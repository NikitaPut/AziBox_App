import {SIDE,MAX_FRAMES,encodeFrame,textBody} from './protocol.mjs';
import {LIBRARY_KEY,decodeLibrary,putProject,writeLibrary,validateProject,withStarters} from './library.mjs';
import {floodFill} from './paint.mjs';
const $=id=>document.getElementById(id),blank=()=>Array(SIDE*SIDE).fill('#000000');
const gameNames={snake:'Змейка',tetris:'Тетрис',arkanoid:'Арканоид',air:'Воздушные битвы',tanks:'Battle City',runner:'Lode Runner'};
const help={snake:'Собирай яблоки. Через край можно перейти на другую сторону; избегай своего хвоста.',tetris:'Фигуры падают медленно. Собирай строки. ↑ и первое действие поворачивают фигуру, второе сбрасывает её вниз.',arkanoid:'Двигай платформу влево и вправо и отбивай мяч.',air:'Управляй самолётом стрелками и стреляй первым действием.',tanks:'Защити голубую базу. Стрелки двигают танк, первое действие стреляет.',runner:'Собери золото, используй лестницы. Действия копают слева и справа.'};

let frames=[blank()],index=0,undo=[],tool='pencil',projectId=null,dirty=false,projects=[],libraryReady=false,tab='paint',preview=null,previewIndex=0;
let connected=false,working=false,pending=0,chain=Promise.resolve(),game=null,lastHeartbeat=0,connecting=false;
let suppliedKey=location.hash.slice(1);if(!/^[a-f0-9]{24}$/.test(suppliedKey))suppliedKey='';
history.replaceState(null,'',location.pathname);
const storage={setItem:async(k,v)=>localStorage.setItem(k,v)};
function message(s){$('message').textContent=s;}
function enable(){document.querySelectorAll('[data-online]').forEach(b=>b.disabled=!connected||working);}
function online(value){connected=value;if(!value){$('pairHint').hidden=false;$('pairBox').hidden=false;}$('connection').textContent=value?'Бокс подключён':'Подключись к Wi-Fi AziBox. При первом подключении нажми «Это мой бокс».';enable();}
async function run(fn){if(working)return;working=true;enable();try{await fn();}catch(e){message(e.message||'Не удалось выполнить действие');}finally{working=false;enable();}}
function api(path,body,key){
 pending++;
 const next=chain.then(async()=>{
  const abort=new AbortController(),timer=setTimeout(()=>abort.abort(),8000);
  try{const headers={'X-AziBox-Client':'web','Content-Type':'text/plain; charset=utf-8'};if(key)headers['X-AziBox-Key']=key;
   const response=await fetch('/v1/'+path,{method:body===undefined?'GET':'POST',headers,body,signal:abort.signal,credentials:'same-origin',cache:'no-store'});
   if(!response.ok){if(response.status===401){online(false);throw new Error('Подтверди подключение: нажми «Это мой бокс» и коснись его сенсора.');}throw new Error('Бокс не смог выполнить команду. Попробуйте ещё раз.');}
   return await response.json();
  }catch(e){if(e instanceof TypeError||e.name==='AbortError'){online(false);throw new Error('Нет ответа бокса. Проверьте Wi-Fi AziBox и отключите VPN.');}throw e;}
  finally{clearTimeout(timer);}
 });
 chain=next.catch(()=>{});return next.finally(()=>pending--);
}
async function connect(){if(connecting)return;connecting=true;try{
 if(suppliedKey){await api('browser','',suppliedKey);suppliedKey='';}
 const state=await api('state?client=web&claim=1');if(state.api!==1||state.frameSide!==8)throw new Error('Обновите прошивку AziBox для браузерного управления.');
 $('rotation').value=String(state.rotation??0);$('mirror').value=state.mirrorX?'1':'0';$('zigzag').value=state.zigzag===false?'0':'1';online(true);$('pairHint').hidden=true;$('pairBox').hidden=true;lastHeartbeat=Date.now();message('Можно рисовать, писать и играть.');
 }catch(e){online(false);message(e.message);}finally{connecting=false;}}
