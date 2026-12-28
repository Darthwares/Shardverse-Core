// Five cast lanterns on an enamelled oak rail. +X faces the courtyard.
// Shares the skep's brass, cedar and woven indigo atlas.
// Run with @gltf-transform/core in /tmp/BellwaterLights.
import {Document,NodeIO} from '@gltf-transform/core'
const doc=new Document(),buf=doc.createBuffer(),mesh=doc.createMesh('NameRail')
doc.createScene().addChild(doc.createNode('NameRail').setMesh(mesh))
const xyz=[],uv=[],idx=[],tau=Math.PI*2
const {sin,cos}=Math
function patch(tile,n,m,point){
 for(let j=0;j<=m;j++)for(let i=0;i<=n;i++){
   const k=xyz.length/3,a=k-n-2
   xyz.push(...point(i/n,j/m))
   uv.push(i/n,(tile+.075+.85*j/m)/8)
   if(i&&j) idx.push(a,k-1,k,a,k,a+1)
 }
}
function timber(tile,x,h,z,w,y,d,angle=0){
 const size=[w,y,d]
 for(let k=0;k<3;k++)for(let side of [-1,1])patch(tile,1,1,(u,v)=>{
   const q=[0,0,0],i=(k+1)%3,j=(k+2)%3
   q[k]=side*size[k]/2;q[i]=(u-.5)*size[i];q[j]=-side*(v-.5)*size[j]
   return [x+q[0],h+q[1]*cos(angle)-q[2]*sin(angle),z+q[1]*sin(angle)+q[2]*cos(angle)]
 })
}
timber(4,-.28,0,0,.74,1.08,3.5)
for(let s of [-1,1]){
 timber(4,-.24,s*.58,0,1,.135,3.72)
 timber(2,.265,s*.58,0,.022,.054,3.73)
 timber(4,-.24,-.89,s*1.55,.85,.54,.135)
 timber(2,.193,-.89,s*1.55,.024,.36,.066)
 timber(1,-.15,.88,s*.96,1.3,.14,2.01,s*.24)
 timber(2,.51,.88,s*.96,.04,.064,2.01,s*.24)
}
for(let i=-2;i<=2;i++){
 const z=i*.68
 timber(1,.105,0,z,.08,1.018,.667)
 timber(6,.16,0,z,.05,.74,.45)
 function cast(tile,profile){
   patch(tile,16,profile.length-1,(u,v)=>{
     const [r,h]=profile[Math.round(v*(profile.length-1))]
     return [.32+r*cos(tau*u),h,z+r*sin(tau*u)]
   })
 }
 cast(3,[[.001,-.43],[.15,-.31],[.175,-.25],[.175,.25],[.22,.29],[.001,.51]])
 for(let s of [-1,1]){
    cast(2,[[.001,s*.23],[.212,s*.23],[.215,s*.275],[.001,s*.275]])
    timber(2,.424,0,z+s*.165,.043,.51,.046)
 }
 cast(2,[[.24,.29],[.24,.33],[.087,.464],[.036,.53],[0,.53]])
 // Scalloped brass hood below the pitched copper cap.
 patch(2,24,6,(u,v)=>{
   const r=.293+.028*cos(tau*v)
   return [.228+.028*sin(tau*v),.16+r*sin(Math.PI*u),z+r*cos(Math.PI*u)]
 })
 timber(i===0?7:4,.278,-.58,z,.055,.135,.485)
 for(let s of [-1,1])timber(2,.311,-.58,z+s*.18,.017,.032,.032,.785)
}
const attr=(kind,values)=>doc.createAccessor().setType(kind).setArray(values).setBuffer(buf)
mesh.addPrimitive(doc.createPrimitive().setAttribute('POSITION',attr('VEC3',new Float32Array(xyz)))
 .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv))).setIndices(attr('SCALAR',new Uint16Array(idx))))
await new NodeIO().write('NameRail.glb',doc)
