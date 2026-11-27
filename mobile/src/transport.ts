import {NativeModules,Platform} from 'react-native';
import {setRequestTransport} from './protocol.mjs';
// Android selects box Wi-Fi or the normal system route when explicit binding is denied.
if(Platform.OS==='android'){
 setRequestTransport(async(url,options={})=>{
  const bridge=NativeModules.AziBoxNetwork;
  if(!bridge)throw new Error('Не удалось запустить подключение. Обновите приложение AziBox.');
  const path=String(url).replace('http://192.168.4.1/v1/','');
  const result=await bridge.request(path,(options.headers as Record<string,string>)['X-AziBox-Key'],options.body===undefined?null:options.body);
  return {ok:result.status>=200&&result.status<300,status:result.status,json:async()=>JSON.parse(result.body)} as Response;
 });
}
