// The outer sound. In metres with Y up in glTF, Z up in Unreal.
// Run in /tmp/BellwaterSound with @gltf-transform/core and sharp.
import {Document,NodeIO} from '@gltf-transform/core'
import sharp from 'sharp'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('Skerries')
doc.createScene().addChild(doc.createNode('Skerries').setMesh(mesh))
const positions=[],indices=[],uv=[]
const {cos,sin,abs,hypot,floor,min,max,PI}=Math
const mix=(a,b,t)=>a+(b-a)*t
function smooth(x){
 const t=max(0,min(1,x))
 return t*t*(3-2*t)
}
function hash(i,j){
 let a=Math.imul(i,1779033703)^Math.imul(j,3144134277)
 a=Math.imul(a^(a>>>16),2246822507)
 return ((a^(a>>>13))>>>0)/2147483648-1
}
function noise(x,y){
 const i=floor(x), j=floor(y), u=smooth(x-i), v=smooth(y-j)
 return mix(mix(hash(i,j),hash(i+1,j),u),mix(hash(i,j+1),hash(i+1,j+1),u),v)
}
function stone(x,y,z,slope){
 positions.push(x,z,y)
 const salt=12*noise(x*.06,y*.06)+25*noise(x*.014,y*.014)
 uv.push(.02+.96*min(1,max(0,slope)),.02+.96*min(1,max(0,(z+salt)/1050)))
}
function ridge(cx,cy,angle,length,depth,top,count){
 const a=angle*PI/180, dx=cos(a),dy=sin(a)
 const steps=Math.ceil(count*depth/length)+8, first=positions.length/3
 const h=(u,v)=>{
    const x=u*length/450+cx*.011,y=v*depth/450+cy*.007
    const bend=v+.23*sin(6*u)+.15*noise(x,y)
    const edge=smooth((1-max(abs(u),abs(v)))*5)
    const shoulder=1-hypot(u,bend*.84)
    // Displaced transverse folds. Sharp crests and slower lee slopes.
    const fold=x+.54*noise(x,y)+.23*noise(x*2,y*2)
    let relief=.76*shoulder+.24-.15*abs(noise(fold*1.4,y*.82))
    for(let i=1;i<=16;i*=2)
        relief+=(.055-.175*abs(noise(fold*i*2.1,y*i*1.5)))/i
    return max(-31,edge*top*(top>500?.68:.81)*relief-31)
 }
 const du=2/count,dv=2/steps
 for(let j=0;j<=count;j++)for(let k=0;k<=steps;k++){
    const u=du*j-1,v=dv*k-1,z=h(u,v)
    const slope=hypot((h(u+du,v)-h(u-du,v))/(2*du*length),
        (h(u,v+dv)-h(u,v-dv))/(2*dv*depth))
    stone(cx+u*length*dx-v*depth*dy,cy+u*length*dy+v*depth*dx,z,slope)
    if(j&&k){
        const n=first+j*(steps+1)+k,p=n-steps-2
        if([p,p+1,n,n-1].some(q=>positions[3*q+1]>-14))
            indices.push(p,p+1,n,p,n,n-1)
    }
 }
}
// Leave open sea between the ranges and a clear channel out of the first quay.
for(const row of [
 [-4220,2170,64,2110,1040,1220,216],[-2980,3760,23,1560,720,920,170],
 [-4170,-1250,107,1850,910,1100,170],[-2360,-3820,28,1700,900,840,166],
 [80,4320,15,1910,970,1120,200],[2690,3990,-29,1190,675,720,136],
 [3690,2120,77,1270,610,550,124],[3440,-2270,34,1120,710,810,136],
 [-2470,720,80,460,190,264,90],[-2480,-640,103,640,265,480,100],
 [-1520,2450,12,426,215,290,84],[-530,2710,-5,440,218,430,90],
 [910,2660,-24,775,294,330,88],[2790,920,60,410,189,252,74],
 [2580,-895,110,540,234,310,76],[550,-2960,175,880,320,420,92]
])ridge(...row)
// A broken arch aligned to the drowned crossing. The legs widen into sea stacks.
for(let i=0;i<=98;i++){
 const t=(i/98*1.14-.07)*PI
 const x=-2240+125*cos(t),y=1810+168*cos(t),z=305*sin(t)
 const width=57+76*abs(cos(t))**5+15*sin(t*5)
 for(let j=0;j<=40;j++){
    const a=2*PI*j/40
    const r=width*(1+.14*noise(i*.23,cos(a)*4)+.12*sin(7*a+t*3)+.05*sin(14*a-t*11))
    const across=r*cos(a)*cos(t),away=r*sin(a)
    stone(x+.60*across-.8*away,y+.80*across+.6*away,z+r*cos(a)*sin(t),.88-.43*cos(a)*sin(t))
    const n=positions.length/3-1
    if(i&&j)indices.push(n-42,n-41,n,n-42,n,n-1)
 }
}
for(let k=0;k<16;k++){
 const angle=k*.7,d=356+174*cos(k*4)
 ridge(-2240+d*cos(angle),1810+d*sin(angle),k*17,88+45*sin(k),58,100+88*cos(2*k),30)
}
// Rock, moss, pale wave cuts and snow. UV0 stores grade and elevation.
const atlas=Buffer.alloc(256*256*3)
for(let y=0;y<256;y++)for(let x=0;x<256;x++){
 const slope=x/256, h=(y/256-.02)*1050/.96
 const c=[63,77,88].map((value,i)=>{
    const moss=[83,108,83][i], salt=[191,201,199][i]
    let v=mix(moss,value,smooth((slope-.23)*2.6))
    v=mix(v,salt,.52*smooth((19-h)/12))
    v=mix(v,salt,smooth((h-351-slope*131)/129))
    return v+1.4*sin(h*.19)+1.7*sin(h*.37)+4*hash(x,y)
 })
 atlas.set(c,(256*y+x)*3)
}
await sharp(atlas,{raw:{width:256,height:256,channels:3}}).png().toFile('T_Strata.png')
// Seamless wind streaks. Fractional drift is applied in the material.
function swell(x,y,n){
 const i=floor(x),j=floor(y),a=smooth(x-i),b=smooth(y-j)
 const sample=(a,b)=>hash((a%n+n)%n,(b%n+n)%n)
 return mix(mix(sample(i,j),sample(i+1,j),a),mix(sample(i,j+1),sample(i+1,j+1),a),b)
}
const tide=Buffer.alloc(512*512*3)
for(let i=0;i<512;i++)for(let j=0;j<512;j++){
 const u=i/512,v=j/512
 const warp=v+.033*swell(u*5,v*5,5)+.012*swell(u*13,v*13,13)
 let d=0
 for(let k=4;k<=128;k*=2)d+=swell(u*k,warp*k*4,k)
 const n=min(255,max(0,123+41*d+48*max(0,d-1.2)))
 tide.fill(n,(j*512+i)*3,(j*512+i+1)*3)
}
await sharp(tide,{raw:{width:512,height:512,channels:3}}).png().toFile('T_Swell.png')

