// Coast grass for the shared tile pool. Y up, metres. UV.x carries blade
// colour variation, UV.y runs from the buried root to the wind-bent tip.
import {Document,NodeIO} from '@gltf-transform/core'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('Marram')
doc.createScene().addChild(doc.createNode('Marram').setMesh(mesh))
const pos=[],uv=[],indices=[]
let seed=21653
function rand(){
    seed=(Math.imul(seed,1664525)+1013904223)>>>0
    return seed/4294967296
}
for(let j=0;j<40;j++){
    const a=2.39996*j,r=.63*Math.sqrt((j+.3)/40)
    const x=r*Math.cos(a),z=r*Math.sin(a),b=rand()*Math.PI*2
    const dx=Math.cos(b),dz=Math.sin(b),shade=rand()
    const h=(.21+rand()*.26)*(1.-r*.44),bend=.085+rand()*.17
    const w=.012+rand()*.014,i=pos.length/3
    function vertex(t,s){
        pos.push(x+dx*t*t*bend-dz*s*w,t*h-.034,z+dz*t*t*bend+dx*s*w)
        uv.push(shade,t)
    }
    vertex(0,-1);vertex(0,1);vertex(.51,-.72);vertex(.51,.72);vertex(1,0)
    indices.push(i,i+1,i+2,i+1,i+3,i+2,i+2,i+3,i+4)
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
 .setAttribute('POSITION',attr('VEC3',new Float32Array(pos)))
 .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
 .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('Marram.glb',doc)
