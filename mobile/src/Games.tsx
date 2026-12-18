import React,{useEffect,useRef,useState} from 'react';
import {Alert,AppState,Pressable,Text,View,StyleSheet} from 'react-native';
import AsyncStorage from '@react-native-async-storage/async-storage';
import {Pairing,request} from './protocol.mjs';
const catalog=[['snake','Змейка','Собирай яблоки. Через край можно перейти на другую сторону. Избегай своего хвоста.'],['tetris','Тетрис','Фигуры падают медленно. Собирай полные строки. ↑ или ↻ поворачивает фигуру, ⤓ сбрасывает её вниз.'],['arkanoid','Арканоид','Двигай платформу влево и вправо. Отбивай мяч и разбей все кирпичи.'],['air','Воздушные битвы','Управляй самолётом стрелками и стреляй. У тебя три жизни.'],['tanks','Battle City','Защити голубую базу внизу. Стреляй в танк противника, кирпичи разрушаются.'],['runner','Lode Runner','Собери всё золото. Поднимайся по лестницам, избегай охранника. Кнопки копают слева и справа.']] as const;

type State={game:string;active:boolean;paused:boolean;over:boolean;won:boolean;score:number;level:number;lives:number;pixels?:string};
type Save={v:number;game:string;data:string};
export function Games({pair,connected}:{pair:Pairing|null;connected:boolean}){
 const [selected,setSelected]=useState('snake'),[game,setGame]=useState<State|null>(null),[message,setMessage]=useState('Выбери игру и подключи бокс'),[best,setBest]=useState<Record<string,number>>({}),[saves,setSaves]=useState<Record<string,Save>>({}),[speed,setSpeed]=useState(500),[busy,setBusy]=useState(false);
 const held=useRef<ReturnType<typeof setInterval>|null>(null);
 function stopHold(){if(held.current){clearInterval(held.current);held.current=null;}}
 const session=useRef({pair,connected,version:0});
 if(session.current.pair?.id!==pair?.id||session.current.pair?.key!==pair?.key||session.current.connected!==connected)session.current={pair,connected,version:session.current.version+1};
 function clearControls(){stopHold();queued.current=[];pendingOperation.current=null;}
 useEffect(()=>{clearControls();return clearControls;},[pair?.id,pair?.key,connected]);
 const pendingOperation=useRef<null|(()=>Promise<void>)>(null);
 const records=useRef<Record<string,number>>({}),queued=useRef<{action:string;repeat:boolean}[]>([]),locked=useRef(false),alive=useRef(true),foreground=useRef(true),saveReady=useRef(false),selection=useRef('snake');
 useEffect(()=>{alive.current=true;saveReady.current=false;Promise.all([AsyncStorage.getItem('azibox.games.records.matrix8.v1'),AsyncStorage.getItem('azibox.games.saves.matrix8.v1')]).then(async ([a,b])=>{const r=a?JSON.parse(a):{},s=b?JSON.parse(b):{};for(const [key,v] of Object.entries(r))if(typeof v!=='number'||v<0||!catalog.some(g=>g[0]===key))delete r[key];for(const [key,v] of Object.entries(s)){const p=v as Save;if(p?.v!==1||p.game!==key||!catalog.some(g=>g[0]===key)||!/^([0-9a-f]{2}){1,2600}$/.test(p.data))delete s[key];}records.current=r;saveReady.current=true;if(alive.current){setBest(r);setSaves(s);}}).catch(()=>setMessage('Не удалось прочитать сохранения. Перезапусти приложение.'));
 const sub=AppState.addEventListener('change',v=>{foreground.current=v==='active';if(v!=='active')clearControls();if(v!=='active'&&pair&&connected)void request(pair,'game?action=pause','').catch(()=>{});});return()=>{alive.current=false;sub.remove();};},[pair,connected]);
 function accept(state:any){if(state.side!==8||!catalog.some(g=>g[0]===state.game))throw new Error('Обновите программное обеспечение бокса');if(alive.current)setGame(state);return state as State;}
 function finishRequest(){
  locked.current=false;if(alive.current)setBusy(false);
  if(!alive.current||!foreground.current||!session.current.connected){queued.current=[];pendingOperation.current=null;return;}
  const op=pendingOperation.current;pendingOperation.current=null;
  if(op){void op();return;}const next=queued.current.shift();if(next)void command(next.action,false,next.repeat);
 }
 async function command(action:string,silent=false,repeat=false){
  const active=session.current;if(!active.pair||!active.connected||!foreground.current||!alive.current)return;
  if(locked.current){if(!silent){if(action==='pause'||action==='stop')queued.current=[];const tail=queued.current[queued.current.length-1];if(repeat&&tail?.repeat&&tail.action===action)return;queued.current.push({action,repeat});}return;}
  locked.current=true;if(!silent)setBusy(true);
  try{const response=await request(active.pair,`game?action=${action}`,'');if(active.version!==session.current.version)return;const state=accept(response);if(alive.current&&(!silent||state.active))setMessage(state.over?(state.won?'Победа!':'Игра окончена. Попробуй снова.'):state.paused?'Пауза':state.active?'Игра идёт':'Можно начать новую игру');
   if(saveReady.current&&state.score>(records.current[state.game]??0)){const next={...records.current,[state.game]:state.score};await AsyncStorage.setItem('azibox.games.records.matrix8.v1',JSON.stringify(next));records.current=next;if(alive.current)setBest(next);}
  }catch(e){if(alive.current&&active.version===session.current.version)setMessage(e instanceof Error?e.message:'Ошибка связи');}finally{finishRequest();}
 }
 useEffect(()=>{if(!pair||!connected)return;void command('ping',true);const timer=setInterval(()=>void command('ping',true),200);return()=>{clearInterval(timer);void request(pair,'game?action=pause','').catch(()=>{});};},[pair,connected]);
 async function save(){if(!pair||!saveReady.current)return;if(locked.current){pendingOperation.current=save;setMessage('Сохраняю партию…');return;}locked.current=true;setBusy(true);try{const p=await request(pair,'game/save');if(p.v!==1||!catalog.some(g=>g[0]===p.game)||!/^([0-9a-f]{2}){1,2600}$/.test(p.data))throw new Error('Сохранение не подошло');const next={...saves,[p.game]:p};await AsyncStorage.setItem('azibox.games.saves.matrix8.v1',JSON.stringify(next));setSaves(next);setGame(v=>v?{...v,paused:true}:v);setMessage('Партия сохранена в телефоне');}catch(e){setMessage((e as Error).message);}finally{finishRequest();}}
 async function restore(){if(!pair||!saves[selected])return;if(locked.current){pendingOperation.current=restore;setMessage('Загружаю партию…');return;}locked.current=true;setBusy(true);try{accept(await request(pair,'game/load',saves[selected].data));setMessage('Партия загружена. Нажми «Продолжить».');}catch(e){setMessage((e as Error).message);}finally{finishRequest();}}
 async function removeSave(){try{const next={...saves};delete next[selected];await AsyncStorage.setItem('azibox.games.saves.matrix8.v1',JSON.stringify(next));setSaves(next);setMessage('Сохранение удалено');}catch{setMessage('Не удалось удалить сохранение');}}
 const running=!!game?.active,canMove=connected&&running&&!game?.paused&&!game.over;
 const button=(title:string,action:()=>void,disabled=false)=><Pressable accessibilityRole="button" accessibilityState={{disabled}} disabled={disabled} onPress={action} style={[s.button,disabled&&{opacity:.4}]}><Text style={s.buttonText}>{title}</Text></Pressable>;
 const control=(title:string,d:number,disabled:boolean)=><Pressable accessibilityRole="button" accessibilityLabel={title} accessibilityState={{disabled}} disabled={disabled} onPressIn={()=>{stopHold();void command('input&dir='+d);if(selected!=='snake'&&!(selected==='tetris'&&(d===0||d===4)))held.current=setInterval(()=>void command('input&dir='+d,false,true),160);}} onPressOut={stopHold} style={[s.button,disabled&&{opacity:.4}]}><Text style={s.buttonText}>{title}</Text></Pressable>;
 const current=catalog.find(g=>g[0]===selected)!;
 return <View style={s.card}><Text style={s.title}>Игры</Text>{(!running||game?.paused||game?.over)&&<View style={s.row}>{catalog.map(g=><React.Fragment key={g[0]}>{button(g[1]+(selected===g[0]?' ✓':''),()=>{if(running)void command('pause');selection.current=g[0];setSelected(g[0]);},busy)}</React.Fragment>)}</View>}
 <Text style={s.title}>{current[1]}</Text>{(!running||game?.paused)&&<Text style={s.body}>{current[2]}</Text>}<Text accessibilityLiveRegion="polite" style={s.body}>{message}</Text><Text style={s.body}>Счёт: {game?.game===selected?game.score:0} · Рекорд: {best[selected]??0}{game?.active&&selected!=='snake'&&selected!=='tetris'?` · Жизни: ${game.lives}`:''}</Text>
 <View style={s.row}>{button(running?'Начать заново':'Начать',()=>{const start=()=>void command(`start&name=${selected}&ms=${speed}`);if(running)Alert.alert('Начать заново?','Текущая партия будет заменена.',[{text:'Отмена',style:'cancel'},{text:'Начать',onPress:start}]);else start();},!connected||busy)}{button(game?.paused?'Продолжить':'Пауза',()=>void command(game?.paused?'resume':'pause'),!connected||busy||!running||game.over||game.game!==selected)}</View>
 <Text style={s.note}>Смотри на матрицу бокса, управляй кнопками ниже.</Text>
 <View style={s.controls}><View style={s.row}>{control('↑',0,!canMove||selected==='arkanoid'||game?.game!==selected)}</View><View style={s.row}>{control('←',3,!canMove||game?.game!==selected)}{control('↓',2,!canMove||selected==='arkanoid'||game?.game!==selected)}{control('→',1,!canMove||game?.game!==selected)}</View><View style={s.row}>{control(selected==='runner'?'Копать слева':selected==='tetris'?'↻':'Огонь',4,!canMove||selected==='snake'||selected==='arkanoid'||game?.game!==selected)}{(selected==='tetris'||selected==='runner')&&button(selected==='runner'?'Копать справа':'⤓',()=>void command('input&dir=5'),!canMove||game?.game!==selected)}</View></View>
 <Text style={s.note}>При потере связи игра автоматически ставится на паузу.</Text>
 {(!running||game?.paused)&&<View style={s.row}>{[500,350,200].map((ms,i)=><React.Fragment key={ms}>{button(['Спокойно','Обычно','Быстро'][i]+(speed===ms?' ✓':''),()=>setSpeed(ms),busy)}</React.Fragment>)}</View>}
 {button('Сохранить партию в телефоне',()=>void save(),!connected||busy||!running||!saveReady.current)}{button('Загрузить сохранённую партию',()=>void restore(),!connected||busy||!saves[selected])}{saves[selected]&&button('Удалить сохранение',()=>Alert.alert('Удалить сохранение?',current[1],[{text:'Отмена',style:'cancel'},{text:'Удалить',style:'destructive',onPress:()=>void removeSave()}]),busy)}
 {button('Завершить игру',()=>void command('stop'),!connected||busy||!running)}</View>;
}
const s=StyleSheet.create({card:{padding:16,borderRadius:22,backgroundColor:'#17243b',gap:8},title:{fontSize:23,fontWeight:'700',color:'#fff'},body:{fontSize:16,color:'#d6e0f2',lineHeight:24},note:{fontSize:14,color:'#afbed7',lineHeight:20},row:{flexDirection:'row',gap:8,justifyContent:'center',flexWrap:'wrap'},controls:{gap:8},button:{backgroundColor:'#3153a4',padding:14,borderRadius:13,minWidth:64,minHeight:52,justifyContent:'center'},buttonText:{fontSize:16,color:'#fff',textAlign:'center',fontWeight:'600'}});
