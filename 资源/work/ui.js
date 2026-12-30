const targets=[
 ['校门广场',0,-18.35,0,false,.102],['唤醒石',0,19,0,true,.052],['升旗台',-7,145,.13,false,.09],['文化楼',0,162,0,true,.425],
 ['文英楼',-79.2,78.72,0,true,.12],['文英教室',-60.35,83.12,0,true,-.052],
 ['文慧楼',79.2,78.72,0,true,.12],['文慧教室',57.25,83.12,0,true,-.052],
 ['文萃楼',-79.6,202,0,true,.42],['文萃教室',-59.95,222.36,0,true,-.052],
 ['田径场',-250.4,-29.5,0,false,.005],['篮球场',-235,80,-pi/2,true,0],
 ['食堂',-169.5,253,0,true,0],['学生公寓',-256.7,226.8,-.448,true,.255],
 ['湖畔',110,280,-2.31,true,.076],['综合楼',90,-58,.53,true,.39],
 ['八人寝室',-275.28,205.94,pi/2,true,-.124],['公寓走廊',-278,211.3,pi,true,-.079]
]
const map=$('map'),help=$('help'),modal=()=>map.open||help.open
function locationName(x,y){
 for(const [i,[a,b,l]] of rooms.entries())if(abs(a-x)<4.94&&y>b&&y<b+l)return targets[5+i*2][0]
 if(y<-2&&abs(x)<55)return '校门广场'
 if(x< -149&&y<59)return '田径场'
 if(x< -149&&y<143)return x< -219?'篮球场':'综合球场'
 const b=dormAt(x,y)
 if(b)return b[2]+'号楼 · '+(x>b[0]+1.4&&abs(y-b[1]-15.54)<2.22?'八人寝室':'公寓走廊')
 if(x< -215&&y>=162)return '学生公寓'
 if(x< -136&&y>228)return '食堂'
 if(x>40&&y>200)return '湖畔'
 if(x>60&&y<23)return '综合楼'
 if(x<-55&&y<9)return '艺体楼'
 if(abs(x)<32)return y>175?'文化楼':y>143?'升旗台':y>35?'下沉广场':y>17?'唤醒石':'校门'
 if(x<-48&&x>-113&&y>183)return '文萃楼'
 if(y>35&&y<139&&abs(x)<113)return x<0?'文英楼':'文慧楼'
 return '校园林荫道'
}
let plan='<rect x="-352" y="-331" width="537" height="400" fill="#93ba90"/><g fill="none" stroke="#e4e2d5" stroke-width="8"><path d="M-338 -151H155 M-135 -298V-11H39 M0 60V-170 M-340 -226H-132 M-44 -151V-295H42V-152 M-134 -295H-42 M-130 -11H152V57H63V-16 M133 -150V-18 M-260 -151V-282 M-302 -151V-282 M-215 -151V-282 M-130 -78H130 M-111 -109H132"/></g>'
function rect(x,y,w,h,col='#638aa0',r=1){return '<rect x="'+(x-w/2)+'" y="'+(-y-h/2)+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+col+'"/>'}
plan+=rect(0,91,52,163,'#ebe7d8')+rect(0,0,64,8,'#eeeadd')+rect(0,30,10,7,'#679848',3)+rect(0,30,8,1.8,'#fcfcfc')+rect(0,191,119,16)+rect(0,191,40,25,'#406984')+rect(81,249,68,70,'#5fa6bb',17)+rect(-250,11,179,93,'#bc7a66',48)+rect(-250,11,154,70,'#85af75',36)+rect(-250,11,110,63,'#91bf83',3)+rect(-252,63,148,8,'#e8ebea')+rect(-169,264,56,39)+rect(-97,-19,53,41)+rect(108,-28,61,37)+rect(116,0,31,21)
for(let x of [-79,79,-79.6]){
 let b=x===-79.6?208:70
 for(let a of [-1,1])plan+=rect(x+a*20,b+26,13,b===208?72:67)+rect(x+a*20,b-17,12,28,'#87a6b5')
 for(let y of [b+1,b+48])plan+=rect(x,y,32,6,'#f1f1e9')
}
for(let x of [-322,-278,-236])for(let y of [190,261])plan+=rect(x,y,23,45)
for(let i=0;i<6;i++)for(let j=0;j<4;j++)plan+=rect(-329+31*i,79+j*17.5,28,15,i<4?'#448e7a':'#c28575')
plan+='<path d="M-350 68H188" stroke="#e2dfd3" stroke-width="10"/>'
function markers(scale=1){
 let a=mode==='fly'?fly:active||pos
 return rides.map(v=>'<circle cx="'+v.x+'" cy="'+(-v.y)+'" r="'+scale*3+'" fill="#103d4b" stroke="white" stroke-width=".8"/>').join('')+'<g transform="translate('+a.x+' '+(-a.y)+') rotate('+(yaw*180/pi)+') scale('+scale+')"><path d="M0 -8L6 6 0 4 -6 6Z" fill="#f48832" stroke="white" stroke-width="1.6"/></g>'
}
function jump(i){
 let t=targets[i];map.close();warp(...t.slice(1));notice('已到达 · '+t[0],1450)
}
function drawMap(){
 $('plan').innerHTML='<svg viewBox="-355 -335 548 411">'+plan+targets.map(([a,x,y],i)=>{
    let off=({3:[17,-23],4:[-7,-9],5:[-1,-27],6:[10,-12],7:[-2,-26],9:[11,-9],13:[12,-5],16:[2,12],17:[-9,-11]})[i]||[0,-12]
    return '<g data-id="'+i+'" transform="translate('+(x+off[0])+' '+(-y+off[1])+')"><circle r="10" fill="#124956" stroke="white" stroke-width="1.1"/><text y="3.4" font-size="9.5" font-weight="600" text-anchor="middle" stroke="none" fill="#fff">'+(i+1)+'</text></g>'
 }).join('')+markers(1.15)+'<g transform="translate(164 -298)" fill="#153e4a" stroke="none" font-size="11"><text x="8">北</text><path d="M5 -5H-18" stroke="#153e4a"/><path d="M-22 -5L-13 -9V-1Z"/></g></svg>'
 $('plan').querySelectorAll('[data-id]').forEach(g=>g.onclick=()=>jump(+g.dataset.id))
}
targets.forEach((t,i)=>{
 const b=document.createElement('button');b.innerHTML='<b>'+String(i+1).padStart(2,'0')+'</b>'+t[0];b.onclick=()=>jump(i);$('jump').append(b)
})
rides.forEach(v=>{
 const b=document.createElement('button');b.className='vbtn';b.textContent=v.label
 b.onclick=()=>{let p=rightHere(v);if(!p){map.close();return notice('请按 R 重置车辆位置')}
    map.close();warp(p.x,p.y,atan2(v.x-p.x,v.y-p.y),false,-.19)
 };$('rides').append(b)
})
function toggleDialog(d){
 if(d.open){d.close();return}
 if(modal())return
 keys={};drag=false;document.body.classList.remove('hide')
 if(document.pointerLockElement)document.exitPointerLock()
 if(d===map)drawMap();d.showModal()
}
for(let d of [map,help])d.addEventListener('click',e=>{
 if(e.target!==d)return
 const r=d.getBoundingClientRect()
 if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)d.close()
})
$('mapBtn').onclick=()=>toggleDialog(map);$('helpBtn').onclick=()=>toggleDialog(help)
$('fullscreenBtn').onclick=()=>{(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()).catch(()=>notice('浏览器未允许全屏'))}
function shoot(){
 let old=renderer.getPixelRatio()
 try{
  renderer.setPixelRatio(1);renderer.setSize(3840,2160,false);cam.aspect=16/9;cam.updateProjectionMatrix()
  renderer.render(scene,cam)
  canvas.toBlob(blob=>{
   if(!blob)return notice('当前显卡暂未能保存 4K 图片')
   let url=URL.createObjectURL(blob),link=document.createElement('a')
   link.href=url;link.download='枝江一中_'+$('where').textContent+'_'+Date.now()+'.png';link.click()
   setTimeout(()=>URL.revokeObjectURL(url),8000);notice('已生成 3840 × 2160 画面')
  },'image/png')
 }finally{resize();dirty=true}
}
$('cameraBtn').onclick=shoot
let lastAim=0,waiting=false
async function capture(){
 if(modal()||waiting||locked)return
 waiting=true
 try {await canvas.requestPointerLock()}catch(e){notice('可按住鼠标拖动视角，稍后再单击锁定')}finally{waiting=false}
}
$('play').onclick=capture
canvas.addEventListener('click',()=>{if(!moved)capture()})
let moved=false
canvas.addEventListener('mousedown',e=>{if(!e.button){drag=true;moved=false}})
addEventListener('mouseup',()=>drag=false)
document.addEventListener('pointerlockchange',()=>{
 locked=document.pointerLockElement===canvas;document.body.classList.toggle('locked',locked);drag=false
 if(!locked){keys={};document.body.classList.remove('hide')}
})
document.addEventListener('pointerlockerror',()=>notice('可拖动鼠标转头，稍后再试锁定'))
document.addEventListener('mousemove',e=>{
 if((locked||drag)&&!modal()){
    if(abs(e.movementX)+abs(e.movementY)>0)moved=true
    yaw+=e.movementX*.00215;pitch=clamp(pitch-e.movementY*.00215,-1.5,1.48)
    lastAim=performance.now();dirty=true
 }
})
const release=()=>{keys={};drag=false;if(active)active.speed=0}
addEventListener('blur',release)
document.addEventListener('visibilitychange',release)
addEventListener('keydown',e=>{
 let k=e.code
 if(e.ctrlKey||e.metaKey||e.altKey)return
 if(k==='KeyM'||k==='KeyH'){if(!e.repeat)toggleDialog(k==='KeyM'?map:help);return}
 if(modal())return
 if(['Space','Tab','KeyW','KeyA','KeyS','KeyD','KeyF','KeyV','KeyC','KeyR','KeyQ','KeyE','KeyP'].includes(k))e.preventDefault()
 if(e.repeat)return
 keys[k]=true;dirty=true
 if(k==='KeyF')toggleVehicle()
 if(k==='KeyV')toggleFlight()
 if(k==='KeyC'&&mode==='walk'){first=!first;updateUI()}
 if(k==='KeyR'){reset();notice('已返回校门，车辆已归位')}
 if(k==='Tab')document.body.classList.toggle('hide')
 if(k==='KeyP')shoot()
})
addEventListener('keyup',e=>{delete keys[e.code]})
let t0=performance.now(),lastUI=-500,lastDraw=0,slow=0
function minimap(t){
 let p=mode==='fly'?fly:active||pos,dist=mode==='fly'?clamp(fly.h*1.6,136,585):128
 $('where').textContent=locationName(p.x,p.y)
 $('nearby').innerHTML='<svg viewBox="'+[p.x-dist/2,-p.y-dist/2,dist,dist].join(' ')+'">'+plan+markers(dist/100)+'</svg>'
 lastUI=t
}
reset();step(0);animateLesson(0);progress(90,'正在准备光照与阴影');await frame();cull()
renderer.render(scene,cam);progress(100,'校园准备就绪');await frame()
$('loading').style.opacity=0;$('loading').style.pointerEvents='none';setTimeout(()=>$('loading').remove(),400)
function tick(t){
 requestAnimationFrame(tick)
 let dt=clamp((t-t0)/1000,0,.10);t0=t
 if(document.hidden||modal())return
 let moving=Object.keys(keys).length||pace>.002||(active&&abs(active.speed)>.003)
 if(moving&&dt>.042){slow++}else if(moving){slow=Math.max(0,slow-.6)}
 if(slow>19&&resolution>.76){resolution=.76;resize();slow=0}
 if(!moving&&!dirty&&resolution<1&&t-lastDraw>325){resolution=1;resize();dirty=true;slow=0}
 const lesson=rooms.some(([x,y,l])=>abs(cam.position.x-x)<18&&abs(cam.position.z+y+l/2)<19&&cam.position.y<9)
 if(!dirty&&!moving&&t-lastDraw<(lesson?30:350))return
 dirty=false
 let n=max(1,Math.ceil(dt/.0167))
 for(let i=0;i<n;i++)step(dt/n)
 animateLesson(t);cull();if(t-lastUI>112)minimap(t)
 renderer.render(scene,cam);lastDraw=t
}
minimap(t0);requestAnimationFrame(tick)
