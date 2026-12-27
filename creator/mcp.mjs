import {McpServer} from '@modelcontextprotocol/sdk/server/mcp.js';
import {StdioServerTransport} from '@modelcontextprotocol/sdk/server/stdio.js';
import {run,input} from './homes.mjs';
const server=new McpServer({name:'shardverse-creator',version:'0.1.0'});
const descriptions={
 init:'Create a private local home with supported profiles or resume the same home.',
 profiles:'Declare supported modes for future sessions. Does not affect running sessions.',
 show:'Read the local home, its revision and its saved destinations.',
 rename:'Change the local display name while retaining identity and supported modes.',
 share:'Return a destination card only. This does not grant entry or publish anything.',
 link:'Bookmark or refresh a destination card locally. Does not connect to any host.',
 unlink:'Remove one local bookmark by destination ID.'
};
for(const [action,schema] of Object.entries(input)){
 server.registerTool('home_'+action,{description:descriptions[action],inputSchema:schema,
 annotations:{readOnlyHint:['share','show'].includes(action),openWorldHint:false}},async args=>{
  try{return {content:[{type:'text',text:JSON.stringify(run(action,args))}]};}
  catch(e){return {isError:true,content:[{type:'text',text:e.code?'Local file operation failed: '+e.code:e.message}]};}
 });
}
await server.connect(new StdioServerTransport());
