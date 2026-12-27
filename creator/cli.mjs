import {run,stage} from './homes.mjs';
const [action='show',json='{}']=process.argv.slice(2);
try{
 console.log(JSON.stringify(action==='stage'?stage(JSON.parse(json)):run(action,JSON.parse(json)),null,2));
}catch(e){console.error(e.message);process.exitCode=1;}
