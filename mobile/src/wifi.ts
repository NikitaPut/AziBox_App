import {PermissionsAndroid, Platform} from 'react-native';
import WifiManager from 'react-native-wifi-reborn';
import {wifiErrorMessage} from './wifi-errors.mjs';
import {waitForBox} from './protocol.mjs';
import type {Pairing} from './protocol.mjs';
let joinedId:string|null=null;
export async function joinBox(pair:Pairing) {
 if(Platform.OS==='android') {
  const permissions=[PermissionsAndroid.PERMISSIONS.ACCESS_COARSE_LOCATION,PermissionsAndroid.PERMISSIONS.ACCESS_FINE_LOCATION];
  if(Number(Platform.Version)>=33) permissions.push(PermissionsAndroid.PERMISSIONS.NEARBY_WIFI_DEVICES);
  const granted=await PermissionsAndroid.requestMultiple(permissions);
  if(permissions.some(p=>granted[p]!==PermissionsAndroid.RESULTS.GRANTED))throw new Error('Разрешите доступ к Wi-Fi в настройках приложения. На Android также может требоваться включённая геолокация.');
 }
 try {
  {
   await WifiManager.connectToProtectedWifiSSID({ssid:pair.ssid,password:pair.password,isWEP:false,isHidden:false,timeout:60});
   joinedId=pair.id;
  }
 } catch(error) { throw new Error(wifiErrorMessage(error)); }
}
export async function releaseBox() {
 joinedId=null;
 if(Platform.OS==='android'){await WifiManager.forceWifiUsageWithOptions(false,{noInternet:true});await WifiManager.disconnect();}
}

export async function connectBox(pair:Pairing,onJoined:()=>void) {
 if(Platform.OS==='android'||joinedId===pair.id){
  try {return await waitForBox(pair,1);}
  catch(error){if(error instanceof Error && /устарело|другой/.test(error.message))throw error;joinedId=null;}
 }
 await joinBox(pair);onJoined();return await waitForBox(pair);
}

// Scan once on request: continuous Wi-Fi scans are throttled by Android.
export async function nearbyBoxes():Promise<string[]> {
 const permissions=[PermissionsAndroid.PERMISSIONS.ACCESS_COARSE_LOCATION,PermissionsAndroid.PERMISSIONS.ACCESS_FINE_LOCATION];
 if(Number(Platform.Version)>=33)permissions.push(PermissionsAndroid.PERMISSIONS.NEARBY_WIFI_DEVICES);
 const result=await PermissionsAndroid.requestMultiple(permissions);
 if(permissions.some(p=>result[p]!==PermissionsAndroid.RESULTS.GRANTED))throw new Error('Разрешите поиск устройств Wi-Fi и включите геолокацию.');
 const list=await WifiManager.reScanAndLoadWifiList();
 return [...new Set(list.map(n=>n.SSID).filter(s=>/^AziBox-[a-f0-9]{1,8}$/.test(s)))];
}
