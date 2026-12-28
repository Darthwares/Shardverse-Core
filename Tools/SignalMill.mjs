// Bellwater signal mill. Metres, +X faces the road, +Y is up in glTF.
// The sail mesh has its origin on the main bearing.
import {Document, NodeIO} from '@gltf-transform/core'
const {sin,cos,PI}=Math
const tau=PI*2
let vertices=[],uv=[],faces=[]
function sheet(tile,n,m,point){
 for(let j=0;j<=m;j++)for(let i=0;i<=n;i++){
  const k=vertices.length/3, a=k-n-2
  vertices.push(...point(i/n,j/m))
  uv.push(i/n,(tile+.08+.84*j/m)/8)
  if(i&&j) faces.push(a,k-1,k,a,k,a+1)
 }
}
function beam(tile,x,y,z,w,h,d,yaw=0,roll=0){
 const sizes=[w,h,d]
 for(let k=0;k<3;k++)for(const side of [-1,1])sheet(tile,1,1,(u,v)=>{
  const q=[0,0,0],i=(k+1)%3,j=(k+2)%3
  q[k]=side*sizes[k]/2;q[i]=(u-.5)*sizes[i];q[j]=-side*(v-.5)*sizes[j]
  const a=z+q[1]*sin(roll)+q[2]*cos(roll), b=x+q[0]
  return [b*cos(yaw)-a*sin(yaw),y+q[1]*cos(roll)-q[2]*sin(roll),a*cos(yaw)+b*sin(yaw)]
 })
}
function drum(tile,low,high,r,s=r){
 sheet(tile,24,1,(u,v)=>{
  const a=tau*u,t=r+(s-r)*v
  return [cos(a)*t,low+v*(high-low),sin(a)*t]
 })
}
async function save(name){
 if(vertices.length/3>=65536 || !vertices.every(Number.isFinite))throw Error(name)
 const doc=new Document(),buf=doc.createBuffer(),mesh=doc.createMesh(name)
 doc.createScene().addChild(doc.createNode(name).setMesh(mesh))
 const attr=(kind,data)=>doc.createAccessor().setType(kind).setArray(data).setBuffer(buf)
 mesh.addPrimitive(doc.createPrimitive().setAttribute('POSITION',attr('VEC3',new Float32Array(vertices)))
  .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv))).setIndices(attr('SCALAR',new Uint16Array(faces))))
 await new NodeIO().write(name+'.glb',doc)
 console.log(name,faces.length/3)
 vertices=[];uv=[];faces=[]
}
// The stone lower storeys are built by the same mason as the curtain wall.
for(let i=0;i<4;i++){
 const a=i*PI/2
 for(const h of [.42,4.2,7.45])beam(3,3.02,h,0,.21,.26,6.2,a)
 for(const side of [-1,1]){
  beam(4,3.02,3.94,side*2.83,.19,7.85,.27,a)
  for(const h of [1.1,6.05]){
   beam(6,3.02,h+.82,side*1.62,.09,1.42,.58,a)
   beam(1,3.09,h+.82,side*1.62,.12,1.32,.47,a)
   for(const offset of [-.73,0,.73])beam(4,3.14,h+.82+offset,side*1.62,.23,.085,.78,a)
  }
 }
 beam(4,2.79,9.86,0,.36,4.5,5.88,a)
 for(let j=-3;j<=3;j++){
  beam(1,2.988,9.92,j*.78,.14,4.26,.747,a)
  beam(4,3.08,9.91,j*.78+.36,.18,4.22,.089,a)
  beam(6,3.084,11.13,j*.78,.1,1.23,.59,a)
  beam(5,3.14,11.13,j*.78,.04,1.12,.47,a)
  beam(4,3.18,11.13,j*.78,.08,1.16,.065,a)
  beam(4,3.18,11.17,j*.78,.08,.071,.55,a)
 }
 for(const h of [8.03,10.38,11.81])beam(4,3.09,h,0,.24,.21,6.35,a)
 for(const h of [8.21,11.95])beam(2,3.09,h,0,.25,.08,6.35,a)
 // Bracketed inspection gallery.
 beam(4,3.19,7.76,0,1.04,.22,7.3,a)
 for(let j=-4;j<=4;j++){
  beam(4,3.61,8.24,j*.8,.13,1.08,.13,a)
  if(j%2===0)beam(4,3.28,7.33,j*.8,.16,.96,.18,a+PI/2,.78)
 }
 for(const h of [8.34,8.77])beam(2,3.61,h,0,.11,.095,7.36,a)
}
for(let j=-4;j<=4;j++)beam(4,3.04,1.42,j*.19,.15,2.86,.178)
for(const h of [.6,2.28])beam(3,3.14,h,0,.13,.16,1.78)
beam(1,3.34,2.97,0,1.23,.22,2.59)
for(let i=0;i<6;i++){
 const t=i/6
 drum(i%2?3:1,12+3*t,12.57+3*t,4.59-3.74*t,3.8-3.74*t)
 drum(2,11.95+3*t,12.04+3*t,4.6-3.74*t)
 drum(3,11.95+3*t,12.02+3*t,2.9-2.5*t,4.6-3.74*t)
}
drum(2,14.9,15.64,.89,.09)
drum(4,15.3,16.92,.07)
beam(7,0,16.39,.83,.085,.58,1.71)
beam(2,0,16.47,0,.1,1.05,.1)
beam(4,3.72,10,0,1.74,.53,.53)
await save('SignalHouse')
for(let i=0;i<4;i++){
 const a=i*PI/2
 function spar(tile,x,r,t,w,h,d){
  beam(tile,x,r*cos(a)-t*sin(a),r*sin(a)+t*cos(a),w,h,d,0,a)
 }
 spar(4,0,2.96,0,.24,5.98,.21)
 spar(2,.125,3.2,0,.03,5.45,.055)
 spar(4,-.035,3.81,1.21,.12,4.34,.095)
 for(let n=0;n<=10;n++)spar(4,-.02,1.67+.424*n,.59,.13,.067,1.54)
 // Bow the stitched panels out from their battens. Two faces for the back road.
 for(let n=0;n<9;n++)for(const side of [-1,1])sheet(n===7?1:n===8?7:5,5,2,(u,v)=>{
  const t=.09+1.09*(side===1?u:1-u),r=1.67+.424*(n+v)
  return [.09+.14*sin(PI*u)*(1+.19*sin(PI*v))+.004*side,r*cos(a)-t*sin(a),r*sin(a)+t*cos(a)]
 })
}
for(const [x,r,tile] of [[0,.55,4],[.18,.45,2],[.28,.28,1],[.34,.17,2]]){
 for(let i=0;i<4;i++)beam(tile,x,0,0,.19,r*1.83,r*.76,0,i*PI/4)
}
await save('SignalSails')
