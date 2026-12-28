// Bell-shaped orchard hive. Centred on the stool, landing board facing +X.
// Run in /tmp/BellwaterSkep with @gltf-transform/core and sharp.
import {Document,NodeIO} from '@gltf-transform/core'
import sharp from 'sharp'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('Skep')
doc.createScene().addChild(doc.createNode('Skep').setMesh(mesh))
const pos=[],uv=[],indices=[]
const {sin,cos,PI,abs,max,min}=Math,tau=PI*2
// Atlas rows contain straw, indigo, brass, slate, cedar, rope, tar and madder.
const ink=[[188,123,53],[18,73,81],[214,148,61],[47,63,80],[113,60,33],[244,181,92],[29,18,19],[150,51,34]]
const size=1024,data=Buffer.alloc(size*size*3)
for(let y=0;y<size;y++)for(let x=0;x<size;x++){
 const tile=y>>7,u=x/size,v=(y%128)/128
 const grain=sin(tau*(v*16+sin(tau*u*4)*.23))*.065+sin(163*x+y*37)*.043
 let shade=.94+grain+.08*sin(33*v+sin(11*u))
 if(tile===0 || tile===5){
    const a=tau*(u*86-v*1.6),b=tau*(u*86+v*1.6)
    shade=.95+.18*sin(a)+.09*sin(3*a)+.07*cos(b)+grain
    if(tile===0 && abs(sin(10*tau*u))<.13) shade*=.54
 }
 let color=ink[tile]
 if(tile===1 && (abs(v-.5)>.32 || abs(abs(u*20%1-.5)+abs(v-.5)*1.6-.36)<.055))color=ink[5]
 for(let k=0;k<3;k++)data[(y*size+x)*3+k]=min(255,max(0,color[k]*shade))
}
await sharp(data,{raw:{width:size,height:size,channels:3}}).png().toFile('T_Skep.png')
function sweep(tile,n,m,point){
 for(let j=0;j<=m;j++)for(let i=0;i<=n;i++){
    const k=pos.length/3,a=k-n-2
    pos.push(...point(i/n,j/m))
    uv.push(i/n,(tile+.075+.85*j/m)/8)
    if(i&&j)indices.push(a,k-1,k,a,k,a+1)
 }
}
function turn(tile,profile,n=48){
 sweep(tile,n,profile.length-1,(u,v)=>{
    const [r,h]=profile[Math.round(v*(profile.length-1))],a=tau*u
    return [r*cos(a),h,r*sin(a)]
 })
}
function box(tile,x,y,z,w,h,d){
 const p=[x,y,z],s=[w,h,d]
 for(let k=0;k<3;k++)for(let sign of [-1,1])sweep(tile,1,1,(u,v)=>{
    let q=p.slice(),i=(k+1)%3,j=(k+2)%3
    q[k]+=sign*s[k]*.5;q[i]+=(u-.5)*s[i];q[j]-=sign*(v-.5)*s[j]
    return q
 })
}
for(let x of [-.33,.33])for(let z of [-.33,.33]){
 box(4,x,.10,z,.105,.95,.105)
 box(1,x,.42,z,.112,.135,.112)
 box(2,x,.45,z,.115,.018,.115)
}
for(let side of [-1,1]){
 box(4,.0,.49,side*.33,.97,.115,.092)
 box(4,side*.33,.39,0,.092,.09,.94)
}
for(let i=-2;i<=2;i++)box(4,0,.585,.202*i,1.04,.08,.197)
box(1,.505,.566,0,.045,.11,1.032)
box(2,.53,.592,0,.009,.014,1.045)
turn(4,[[.46,.622],[.46,.681],[.44,.704]])
function coil(h,r,tile){
 const p=[]
 for(let i=0;i<=10;i++)p.push([r+.042*sin(i*PI/5),h-.041*cos(i*PI/5)])
 turn(tile,p,96)
}
for(let i=0;i<13;i++){
 const h=.703+i*.072,r=.41-.145*(i/12)**2
 coil(h,r,i===2||i===9?5:0)
}
for(let [r,h] of [[.456,.913],[.38,1.354]]){
 turn(1,[[r-.048,h-.053],[r,h-.047],[r,h+.047],[r-.048,h+.055]])
}
box(6,.452,.759,0,.026,.117,.185)
box(4,.528,.69,0,.235,.034,.267)
for(let s of [-1,1])box(2,.466,.765,s*.10,.025,.144,.021)
turn(4,[[.27,1.52],[.566,1.59],[.566,1.64]])
turn(2,[[.575,1.595],[.575,1.635],[.54,1.65]],16)
for(let j=0;j<3;j++){
 const r=.57-j*.144,h=1.63+.093*j
 turn(3,[[r-.06,h-.02],[r,h],[r-.009,h+.026],[r-.187,h+.129]],16)
}
turn(2,[[.182,1.898],[.148,1.94],[.055,2.01],[.045,2.07],[.005,2.079]],16)
sweep(2,32,8,(u,v)=>{
 const r=.091+.014*cos(v*tau)
 return [.014*sin(v*tau),2.144+r*sin(tau*u),r*cos(tau*u)]
})
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
 .setAttribute('POSITION',attr('VEC3',new Float32Array(pos)))
 .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
 .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('Skep.glb',doc)
