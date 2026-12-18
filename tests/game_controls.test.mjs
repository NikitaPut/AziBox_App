import {readFileSync} from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
const source=readFileSync(new URL('../web/app.js',import.meta.url),'utf8');
const handlers=source.slice(source.indexOf('for(const b of document.querySelectorAll'),source.indexOf("document.addEventListener('keydown'"));
assert.ok(handlers.length>0);
for(const kind of ['tetris','snake','arkanoid','air','tanks','runner'])for(const dir of ['0','1','2','3','4']){
 const inputs=[],timers=[];const button={dataset:{dir},setPointerCapture(){},addEventListener(){}};
 const context={document:{querySelectorAll:()=>[button]},game:{game:kind},input:d=>inputs.push(d),held:null,stopHold(){timers.length=0;},setInterval:fn=>{timers.push(fn);return 1;}};
 vm.runInNewContext(handlers,context);button.onpointerdown({preventDefault(){},pointerId:1});
 for(let t=0;t<5;t++)for(const fn of timers)fn();
 const discrete=kind==='snake'||kind==='tetris'&&(dir==='0'||dir==='4');
 assert.equal(inputs.length,discrete?1:6,`${kind} dir ${dir}`);
 if(discrete){button.onpointerdown({preventDefault(){},pointerId:1});assert.equal(inputs.length,2,'Second press must rotate once more');}
}
console.log('PASS: held Tetris rotation sends one command; each new press sends one; movement still repeats');
