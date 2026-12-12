export interface Pairing {v:1|2;id:string;ssid:string;host:string;key:string;password:string}
export const SIDE:number;
export const MAX_FRAMES:number;
export function parsePairing(raw:string):Pairing;
export function encodeFrame(pixels:string[]):string;
export function textBody(value:string):string;
export function request(pair:Pairing,path:string,body?:string,fetcher?:typeof fetch):Promise<any>;

export function waitForBox(pair:Pairing,attempts?:number,fetcher?:typeof fetch,pause?:(ms:number)=>Promise<void>):Promise<any>;

export function parseScannedPairing(result:{raw?:string;data?:string}):Pairing;

export function setRequestTransport(transport:typeof fetch):void;
