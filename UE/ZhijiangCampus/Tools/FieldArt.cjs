// Cartography for the campus in metres. East points right and north points up.
// The same chart is sampled by both the local compass and the destination page.
const fs=require('node:fs'),path=require('node:path');
const root=process.env.campus_root||path.resolve(__dirname,'../../..');
const paths=require('./CampusPaths.cjs');
const sharp=require(require.resolve('sharp',{paths:[__dirname,path.join(root,'.review-build','ZJCampusReview_30Dec26')]}));
const dest=path.join(process.env.campus_build||path.join(root,'.review-build','Campus'),'Export');
fs.mkdirSync(dest,{recursive:true});
let state=52387;
function rnd(a=0,b=1){state=(Math.imul(state,1664525)+1013904223)>>>0;return a+(b-a)*state/4294967296;}
function svg(w,h,body,view='0 0 '+w+' '+h){
    return Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" viewBox="'+view+'" width="'+w+'" height="'+h+'">'+body+'</svg>');
}
async function bake(source,name,grain=false){
    const {data,info:{width:w,height:h}}=await sharp(source).ensureAlpha().raw().toBuffer({resolveWithObject:true});
    if(grain)for(let i=0;i<data.length;i+=4){
        const dust=rnd(-3,3)+rnd(-3,3);
        for(let k=0;k<3;k++)data[i+k]=Math.max(0,Math.min(255,data[i+k]+dust));
    }
    if(process.argv.includes('--preview'))await sharp(data,{raw:{width:w,height:h,channels:4}}).resize({width:1100}).png().toFile(path.join(dest,name+'.png'));
    const head=Buffer.alloc(8);head.writeInt32LE(w);head.writeInt32LE(h,4);
    for(let i=0;i<data.length;i+=4){const temp=data[i];data[i]=data[i+2];data[i+2]=temp;}
    fs.writeFileSync(path.join(dest,name+'.bin'),Buffer.concat([head,data]));
    console.log(name,w,h);
}
function chart(terrain){
    const content=[];
    const put=s=>content.push(s),fmt=n=>Math.round(n*100)/100;
    const box=(x,y,w,h,c,edge='none',weight=.5,r=0)=>put('<rect x="'+(x-w/2)+'" y="'+(y-h/2)+'" width="'+w+'" height="'+h+'" rx="'+r+'" fill="'+c+'" stroke="'+edge+'" stroke-width="'+weight+'"/>');
    const line=(x,y,u,v,c,w)=>put('<path d="M'+[x,y]+' L'+[u,v]+'" stroke="'+c+'" stroke-width="'+w+'" fill="none"/>');
    const dot=(x,y,r,c,stroke='none',s=.5)=>put('<circle cx="'+fmt(x)+'" cy="'+fmt(y)+'" r="'+fmt(r)+'" fill="'+c+'" stroke="'+stroke+'" stroke-width="'+s+'"/>');
    const shape=points=>'M'+points.join(' L')+' Z';
    const paint=(d,fill,stroke,w=.5)=>put('<path d="'+d+'" stroke="'+stroke+'" stroke-width="'+w+'" fill="'+fill+'"/>');
    const roof=(x,y,w,h)=>{
        box(x+1.6,y-2,w+2,h+2,'#0f1d21','none',0,1.1);
        box(x,y,w,h,'#9f916f','#d5be8f',.85,.7);
        box(x,y,w-2.9,h-2.9,'#716c5c','#46483f',.5);
        if(h>w){
            line(x,y-h*.5+2,x,y+h*.5-2,'#ccaf7e',.56);
            for(let a=-h*.5+4;a<h*.5-1;a+=4.1)box(x-w*.25,y+a,w*.28,1,'#89816a');
        }else{
            line(x-w*.5+2,y,x+w*.5-2,y,'#cfb680',.56);
            for(let a=-w*.5+4;a<w*.5-1;a+=4.1)box(x+a,y+h*.25,1,h*.28,'#928569');
        }
    };
    const tree=(x,y,r)=>{
        x+=rnd(-.6,.6);y+=rnd(-.6,.6);
        dot(x+.67,y-.9,r,'#172a28');
        dot(x,y,r,['#385246','#344f48','#475d49','#3c5644'][Math.floor(rnd(0,4))],'#253d35',.38);
        dot(x-r*.23,y+r*.22,r*.62,rnd()<.52?'#53654d':'#475e4d');
    };

    put('<defs><radialGradient id="wash"><stop offset="0" stop-color="#3c5044"/><stop offset="1" stop-color="#243831"/></radialGradient>'+
        '<pattern id="hatch" patternUnits="userSpaceOnUse" width="5" height="5"><path d="M0 5L5 0" stroke="#d6bc93" stroke-width=".21" opacity=".25"/></pattern></defs>');
    put('<g transform="translate(365,340) scale(1,-1)" stroke-linejoin="round" stroke-linecap="round">');
    box(-90,130,550,420,'#152529');
    box(-85.5,132,539,402,'url(#wash)','#969378',1.15,5);
    box(-85.5,132,537,400,'url(#hatch)');
    for(const [x,y,s] of terrain.trees)
        if(x>-355&&x<184&&y>-69&&y<333)tree(x,y,2.96*s);
    // Stroke the outer contours first, then flood the whole road surface.
    // A dark end cap or an outline must never cut across a crossing.
    const lane=terrain.faces.filter(f=>f.material==='asphalt').map(f=>shape(f.p)).join(' ');
    const walk=terrain.faces.filter(f=>f.material!=='asphalt').map(f=>shape(f.p)).join(' ');
    paint(lane+' '+walk,'#192525','#142328',1.27);
    paint(walk,'#908368','#908368',.32);
    paint(lane,'#ada084','#ada084',.32);
    // Actual courtyard footprints, including the shorter classroom wings,
    // and the two covered walkways, which sit above the ground paths.
    function wing(mid,south,north,offset,link,annex){
        box(mid,(south+north)/2,offset*2-13.6,north-south,'#8d8268');
        for(const s of [-1,1]){
            const x=mid+s*offset;
            roof(x,(south+north)/2,13.6,north-south);
            const start=annex[s>0?1:0];
            if(start)roof(mid===-79.6?-98.2:x,(south+start)/2,mid===-79.6?18.8:13.6,south-start);
            const depth=(link-south)*.49;
            box(mid+s*6.6,south+depth,6.8,Math.max(4,depth*1.16),'#40584a','#6d7058',.38);
            for(let k=0;k<3;k++)tree(mid+s*6.6,south+depth+(k-1)*depth*.345,2.2);
        }
        for(const y of [south+3.04,link])roof(mid,y,offset*2-13.6,4.1);
    }
    wing(-79.6,208.8,282,21.2,260.65,[186.8,null]);
    wing(-79.2,69.6,130.4,20.4,127.36,[38,38]);
    wing(79.2,69.6,130.4,20.4,127.36,[38,49.8]);
    for(const x of [-322,-278,-236])for(const y of [190.4,260.8])roof(x,y,22.2,44.5);
    roof(-169.5,262.5,53.3,39.5);
    roof(-203.76,275.88,16.28,21.86);
    roof(-185,313.5,60,16.39);roof(-234.5,298.5,31,18.61);
    for(const x of [-21,21]){
        box(x,254,8.4,72,'#636455','#a5987b',.63);
        for(let i=0;i<28;i++)line(x-3.9,219+i*2.5,x+3.9,219+i*2.5,'#948976',.42);
    }
    // Stone steps around the sunken plaza and the path from the front gate.
    box(0,94,51.4,107,'#8d8268');
    box(0,27,54,22,'#8d8268');
    for(const w of [32,30.2,28.4,26.6])box(0,91.5,w,75+w,'#716d5d','#a89675',.46,.4);
    for(let y=54;y<138;y+=8)line(-12,y,12,y,'#83816d',.46);
    dot(0,30,7,'#3e5643','#aca180',1.35);
    box(0,30,10,5,'#e1c999','#453c2f',.8);
    box(0,166,113,20,'#8d8268');
    box(0,159,8,4,'#95856b','#cab386',.7,1.5);dot(0,159,1.36,'#d8ba85');
    box(0,206.15,120.5,8.76,'#8d8268');
    for(let y=204;y<210;y+=1.3)line(-5.7,y,5.7,y,'#c4b28e',.61);
    roof(0,191,120.45,18.5);roof(0,191,40,25.8);dot(0,187,5,'#baaa80','#f0d39b');
    // The contour, stone fascia and promenade share park.pond's parametrization.
    function shoreline(radius){
        const pond=[];
        for(let j=0;j<96;j++){
            const a=Math.PI*2*j/96,s=Math.sin(a),c=Math.cos(a);
            const f=radius*(Math.abs(s)**3.6+Math.abs(c)**3.6)**(-1/3.6);
            pond.push([fmt(81.4+35*f*c+1.24*Math.sin(6*a)),fmt(248.7+34*f*s+1.61*Math.cos(5*a))]);
        }
        return shape(pond);
    }
    paint(shoreline(1.16),'#908368','#908368',.25);
    paint(shoreline(1.04),'#182c2e','#182c2e',.36);
    paint(shoreline(1),'#21464b','#719790',.84);
    for(let i=0;i<56;i++){
        const x=rnd(56,103),y=rnd(224,273);
        line(x,y,x+rnd(.5,8),y,'#396467',.46);
    }
    // Eight lanes around the sports field and the outdoor courts.
    box(-250.4,11,188.8,94.4,'#405547','#677359',.5,3);
    for(let i=8;i>=0;i--){
        const r=36.5+1.22*i;
        box(-250.4,11,84.39+r*2,2*r,i?'#78493e':'#45614b','#c5a37e',i===8?.8:.26,r);
    }
    const chalk='#aaa984';
    box(-250.4,11,105,68,'none',chalk,.59);line(-250.4,-23,-250.4,45,chalk,.56);
    dot(-250.4,11,9.15,'none',chalk,.61);
    for(const s of [-1,1]){box(-250.4+s*44.25,11,16.5,40.3,'none',chalk,.53);box(-250.4+s*49.75,11,5.5,18.3,'none',chalk,.51);}
    roof(-250.4,63.47,150.3,9.34);
    box(-282,105,127.8,73.2,'#6c493f');box(-184.38,105,68.97,72.91,'#435e50');
    for(let i=0;i<4;i++)for(let j=0;j<4;j++){
        const x=-329.75+31.5*i,y=79.35+17.56*j;
        box(x,y,28,15,'#40554a',chalk,.46);line(x,y-7.5,x,y+7.5,chalk,.36);
        dot(x,y,1.8,'none',chalk,.42);
        for(const s of [-1,1])box(x+s*11.2,y,5.6,4.9,'#754f43',chalk,.35);
    }
    for(const x of [-203,-178])for(const y of [79,96.5,114.5,131.8]){
        box(x,y,19.2,10.8,'#7b5245',chalk,.43);line(x,y-5.4,x,y+5.4,chalk,.42);
    }
    roof(-152.61,116.25,4.68,18.52);
    roof(-101.8,-25.61,52.8,36.6);
    roof(-77.72,-1.281,41.078,12.137);roof(-66.2,-16.556,18.241,18.595);
    box(100.8,-45.285,50.4,4.47,'#908368');
    roof(100.8,-34.731,45.7,16.535);roof(114.75,-8.507,29.86,36.16);roof(131.55,-39.28,10.82,14);
    for(const s of [-1,1]){
        roof(s*21,2.87,18,7);
        // Match the circular drive at the two flower beds in front of the gate.
        const arc='M'+s*61+' -81 V-60 A43 43 0 0 '+(s>0?1:0)+' '+s*18+' -17';
        paint(arc,'none','#ada084',8);
    }
    box(0,0,28,4,'#bd865e','#ebc38b',.8);
    put('</g>');
    return svg(2200,1680,content.join(''),'0 0 550 420');
}

