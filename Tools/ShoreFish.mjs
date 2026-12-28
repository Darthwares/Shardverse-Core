// Suspended cloth fish. U wraps around the body, V runs from the hoop to the fork.
import {Document,NodeIO} from '@gltf-transform/core'
import {writeFileSync} from 'node:fs'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('ShoreFish')
doc.createScene().addChild(doc.createNode('ShoreFish').setMesh(mesh))
const pos=[],uv=[],idx=[]
for(let j=0;j<=32;j++) for(let i=0;i<=32;i++){
    const v=j/32,u=i/32,angle=u*2*Math.PI,fin=Math.max(0,(v-.73)/.27)
    const radius=.16+.114*Math.sin(v*Math.PI*1.48)-.066*v
    const x=Math.cos(angle),z=Math.sin(angle),n=pos.length/3
    pos.push(x*(radius+fin*.29),-v*1.67+fin*fin*.26*Math.abs(z),
             z*(radius*.83+.027*fin)+.038*Math.sin(v*9)*v)
    uv.push(u,v)
    if(i*j)idx.push(n-34,n-33,n,n-34,n,n-1)
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
    .setAttribute('POSITION',attr('VEC3',new Float32Array(pos)))
    .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
    .setIndices(attr('SCALAR',new Uint16Array(idx))))
await new NodeIO().write('ShoreFish.glb',doc)
for(const [name,base,light] of [['Coral',[194,52,23],[255,141,50]],['Lagoon',[9,74,103],[31,182,170]]]){
    const w=512,h=768,tex=Buffer.alloc(18+w*h*3)
    tex[2]=2;tex.writeUInt16LE(w,12);tex.writeUInt16LE(h,14);tex[16]=24;tex[17]=32
    const gold=[255,211,116],bone=[255,242,191],ink=[22,26,45]
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
        const u=i/w,v=j/h,x=(u%.5-.25),ring=Math.hypot(x,(v-.145)*1.2)
        let c=base
        if(v>.237 && v<.72){
            const row=Math.floor(v*16)
            const arc=Math.hypot((u*16+.5*(row%2))%1-.5,(v*16%1)*.58)
            c=arc<.29?light:arc<.42?base:arc<.5?gold:ink
        }else if(v>.77)c=Math.cos(u*32*Math.PI)>.5?light:base
        if(v<.03 || Math.abs(v-.238)<.009 || Math.abs(v-.75)<.021 || v>.97)c=gold
        if(ring<.087)c=ink
        if(ring<.076)c=bone
        if(ring<.048)c=ink
        if(Math.hypot(x+.019,v-.127)<.012)c=bone
        const thread=.94+.04*Math.sin(i*2.4)+.037*Math.sin(j*2.8)
        for(let k=0;k<3;k++)tex[18+3*(j*w+i)+k]=Math.min(255,c[2-k]*thread)
    }
    writeFileSync('T_Fish'+name+'.tga',tex)
}
