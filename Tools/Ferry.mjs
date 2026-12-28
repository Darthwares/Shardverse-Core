// Inverted, double-ended clinker ferry. Metres, +Y up. The lap between
// adjacent planks is part of the silhouette, including at the cutwater.
import {Document,NodeIO} from '@gltf-transform/core'
import {writeFileSync} from 'node:fs'
const doc=new Document(),buffer=doc.createBuffer(),mesh=doc.createMesh('Keel')
doc.createScene().addChild(doc.createNode('Keel').setMesh(mesh))
const points=[],uv=[],indices=[]
const steps=64
for(const side of [-1,1]){
    let row=0
    function edge(t,lap,v){
        for(let i=0;i<=steps;i++){
            const x=i/steps*2-1, taper=1-Math.pow(Math.abs(x),2.4)
            const k=points.length/3
            points.push(5.5*x,1.94*Math.sin(t*1.39)-.83*x**4,
                side*taper*(1.84*Math.cos(t*1.54)+lap))
            uv.push(i/steps,v)
            if(i && row){
                const a=k-steps-2,b=a+1
                if(side>0)indices.push(a,b,k,a,k,k-1)
                else indices.push(a,k,b,a,k-1,k)
            }
        }
        row++
    }
    for(let j=0;j<9;j++){
        edge(j/9,.047,j/10)
        edge((j+1)/9,0,(j+.94)/10)
    }
    edge(1,.027,.92)
    edge(1.06,.112,.97)
    edge(1.06,-1.84*Math.cos(1.06*1.54),1)
}
const attr=(type,arr)=>doc.createAccessor().setType(type).setArray(arr).setBuffer(buffer)
mesh.addPrimitive(doc.createPrimitive()
    .setAttribute('POSITION',attr('VEC3',new Float32Array(points)))
    .setAttribute('TEXCOORD_0',attr('VEC2',new Float32Array(uv)))
    .setIndices(attr('SCALAR',new Uint16Array(indices))))
await new NodeIO().write('Keel.glb',doc)

// A pair of eyes watches both banks. Fourteen brass rosettes mark the
// oarlocks. The pale wave stripe repeats the embroidery on the wedding line.
const w=2048,h=512,tex=Buffer.alloc(18+w*h*3)
tex[2]=2;tex.writeUInt16LE(w,12);tex.writeUInt16LE(h,14);tex[16]=24;tex[17]=32
const gold=[233,162,74],bone=[250,224,164],ink=[18,37,50]
for(let j=0;j<h;j++)for(let i=0;i<w;i++){
    const u=(i+.5)/w,v=(j+.5)/h,d=Math.min(u,1-u),p=v*10%1
    const wood= j+.78*Math.sin(i*.018+j*.2)+.81*Math.cos(i*.052)+1.2*Math.sin(i*.012)
    const grain=.92+.048*Math.sin(wood*1.6)+.057*Math.cos(wood*.38)+.048*Math.cos(i*43+j*7)
    let c=v<.1?[123,55,30]:v<.39?[23,89,103]:v<.57?[166,58,35]:[78,43,31]
    if(Math.abs(v-.1)<.017 || Math.abs(v-.38)<.013 || Math.abs(v-.55)<.009)c=gold
    const wave=.232+.048*Math.sin(28*Math.PI*u)
    if(d>.172 && (Math.abs(v-wave)<.012 || Math.abs(v-wave-.04)<.006))c=bone
    const eyeX=(d-.097)/.061,eyeY=(v-.247)/.114
    if(Math.abs(eyeY)+eyeX**2<1.17)c=ink
    if(Math.abs(eyeY)+eyeX**2<.92)c=bone
    if(Math.hypot(eyeX*1.65,eyeY)<.71)c=gold
    if(Math.hypot(eyeX*1.65,eyeY)<.47)c=ink
    if(Math.hypot((u*14%1-.5)*3,v*10-.5)<.21)c=gold
    if(d<.018)c=gold
    const shade=p>.93?.43:p<.045?1.15:1
    for(let k=0;k<3;k++)tex[18+3*(j*w+i)+k]=Math.min(255,c[2-k]*grain*shade)
}
writeFileSync('T_Keel.tga',tex)