// Area-weighted normals let adjacent triangles share vertices on the ridges.
const normals=new Float32Array(positions.length)
for(let k=0;k<indices.length;k+=3){
 const a=indices[k]*3,b=indices[k+1]*3,c=indices[k+2]*3
 const ux=positions[b]-positions[a],uy=positions[b+1]-positions[a+1],uz=positions[b+2]-positions[a+2]
 const vx=positions[c]-positions[a],vy=positions[c+1]-positions[a+1],vz=positions[c+2]-positions[a+2]
 for(const n of [a,b,c]){
    normals[n]+=uy*vz-uz*vy
    normals[n+1]+=uz*vx-ux*vz
    normals[n+2]+=ux*vy-uy*vx
 }
}
for(let k=0;k<normals.length;k+=3){
 const d=hypot(normals[k],normals[k+1],normals[k+2])
 if(!d) normals[k+1]=1
 else for(let i=k;i<k+3;i++)normals[i]/=d
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
 .setAttribute('POSITION',attr('VEC3',new Float32Array(positions)))
 .setAttribute('NORMAL',attr('VEC3',normals))
 .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
 .setIndices(attr('SCALAR',new Uint32Array(indices))))
let inner=Infinity
for(let i=0;i<positions.length;i+=3)if(positions[i+1]>-3)inner=min(inner,hypot(positions[i],positions[i+2]))
if(inner<2160)throw Error('Outcrop overlaps playable coast')
console.log(indices.length/3,'triangles, first exposed rock at',inner,'m')
await new NodeIO().write('Skerries.glb',doc)
