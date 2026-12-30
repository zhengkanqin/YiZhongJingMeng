import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
const $=s=>document.getElementById(s), hid=(id,b)=>$(id).hidden=b
const progress=(n,s)=>{$('progress').textContent=s; document.querySelector('#bar div').style.width=n+'%'}
const pi=Math.PI,{sin,cos,abs,max,min,hypot,atan2}=Math,clamp=(x,l,h)=>max(l,min(x,h)),turn=a=>atan2(sin(a),cos(a))
let tipTime
function notice(s,d=2300){clearTimeout(tipTime);$('notice').textContent=s;hid('notice',false);tipTime=setTimeout(()=>hid('notice',true),d)}
const frame=()=>new Promise(r=>requestAnimationFrame(r))
async function boot(){
 const renderer=new T.WebGLRenderer({antialias:true,powerPreference:'high-performance',logarithmicDepthBuffer:true})
 const canvas=renderer.domElement;$('stage').append(canvas)
 const scene=new T.Scene(),cam=new T.PerspectiveCamera(59,innerWidth/innerHeight,.065,1250)
 let resolution=1
 const ratio=()=>min(1.5,devicePixelRatio,Math.sqrt(3060000/(innerWidth*innerHeight)))*resolution
 function resize(){renderer.setPixelRatio(ratio());renderer.setSize(innerWidth,innerHeight);cam.aspect=innerWidth/innerHeight;cam.updateProjectionMatrix()}
 resize();addEventListener('resize',resize)
 scene.fog=new T.FogExp2(0xd2e3ee,.00225)
 renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap
 const sun=new T.DirectionalLight(0xffefd4,2.18), skyLight=new T.HemisphereLight(0xe4f1ff,0xcdd3cd,1.88)
 scene.add(skyLight,sun,sun.target)
 sun.castShadow=true;sun.shadow.mapSize.set(2048,2048)
 sun.shadow.bias=-.00019;sun.shadow.normalBias=.035;sun.shadow.radius=2
 const sc=sun.shadow.camera
 Object.assign(sc,{near:2,far:460,left:-77,right:77,top:77,bottom:-77});sc.updateProjectionMatrix()
 progress(13,'正在展开离线模型')
 const raw=atob($('payload').textContent.trim());$('payload').remove()
 const bytes=new Uint8Array(raw.length);for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i)
 const glb=await new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()
 const len=new DataView(glb).getUint32(12,true),base=28+len
 const doc=JSON.parse(new TextDecoder().decode(new Uint8Array(glb,20,len)))
 function getView(i){return doc.bufferViews[i]}
 function arr(i){let a=doc.accessors[i],v=getView(a.bufferView),type={5123:Uint16Array,5125:Uint32Array,5126:Float32Array}[a.componentType];return new type(glb,base+v.byteOffset,v.byteLength/type.BYTES_PER_ELEMENT)}
 progress(34,'正在铺设道路与建筑材质')
 const loader=new T.TextureLoader(),sky=await loader.loadAsync(skyData)
 sky.mapping=T.EquirectangularReflectionMapping;sky.colorSpace=T.SRGBColorSpace
 scene.background=sky;scene.environment=sky;scene.environmentIntensity=.26
 const maps=await Promise.all(doc.images.map(async im=>{
   const v=getView(im.bufferView),url=URL.createObjectURL(new Blob([new Uint8Array(glb,base+v.byteOffset,v.byteLength)],{type:im.mimeType}))
   let map=await loader.loadAsync(url);URL.revokeObjectURL(url)
   map.flipY=false;map.colorSpace=T.SRGBColorSpace;map.wrapS=map.wrapT=T.RepeatWrapping;map.anisotropy=4;return map
 }))
 const move={},parts={},trees=[],batch=[],cache={},v3=new T.Vector3(),quat=new T.Quaternion(),scale=new T.Vector3()
 function pbr(k,p){
   if(cache[k])return cache[k]
   let t=maps[p.baseColorTexture?.index]
   let mat=new T.MeshStandardMaterial({vertexColors:true,map:t||null,roughness:k=='reflect'?.22:k=='metal'?.34:.78,metalness:k=='reflect'?.44:k=='metal'?.51:.012,side:T.DoubleSide})
   if(t&&k.startsWith('screen')){mat.emissive.set(0xffffff);mat.emissiveMap=t;mat.emissiveIntensity=.54}
   if(k=='clear'){mat.transparent=true;mat.opacity=.068;mat.depthWrite=false}
   if(k=='glow'){mat.emissive.set(0xede5d6);mat.emissiveIntensity=.78}
   if(k=='reflect'||k=='metal')mat.envMapIntensity=.73
   cache[k]=mat;return mat
 }
 for(const key of Object.keys(metadata.start)){
    move[key]=new T.Group();move[key].name=key;scene.add(move[key])
 }
 const templates={}
 const tracks=new Map(),actors=[],clip=doc.animations?.[0]
 if(clip)for(const ch of clip.channels){
    const s=clip.samplers[ch.sampler]
    tracks.set(doc.nodes[ch.target.node],{times:arr(s.input),values:arr(s.output)})
 }
 const tmpM=new T.Matrix4(),tmpQ=new T.Quaternion(),endQ=new T.Quaternion()
 function animateLesson(ms){
    const inside=rooms.some(([x,y,l])=>abs(cam.position.x-x)<18&&abs(cam.position.z+y+l/2)<19&&cam.position.y<9)
    for(const group of actors){
       const {meshes,members}=group
       let count=0
       for(const {loc,size,track,initial} of members){
          if(loc.distanceToSquared(cam.position)>45*45)continue
          if(track&&inside){
             const {times,values}=track
             const period=times[times.length-1],dt=ms*.001%period
             const offset=dt*(times.length-1)/period,idx=Math.floor(offset)
             tmpQ.fromArray(values,4*idx).slerp(endQ.fromArray(values,4*(idx+1)),offset-idx)
          }else tmpQ.copy(initial)
          tmpM.compose(loc,tmpQ,size)
          for(const mesh of meshes)mesh.setMatrixAt(count,tmpM)
          count++
       }
       for(const mesh of meshes){
          mesh.visible=count>0;mesh.count=count
          if(count)mesh.instanceMatrix.needsUpdate=true
       }
    }
 }
 for(let i=0;i<doc.meshes.length;i++){
    const mesh=doc.meshes[i],name=mesh.name,root=name.split('_')[0],mobile=move[root],isTree=name.startsWith('@tree'),isTemplate=name[0]=='@'
    let bunch={},group=new T.Group()
    group.name=name
    for(const part of mesh.primitives){
        let m=doc.materials[part.material],p=m.pbrMetallicRoughness,at=part.attributes
        const geometry=new T.BufferGeometry(),a=arr(at.POSITION),rgb=p.baseColorFactor
        let color=new Float32Array(a.length)
        for(let j=0;j<a.length;j+=3){color[j]=rgb[0];color[j+1]=rgb[1];color[j+2]=rgb[2]}
        geometry.setAttribute('position',new T.BufferAttribute(a,3))
        geometry.setAttribute('normal',new T.BufferAttribute(arr(at.NORMAL),3))
        geometry.setAttribute('color',new T.BufferAttribute(color,3))
        if(at.TEXCOORD_0!==undefined)geometry.setAttribute('uv',new T.BufferAttribute(arr(at.TEXCOORD_0),2))
        geometry.setIndex(new T.BufferAttribute(arr(part.indices),1))
        let key=m.alphaMode==='BLEND'?'clear':m.emissiveTexture?'screen'+m.emissiveTexture.index:p.baseColorTexture?'tex'+p.baseColorTexture.index:m.emissiveFactor?'glow':/glass|t_gl[123]|windshield/.test(m.name)?'reflect':p.metallicFactor>.28?'metal':'plain'
        if(!bunch[key])bunch[key]={mat:pbr(key,p),pieces:[]}
        bunch[key].pieces.push(geometry)
    }
    const placements=doc.nodes.filter(n=>n.mesh===i)
    const actor=name.startsWith('@课堂')?{meshes:[],members:placements.map(n=>({loc:new T.Vector3().fromArray(n.translation),size:new T.Vector3().fromArray(n.scale),initial:new T.Quaternion().fromArray(n.rotation),track:tracks.get(n)}))}:null
    if(actor)actors.push(actor)
    if(mobile){
       let pivot=new T.Group(),offset=new T.Vector3()
       if(name.includes('_')){
        let left=name.endsWith('L')?-1:1,front=name.includes('_F')?-1:1
        if(root==='car')offset.set(.804*left,.333,1.405*front)
        else if(root==='guide'){let leg=name.includes('leg');offset.set((leg?.1:.205)*left,leg?.86:1.405,0)}
        else offset.set(0,.243,.635*front)
       }
       pivot.position.copy(offset);group.position.copy(offset).negate();pivot.add(group);mobile.add(pivot);parts[name]=pivot
    }else if(!isTemplate)scene.add(group)
    let matrices=placements.map(n=>new T.Matrix4().compose(v3.fromArray(n.translation),quat.fromArray(n.rotation),scale.fromArray(n.scale)))
    if(isTree){
       templates[name]=matrices
       let low=[]
       const color=[0x4e7937,0x437445,0x759341,0x355f49,0xa1853e][Number(name.at(-1))]
       for(let i=0;i<6;i++){
           let g=new T.IcosahedronGeometry(1,0)
           let a=i*1.25664,top=i===5,s=top?2.78:2.27
           g.scale(s,s*1.12,s).translate(top?0:2.15*cos(a),top?6.92:4.96+.36*cos(a),top?0:2.15*sin(a))
           low.push(g)
       }
       let g=mergeGeometries(low),obj=new T.InstancedMesh(g,new T.MeshLambertMaterial({color}),matrices.length)
       obj.frustumCulled=false;obj.receiveShadow=true;scene.add(obj)
       obj.instanceMatrix.setUsage(T.DynamicDrawUsage);trees.push({obj,matrices,far:true})
    }
    for(const {mat,pieces} of Object.values(bunch)){
        let g=pieces.length===1?pieces[0]:mergeGeometries(pieces)
        g.computeBoundingSphere()
        let obj
        if(isTemplate){
            obj=new T.InstancedMesh(g,mat,matrices.length)
            matrices.forEach((m,k)=>obj.setMatrixAt(k,m));scene.add(obj)
            if(actor){actor.meshes.push(obj);obj.instanceMatrix.setUsage(T.DynamicDrawUsage);obj.frustumCulled=false}
            if(isTree){obj.frustumCulled=false;obj.instanceMatrix.setUsage(T.DynamicDrawUsage);trees.push({obj,matrices})}
        }else{
            obj=new T.Mesh(g,mat);group.add(obj)
            if(!mobile&&!name.startsWith('00'))batch.push(obj)
        }
        obj.receiveShadow=true;obj.castShadow=!mat.transparent&&!name.startsWith('00 地表')
    }
    if(i%20===0){progress(40+Math.round(46*i/doc.meshes.length),'正在布置楼群、树木和车辆');await frame()}
 }
 const treeM=Object.values(templates).flat(),fake=new T.Object3D()
 const dotTex=document.createElement('canvas');dotTex.width=dotTex.height=64
 const ctx=dotTex.getContext('2d'),cg=ctx.createRadialGradient(32,32,1,32,32,32)
 cg.addColorStop(0,'#0c2119ba');cg.addColorStop(.55,'#0c211976');cg.addColorStop(1,'#0c211900');ctx.fillStyle=cg;ctx.fillRect(0,0,64,64)
 const shadowMat=new T.MeshBasicMaterial({map:new T.CanvasTexture(dotTex),transparent:true,opacity:.65,depthWrite:false})
 const plane=new T.PlaneGeometry(1,1).rotateX(-pi/2),blobs=new T.InstancedMesh(plane,shadowMat,treeM.length)
 treeM.forEach((m,i)=>{let a=m.elements;fake.position.set(a[12],.005,a[14]);let h=Math.hypot(a[0],a[2])*9;fake.scale.set(h,1,h);fake.updateMatrix();blobs.setMatrixAt(i,fake.matrix)})
 scene.add(blobs)
 let rides=[{id:'moto1',label:'青色电动车'},{id:'moto2',label:'米色电动车'},{id:'car',label:'黑色轿车'}]
 for(let v of rides){v.car=v.id==='car';v.obj=move[v.id];v.shadow=new T.Mesh(plane,shadowMat);v.shadow.scale.set(v.car?3.1:1.2,1,v.car?6.2:2.7);v.obj.add(v.shadow);v.shadow.position.y=.018}
 const person=move.guide,rider=move.motoRider
 const pos={x:0,y:-16},fly={x:0,y:-16,h:3}
 let mode='walk',active=null,first=false,yaw=0,pitch=0,heading=0,pace=0,walk=0,keys={},dirty=true,elevation=.04,lookYaw=0,lookPitch=0,oldView,near=null,locked=false,drag=false,hopping=false
 const grid=new Map(),cell=(x,y)=>Math.floor(x/10)*1000+Math.floor(y/10)
 for(let b of metadata.colliders){
   for(let x=Math.floor((b[0]-2)/10);x<=Math.floor((b[2]+2)/10);x++)for(let y=Math.floor((b[1]-2)/10);y<=Math.floor((b[3]+2)/10);y++){
      let k=x*1000+y;if(!grid.has(k))grid.set(k,[]);grid.get(k).push(b)
   }
 }
 function wall(x,y,r){
   let set=grid.get(cell(x,y));if(!set)return false
   for(let b of set){let dx=x-clamp(x,b[0],b[2]),dy=y-clamp(y,b[1],b[3]);if(dx*dx+dy*dy<r*r)return true}return false
 }
 function distance(v,x,y){
    let a=x-v.x,b=y-v.y
    return hypot(max(0,abs(a*cos(v.h)-b*sin(v.h))-(v.car?.97:.355)),max(0,abs(a*sin(v.h)+b*cos(v.h))-(v.car?2.37:.94)))
 }
 function free(x,y,r,exclude){
   return x>-346.6+r&&x<181-r&&y>-64+r&&y<327-r&&!wall(x,y,r)&&!rides.some(v=>v!==exclude&&distance(v,x,y)<r)
 }
 const dorms=[-236,-278,-322].flatMap((x,i)=>[190.4,260.8].map((y,j)=>[x,y,i+1+j*3]))
 function dormAt(x,y){return dorms.find(([a,b])=>abs(x-a)<11.21&&abs(y-b)<22.61)}
 const rooms=[[-60.35,81.76,12.16],[57.25,81.76,12.16],[-59.95,221,12.2]]
 // Localised ambient shadows keep the classroom readable under the roof.
 const shade=new T.InstancedMesh(plane,shadowMat,rooms.length*44)
 let si=0
 function contact(x,y,z,w,d){
   fake.position.set(x,z,-y);fake.scale.set(w,1,d);fake.updateMatrix()
   shade.setMatrixAt(si++,fake.matrix)
 }
 for(const [x,y,l] of rooms){
    for(let j=0;j<5;j++)for(let u of [-3.38,-1.35,1.35,3.38]){
       contact(x+u,y+3.03+j*1.389,.148,2.29,1.49)
       contact(x+u,y+2.51+j*1.389,.148,1.9,1.12)
    }
    contact(x-.94,y+l-1.49,.311,2.5,1.23)
    contact(x-4.19,y+l-.45,.148,1.27,1.17)
    contact(x-.13,y+.43,.148,5.83,1.18)
    contact(x-3.96,y+.4,.148,2.16,1.19)
 }
 scene.add(shade)
 const deskLamps=[0,1].map(()=>{const l=new T.PointLight(0xfff4db,0,7.4,2);scene.add(l);return l})
 function ground(x,y){
   if(dormAt(x,y))return .145
   for(const [a,b,l] of rooms)if(abs(x-a)<4.91&&y>b&&y<b+l)return abs(x-a)<3.78&&y>b+l-2.025?.308:.144
   if(y>37.95&&y<145.05&&abs(x)<16)return .055-.111*clamp(Math.ceil(min(y-38,145-y,16-abs(x))/.9)-1,0,4)
   if(((abs(x)>=51&&abs(x)<107)&&(y>37.9&&y<130.5))||((x<-51&&x>-108)&&(y>186&&y<282.5)))return .12
   if(x< -149&&y<142)return .093
   if(x< -144&&x>-198&&y>242&&y<285)return .089
   if(abs(x)<11&&y>178&&y<204)return .122
   if(abs(x)<28&&y>15.8&&y<178)return .058
   return .042
 }
 function rightHere(v){
    for(let d of [v.car?1.74:1.08,2.3,3.5,4.3])for(let a of [-pi/2,pi/2,pi,0,.7,-.7,2.4,-2.4]){
       let x=v.x+d*sin(v.h+a),y=v.y+d*cos(v.h+a)
       if(free(x,y,.38))return {x,y}
    }
    return null
 }
 function findRide(){
    let d=2.15,n=null
    for(let v of rides){let dd=distance(v,pos.x,pos.y);if(dd<d){d=dd;n=v}}
    return n
 }
 function updateUI(){
    const f=mode==='fly',d=mode==='drive'
    $('modebox').textContent=f?'自由飞行':d?active.label:first?'第一人称':'第三人称'
    $('controls').innerHTML=(f?[['WASD','飞行'],['Q / E','降升'],['Shift','加速'],['V','返回'],['Esc','释放鼠标']]:d?[['W S','前后'],['A D','转向'],['空格','刹车'],['F','下车'],['V','自由视角']]:[['WASD','移动'],['Shift','快跑'],['C','人称'],['V','自由视角'],['F','驾驶'],['Esc','释放鼠标']]).map(([key,label])=>'<span class="ctrl"><kbd>'+key+'</kbd>'+label+'</span>').join('')
    hid('speed',!d);hid('prompt',true);near=null
    dirty=true
 }
 function parkRide(v){
    v.obj.position.set(v.x,ground(v.x,v.y),-v.y);v.obj.rotation.y=-v.h
    v.shadow.position.y=.024
 }
 function warp(x,y,h=0,fp=false,p=0){
    if(active)active.speed=0
    if(!free(x,y,.31)){
      for(let i=0;i<225;i++){
       let r=.42*Math.sqrt(i),a=i*2.4
       if(free(x+r*sin(a),y+r*cos(a),.32)){x+=r*sin(a);y+=r*cos(a);break}
      }
    }
    keys={};mode='walk';active=null;pos.x=x;pos.y=y;first=fp;yaw=heading=h;pitch=p;elevation=ground(x,y);pace=0;updateUI()
 }
 function reset(){
    for(let v of rides){let [x,y,z,a]=metadata.start[v.id];Object.assign(v,{x,y,h:-a,speed:0});parkRide(v)}
    warp(0,-18.35,0,false,.102)
 }
 function toggleVehicle(){
   if(mode==='fly')return
   if(active){
      const next=rightHere(active);if(!next)return notice('这里空间不足，请先开到空旷处')
      active.speed=0;warp(next.x,next.y,active.h,false,-.05);return
   }
   let n=findRide();if(!n)return notice('靠近车辆后按 F，按 M 可查看车辆位置')
   active=n;active.speed=0;mode='drive';yaw=n.h;pitch=-.215;keys={};updateUI()
 }
 function toggleFlight(){
   if(mode==='fly'){mode=active?'drive':'walk';yaw=lookYaw;pitch=lookPitch}
   else{
      if(active)active.speed=0
      lookYaw=yaw;lookPitch=pitch;mode='fly'
      Object.assign(fly,{x:cam.position.x,y:-cam.position.z,h:cam.position.y})
      notice('自由飞行　Q 下降　E 上升　V 返回')
   }
   keys={};updateUI()
 }
 function drive(dt){
    let v=active,th=(keys.KeyW?1:0)-(keys.KeyS?1:0),steer=(keys.KeyD?1:0)-(keys.KeyA?1:0)
    let b=keys.Space?12:th&&v.speed*th<0?8:!th?2.55:0
    if(b)v.speed=Math.sign(v.speed)*max(0,abs(v.speed)-b*dt)
    else v.speed=clamp(v.speed+th*(v.car?5:4.2)*dt,-4.4,v.car?14:10)
    let delta=v.speed*dt,dh=steer*clamp(delta/(v.car?4.1:2.45),-1.85*dt,1.85*dt)
    let h=v.h+dh,x=v.x+sin(h)*delta,y=v.y+cos(h)*delta
    const ok=(x,y,h)=>(v.car?[-1.45,0,1.45]:[-.51,.51]).every(a=>free(x+sin(h)*a,y+cos(h)*a,v.car?.99:.447,v))
    if(ok(x,y,h)){
        v.x=x;v.y=y;v.h=h;yaw+=dh
        for(let k of (v.car?['FL','FR','RL','RR']:['F','R']))parts[v.id+'_'+k].rotation.x-=delta/(v.car?.333:.243)
    }else v.speed=0
    if(abs(v.speed)>.25&&performance.now()-lastAim>1100)yaw+=turn(h-yaw)*min(dt*3.35,1)
    parkRide(v);$('speed').innerHTML='<b>'+(v.speed<-.08?'R ':'')+Math.round(abs(v.speed)*3.6)+'</b>km/h'
 }
 const focus=new T.Vector3(),front=new T.Vector3()
 function step(dt){
   let dz=(keys.KeyW?1:0)-(keys.KeyS?1:0),dx=(keys.KeyD?1:0)-(keys.KeyA?1:0)
   let run=keys.ShiftLeft||keys.ShiftRight,l=max(1,hypot(dz,dx));dz/=l;dx/=l
   if(mode==='walk'){
      let speed=run?7:3.55,u=(dz*sin(yaw)+dx*cos(yaw))*dt*speed,v=(dz*cos(yaw)-dx*sin(yaw))*dt*speed
      if(free(pos.x+u,pos.y,.32))pos.x+=u;else u=0
      if(free(pos.x,pos.y+v,.32))pos.y+=v;else v=0
      if(u||v){heading+=turn(atan2(u,v)-heading)*min(1,dt*16);walk+=hypot(u,v)*(run?2.23:3.1)}
      pace+=((u||v?1:0)-pace)*min(1,dt*14)
      let wave=sin(walk)*pace*(run?.85:.57)
      parts.guide_legL.rotation.x=-wave;parts.guide_legR.rotation.x=wave
      parts.guide_armL.rotation.x=wave*.73;parts.guide_armR.rotation.x=-wave*.73
      let n=findRide()
      if(near!==n){near=n;hid('prompt',!near);if(near)$('prompt').innerHTML='<kbd>F</kbd> 驾驶'+near.label}
      elevation+=(ground(pos.x,pos.y)-elevation)*min(1,dt*18)
      person.position.set(pos.x,elevation+abs(sin(walk))*.039*pace,-pos.y);person.rotation.y=-heading
   }else if(mode==='drive')drive(dt)
   else{
      let z=dz*cos(pitch),speed=(run?58:16)*dt
      fly.x=clamp(fly.x+(z*sin(yaw)+dx*cos(yaw))*speed,-610,460)
      fly.y=clamp(fly.y+(z*cos(yaw)-dx*sin(yaw))*speed,-465,555)
      fly.h=clamp(fly.h+(dz*sin(pitch)+(keys.KeyE?1:0)-(keys.KeyQ?1:0))*speed,.51,480)
   }
   person.visible=!active&&(!first||mode==='fly')
   rider.visible=!!active&&!active.car
   if(rider.visible){rider.position.copy(active.obj.position);rider.rotation.y=-active.h}
   camera()
 }
 function camera(){
    const flying=mode==='fly',car=active?.car,t=flying?fly:(active||pos)
    const height=flying?fly.h:active?ground(t.x,t.y)+(car?2.06:1.73):elevation+(first?1.64:1.51)
    let dist=(flying||(!active&&first))?0:car?9.24:active?6.18:6.18
    let sy=sin(yaw),cy=cos(yaw)
    if(dist){
       for(let d=active?1.1:.27;d<dist;d+=.17){
          if(wall(t.x-d*sy,t.y-d*cy,.16)){dist=max(.03,d-.18);break}
       }
       if(dist<1.05&&!active)person.visible=false
    }
    const rise=dist*(active?.04:.064)-Math.sin(pitch)*dist*(active?.78:1.01)
    const interior=dormAt(t.x,t.y)||(abs(t.x)>51&&abs(t.x)<108&&t.y>37&&t.y<283)||(t.x<-143&&t.x>-201&&t.y>240&&t.y<282)||(abs(t.x)<19&&t.y>177&&t.y<203)
    cam.position.set(t.x-sy*dist,clamp(height+rise,flying?.45:ground(t.x,t.y)+.64,!flying&&interior?3.27:720),-t.y+cy*dist)
    cam.rotation.set(pitch,-yaw,0,'YXZ')
    const currentRoom=rooms.find(([x,y,l])=>abs(t.x-x)<8&&t.y>y-2&&t.y<y+l+2&&height<4.2)
    const house=height<4.2?dormAt(t.x,t.y):null
    for(let i=0;i<2;i++){
       const light=deskLamps[i];light.intensity=currentRoom?5.2:0
       if(house){
          const room=t.x>house[0]+1.42
          light.intensity=room?5.9:2.8
          if(room)light.position.set(house[0]+3.75+i*4.865,2.808,-house[1]-15.54)
          else light.position.set(house[0],2.812,-clamp(t.y-2.25+4.5*i,house[1]-21,house[1]+21))
       }
       if(currentRoom)light.position.set(currentRoom[0]-.3,2.99,-currentRoom[1]-3.2-i*5.95)
    }
    focus.set(t.x,0,-t.y);front.set(sy,0,-cy)
    let radius=flying?clamp(fly.h*1.86+94,94,390):64
    let snap=radius*2/2048,center=focus.clone().addScaledVector(front,flying?0:22)
    center.x=Math.round(center.x/snap)*snap;center.z=Math.round(center.z/snap)*snap
    sun.target.position.copy(center);sun.position.copy(center).add(new T.Vector3(92,130,189))
    if(sc.right!==radius){sc.left=sc.bottom=-radius;sc.right=sc.top=radius;sc.far=radius>190?820:460;sc.updateProjectionMatrix()}
 }
 let lastTree={x:8000,y:0,yaw:0}
 function cull(){
   let x=cam.position.x,y=-cam.position.z,h=cam.position.y
   if(hypot(x-lastTree.x,y-lastTree.y)<4&&abs(lastTree.yaw-yaw)<.22&&abs(h-lastTree.h)<10&&abs(pitch-lastTree.p)<.11)return
   lastTree={x,y,yaw,h,p:pitch}
   const visible=new Map(),sy=sin(yaw),cy=cos(yaw)
   for(let {obj,matrices,far} of trees){
      let lists=visible.get(matrices)
      if(!lists){lists=[[],[]];matrices.forEach(m=>{
         let a=m.elements[12]-x,b=-m.elements[14]-y,d=hypot(a,b)
         if(d<78||(d<min(785,h*2.3+352)&&(h>35||abs(pitch)>.65||(a*sy+b*cy)>d*(cam.aspect>2.1?.14:.31))))lists[d>120&&h<120?1:0].push(m)
      });visible.set(matrices,lists)}
      const list=lists[far?1:0]
      obj.count=list.length;list.forEach((m,i)=>obj.setMatrixAt(i,m));obj.instanceMatrix.needsUpdate=true
   }
   for(const obj of batch){const s=obj.geometry.boundingSphere
      obj.visible=s.center.distanceTo(cam.position)<max(318,h*2.34+275)+s.radius
   }
 }
 // UI and keyboard
 __UI__
}
boot().catch(e=>{console.error(e);progress(100,'加载失败，请用开启硬件加速的新版 Chrome 或 Edge 打开。 '+e.message)})
