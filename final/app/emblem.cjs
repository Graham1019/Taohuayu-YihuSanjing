// node emblem.cjs temporary-directory
// One vector master, rendered at each native pixel size. No web resources.
const fs=require('node:fs'),path=require('node:path'),cp=require('node:child_process')
const convert=require('sharp')
const svg=fs.readFileSync(path.join(__dirname,'Emblem.svg'),'utf8')
const root=path.join(process.argv[2],'WestLake.iconset')
fs.mkdirSync(root,{recursive:true})
;(async()=>{
 {
  async function render(w){
    return convert(Buffer.from(svg),{density:144}).resize(w,w).png().toBuffer()
  }
  for(const w of [16,32,128,256,512])for(const scale of [1,2]){
    const s=w+'x'+w+(scale==2?'@2x':'')
    fs.writeFileSync(path.join(root,'icon_'+s+'.png'),await render(scale*w))
  }
  const sizes=[16,24,32,48,64,96,128,256],images=[]
  const header=Buffer.alloc(6+16*sizes.length)
  header.writeUInt16LE(1,2);header.writeUInt16LE(sizes.length,4)
  let next=header.length
  for(const [index,w] of sizes.entries()){
    const k=index*16+6,img=await render(w)
    header[k]=header[k+1]=w&255
    header.writeUInt16LE(1,k+4);header.writeUInt16LE(32,k+6)
    header.writeUInt32LE(img.length,k+8);header.writeUInt32LE(next,k+12)
    images.push(img);next+=img.length
  }
  fs.writeFileSync(path.join(__dirname,'WestLake.ico'),Buffer.concat([header,...images]))
 }
 if(process.platform==='darwin')cp.execFileSync('iconutil',['-c','icns','-o',path.join(__dirname,'WestLake.icns'),root])
})().catch(e=>{console.error(e);process.exitCode=1})
