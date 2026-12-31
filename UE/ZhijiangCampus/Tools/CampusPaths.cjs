// Read-only survey of the packaged campus source. Both the chart and the
// incremental UE mesh use metres (east, north, height) until serialization.
const fs=require('node:fs'),path=require('node:path');
const round=n=>Math.round(n*1000)/1000;
const key=(m,p,z)=>[m,...p,z].map(x=>typeof x==='number'?round(x):x).join(',');
function bounds(vertices){
    const x=vertices.map(v=>v[0]),y=vertices.map(v=>v[1]);
    return [Math.min(...x),Math.min(...y),Math.max(...x),Math.max(...y)];
}
function survey(root){
    const file=fs.readFileSync(path.join(root,'资源','outputs','枝江一中_无人场景.glb'));
    if(file.toString('ascii',0,4)!=='glTF')throw Error('Missing GLB. Fetch the campus Git LFS assets first.');
    const end=20+file.readUInt32LE(12),data=JSON.parse(file.toString('utf8',20,end));
    const read=i=>{
        const a=data.accessors[i],view=data.bufferViews[a.bufferView];
        const Type={5123:Uint16Array,5125:Uint32Array,5126:Float32Array}[a.componentType];
        return new Type(file.buffer,file.byteOffset+end+8+(view.byteOffset||0)+(a.byteOffset||0),a.count*(a.type==='VEC3'?3:1));
    };
    const supplied=new Map(),faces=[],trees=[],poles=[];
    const ground=data.meshes.find(m=>m.name.includes('地表')&&m.name.includes('车道'));
    if(!ground)throw Error('Campus road geometry not found');
    for(const section of ground.primitives){
        const material=data.materials[section.material].name;
        if(!['pave','sidewalk','asphalt'].includes(material))continue;
        const v=read(section.attributes.POSITION),n=read(section.attributes.NORMAL),ix=read(section.indices);
        for(let i=0;i<ix.length;i+=3){
            const t=[ix[i]*3,ix[i+1]*3,ix[i+2]*3];
            if(!t.every(j=>n[j+1]>.995))continue;
            const p=t.map(j=>[round(v[j]),round(-v[j+2])]);
            const z=v[t[0]+1],box=bounds(p);
            if(box[3]<-78)continue; // The external city highway is beyond the game boundary.
            const k=key(material,box,z);
            supplied.set(k,1+(supplied.get(k)||0));
            faces.push({material,p});
        }
    }
    if(faces.length<200)throw Error('Incomplete road survey');
    for(const node of data.nodes){
        const name=data.meshes[node.mesh]?.name;
        if(!node.translation)continue;
        const [x,z,y]=node.translation;
        if(/^@tree[0-4]$/.test(name))trees.push([x,-y,node.scale[0]]);
        if(name==='@道路灯')poles.push([x,-y,1]);
    }
    if(!trees.length||!poles.length)throw Error('Missing tree or streetlight positions');
    const links=[];
    const sectors=JSON.parse(fs.readFileSync(path.join(root,'资源','work','path_links.json'),'utf8'));
    for(const [sector,roads] of Object.entries(sectors)){
        for(const [material,x,y,u,v,w,z] of roads){
            if(!['pave','sidewalk','asphalt'].includes(material)||!((x===u)!==(y===v))||w<1||z<0||z>.12)
                throw Error('Invalid path in '+sector);
            const l=Math.min(x,u)-(x===u?w/2:0),r=Math.max(x,u)+(x===u?w/2:0),
                  b=Math.min(y,v)-(y===v?w/2:0),t=Math.max(y,v)+(y===v?w/2:0);
            const p=[[l,b],[r,b],[r,t],[l,t]];
            // Skip built-in links when the supplied GLB has been regenerated.
            if(supplied.get(key(material,[l,b,r,t],z))===2)continue;
            for(const [a,h,s] of [...trees,...poles]){
                const clearance=Math.hypot(Math.max(l-a,0,a-r),Math.max(b-h,0,h-t));
                if(clearance<.31*s)throw Error('Path in '+sector+' overlaps a trunk or post at '+[a,h]);
            }
            for(const link of links){
                const [L,B,R,T]=bounds(link.p);
                if(Math.min(r,R)-Math.max(l,L)>.001&&Math.min(t,T)-Math.max(b,B)>.001)
                    throw Error('Overlapping path slabs in '+sector);
            }
            const link={material,p,z};
            links.push(link);
            faces.push(link);
        }
    }
    console.log('CampusPaths:',links.length,'new links,',faces.length,'road faces,',trees.length,'trees,',poles.length,'poles');
    return {links,faces,trees};
}

function bakePaths(dest,links){
    const materialNames=['asphalt','pave'];
    const color={asphalt:[.147027,.155926,.177888],pave:[.450786,.456411,.450786],sidewalk:[.62396,.584078,.508881]};
    const chunks=materialNames.map(()=>({vertices:[],indices:[]}));
    for(const {material,p,z} of links){
        const asphalt=material==='asphalt';
        const {vertices,indices}=chunks[asphalt?0:1];
        const tile=asphalt?5:6.4;
        function quad(points,[east,north,up]){
            const k=vertices.length/11;
            for(const [x,y,h] of points){
                // Match pack.py's world-locked UVs and PrepareCampus.py's axis swap.
                vertices.push(y*100,x*100,h*100,north,east,up,(east?y:x)/tile,-(up?y:h)/tile,...color[material]);
            }
            indices.push(k,k+1,k+2,k,k+2,k+3);
        }
        const top=p.map(([x,y])=>[x,y,z]),base=p.map(([x,y])=>[x,y,-.09]);
        quad(top,[0,0,1]);
        quad([...base].reverse(),[0,0,-1]);
        for(let i=0;i<4;i++){
            const j=(i+1)%4;
            quad([base[i],base[j],top[j],top[i]],[[0,-1,0],[1,0,0],[0,1,0],[-1,0,0]][i]);
        }
    }
    // DreamProps.inl reuse mode. No materials are created or resaved here.
    const buffers=[];
    const putInts=(...a)=>buffers.push(Buffer.from(Int32Array.from(a).buffer));
    const putName=name=>{const b=Buffer.from(name);putInts(b.length);buffers.push(b);};
    putInts(0x5a4a0501,materialNames.length,1);
    for(const name of materialNames)putName('Campus_'+name);
    const sections=chunks.filter(c=>c.indices.length);
    if(!sections.length)throw Error('All links are already in the source campus. Remove the incremental path actor before rebuilding.');
    putInts(1);putName('CampusLinks');putName('CampusLinks');putInts(1,6,0,sections.length);
    for(const section of sections){
        const {vertices,indices}=section;
        if(!vertices.every(Number.isFinite))throw Error('Non-finite vertex');
        putInts(chunks.indexOf(section),vertices.length/11,indices.length/3);
        buffers.push(Buffer.from(Float32Array.from(vertices).buffer),Buffer.from(Int32Array.from(indices).buffer));
    }
    fs.writeFileSync(path.join(dest,'CampusLinks.bin'),Buffer.concat(buffers));
}
module.exports={survey,bakePaths};
