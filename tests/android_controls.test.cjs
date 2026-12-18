// Actual Games.tsx rendered with React; native UI, storage and network are isolated test doubles.
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'..'),runtime=process.env.AZIBOX_QA_RUNTIME||path.join(root,'mobile/node_modules');
const React=require(path.join(runtime,'react')),Renderer=require(path.join(runtime,'react-test-renderer')),ts=require(path.join(root,'mobile/node_modules/typescript'));
global.IS_REACT_ACT_ENVIRONMENT=true;
const {act}=Renderer;const timers=new Map(),storage=new Map(),calls=[];let id=0,appChange=null,delayInput=false;const delayed=[];
let state={side:8,game:'snake',active:false,paused:true,over:false,won:false,score:0,level:1,lives:3};
async function request(pair,p,body){calls.push({p,body});const u=new URL('http://box/'+p),action=u.searchParams.get('action');
 if(p==='game/save'){state={...state,paused:true};return {v:1,game:state.game,data:'aabb'};}
 if(p==='game/load'){state={...state,paused:true};return {...state};}
 if(delayInput&&action==='input')await new Promise(resolve=>delayed.push(resolve));
 if(action==='start')state={...state,game:u.searchParams.get('name'),active:true,paused:false};
 if(action==='pause')state={...state,paused:true};if(action==='resume')state={...state,paused:false};if(action==='stop')state={...state,active:false};return {...state};}
const native={View:'View',Text:'Text',Pressable:'Pressable',StyleSheet:{create:x=>x},Alert:{alert:(a,b,choices)=>choices.find(c=>c.text==='Начать')?.onPress()},AppState:{addEventListener:(name,fn)=>{appChange=fn;return{remove(){appChange=null;}}}}};
const moduleObj={exports:{}};const src=ts.transpileModule(fs.readFileSync(path.join(root,'mobile/src/Games.tsx'),'utf8'),{compilerOptions:{jsx:ts.JsxEmit.React,module:ts.ModuleKind.CommonJS,target:ts.ScriptTarget.ES2020,esModuleInterop:true}}).outputText;
const context={module:moduleObj,exports:moduleObj.exports,console,setInterval:(fn,ms)=>{timers.set(++id,{fn,ms});return id;},clearInterval:n=>timers.delete(n),require:n=>{
 if(n==='react')return React;if(n==='react-native')return native;if(n==='@react-native-async-storage/async-storage')return {getItem:async k=>storage.get(k)||null,setItem:async(k,v)=>storage.set(k,v)};if(n==='./protocol.mjs')return {request};throw Error(n);
}};vm.runInNewContext(src,context);const Games=moduleObj.exports.Games;let renderer;
function text(node){if(typeof node==='string')return node;return (node.children||[]).map(text).join('');}
function button(label){const b=renderer.root.findAllByType('Pressable').find(n=>n.props.accessibilityLabel===label||text(n)===label||text(n)===label+' ✓');assert.ok(b,'Missing '+label);return b;}
async function press(label){await act(async()=>{const b=button(label);assert.ok(!b.props.disabled,label+' disabled');if(b.props.onPress)b.props.onPress();else {b.props.onPressIn();b.props.onPressOut();}await Promise.resolve();});}
(async()=>{
 await act(async()=>{renderer=Renderer.create(React.createElement(Games,{pair:{host:'192.168.4.1',key:'0'.repeat(24)},connected:true}));});
 for(const [name,label] of [['snake','Змейка'],['tetris','Тетрис'],['arkanoid','Арканоид'],['air','Воздушные битвы'],['tanks','Battle City'],['runner','Lode Runner']]){
  if(name!=='snake')await press(label);await press('Начать');assert.equal(state.game,name);
  for(const [label,dir] of [['←','3'],['→','1']]){const n=calls.length;await press(label);const req=calls.slice(n).find(c=>c.p.includes('action=input'));assert.ok(req,`${name} ${label} missing request`);assert.equal(new URL('http://box/'+req.p).searchParams.get('dir'),dir,`${name} ${label}`);}
  if(name==='tetris'){
   if(process.env.AZIBOX_TEST_QUEUED_ROTATIONS==='1'){
    const n=calls.length;delayInput=true;
    for(let i=0;i<3;i++)await act(async()=>{button('↻').props.onPressIn();button('↻').props.onPressOut();});
    delayInput=false;await act(async()=>{for(const resolve of delayed.splice(0))resolve();await Promise.resolve();});
    const actual=calls.slice(n).filter(c=>c.p.includes('action=input')).length;assert.equal(actual,3,'Three accepted rotation taps during a slow request must not be collapsed');
   }
   for(const label of ['↑','↻']){const n=calls.length;await act(async()=>{button(label).props.onPressIn();});for(let i=0;i<5;i++)await act(async()=>{for(const t of [...timers.values()])if(t.ms===160)await t.fn();});await act(async()=>{button(label).props.onPressOut();});assert.equal(calls.slice(n).filter(c=>c.p.includes('action=input')).length,1,'held rotation repeats');}
  }
  if(name==='arkanoid'&&process.env.AZIBOX_TEST_DISCONNECT_HOLD==='1'){
   await act(async()=>{button('→').props.onPressIn();});
   await act(async()=>{renderer.update(React.createElement(Games,{pair:{host:'192.168.4.1',key:'0'.repeat(24)},connected:false}));});
   const n=calls.length;await act(async()=>{for(const t of [...timers.values()])if(t.ms===160)await t.fn();});
   assert.equal(calls.slice(n).filter(c=>c.p.includes('action=input')).length,0,'Holding control must stop on disconnect');
   await act(async()=>{renderer.update(React.createElement(Games,{pair:{host:'192.168.4.1',key:'0'.repeat(24)},connected:true}));});
  }
  await press('Сохранить партию в телефоне');assert.ok(state.paused);await press('Загрузить сохранённую партию');await press('Продолжить');
  await act(async()=>{appChange('background');});assert.ok(state.paused);await act(async()=>{appChange('active');});await press('Завершить игру');
 }
 await act(async()=>{renderer.unmount();});assert.equal(timers.size,0,'timers leak after unmount');
 console.log('PASS: actual Android Games.tsx, six games, left=3/right=1, single rotation on hold, save/load, background pause, timer cleanup');
})().catch(e=>{console.error(e);process.exitCode=1;});
