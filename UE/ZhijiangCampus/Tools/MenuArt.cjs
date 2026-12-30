// Interface art packer. The imported UI assets hold the lossless source pixels in Unreal.
const fs=require("node:fs"),path=require("node:path");
const home=process.env.campus_root||path.resolve(__dirname,"../../..");
const sharp=require(path.join(home,".review-build","ZJCampusReview_30Dec26","node_modules","sharp"));
const out=path.join(process.env.campus_build||path.join(home,".review-build","Campus"),"Export");
const [gate,brush]=process.argv.slice(2);
if(gate!=="--icon"&&(!gate||!brush))throw new Error("MenuArt.cjs <night-gate.png> <white-calligraphy.png>");
fs.mkdirSync(out,{recursive:true});
async function pixels(im,name){
  const {data:bytes,info:{width:w,height:h}}=await im.ensureAlpha().raw().toBuffer({resolveWithObject:true});
  const head=Buffer.alloc(8);
  if(w>4096||h>4096||bytes.length!==w*h*4)throw Error(name);
  head.writeUInt32LE(w,0);head.writeUInt32LE(h,4);
  for(let b=0;b<bytes.length;b+=4){const r=bytes[b];bytes[b]=bytes[b+2];bytes[b+2]=r}
  fs.writeFileSync(path.join(out,name+".bin"),Buffer.concat([head,bytes]));
  console.log(name,w,h);
}
// Single monochrome atlas for wax, brushwork, gradients, mist and light. No external UI pack.
function ink(){
  const w=1024,h=1024,p=Buffer.alloc(w*h*4,0);
  const {sin,cos,abs,pow,exp,sqrt,floor,max,min,hypot}=Math,clamp=t=>max(0,min(1,t));
  function plot(x,y,v){const b=(y*w+x)*4;p[b]=p[b+1]=p[b+2]=255;p[b+3]=Math.round(255*clamp(v))}
  function copy(X,Y,W,H,f){
    for(let y=0;y<H;y++)for(let x=0;x<W;x++)plot(x+X,y+Y,f((x+.5)/W,(y+.5)/H,x,y))
  }
  const rnd=(x,y)=>{let a=Math.imul(x,2654435769)^Math.imul(y,1597334677);a=Math.imul((a^(a>>>16)),0x7feb352d);a=Math.imul((a^(a>>>15)),0x846ca68b);return ((a^(a>>>16))>>>0)/4294967295};
  const lerp=(l,r,t)=>l+(r-l)*t;
  function noise(x,y){
    const i=floor(x),j=floor(y),a=x-i,b=y-j;
    return lerp(lerp(rnd(i,j),rnd(i+1,j),a),lerp(rnd(i,j+1),rnd(i+1,j+1),a),b)
  }
  // Full broad, slightly curved dry brush. The bristles lift individually at the edges.
  copy(0,0,1024,204,(u,v,x,y)=>{
    const b=v-.512+.045*sin(u*4.1)-.027*sin(2.7+u*6.83),z=b*210;
    const bristle=noise(u*3,z*1.07),bundle=noise(u*5,z*.186),fin=noise(u*27,z*1.5);
    const brush=abs(b)*2;
    const edge=(.84-.177*pow(u,6)+.031*sin(u*54+7)+.022*sin(u*94-2)+.019*sin(u*412)-brush)/.106;
    const left=clamp((u-.041-.066*brush-.045*(bundle-.5)-.029*bristle-.019*fin)/.016);
    const right=clamp((.977-.088*bristle-.055*bundle-.084*brush-u+.039*(fin-.5))/.019);
    const fill=clamp(edge+.7*(bristle+bundle-.8))*left*right;
    const grit=rnd(x,y),scratch=clamp((.27-bristle*fin)*clamp((brush-.48)*3)*3.4);
    const middle=clamp((.59-brush)*6)*clamp(1-abs(u-.485)*2);
    let a=fill*(.923+.069*grit-.053*scratch+.029*middle-.17*scratch*scratch);
    if((abs(b)>.315||abs(u-.5)>.306)&&abs(b)<.492&&u>.012&&u<.99){
       const hairs=clamp((noise(u*15,z*2.6)-.65)*5)*clamp(1-abs(b)*1.89);
       a=max(a,hairs*.62);
    }
    return clamp(a+middle*.058)
  });
  copy(0,208,1024,122,(u,v,x,y)=>{
    const dy=abs(v-.5+.045*sin(u*6)-.029*sin(u*20));
    let e=pow(clamp(1-abs(u*2-1)**4),2);
    return clamp(1-2*dy)**.38*e*(.66+.34*noise(u*8,v*75)+.09*rnd(x,y))
  });
  copy(0,336,1024,42,(u,v,x,y)=>clamp((1-abs(v*2-1))**.6*(1-abs(u*2-1)**1.6)*(.4+noise(u*9,(v+sin(u*9)*.067)*44)*.95)));
  copy(0,384,1024,248,(u,v,x,y)=>{
    let n=.4*noise(u*6,v*5)+.27*noise(u*12,v*10)+.18*noise(u*28,v*24)+.11*noise(u*59,v*58)+.04*noise(u*138,v*111);
    n+=.13*sin(u*8+v*6+2*noise(u*7,v*11));
    return pow(clamp(n-.11),1.48)*max(0,1-(2*v-1)**2)**2*(1-(2*u-1)**2)**2
  });
  copy(0,640,256,256,(u,v,x,y)=>{
    const border=min(u*1.26,(1-u)*1.26,v,(1-v));
    return clamp((border-.022-.046*noise(x*.081,y*.089)-.029*rnd(x,y))/.016)*(.71+.26*rnd(x,y)+.12*noise(x*.07,y*.055))*(noise(x*.21,y*.32)<.108?.19:1);
  });
  copy(264,640,256,256,(u,v)=>{
    const r=hypot(u-.5,v-.5)*2;
    return (exp(-r*r*6.7)*.72+exp(-r*r*93)*.28)*clamp(4-4*r)
  });
  copy(528,640,288,288,(u,v,x,y)=>{
    let n=.55*noise(u*6,v*9)+.24*noise(u*18,v*17)+.135*noise(u*37,v*84)+.075*noise(u*140,v*170);
    return .54*n+.34*rnd(x,y)+.12*noise((u+v*1.33)*14,v*213)
  });
  // A ginkgo leaf and its fine radiating veins.
  let s='<svg width="192" height="192" xmlns="http://www.w3.org/2000/svg"><g fill="#fff"><path d="M91 132Q78 106 51 101Q22 94 9 74Q7 64 19 64Q15 51 26 53Q22 37 39 42Q35 26 54 30Q58 17 69 24Q78 11 86 20L91 56L96 18Q104 8 112 23Q127 17 130 32Q148 25 146 39Q167 33 163 52Q180 46 177 65Q195 72 176 83Q165 94 134 102Q105 109 98 132Q103 165 124 180L118 184Q98 166 91 132"/></g>';
  for(let k=0;k<19;k++){let a=(k-9)/9; s+='<path d="M95 128 Q'+(94+28*a)+' 80 '+(93+73*a)+' '+(29+43*a*a)+'" stroke="#000" stroke-opacity=".28" fill="none" stroke-width="1.4"/>'}
  s+='</svg>';
  copy(0,937,1000,20,(u,v)=>1-u*u*(3-2*u));
  copy(0,963,1000,20,(u,v)=>u*u*(3-2*u));
  copy(828,846,80,80,()=>1);
  copy(0,989,1000,31,(u,v)=>clamp(1-abs(2*u-1))**.48);
  return sharp(p,{raw:{width:w,height:h,channels:4}}).composite([{input:Buffer.from(s),left:827,top:640,blend:"over"}]);
}
// One legible white 中 seal for the taskbar, down to 16 px. No installed font dependency.
async function appIcon(){
  const sizes=[16,20,24,32,40,48,64,96,128,256];
  const images=[];
  const mark=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" width="512" height="512">
<defs><linearGradient id="c" x1="0" y1=".18" x2=".64" y2="1"><stop offset="0" stop-color="#CC482E"/><stop offset="1" stop-color="#952314"/></linearGradient></defs>
<path fill="#251716" d="M14 22 L41 15 218 10Q247 10 246 38L249 224Q250 246 228 248L32 251Q11 252 11 231L7 40Z"/>
<path fill="url(#c)" d="M12 12 L36 8 212 5Q243 4 243 25L247 178 246 220Q245 239 225 241L85 244 26 242Q11 243 10 229L6 117 7 25Z"/>
<path fill="none" stroke="#FFEFDF" stroke-width="4" stroke-opacity=".78" d="M25 74 L23 34Q23 25 34 25L143 22 M166 22L215 20Q227 21 227 30L230 161M231 176L230 214 Q230 224 214 223L97 226 M79 226L34 227Q27 227 26 218L24 82"/>
<path fill="#fff" d="M39 86Q52 81 69 92L71 152 71 172 60 180 52 167ZM56 94Q99 88 166 78L187 71Q192 70 214 86L201 98 181 154 169 150 175 98Q152 96 51 112ZM59 153Q94 142 172 137L184 133 198 146Q196 150 187 153L63 169Z"/>
<path fill="#fff" d="M101 43Q123 30 147 50L140 70 135 137 131 179 123 215 120 194 116 201 114 166 114 94 112 57Z"/>
<path fill="#fad9cb" d="M91 139L104 132 84 135 66 145M153 66L143 75 152 44ZM144 108L141 166 137 172ZM166 157L142 164 163 162 186 154Z"/>
</svg>`;
  for(const size of sizes){
    images.push(await sharp(Buffer.from(mark)).resize(size).png().toBuffer());
  }
  const header=Buffer.alloc(6+16*images.length);
  header.writeUInt16LE(1,2);header.writeUInt16LE(images.length,4);
  let cursor=header.length;
  for(const [i,img] of images.entries()){
    const base=i*16+6;
    header[base]=header[base+1]=sizes[i]%256;
    header.writeUInt16LE(1,base+4);header.writeUInt16LE(32,base+6);
    header.writeUInt32LE(img.length,base+8);header.writeUInt32LE(cursor,base+12);
    cursor+=img.length;
  }
  const dir=path.resolve(__dirname,"../Build/Windows");
  fs.mkdirSync(dir,{recursive:true});
  fs.writeFileSync(path.join(dir,"Application.ico"),Buffer.concat([header,...images]));
}
(async()=>{
  await appIcon();
  if(gate==="--icon")return;
  await pixels(sharp(gate),"T_NightGate");
  // A normalized size to retain the dry-brush texture on both full-HD and high-DPI screens.
  const b=sharp(brush);
  if(!(await b.metadata()).hasAlpha)throw Error("Expected transparent white title");
  await pixels(b.resize({width:1350,withoutEnlargement:true}),"T_DreamTitle");
  await pixels(ink(),"T_Ink");
})().catch(e=>{console.error(e);process.exitCode=1});


