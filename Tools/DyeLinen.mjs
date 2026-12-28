// Author the folded linen across the drying poles. UV V is zero on the
// pinned top fold and increases towards both free edges, including the back.
import {Document,NodeIO} from '@gltf-transform/core'
import {writeFileSync} from 'node:fs'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('DyeLinen')
doc.createScene().addChild(doc.createNode('DyeLinen').setMesh(mesh))
const pos=[],uv=[],indices=[],cols=20,rows=24
for(let j=-rows;j<=rows;j++)for(let i=0;i<=cols;i++){
    const u=i/cols,v=Math.abs(j)/rows,side=Math.sign(j),k=pos.length/3
    const fold=Math.sin(6*Math.PI*u+.73*v)*.043*Math.sqrt(v)
    const curl=.05*Math.sin(9*u+side)*v*v
    const y=-(j<0?1.19:1.65)*v+.025*Math.cos(u*14)*v
    pos.push(.81*(u-.5),y,fold+curl+side*(.039+.038*v))
    uv.push(u,v)
    if(i && j!==-rows)indices.push(k-cols-2,k-1,k,k-cols-2,k,k-cols-1)
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
    .setAttribute('POSITION',attr('VEC3',new Float32Array(pos)))
    .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
    .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('DyeLinen.glb',doc)

for(const [name,dye] of [['Blue',[34,86,137]],['Red',[163,47,24]]]){
    const w=256,h=512,tex=Buffer.alloc(18+w*h*3)
    tex[2]=2; tex.writeUInt16LE(w,12); tex.writeUInt16LE(h,14)
    tex[16]=24; tex[17]=32
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
        const u=i/w, v=j/h
        const seam=Math.min(i,w-1-i)
        const band=Math.abs(v-.89)
        const warp=.979+.027*Math.sin(i*2.8)+.041*Math.cos(j*2.1)+.025*Math.sin(i*.248)
        const dip=Math.min(1,Math.max(0,(v-.19+.013*Math.sin(i*.11))*3))
        const resist=seam<4 || Math.abs(band-.047)<.006 ||
            Math.abs(band-Math.abs((u*10)%1-.5)*.071)<.004
        const ink=resist?0:.28+dip*.72
        for(let c=0;c<3;c++) tex[18+(j*w+i)*3+c]=
            Math.min(255,warp*([169,221,243][c]*(1-ink)+dye[2-c]*ink))
    }
    writeFileSync('T_Linen'+name+'.tga',tex)
}
