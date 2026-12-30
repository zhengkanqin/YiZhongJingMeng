// Build a small BGRA atlas of in-game photos. All frames are real maps rendered by the game.
const path=require("node:path");
const fs=require("node:fs");
const root=process.env.campus_root || path.resolve(__dirname,"../../..");
const base=process.env.campus_build || path.join(root,".review-build","Campus");
const sharp=require(path.join(root,".review-build","ZJCampusReview_30Dec26","node_modules","sharp"));
const dir=process.argv[2] || path.join(base,"Capture","Album");
const out=path.join(base,"Export","Album.bin");
(async()=>{
 const w=512,h=252, W=3*w,H=12*h;
 const all=Buffer.alloc(8+W*H*4);
 all.writeInt32LE(W); all.writeInt32LE(H,4);
 for(let i=0;i<36;i++){
  const from=path.join(dir,"view-"+String(i).padStart(3,"0")+".png");
  const raw=await sharp(from).resize(w,h,{fit:"cover",position:"centre"}).ensureAlpha().raw().toBuffer();
  for(let r=0;r<h;r++)for(let c=0;c<w;c++){
   const j=4*(r*w+c), k=8+4*((Math.floor(i/3)*h+r)*W+i%3*w+c);
   all[k]=raw[j+2];all[k+1]=raw[j+1];all[k+2]=raw[j];all[k+3]=255;
  }
 }
 fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,all);
 console.log(out,W,H);
})().catch(e=>{console.error(e);process.exitCode=1});
