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
 const strokes=[],leaves=[];
 function branch(x,y,X,Y,size) {
  strokes.push('<path stroke="#716654" stroke-width="'+fmt(size)+'" fill="none" stroke-linecap="round" d="M'+fmt(x)+' '+fmt(y)+' Q'+fmt(x*.32+X*.68+rand(-6,6))+' '+fmt(.52*y+.48*Y)+' '+fmt(X)+' '+fmt(Y)+'"/>');
 }
 function leaf(x,y,angle,d,aspect) {
  let endX=x+d*Math.cos(angle),endY=y+d*Math.sin(angle);
  if(endX<10||endX>502||endY<10||endY>502) return;
  const q=rand(.79,1)*(1-.19*y/512),a=d*aspect,b=d*rand(.12,.37),u=rand(-.1,.14)*d;
  const tone=t=>'rgb('+[255,255,246].map((p,k)=>Math.round(Math.min(255,p*q*t*(k==2?rand(.86,1.06):1)))).join(',')+')';
  const v=fmt(d),h=fmt(a),m=fmt(-a),k=fmt(b),p=fmt(.57*d);
  leaves.push('<g transform="translate('+fmt(x)+' '+fmt(y)+') rotate('+fmt(angle*180/Math.PI)+')">'+
  '<path fill="'+tone(1.04)+'" d="M0,0 C'+k+' '+h+' '+p+' '+h+' '+v+' '+fmt(u)+' Q'+p+' 0 0 0"/>'+
  '<path fill="'+tone(.86)+'" d="M0,0 C'+k+' '+m+' '+p+' '+m+' '+v+' '+fmt(u)+' Q'+p+' 0 0 0"/>'+
  '<path fill="none" stroke="'+tone(1.19)+'" stroke-width="1" d="M0 0 Q'+p+' 0 '+v+' '+fmt(u)+'"/></g>');
 }
 let px=250,py=498;
 for(let n=0;n<6;n++){
   const v=n/5, X=255+Math.sin(v*5+variant)*32,Y=441-v*337;
   branch(px,py,X,Y,6-v*4);
   for(const side of [-1,1]){
     const L=(1-.6*v*v)*rand(124,185);
     const angle=side>0?rand(-.72,-.23):Math.PI+rand(.24,.72);
     const A=X+Math.cos(angle)*L,B=Y+Math.sin(angle)*L;
     branch(X,Y,A,B,rand(2.2,3.6));
     for(let j=0;j<4;j++){
       const a=(j+.37)/4, x=X+(A-X)*a,y=Y+(B-Y)*a;
       const dir=angle+((j%2)?1:-1)*rand(.38,1.4);
       const length=rand(44,99)*(1+variant*.025);
       leaf(x,y,dir,length,rand(.21,.33));
       if(j==2||rand(0,1)<.15) {
         const xx=x+Math.cos(dir)*rand(21,45),yy=y+Math.sin(dir)*rand(21,45);
         branch(x,y,xx,yy,1.25);
         leaf(xx,yy,dir+.72,rand(39,76),rand(.20,.32));
         leaf(xx,yy,dir-.8,rand(41,69),rand(.22,.32));
       }
     }
     leaf(A,B,angle,rand(49,85),.28);
     leaf(X,Y,rand(-2.15,-.95),rand(50,90),.32);
   }
   px=X;py=Y;
 }
 return vector(512,512,strokes.join('')+leaves.join(''));
}
async function sprays(){
 const layers=[];for(let k=0;k<4;k++) layers.push({input:twig(k),left:k%2*512,top:Math.floor(k/2)*512});
 await pack(sharp({create:{width:1024,height:1024,channels:4,background:'#ffffff00'}}).composite(layers),'Spray');
}
async function board(){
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
 const bark=['<rect width="512" height="1024" fill="#B9AB9B"/>'];
 for(let i=0;i<530;i++){
   const x=rand(-50,559),y=rand(-420,987),v=rand(10,386),w=rand(.5,12);
   bark.push('<path d="M'+fmt(x)+' '+fmt(y)+' q'+fmt(rand(-24,21))+' '+fmt(.25*v)+' 0 '+fmt(v)+' l'+fmt(w)+' -1Z" fill="'+(i%5==0?'#fffcdf':'#3c3332')+'" opacity="'+fmt(rand(.07,.39))+'"/>');
 }
 await pack(sharp(vector(512,1024,bark.join(''))),'Bark');
}
(async()=>{await sprays();await board();await surfaces()})().catch(e=>{console.error(e);process.exitCode=1;});


