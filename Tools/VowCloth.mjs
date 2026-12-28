// Run beside @gltf-transform/core. The cloth hangs from its top seam.
// glTF X is the width, Y is up, Z follows the depth of the pleats.
import {Document,NodeIO} from '@gltf-transform/core'
import {writeFileSync} from 'node:fs'
const doc=new Document(), buffer=doc.createBuffer(), mesh=doc.createMesh('VowCloth')
doc.createScene().addChild(doc.createNode('VowCloth').setMesh(mesh))
const positions=[],coords=[],indices=[],W=20,H=24
for(let j=0;j<=H;j++)for(let i=0;i<=W;i++){
    const u=i/W,v=j/H,k=positions.length/3
    const tail=.34*Math.max(0,1-2*Math.abs(u-.5))*v**5
    const z=(.018+.043*v)*Math.sin(5*Math.PI*u+.65*v)+v*v*.074
    positions.push((u-.5)*.82, -v*1.58+tail,z)
    coords.push(u,v)
    if(i && j)indices.push(k-W-2,k-1,k,k-W-2,k,k-W-1)
}
const attr=(type,values)=>doc.createAccessor().setType(type).setArray(values).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
    .setAttribute('POSITION',attr('VEC3',new Float32Array(positions)))
    .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(coords)))
    .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('VowCloth.glb',doc)

// Woven indigo and persimmon. Distances are measured in cloth metres.
for(const [name,ground] of [['Indigo',[29,76,103]],['Madder',[166,57,35]]]){
    const w=512,h=1024,data=Buffer.alloc(18+w*h*3)
    data[2]=2; data.writeUInt16LE(w,12); data.writeUInt16LE(h,14)
    data[16]=24; data[17]=32
    for(let j=0;j<h;j++)for(let i=0;i<w;i++){
        const u=i/w,v=j/h,x=(u-.5)*.82,y=(v-.419)*1.48
        const edge=Math.min(.41-Math.abs(x),v*1.58,(1-v)*1.42)
        const ring=Math.min(...[-1,1].map(sign=>Math.abs(Math.hypot(x-sign*.104,y)-.171)))
        const diamonds=Math.abs(x)+Math.abs(Math.abs(y)-.307)*.73
        const scallop=Math.abs(.103+.024*Math.cos(x*41)-Math.min(v,1-v))
        const stitch=(Math.abs(edge-.057)<.004 && Math.sin(98*(u+v))>-.5)
        const gold=ring<.019 || edge<.026 || diamonds<.057 || scallop<.007
        const ivory=stitch || Math.abs(ring-.034)<.004 || Math.abs(diamonds-.082)<.005 ||
             Math.abs(edge-.037)<.004 || Math.abs(Math.abs(y)-.224)<.01 && Math.abs(x)<.022
        const dye=ivory?[248,228,171]:gold?[232,166,66]:ground
        const weave=.96+.034*Math.cos(Math.PI*i)+.028*Math.sin(j*2.4)+.052*Math.cos(u*32+v)
        for(let c=0;c<3;c++)data[18+(j*w+i)*3+c]=Math.min(255,Math.round(dye[2-c]*weave))
    }
    writeFileSync('T_Vow'+name+'.tga',data)
}
