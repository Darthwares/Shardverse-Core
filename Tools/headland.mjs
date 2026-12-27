import {Document,NodeIO} from '@gltf-transform/core'
const doc=new Document(), b=doc.createBuffer(), m=doc.createMesh('Headland'),n=doc.createNode('Headland').setMesh(m)
doc.createScene().addChild(n)
const pos=[],uv=[],index=[],norm=[],sx=240,sy=200
function smooth(a,b,x){const t=Math.min(1,Math.max(0,(x-a)/(b-a)));return t*t*(3-2*t)}
function terrain(x,z){
 const bank=smooth(14.8,26,Math.abs(z)),edge=smooth(27,36,Math.abs(z)+1.4*Math.sin(.3*x))
 const hill=3.7+1.45*Math.cos(.24*x+.5*z)+.78*Math.cos(.62*x-.41*z)+.45*Math.sin(.74*x+.9*z)+.16*Math.sin(1.9*x-2.4*z)+.078*Math.cos(4*x+1.2*z)
 const end=smooth(55,64,x+Math.abs(z)*.15)
 return (bank*hill+.18*Math.cos(.35*x)*smooth(6,14,Math.abs(z)))*(1-end)-5*edge-5*end-6*smooth(18,28,-x)
}
for(let i=0;i<=sx;i++)for(let j=0;j<=sy;j++){
 let x=-30+i*.4,z=-40+j*.4,k=pos.length/3
 pos.push(x,terrain(x,z),z);uv.push(x/2.6,z/2.6)
 let v=[terrain(x-.04,z)-terrain(x+.04,z),.08,terrain(x,z-.04)-terrain(x,z+.04)]
 norm.push(...v.map(w=>w/Math.hypot(...v)))
 if(i&&j)index.push(k-sy-2,k-sy-1,k,k-sy-2,k,k-1)
}
function attr(type,a){return doc.createAccessor().setType(type).setArray(a).setBuffer(b)}
m.addPrimitive(doc.createPrimitive().setAttribute('POSITION',attr('VEC3',new Float32Array(pos))).setAttribute('NORMAL',attr('VEC3',new Float32Array(norm))).setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv))).setIndices(attr('SCALAR',new Uint16Array(index))))
await new NodeIO().write('Headland.gltf',doc)
