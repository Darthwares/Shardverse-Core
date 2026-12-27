import {randomUUID} from 'node:crypto';
import {existsSync,lstatSync,mkdirSync,readFileSync,writeFileSync,renameSync,unlinkSync,rmdirSync} from 'node:fs';
import {dirname,resolve,join} from 'node:path';
import {fileURLToPath} from 'node:url';
import {z} from 'zod';

export const project=fileURLToPath(new URL('../',import.meta.url));
const base=resolve(process.env.SHARDVERSE_HOMES||join(dirname(resolve(project)), 'Shardverse-Homes'));
export const modes=z.enum(['rpg','first-person','strategy','arpg','racing']);
const label=z.string().trim().min(1).max(48).regex(/^[\p{L}\p{N}][\p{L}\p{M}\p{N} .’'-]*$/u);
const id=z.uuidv4();
const supported=z.array(modes).min(1).max(5).refine(values=>new Set(values).size===values.length);
const card=z.strictObject({version:z.literal(1),id,name:label,supported});
const home=card.extend({revision:z.int().nonnegative(),access:z.literal('private'),pvp:z.literal(false),portals:z.array(card).max(32)});
export const input={
 init:z.strictObject({name:label.optional(),supported:supported.optional()}),
 profiles:z.strictObject({revision:z.int().nonnegative(),supported}),
 show:z.strictObject({}),
 rename:z.strictObject({name:label,revision:z.int().nonnegative()}),
 link:z.strictObject({destination:card,revision:z.int().nonnegative()}),
 unlink:z.strictObject({id,revision:z.int().nonnegative()}),
 share:z.strictObject({})
};
function folder(path){
 mkdirSync(path,{recursive:true,mode:0o700});
 if(!lstatSync(path).isDirectory())throw Error('Expected a directory, not a link.');
}
function read(file){
 const st=lstatSync(file);
 if(!st.isFile()||st.size>32768)throw Error('Invalid home file.');
 return home.parse(JSON.parse(readFileSync(file,'utf8')));
}
function save(file,data){
 const tmp=file+'.'+randomUUID();
 writeFileSync(tmp,JSON.stringify(home.parse(data),null,2)+'\n',{mode:0o600,flag:'wx'});
 try{renameSync(tmp,file);}catch(e){unlinkSync(tmp);throw e;}
}
export function run(action,raw){
 if(!Object.hasOwn(input,action))throw Error('Unknown operation');
 const args=input[action].parse(raw);
 folder(base);
 const file=join(base,'home.json'),lock=join(base,'.editing');
 if(action==='show')return read(file);
 if(action==='share'){
  const {version,id,name,supported}=read(file);
  return {version,id,name,supported};
 }
 mkdirSync(lock,{mode:0o700});
 try{
  if(action==='init'){
   if(existsSync(file)){
    const current=read(file);
    if((args.supported&&args.supported.join()!==current.supported.join())||(args.name&&args.name!==current.name))
      throw Error('Home already exists. Rename separately. Use profiles to edit supported modes.');
    return current;
   }
   const fresh={version:1,id:randomUUID(),name:args.name??'First Light',supported:args.supported??['rpg'],revision:0,access:'private',pvp:false,portals:[]};
   save(file,fresh);return fresh;
  }
  const current=read(file);
  if(current.revision!==args.revision)throw Error('Home changed. Read again before editing.');
  if(action==='profiles')current.supported=args.supported;
  if(action==='rename')current.name=args.name;
  if(action==='link'){
   if(current.id===args.destination.id)throw Error('Cannot link to this home.');
   const old=current.portals.find(p=>p.id===args.destination.id);
   if(old)Object.assign(old,args.destination);
   else current.portals.push(args.destination);
  }
  if(action==='unlink'){
   if(!current.portals.some(p=>p.id===args.id))throw Error('Unknown destination.');
   current.portals=current.portals.filter(p=>p.id!==args.id);
  }
  current.revision++;save(file,current);return current;
 }finally{rmdirSync(lock);}
}
export function session(data,raw){
 const world=home.parse(data);
 const {mode}=z.strictObject({mode:modes}).parse(raw);
 if(!world.supported.includes(mode))throw Error('This world has no adapter for that mode.');
 return Object.freeze({version:1,id:world.id,name:world.name,mode,revision:world.revision});
}
// The Unreal host reads this once at startup. Visitors never write it.
export function stage(raw){
 const data=session(run('show',{}),raw);
 const dir=join(project,'Saved');
 folder(dir);
 const tmp=join(dir,randomUUID()+'.tmp');
 writeFileSync(tmp,JSON.stringify(data),{mode:0o600,flag:'wx'});
 try{renameSync(tmp,join(dir,'Session.json'));}catch(e){unlinkSync(tmp);throw e;}
 return data;
}
