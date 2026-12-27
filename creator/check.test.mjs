import {test} from 'node:test';
import assert from 'node:assert/strict';
import {mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {randomUUID} from 'node:crypto';
import {Client} from '@modelcontextprotocol/sdk/client/index.js';
import {StdioClientTransport} from '@modelcontextprotocol/sdk/client/stdio.js';
test('a private home keeps one identity across session modes',async t=>{
 const dir=mkdtempSync(join(tmpdir(),'shardverse-'));
 t.after(()=>rmSync(dir,{recursive:true,force:true}));
 process.env.SHARDVERSE_HOMES=dir;
 const {run,session}=await import('./homes.mjs');
 const first=run('init',{name:'Fern',supported:['strategy','arpg']});
 assert.deepEqual(first,run('init',{}));
 assert.equal(first.pvp,false);
 assert.throws(()=>run('init',{mode:'rpg'}));
 assert.throws(()=>run('rename',{revision:0,name:'Fern',mode:'racing'}));
 assert.throws(()=>run('rename',{revision:0,name:'../escape'}));
 const dest={...run('share',{}),id:randomUUID(),supported:['racing']};
 assert.throws(()=>run('link',{revision:0,destination:{...dest,access:'public'}}));
 assert.equal(run('link',{revision:0,destination:dest}).portals.length,1);
 assert.throws(()=>run('rename',{revision:0,name:'New'}));
 assert.equal(run('rename',{revision:1,name:'New'}).id,first.id);
 const original=session(first,{mode:'strategy'});
 assert.equal(original.mode,'strategy');
 assert.equal(session(first,{mode:'arpg'}).id,original.id);
 assert.throws(()=>session(first,{mode:'first-person'}));
 assert.throws(()=>session(first,{mode:'arpg',pvp:true}));
 assert.throws(()=>{original.mode='arpg'});
 assert.deepEqual(run('share',{}).supported,['strategy','arpg']);
 assert.equal(run('share',{}).portals,undefined);
 assert.throws(()=>run('link',{revision:2,destination:{...dest,mode:'rpg'}}));
 assert.equal(run('unlink',{revision:2,id:dest.id}).portals.length,0);
 const updated=run('profiles',{revision:3,supported:['first-person']});
 assert.equal(session(updated,{mode:'first-person'}).id,original.id);
 assert.equal(original.mode,'strategy');
 assert.throws(()=>session(updated,{mode:'arpg'}));
 const client=new Client({name:'check',version:'1'});
 await client.connect(new StdioClientTransport({command:process.execPath,args:[join(import.meta.dirname,'mcp.mjs')],env:{SHARDVERSE_HOMES:dir}}));
 try{
  assert.equal((await client.listTools()).tools.length,7);
  const result=await client.callTool({name:'home_show',arguments:{}});
  assert.equal(JSON.parse(result.content[0].text).id,first.id);
  assert.ok((await client.callTool({name:'home_init',arguments:{mode:'racing'}})).isError);
 }finally{await client.close();}
});

test('destination metadata cannot add authority or executable fields',async()=>{
 const {input}=await import('./homes.mjs');
 const card={version:1,id:randomUUID(),name:'Bellwater',supported:['rpg']};
 const valid=destination=>input.link.safeParse({revision:0,destination}).success;
 assert.equal(valid(card),true);
 for(const extra of [{pvp:true},{access:'public'},{command:'example'},{url:'example'},
  {inventory:[]},{version:2},{supported:['unsupported']},{name:'x'.repeat(49)}]){
  assert.equal(valid({...card,...extra}),false);
 }
});
