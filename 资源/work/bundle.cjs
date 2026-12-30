const fs=require('fs'),esbuild=require('esbuild')
process.chdir(__dirname)
const read=f=>fs.readFileSync(f,'utf-8')
const js=read('viewer.js').replace('__UI__',()=>read('ui.js'))
const app=esbuild.buildSync({stdin:{contents:js,resolveDir:__dirname},bundle:true,minify:true,format:'iife',target:'es2021',write:false}).outputFiles[0].text
let page=read('view.html').replace('__GLB__',()=>fs.readFileSync('model.gz').toString('base64')).replace('__DATA__',()=>read('data.json')).replace('__SKY__',()=>fs.readFileSync('maps/sky.jpg').toString('base64')).replace('__CODE__',()=>app.replace(/<\/script/gi,'<\\/script'))
page=page.replace('</head>',()=>'\n<!-- Three.js\n'+read('node_modules/three/LICENSE')+'\n-->\n</head>')
fs.writeFileSync('../outputs/枝江一中校园漫游.html',page)
console.log(page.length)
