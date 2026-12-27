import {Document,NodeIO} from '@gltf-transform/core'
import fs from 'node:fs'
const doc=new Document(),b=doc.createBuffer(),m=doc.createMesh('Reach'),n=doc.createNode('Reach').setMesh(m)
doc.createScene().addChild(n)
const pos=new Float32Array(fs.readFileSync('Region.bin').buffer),uv=[],index=[],norm=[],N=577
for(let i=0;i<N;i++)for(let j=0;j<N;j++){
 const k=i*N+j,a=3*k
 uv.push(pos[a]/3.1,pos[a+2]/3.1)
 const dx=i<N-1?3*N:-3*N,dz=j<N-1?3:-3
 const v=[-(pos[a+dx+1]-pos[a+1])/(pos[a+dx]-pos[a]),1,-(pos[a+dz+1]-pos[a+1])/(pos[a+dz+2]-pos[a+2])]
 norm.push(...v.map(w=>w/Math.hypot(...v)))
 if(i&&j)index.push(k-N-1,k-N,k,k-N-1,k,k-1)
}
function attr(type,a){return doc.createAccessor().setType(type).setArray(a).setBuffer(b)}
m.addPrimitive(doc.createPrimitive().setAttribute('POSITION',attr('VEC3',pos)).setAttribute('NORMAL',attr('VEC3',new Float32Array(norm))).setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv))).setIndices(attr('SCALAR',new Uint32Array(index))))
await new NodeIO().write('Reach.gltf',doc)
