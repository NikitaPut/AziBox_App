export const SIDE = 8;
export const MAX_FRAMES = 8;
export function parsePairing(raw) {
 const wifi=typeof raw==='string'?raw.trim().match(/^WIFI:T:WPA;S:AziBox-([a-f0-9]{1,8});P:([a-f0-9]{24});;$/):null;
 if(wifi)return parsePairing(`azibox://${wifi[1]}/${wifi[2]}`);
 const compact=typeof raw==='string'?raw.trim().match(/^azibox:\/\/([a-f0-9]{1,8})\/([a-f0-9]{24})$/):null;
 if(compact)return parsePairing(JSON.stringify({v:1,id:compact[1],ssid:`AziBox-${compact[1]}`,host:'192.168.4.1',key:compact[2],password:compact[2]}));
 let p;
 try { p=JSON.parse(raw.replace(/^\uFEFF/,'').trim()); } catch { throw new Error('Это не QR-код AziBox'); }
 if(!p || ![1,2].includes(p.v) || !/^[a-f0-9]{1,8}$/.test(p.id) || p.ssid!==`AziBox-${p.id}` ||
 p.host!=='192.168.4.1' || !/^[a-f0-9]{24}$/.test(p.key) || (p.v===1?p.password!==p.key:p.password!=='azibox888')) {
 throw new Error('Неверные данные подключения AziBox');
 }
 return {v:p.v,id:p.id,ssid:p.ssid,host:p.host,key:p.key,password:p.password};
}
// Android exposes displayValue as data and rawValue as raw. Prefer the original.
export function parseScannedPairing(result) {
 let failure;
 for(const candidate of [result?.raw,result?.data]) {
  if(typeof candidate!=='string'||!candidate.trim())continue;
  try {return parsePairing(candidate);} catch(error){failure=error;}
 }
 throw failure || new Error('Не удалось прочитать данные QR AziBox');
}
export function encodeFrame(pixels) {
 if(!Array.isArray(pixels)||pixels.length!==SIDE*SIDE||pixels.some(c=>!/^#[0-9a-fA-F]{6}$/.test(c)))throw new Error('Некорректный кадр');
 return pixels.map(c=>c.slice(1).toLowerCase()).join('');
}
export function textBody(value) {
 let bytes=0;
 for(const char of value){const cp=char.codePointAt(0);bytes+=cp<=0x7f?1:cp<=0x7ff?2:cp<=0xffff?3:4;}
 if(bytes>160) throw new Error('Текст слишком длинный. Сократи сообщение и попробуй снова.');
 return value;
}
let requestTransport=(...args)=>fetch(...args);
export function setRequestTransport(transport){requestTransport=transport;}
export async function request(pair, path, body, fetcher=requestTransport) {
 const abort=new AbortController();const timer=setTimeout(()=>abort.abort(),12000);
 try {
 const response=await fetcher(`http://${pair.host}/v1/${path==='state'?'state?client=app':path}`,{
 method:body===undefined?'GET':'POST', headers:{'X-AziBox-Key':pair.key,'Content-Type':'text/plain; charset=utf-8'},
 body,signal:abort.signal});
 if(!response.ok)throw new Error(response.status===401?'Подключение устарело. Подключите бокс заново и коснитесь его сенсора.':'Бокс не смог выполнить команду. Попробуйте ещё раз.');
 const result=await response.json();
 if((path==='state'||path.startsWith('state?')) && (result.api!==1 || result.id!==pair.id || typeof result.led!=='boolean'))throw new Error('Подключён другой бокс или несовместимая прошивка');
 return result;
 }catch(e){if(e.name==='AbortError')throw new Error('Бокс не отвечает. Подойдите ближе и повторите подключение.');if(e instanceof TypeError)throw new Error('Нет связи с боксом по Wi-Fi. Повторите подключение; подтвердите сеть без интернета.');throw e;}
 finally{clearTimeout(timer);}
}

// A Wi-Fi join callback can arrive before DHCP and local routing are ready.
export async function waitForBox(pair, attempts=3, fetcher=requestTransport, pause=ms=>new Promise(resolve=>setTimeout(resolve,ms))) {
 let failure;
 for(let attempt=0;attempt<attempts;attempt++) {
  try { return await request(pair,'state?client=app&claim=1',undefined,fetcher); }
  catch(error) {
   failure=error;
   if(error.code==='box_vpn_active'||error.message.includes('устарело')||error.message.includes('другой'))throw error;
   if(attempt+1<attempts)await pause(700);
  }
 }
 throw failure;
}
