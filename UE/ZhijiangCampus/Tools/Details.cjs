// Procedural art for two surfaces. The foliage alpha is a vector drawing of branching twigs.
const path=require('node:path'),fs=require('node:fs');
const root=process.env.campus_root||path.resolve(__dirname,"../../..");
const out=path.join(process.env.campus_build||path.join(root,".review-build","Campus"),"Export");
const sharp=require(path.join(root,".review-build","ZJCampusReview_30Dec26","node_modules","sharp"));
fs.mkdirSync(out,{recursive:true});
let seed=13615;
function rand(a,b){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return a+(b-a)*seed/4294967296;}
const fmt=n=>n.toFixed(2);
function vector(w,h,body) {
 return Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'">'+body+'</svg>');
}
async function pack(tex,name) {
 const {data,info:{width:w,height:h}}=await tex.ensureAlpha().raw().toBuffer({resolveWithObject:true});
 const b=Buffer.alloc(8+w*h*4);
 b.writeInt32LE(w); b.writeInt32LE(h,4);
 for(let i=0;i<w*h*4;i+=4){
  b[i+8]=data[i+3]>2?data[i+2]:180;
  b[i+9]=data[i+3]>2?data[i+1]:180;
  b[i+10]=data[i+3]>2?data[i]:180;
  b[i+11]=data[i+3];
 }
 fs.writeFileSync(path.join(out,name+".bin"),b);
 await sharp(data,{raw:{width:w,height:h,channels:4}}).png().toFile(path.join(out,name+".png"));
 console.log(name,w,h);
}
function twig(variant) {
 const twigs=[],blades=[];
 const direction=[-.7,1.,-.5,.35][variant], ratio=[.217,.268,.234,.254][variant];
 function stem(x,y,X,Y,w) {
   const u=x+.55*(X-x)+rand(-5,5),v=y+.55*(Y-y)+rand(-6,6);
   twigs.push('<path d="M'+fmt(x)+' '+fmt(y)+' Q'+fmt(u)+' '+fmt(v)+' '+fmt(X)+' '+fmt(Y)+'" stroke="#837655" stroke-width="'+fmt(w)+'" fill="none" stroke-linecap="round"/>');
 }
 function leaf(x,y,angle,length,juvenile) {
   const dx=Math.cos(angle),dy=Math.sin(angle);
   const bx=(dx>0?499-x:13-x)/dx,by=(dy>0?499-y:13-y)/dy;
   const L=Math.min(length,bx,by),width=ratio*rand(.73,1.15);
   if(L<24)return;
   const q=rand(.85,.99)*(1.-.13*y/512);
   const tone=t=>'rgb('+[255,255,juvenile?209:244].map(p=>Math.round(Math.min(255,p*q*t))).join(',')+')';
   const a=fmt(100*width),b=fmt(-92*width),tip=fmt(rand(-7,7)),h=fmt(rand(-4,4));
   const k=fmt(rand(12,25)),c=fmt(rand(54,78));
   // Two folded halves, a gently swept midrib and paired secondary veins.
   blades.push('<g transform="translate('+fmt(x)+' '+fmt(y)+') rotate('+fmt(angle*180/Math.PI)+') scale('+fmt(L/100)+')">'+
     '<path fill="'+tone(1.04)+'" d="M0 0 C'+k+' '+a+' '+c+' '+a+' 100 '+tip+' Q54 '+fmt(Number(h)-1)+' 0 0Z"/>'+
     '<path fill="'+tone(.88)+'" d="M0 0 C'+k+' '+b+' '+c+' '+b+' 100 '+tip+' Q54 '+fmt(Number(h)+1)+' 0 0Z"/>'+
     '<path fill="none" stroke="'+tone(1.22)+'" stroke-width="1.24" d="M-2 0 Q54 '+h+' 99 '+tip+'"/>'+
     '<path fill="none" stroke="'+tone(1.17)+'" opacity=".48" stroke-width="1.07" d="M12 0 Q21 -8 33 -11 M15 0 Q24 8 36 11 M30 0 Q43 -9 56 -11 M34 0 Q47 9 58 11 M51 0 Q64 -7 76 -8"/></g>');
 }
 let x=255,y=498;
 for(let n=0;n<6;n++) {
   const t=n/5, X=255+Math.sin(t*4.5)*direction*26, Y=436-340*t;
   stem(x,y,X,Y,7.4-4.7*t);
   for(const s of [-1,1]) {
     const A=X+s*(1-.46*t*t)*rand(135,171);
     const B=Y-rand(23,74)*(1-.55*t);
     stem(X,Y,A,B,4.4-1.8*t);
     for(let j=0;j<4;j++) {
       const u=(j+rand(.10,.79))/4;
       const ox=X+u*(A-X),oy=Y+u*(B-Y);
       const angle=Math.atan2(B-Y,A-X);
       for(const flank of [-1,1]) {
         const a=angle+flank*rand(.76,1.36);
         leaf(ox,oy,a,rand(74,114)*(1-.13*t),n>=4);
       }
     }
     leaf(A,B,Math.atan2(B-Y,A-X),rand(81,110),t>.6);
   }
   for(const s of [-1,1])leaf(X,Y,-Math.PI*.5+s*rand(.18,.73),rand(62,99),n>=4);
   x=X;y=Y;
 }
 leaf(x,y,-Math.PI*.5,87,true);
 return vector(512,512,'<clipPath id="fan"><rect x="8" y="8" width="496" height="496"/></clipPath><g clip-path="url(#fan)">'+twigs.join('')+blades.join('')+'</g>');
}
async function sprays(){
 const layers=[];for(let k=0;k<4;k++) layers.push({input:twig(k),left:k%2*512,top:Math.floor(k/2)*512});
 await pack(sharp({create:{width:1024,height:1024,channels:4,background:'#ffffff00'}}).composite(layers),'Spray');
}
async function board(){
 // Preserve the existing board artwork when the tree atlas changes.
 seed=918886633;
 const W=2048,H=1024;
 const g=['<defs><linearGradient id="sky" x1="0%" x2="0%" y1="0%" y2="100%"><stop stop-color="#163938"/><stop offset="1" stop-color="#77A58C"/></linearGradient><pattern id="dot" width="6" height="6" patternUnits="userSpaceOnUse"><rect width="6" height="6" fill="none" stroke-width=".65" stroke="#101819" opacity=".65"/></pattern></defs><rect width="2048" height="1024" fill="url(#sky)"/><circle cx="1680" cy="408" r="151" fill="#F5D19A"/>'];
 for (let k=0;k<5;k++) {
   let d='M0 1024 ';
   for (let i=0;i<=2048;i+=4) {
    const y=695+85*k-245*Math.exp(-Math.pow((i-1500-k*90)/550,2))+57*Math.sin(i/157+k)+29*Math.sin(i/71+2*k)+18*Math.sin(i/33-k)+rand(-4,4);
    d+=' L'+i+' '+Math.round(y);
   }
   g.push('<path fill="'+['#507E75','#416E68','#355E59','#275150','#173935'][k]+'" d="'+d+' L2048 1024Z"/>');
 }
 for(let i=0;i<6;i++){
   const X=1285+i*45,Y=290-28*Math.sin(i*.85)-10*i;
   g.push('<path transform="translate('+X+' '+Y+')" d="M-18-8Q-4-6 0 0Q5-9 20-13" stroke="#f3e6c6" fill="none" stroke-width="3.5"/>');
 }
 g.push('<path d="M163 242H786M163 656H880" stroke="#F8D79F" stroke-width="3" fill="none"/>');
 const parts=[];
 async function title(text,font,x,y,color){
   const span='<span foreground="'+color+'">'+text+'</span>';
   const input=await sharp({text:{text:span,font,rgba:true,dpi:72}}).png().toBuffer();
   parts.push({input,left:x,top:y});
 }
 await title('枝  江  一  中','Microsoft YaHei 54',172,143,'#F6DCA8');
 await title('好久不见','STXingkai 208',155,338,'#FCF3DE');
 await title('欢  迎  回  到  校  园','Microsoft YaHei 59',171,737,'#F8EFE2');
 parts.push({input:vector(W,H,'<rect width="2048" height="1024" fill="url(#dot)"/><defs><pattern id="dot" width="5" height="5" patternUnits="userSpaceOnUse"><rect width="5" height="5" fill="none" stroke-width=".8" stroke="#0D161B" opacity=".5"/></pattern></defs>'),left:0,top:0});
 await pack(sharp(vector(W,H,g.join(''))).composite(parts),'Board');
}
// Periodic wood grain. Distort a cellular field before evaluating the
// fissures so neighbouring tapered limbs can all use the same wrap texture.
function barkSurface(){
 const w=512,h=1024,pixels=Buffer.alloc(w*h*3);
 const wrap=(k,n)=>((k%n)+n)%n;
 function noise(nx,ny){
   const samples=Float32Array.from({length:nx*ny},()=>rand(-1,1));
   return (x,y)=>{
     const a=x*nx,b=y*ny,ix=Math.floor(a),iy=Math.floor(b);
     const tx=a-ix,ty=b-iy,u=tx*tx*(3-2*tx),v=ty*ty*(3-2*ty);
     const j=wrap(ix,nx),k=wrap(ix+1,nx),p=wrap(iy,ny)*nx,q=wrap(iy+1,ny)*nx;
     return (samples[p+j]*(1-u)+samples[p+k]*u)*(1-v)+(samples[q+j]*(1-u)+samples[q+k]*u)*v;
   };
 }
 const warp=noise(9,6),bend=noise(29,28),knot=noise(36,24);
 const chip=noise(113,78),grain=noise(175,61),lichen=noise(23,39),ridge=noise(52,22);
 const nx=33,ny=16;
 const seeds=Array.from({length:nx*ny},()=>[rand(.09,.91),rand(.08,.92),rand(-1,1)]);
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const u=x/w,v=y/h,g=chip(u,v),r=grain(u,v);
   const U=u+.011*warp(u,v)+.0052*bend(u,v)+.0023*g+.0011*r;
   const V=v+.014*knot(u,v)+.0031*g;
   const a=U*nx,b=V*ny,ix=Math.floor(a),iy=Math.floor(b);
   let near=10,next=10,plate=0,dx=0;
   for(let j=iy-1;j<=iy+1;j++)for(let i=ix-1;i<=ix+1;i++){
     const s=seeds[wrap(j,ny)*nx+wrap(i,nx)],p=i+s[0]-a,q=j+s[1]-b;
     const d=p*p+q*q;
     if(d<near){next=near;near=d;plate=s[2];dx=p;}
     else if(d<next)next=d;
   }
   const edge=Math.sqrt(next)-Math.sqrt(near);
   const crack=Math.exp(-edge*22);
   const lip=dx>0?Math.exp(-Math.pow((edge-.116)*12,2)):0;
   const fleck=lichen(U,V)+.36*g+.29*r;
   const moss=Math.max(0,fleck-.65)*40;
   const lum=plate*14-59*crack+19*lip+13*ridge(U,V)+13*g+18*r+rand(-9,9);
   const at=3*(y*w+x);
   pixels[at]=Math.min(255,182+lum+.31*moss);
   pixels[at+1]=Math.min(255,169+lum+.9*moss);
   pixels[at+2]=Math.min(255,152+lum+.71*moss);
 }
 return sharp(pixels,{raw:{width:w,height:h,channels:3}});
}
async function surfaces(){
 const lines=['<rect width="512" height="512" fill="#F8F9FC"/>'];
 for(let i=0;i<512;i+=64){
  lines.push('<rect width="512" height="21" y="'+i+'" fill="#8CA1B2" opacity=".41"/><rect height="512" width="21" x="'+i+'" fill="#8CA1B2" opacity=".41"/>');
  lines.push('<path d="M0 '+(i+28)+'h512M'+(i+28)+' 0v512" stroke="#92a3ae" stroke-width="2" opacity=".82"/>');
 }
 for(let i=0;i<512;i+=4) lines.push('<path d="M0 '+i+'h512M'+i+' 0v512" stroke="#707B7F" stroke-width=".6" opacity=".26"/>');
 await pack(sharp(vector(512,512,lines.join(''))),'Linen');
 const tile=['<rect width="1024" height="1024" fill="#959A96"/>'];
 for(let x=0;x<1024;x+=256)for(let y=0;y<1024;y+=256){
   const k=Math.floor(rand(225,239));
   tile.push('<rect x="'+(x+1)+'" y="'+(y+1)+'" width="254" height="254" rx="2" fill="rgb('+(k+4)+','+(k+4)+','+(k-4)+')"/>');
   tile.push('<path stroke="#ffffff" stroke-opacity=".75" d="M'+(x+2)+' '+(y+254)+'v-252h252" fill="none"/>');
 }
 for(let i=0;i<6200;i++)tile.push('<circle cx="'+fmt(rand(0,1024))+'" cy="'+fmt(rand(0,1024))+'" r="'+fmt(rand(.18,1.1))+'" fill="#5c5855" opacity="'+fmt(rand(.02,.23))+'"/>');
 await pack(sharp(vector(1024,1024,tile.join(''))),'DiningTile');
 await pack(barkSurface(),'Bark');
}
(async()=>{await sprays();await board();await surfaces()})().catch(e=>{console.error(e);process.exitCode=1;});