function fieldInk(){
    const content=[];
    const add=s=>content.push(s);
    const path=(d,w=0,alpha=1)=>add('<path d="'+d+'" stroke-linejoin="round" stroke-linecap="round" '+(w?'fill="none" stroke="white" stroke-width="'+w+'"':'fill="white"')+' opacity="'+alpha+'"/>');
    // The icon masks share a baseline and preserve negative space at quick-bar scale.
    for(let id=0;id<16;id++){
        add('<g transform="translate('+((id%4)*256)+' '+(Math.floor(id/4)*128)+')">');
        if(id===0){
            path('M127 114Q124 76 101 74Q70 68 72 41Q72 33 88 31Q99 14 115 20L127 43L131 19Q144 9 151 23Q170 17 174 34Q199 36 181 58Q169 74 152 72Q127 82 131 112Z');
        }else if(id<=2){
            const n=id===1?191:211;
            add('<g transform="translate('+(id===1?0:-10)+' 0)">');
            path('M57 28L64 25H'+(n-6)+'L'+n+' 31V47H54Z');
            path('M60 50H'+(n-10)+'V59H125L112 65H86L70 111L44 105L63 59L54 55Z');
            path('M85 61L81 78H118Q125 77 123 57M95 60Q93 70 104 72',4);
            path('M74 25V20H83V25M'+(n-14)+' 25V20H'+(n-8)+'V27',4);
            if(id===2)path('M63 21V11H92L99 21M132 51L145 63L160 60V53');
            add('</g>');
        }else if(id<=4){
            path('M15 53L53 49L72 54V67H53L16 85ZM74 40H136V72H74ZM138 47H184V62H138ZM187 50H236V57H187Z');
            path('M76 72L65 100L78 103L90 73M111 72Q114 94 126 106L144 100L129 70M223 49V45H244V61H224Z');
            path('M84 74V84H107L111 72M95 73L98 79M177 48V39',3.8);
            if(id===4)path('M62 24H87L91 28H122L138 21H155V37H64ZM72 33H80V41H72ZM129 33H138V41H129Z');
            else path('M86 38L92 27H105L111 39M138 46L145 38H168V45Z');
        }else if(id<=6){
            path('M110 25H145V38H110ZM106 43H149L157 53V96L150 104H105L98 96V52Z',5);
            path('M116 42H141V50H116ZM108 88H146V94H108Z');
            path('M141 26L155 19L166 32V80',4);
            path(id===5?'M131 52L113 71H125L118 86L142 65H131Z':'M110 59H144V65H110ZM110 74H144V80H110Z');
        }else if(id<=10){
            path('M128 8L176 64L128 120L80 64Z',3.5);
            path(['M128 33L151 43Q150 78 128 92Q106 81 105 43ZM128 40V81M111 57H145',
                'M104 52L147 41L119 62L151 58L114 88M99 69L108 67',
                'M108 63L128 40L148 63M128 48V91M111 82L110 91H146V82',
                'M111 42V87M144 42V87M96 64H159M147 52L159 64L147 76'][id-7],5.6);
        }else if(id===11){
            path('M28 95L165 48',8);
            path('M161 40Q189 39 215 13L235 60L205 57L211 64L166 61Z');
            path('M154 42L162 64',4);
        }else if(id===12){
            add('<g transform="rotate(-19 128 64)">');
            path('M26 64H143',5);path('M25 64H78',13);
            add('<ellipse cx="178" cy="64" rx="41" ry="29" stroke="white" stroke-width="7" fill="none"/>');
            for(let i=-3;i<=3;i++){let dy=25*Math.sqrt(1-i*i/16);path('M'+(178+9*i)+' '+(64-dy)+'v'+2*dy,1.9);}
            for(let i=-2;i<=2;i++){let dx=37*Math.sqrt(1-i*i/9);path('M'+(178-dx)+' '+(64+8*i)+'h'+2*dx,1.9);}
            add('</g>');
        }else if(id===13){
            path('M25 100L77 79M66 65L80 97',9);
            path('M77 72L215 19L243 17L220 32L82 85Z');
        }else if(id===14){
            path('M128 8L176 64L128 120L80 64Z',3.5);
            path('M99 64Q128 28 157 64Q128 100 99 64M148 37L108 91',5.6);
            path('M118 62Q121 51 132 55M124 73Q137 76 138 64',4.2);
        }else{
            add('<g transform="rotate(22 128 64)">');
            path('M103 23H123Q138 23 138 38L138 60H99L95 52V32ZM100 64H136V98H100ZM97 102H139V111H97Z');
            path('M138 28H148V55H138ZM151 22H159V61H151Z');
            path('M171 33L195 24M171 42H201M171 51L195 60',5);
            add('</g>');
        }
        add('</g>');
    }
    // Each fibre has its own pressure, raised tip and dry gaps. Health clips this
    // fixed stroke in texture space, so losing health doesn't stretch the paper.
    for(let i=0;i<430;i++){
        const t=rnd(-1,1),y=566+23*t,edge=Math.abs(t)**4;
        const left=67+rnd(-18,15)+edge*40+rnd(-11,10);
        const right=rnd(887,1009)-edge*rnd(7,247)-rnd(0,65);
        const d='M'+left+' '+y+'C'+[201,y-10+rnd(-6,3),433,y+4+rnd(-5,3),615,y+1]+' S'+[right-115,y-11,right,y-6*t-9+rnd(-3,3)];
        path(d,rnd(.35,2.6),rnd(.42,.99)*(1-.57*edge));
    }
    for(let j=0;j<120;j++){
        const a=rnd(46,960),b=rnd()<.5?540:589;
        path('M'+a+' '+(b+rnd(-4,4))+' l'+rnd(1,55)+' -2',rnd(.55,1.5),rnd(.26,.87));
    }
    for(let j=0;j<74;j++){
        const a=rnd(5,1e2),b=rnd(530,600);
        path('M'+a+' '+b+' l'+rnd(.3,8)+' -1',rnd(.6,4),rnd(.42,.87));
    }
    // Three hand-shaped rice grains. The posture of the final grain is slightly raised.
    for(let i=0;i<3;i++){
        add('<g transform="translate('+(64+128*i)+' 673) rotate('+[-13,-8,-17][i]+')">');
        path('M-47 3C-46 -17 -29 -30 -4 -31C22 -33 49 -24 48 -3C46 19 20 32 -6 30C-31 29 -48 19 -47 3Z');
        add('</g>');
    }
    path('M457 615L495 714L457 693L418 714Z');
    // Compass edges have graphite weight on the outside and a finer broken ring.
    add('<g transform="translate(140 880)">');
    for(let i=0;i<73;i++){
        const a=rnd(0,6.284),l=rnd(.21,2.7),r=rnd(114,121.8);
        path('M'+[Math.cos(a)*r,Math.sin(a)*r]+' A'+[r,r,0,0,1,Math.cos(a+l)*r,Math.sin(a+l)*r],rnd(.29,1.92),rnd(.25,.59));
    }
    for(let j=0;j<48;j++){
        const a=Math.PI*j/24,k=j%12===0?9:j%3===0?4:2;
        path('M'+[Math.cos(a)*109,Math.sin(a)*109]+' L'+[Math.cos(a)*(109-k),Math.sin(a)*(109-k)],1.2,.57);
    }
    add('<circle cx="0" cy="0" r="112" fill="none" stroke="white" stroke-width="1.4" opacity=".7"/></g>');
    return svg(1024,1024,content.join(''));
}
(async()=>{
    const terrain=paths.survey(root);
    // Match the crown centres and widths of the final fitted HISM trees.
    const planted=path.join(dest,'Planting.json');
    if(fs.existsSync(planted))terrain.trees=JSON.parse(fs.readFileSync(planted,'utf8'));
    paths.bakePaths(dest,terrain.links);
    await bake(chart(terrain),'T_CampusChart',true);
    // Icon details stay unchanged when trees or roads are added to the map.
    state=2222780657;
    await bake(fieldInk(),'T_FieldInk');
})().catch(e=>{console.error(e);process.exitCode=1;});