$('reconnect').onclick=()=>void connect();
function draw(canvas,pixels,grid=false){const ctx=canvas.getContext('2d'),cell=canvas.width/SIDE;for(let i=0;i<pixels.length;i++){ctx.fillStyle=pixels[i];ctx.fillRect(i%SIDE*cell,Math.floor(i/SIDE)*cell,cell,cell);}if(grid){ctx.strokeStyle='#666';ctx.lineWidth=.4;ctx.beginPath();for(let i=0;i<=SIDE;i++){ctx.moveTo(i*cell,0);ctx.lineTo(i*cell,canvas.height);ctx.moveTo(0,i*cell);ctx.lineTo(canvas.width,i*cell);}ctx.stroke();}}
function editor(){draw($('drawing'),frames[preview?previewIndex:index],true);$('frameLabel').textContent=`Кадр ${index+1} из ${frames.length}`;$('addFrame').disabled=frames.length>=MAX_FRAMES;$('deleteFrame').disabled=frames.length===1;}
function stopPreview(){if(preview){clearInterval(preview);preview=null;$('preview').textContent='Посмотреть анимацию';editor();}}
function remember(){stopPreview();undo.push([...frames[index]]);if(undo.length>30)undo.shift();dirty=true;}
function chooseTool(value){tool=value;for(const v of ['pencil','fill'])$(v).setAttribute('aria-pressed',String(v===tool));}
$('pencil').onclick=()=>chooseTool('pencil');$('fill').onclick=()=>chooseTool('fill');
let pointer=null,lastCell=null;
function cellAt(e){const r=$('drawing').getBoundingClientRect(),x=Math.floor((e.clientX-r.left)/r.width*SIDE),y=Math.floor((e.clientY-r.top)/r.height*SIDE);return x<0||x>=SIDE||y<0||y>=SIDE?null:y*SIDE+x;}
function stroke(cell){if(cell===null)return;const c=$('color').value;if(tool==='fill')frames[index]=floodFill(frames[index],cell,c);else{const from=lastCell??cell,x=from%SIDE,y=Math.floor(from/SIDE),dx=cell%SIDE-x,dy=Math.floor(cell/SIDE)-y,n=Math.max(Math.abs(dx),Math.abs(dy));for(let i=0;i<=n;i++)frames[index][Math.round(y+dy*i/(n||1))*SIDE+Math.round(x+dx*i/(n||1))]=c;}lastCell=cell;editor();}
$('drawing').onpointerdown=e=>{if(pointer!==null)return;const cell=cellAt(e);if(cell===null)return;e.preventDefault();remember();pointer=e.pointerId;lastCell=null;$('drawing').setPointerCapture(pointer);stroke(cell);};
$('drawing').onpointermove=e=>{if(e.pointerId===pointer&&tool==='pencil')stroke(cellAt(e));};
for(const event of ['pointerup','pointercancel','lostpointercapture'])$('drawing').addEventListener(event,()=>{pointer=null;lastCell=null;});
$('undo').onclick=()=>{stopPreview();if(undo.length){frames[index]=undo.pop();dirty=true;editor();}};
$('clear').onclick=()=>{if(confirm('Очистить текущий кадр?')){remember();frames[index]=blank();editor();}};
function changeFrame(delta){stopPreview();index=(index+delta+frames.length)%frames.length;undo=[];editor();}
$('previous').onclick=()=>changeFrame(-1);$('next').onclick=()=>changeFrame(1);
$('addFrame').onclick=()=>{if(frames.length>=MAX_FRAMES)return;stopPreview();frames.push([...frames[index]]);index=frames.length-1;undo=[];dirty=true;editor();};
$('deleteFrame').onclick=()=>{if(frames.length<=1||!confirm('Удалить текущий кадр?'))return;stopPreview();frames.splice(index,1);index=Math.min(index,frames.length-1);undo=[];dirty=true;editor();};
$('interval').onchange=()=>{stopPreview();dirty=true;};
$('preview').onclick=()=>{if(preview){stopPreview();return;}previewIndex=0;preview=setInterval(()=>{previewIndex=(previewIndex+1)%frames.length;editor();},Number($('interval').value));$('preview').textContent='Остановить просмотр';editor();};
async function upload(persist){stopPreview();for(let i=0;i<frames.length;i++){await api('frame?slot='+i,encodeFrame(frames[i]));if(persist)await api('save?slot='+i,'');}await api(`play?count=${frames.length}&ms=${$('interval').value}${persist?'&persist=1':''}`,'');message(persist?'Работа сохранена в боксе и запущена':'Работа показана на боксе');}
$('sendDrawing').onclick=()=>void run(()=>upload(false));$('storeDrawing').onclick=()=>void run(()=>upload(true));
function uid(){return 'p'+Date.now().toString(36)+'-'+Math.random().toString(36).slice(2,8);}
function project(){return validateProject({id:projectId||uid(),name:$('projectName').value.trim()||'Мой рисунок',frames,interval:Number($('interval').value),updatedAt:Date.now()});}
function allowReplace(){return !dirty||confirm('В работе есть изменения. Продолжить без сохранения?');}
function openProject(p){if(!allowReplace())return;stopPreview();frames=p.frames.map(f=>[...f]);index=0;projectId=p.id;$('projectName').value=p.name;if(![...$('interval').options].some(o=>Number(o.value)===p.interval)){$('interval').add(new Option(p.interval+' мс',String(p.interval)));}$('interval').value=String(p.interval);undo=[];dirty=false;editor();message('Работа открыта');}
async function persistProjects(next){if(!libraryReady)throw new Error('Библиотека недоступна. Скачайте работу в файл.');await writeLibrary(storage,next);projects=next;renderLibrary();}
function renderLibrary(){const list=$('library');list.replaceChildren();for(const p of projects){const row=document.createElement('div');row.className='work';const title=document.createElement('span');title.textContent=p.name+' · '+p.frames.length+' кадр.';const open=document.createElement('button');open.textContent='Открыть';open.onclick=()=>openProject(p);const remove=document.createElement('button');remove.textContent='Удалить';remove.onclick=()=>void run(async()=>{if(confirm('Удалить «'+p.name+'» из библиотеки?')){await persistProjects(projects.filter(x=>x.id!==p.id));if(projectId===p.id)projectId=null;message('Работа удалена');}});row.append(title,open,remove);list.append(row);}}
$('saveProject').onclick=()=>void run(async()=>{const p=project();await persistProjects(putProject(projects,p));projectId=p.id;dirty=false;message('Работа сохранена в этом браузере');});
$('newProject').onclick=()=>{if(!allowReplace())return;stopPreview();frames=[blank()];index=0;undo=[];projectId=null;$('projectName').value='Мой рисунок';dirty=false;editor();};
function download(value,name){const url=URL.createObjectURL(new Blob([JSON.stringify(value)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download=name;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),30000);}
$('exportProject').onclick=()=>void run(async()=>{download({app:'AziBox',v:1,project:project()},'AziBox-рисунок.json');message('Файл подготовлен. Сохраните его в «Файлы».');});
async function readFile(input){const file=input.files[0];if(!file)return null;if(file.size>1024*1024)throw new Error('Файл слишком большой');return JSON.parse(await file.text());}
$('importProject').onchange=()=>void run(async()=>{try{const data=await readFile($('importProject'));if(!data)return;const p=validateProject(data.project??data);await persistProjects(putProject(projects,{...p,id:uid(),updatedAt:Date.now()}));message('Работа добавлена в библиотеку');}finally{$('importProject').value='';}});
function acceptGame(value){if(!Object.prototype.hasOwnProperty.call(gameNames,value.game)||value.side!==8)throw new Error('Несовместимая игра. Обновите прошивку бокса.');game=value;let best=Number(localStorage.getItem('azibox.best.matrix8.'+game.game)||0);if(!Number.isFinite(best)||best<0)best=0;if(game.score>best){best=game.score;try{localStorage.setItem('azibox.best.matrix8.'+game.game,String(best));}catch{message('Не хватает места для сохранения рекорда');}}$('score').textContent=`${gameNames[game.game]} · Счёт: ${game.score} · Рекорд: ${best}${game.over?(game.won?' · Победа!':' · Игра окончена'):game.paused?' · Пауза':''}`;}
async function gameCommand(action){const state=await api('game?action='+action,'');acceptGame(state);}
$('startGame').onclick=()=>void run(async()=>{if(game?.active&&!confirm('Начать новую партию вместо текущей?'))return;await gameCommand(`start&name=${$('gameName').value}&ms=${$('speed').value}`);});
$('pauseGame').onclick=()=>void run(()=>gameCommand(game?.paused?'resume':'pause'));
$('stopGame').onclick=()=>void run(()=>gameCommand('stop'));
function gameHelp(){const name=$('gameName').value;$('gameHelp').textContent=help[name];$('action1').textContent=name==='runner'?'Копать слева':name==='tetris'?'Повернуть':'Огонь';$('action2').textContent=name==='runner'?'Копать справа':'Сбросить фигуру';$('action1').hidden=['snake','arkanoid'].includes(name);$('action2').hidden=!['runner','tetris'].includes(name);}
$('gameName').onchange=()=>{gameHelp();if(connected&&game?.active)void run(()=>gameCommand('pause'));};
function input(dir){if(!connected||tab!=='games'||!game?.active||game.paused||game.over||game.game!==$('gameName').value)return;void run(()=>gameCommand('input&dir='+dir));}
let held=null;
function stopHold(){if(held){clearInterval(held);held=null;}}
for(const b of document.querySelectorAll('[data-dir]')){b.onpointerdown=e=>{e.preventDefault();stopHold();input(b.dataset.dir);if(game?.game!=='snake'&&!(game?.game==='tetris'&&(b.dataset.dir==='0'||b.dataset.dir==='4')))held=setInterval(()=>input(b.dataset.dir),130);b.setPointerCapture(e.pointerId);};for(const evt of ['pointerup','pointercancel','lostpointercapture'])b.addEventListener(evt,stopHold);b.onclick=e=>{if(e.detail===0)input(b.dataset.dir);};}
document.addEventListener('keydown',e=>{if(['INPUT','TEXTAREA','SELECT'].includes(e.target.tagName)||e.repeat||tab!=='games')return;const d={ArrowUp:0,ArrowRight:1,ArrowDown:2,ArrowLeft:3,' ':4,x:5,X:5}[e.key];if(d!==undefined){e.preventDefault();input(d);}});
function saveKey(){return 'azibox.game.matrix8.'+$('gameName').value;}
function validateSave(p){if(!p||p.v!==1||!Object.prototype.hasOwnProperty.call(gameNames,p.game)||!/^([0-9a-f]{2}){1,2600}$/.test(p.data))throw new Error('Неверный файл сохранения');return p;}
$('saveGame').onclick=()=>void run(async()=>{const p=validateSave(await api('game/save'));localStorage.setItem('azibox.game.matrix8.'+p.game,JSON.stringify(p));if(game)game.paused=true;message('Партия сохранена в этом браузере');});
$('loadGame').onclick=()=>void run(async()=>{const raw=localStorage.getItem(saveKey());if(!raw)throw new Error('У этой игры пока нет сохранения');const p=validateSave(JSON.parse(raw));acceptGame(await api('game/load',p.data));message('Партия загружена. Нажмите «Пауза / продолжить».');});
$('deleteGameSave').onclick=()=>void run(async()=>{if(confirm('Удалить сохранение выбранной игры?')){localStorage.removeItem(saveKey());message('Сохранение удалено');}});
$('exportGame').onclick=()=>void run(async()=>{const raw=localStorage.getItem(saveKey());if(!raw)throw new Error('Сначала сохраните партию');download(validateSave(JSON.parse(raw)),'AziBox-игра.json');});
$('importGames').onchange=()=>void run(async()=>{try{const p=validateSave(await readFile($('importGames')));localStorage.setItem('azibox.game.matrix8.'+p.game,JSON.stringify(p));message('Сохранение игры импортировано');}finally{$('importGames').value='';}});
$('sendText').onclick=()=>void run(async()=>{await api('text',textBody($('textValue').value));message('Сообщение сохранено в боксе');});
$('sendLight').onclick=()=>void run(async()=>{const c=$('lightColor').value,v=Number($('brightness').value)/100,[r,g,b]=[1,3,5].map(i=>Math.round(parseInt(c.slice(i,i+2),16)*v));await api(`light?r=${r}&g=${g}&b=${b}`,'');message('Цвет применён');});
$('layout').onclick=()=>void run(async()=>{await api(`layout?rotation=${$('rotation').value}&zigzag=${$('zigzag').value}&mirror=${$('mirror').value}`,'');message('Положение матрицы сохранено');});
$('pairBox').onclick=()=>void run(async()=>{
 $('pairBox').disabled=true;
 try{const {nonce}=await api('pair/start','');message('Матрица мигает синим. Коснись сенсора своего бокса. Если мигает чужой бокс — вернись в Wi-Fi и выбери другую сеть.');
 const until=Date.now()+45000;
 while(Date.now()<until){const result=await api('pair/status?nonce='+nonce);if(!result.waiting){await connect();return;}await new Promise(r=>setTimeout(r,600));}
 throw new Error('Время ожидания касания закончилось. Попробуй ещё раз.');
 }finally{$('pairBox').disabled=false;}
});

function pause(){stopHold();if(connected&&game?.active&&!game.paused)void api('game?action=pause','').then(acceptGame).catch(()=>{});}
for(const b of document.querySelectorAll('[data-tab]'))b.onclick=()=>{if(tab==='games')pause();stopPreview();tab=b.dataset.tab;for(const x of ['paint','games','text','light'])$(x).hidden=x!==tab;for(const btn of document.querySelectorAll('[data-tab]'))btn.setAttribute('aria-pressed',String(btn===b));};
document.addEventListener('visibilitychange',()=>{if(document.hidden){pause();stopPreview();}});window.addEventListener('pagehide',pause);
setInterval(()=>{if(!connected||document.hidden||pending||working)return;if(tab==='games'){void api('game?action=ping','').then(acceptGame).catch(e=>message(e.message));}else if(Date.now()-lastHeartbeat>5000){lastHeartbeat=Date.now();void api('state?client=web').catch(e=>message(e.message));}},250);
window.addEventListener('beforeunload',e=>{if(dirty){e.preventDefault();e.returnValue='';}});
(async()=>{try{const raw=localStorage.getItem(LIBRARY_KEY);projects=decodeLibrary(raw);if(raw===null){projects=withStarters(projects);await writeLibrary(storage,projects);}libraryReady=true;renderLibrary();}catch{message('Не удалось открыть библиотеку. Сохранённые данные не изменены; скачивайте работы в файлы.');}editor();gameHelp();online(false);void connect();})();

$('layoutTest').onclick=()=>void run(async()=>{await api('layout/test','');message('Проверка на 30 секунд: красная линия сверху, зелёная слева, стрелка вправо');});
