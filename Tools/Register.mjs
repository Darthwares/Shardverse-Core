// Run in /tmp/BellwaterRegister with sharp and @gltf-transform/core.
import sharp from 'sharp'
import {Document,NodeIO} from '@gltf-transform/core'
let seed=1621
const roll=()=> (seed=seed*16807%2147483647)/2147483647
let art=`<svg xmlns="http://www.w3.org/2000/svg" width="2048" height="1024" viewBox="0 0 1024 512">
<defs>
<linearGradient id="vellum"><stop stop-color="#ac7e4f"/><stop offset=".07" stop-color="#e8c991"/><stop offset=".33" stop-color="#f6dfab"/><stop offset=".46" stop-color="#ebce99"/><stop offset=".5" stop-color="#79523c"/><stop offset=".54" stop-color="#eaca95"/><stop offset=".72" stop-color="#f6dfab"/><stop offset=".94" stop-color="#eaca95"/><stop offset="1" stop-color="#a77144"/></linearGradient>
</defs>
<rect width="1024" height="512" fill="#4b2620"/>
<rect x="5" y="5" width="1014" height="502" rx="9" fill="#ad773e"/>
<rect x="8" y="8" width="1008" height="496" rx="9" fill="#4a2921"/>`
const path=(d,stroke,w=1,fill='none')=>art+='<path d="'+d+'" fill="'+fill+'" stroke="'+stroke+'" stroke-width="'+w+'"/>'
const teal='#204546',ruby='#963f2b',gold='#ae7838'
for(let i=0;i<6;i++)path(`M18 ${28-i*3} Q300 ${13-i} 512 ${35-i*2} Q800 ${13-i} 1006 ${27-i*2} V${493-i*2} Q840 ${488-i*2} 512 ${499-i*2} Q320 ${485-i*2} 18 ${494-i*2}Z`,'#90603e',1,i===5?'url(#vellum)':'#deba84')
for(let i=0;i<900;i++){
 const x=24+roll()*974,y=30+roll()*447
 art+=`<circle cx="${x}" cy="${y}" r="${roll()**6*10+.3}" fill="#79371c" opacity="${roll()*.063}"/>`
}
for(let offset of [0,496]){
 art+='<g transform="translate('+offset+' 0)">'
 for(let d of [0,4])path(`M${40+d} ${43+d}h${448-2*d}v${422-2*d}h${2*d-448}Z`,gold,d?1:2)
 for(let x of [40,488])for(let y of [43,465]){
  art+=`<g transform="translate(${x} ${y}) scale(${x===40?1:-1} ${y===43?1:-1})">`
  path('M0 0H74Q22 6 14 14Q6 22 0 74Z',teal,1,teal)
  path('M8 8Q41 14 32 28T19 18M8 8Q14 41 28 32T18 19',ruby,1.5)
  path('M-9 0L0 -9L9 0L0 9Z',gold,2,ruby)
  art+='</g>'
 }
 for(let y of [104,109,368])path('M96 '+y+'H432',gold,.85)
 for(let x of [235,264,293])path('M'+x+' 107l-5 -5 5 -5 5 5Z',gold,1,ruby)
 art+='<g transform="translate(264 71)">'
 if(!offset){
  for(let k=0;k<24;k++)art+='<path transform="rotate('+15*k+')" d="M-1 -14 L0 -'+(k%2?19:25)+'L1 -14Z" fill="'+ruby+'"/>'
  art+='<circle r="12" fill="'+ruby+'"/>'
 }else for(let x of [-10,10])art+='<circle cx="'+x+'" r="16" fill="none" stroke="'+ruby+'" stroke-width="3"/>'
 art+='</g><g opacity=".24">'
 for(let y=156;y<356;y+=32)path('M70 '+y+'H458',gold,.8)
 art+='</g><g opacity=".88">'
 // The village rises from the bridge, with the drowned rooflines below it.
 for(let i=0;i<15;i++){
  let x=65+i*25,w=11+roll()*13,h=8+roll()*19
  path(`M${x} 414v-${h}l${w/2} -10 ${w/2} 10v${h}Z`,teal,1,i%3?teal:'#bb9058')
  for(let j=3;j<w-1;j+=6)path(`M${x+j} ${417-h}v4`,'#efc483',2)
 }
 path('M54 414H470V438H54Z',teal,1,teal)
 for(let x=61;x<460;x+=58)path('M'+x+' 439v-5c0 -20 43 -20 43 0v5Z','none',0,'#e4c18a')
 for(let i=0;i<220;i++){
  let y=roll()*16
  path(`M${55+roll()*382} ${438+y}h${roll()*30}`,i%5?teal:ruby,1-y/22)
 }
 art+='</g></g>'
}
art+='<path d="M503 23h16v79l-8 -9 -8 9Z" fill="#963b26"/></svg>'
const data=await sharp(Buffer.from(art)).removeAlpha().raw().toBuffer()
for(let i=0;i<data.length;i+=3){
 const d=(roll()-.5)*18
 for(let j=i;j<i+3;j++)data[j]=Math.max(0,Math.min(255,data[j]+d))
}
await sharp(data,{raw:{width:2048,height:1024,channels:3}}).png().toFile('T_Register.png')
// Curved leaves in metres. V increases toward the reader.
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('Folio')
doc.createScene().addChild(doc.createNode('Folio').setMesh(mesh))
const points=[],uv=[],indices=[]
for(let j=0;j<=8;j++)for(let i=0;i<=64;i++){
 const u=i/64,v=j/8,x=Math.abs(2*u-1)
 points.push((u-.5)*.94,.018+.046*Math.sin(x*Math.PI)**.6+.007*Math.sin(6*v)*x,(v-.5)*.49)
 uv.push(u,v)
 const k=points.length/3-1
 if(i&&j)indices.push(k-66,k-1,k,k-66,k,k-65)
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
 .setAttribute('POSITION',attr('VEC3',new Float32Array(points)))
 .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
 .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('Folio.glb',doc)

// The desk carries the clerk's pen strokes. The close reader replaces those
// small marks with live text that reflects the state of this particular shore.
art=art.slice(0,-6)
for(const leaf of [0,496]){
 art+='<g transform="translate('+leaf+' 0) skewX(-4)">'
 // Two differently angled signatures and the clerk's cross.
 const signature=leaf?
  'M-10 -36Q27 -47 70 -38 M31 -42L9 6Q4 19 -16 12 M14 0Q47 -17 47 -12C19 -20 27 12 44 -3Q57 -21 38 -12 Q52 -7 67 -18L58 0Q84 -32 77 0Q101 -31 94 -4T114 -14C94 -5 101 18 122 -16Q107 17 143 -17C124 -11 160 6 119 6Q153 -6 223 -2':
  'M1 -19C-23 -25 35 -61 25 -32S1 11 -4 0Q6 -7 30 1Q38 2 42 -15Q33 8 54 -14C35 34 14 16 44 7Q60 2 70 -19C52 -11 82 5 57 2Q68 4 89 -15C72 -22 71 19 94 -17Q79 17 116 -10 M125 -16h25m-12 -12v25 M164 -34Q177 -48 174 -33L175 1Q204 -43 218 -46 M188 2Q218 -18 207 -16Q185 4 212 -3L222 -14Q212 10 235 -17C211 42 185 16 231 3L262 -8'
 art+='<g transform="translate(140 157)" stroke-linecap="round">'
 path(signature,ruby,4)
 art+='</g>'
 for(const [n,y] of [151,195,227,259,291,341].entries()){
  if(!n)continue
  let x=117+roll()*19, stop=n===5?268:365+roll()*44
  if(n===5)path(`M${x-9} ${y-23}h23l-5 25h-24Z`,gold,3,ruby)
  while(x<stop){
   const length=2+Math.floor(roll()*6)
   let d=`M${x} ${y}`
   for(let i=0;i<length;i++){
    const h=7+roll()**3*20
    if(roll()<.19)d+='q5 -14 11 -7t-7 5l5 2'
    else if(roll()<.21)d+='q-3 27 -9 12t18 -12'
    else d+=`q9 -${h*1.8} 3 -2q0 5 6 1l0 1`
   }
   path(d,teal,2.4)
   x+=9*length+14
  }
 }
 art+='</g>'
}
art+='<g transform="translate(882 324)">'
path('M-33 -6Q-34 -37 -10 -32T28 -23T28 20T-12 30T-33 -6Z','#7a301d',5,'#ac3421')
for(const x of [-8,8])art+='<circle cx="'+x+'" r="13" stroke="#ed9c56" stroke-width="3" fill="none"/>'
art+='</g></svg>'
await sharp(Buffer.from(art)).removeAlpha().resize(1024,512).png().toFile('T_Ink.png')
