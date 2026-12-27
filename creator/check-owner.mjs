import {readFileSync} from 'node:fs';
const rules=readFileSync(new URL('../.github/CODEOWNERS',import.meta.url),'utf8')
 .split(/\r?\n/).map(line=>line.trim()).filter(line=>line&&!line.startsWith('#'));
if(rules.length!==1||rules[0]!=='* @Chibionos'){
 console.error('Expected exactly one global owner, @Chibionos.');
 process.exitCode=1;
}else console.log('Sole owner verified locally. Check branch enforcement separately.');
