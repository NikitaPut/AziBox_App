import test from 'node:test';
import assert from 'node:assert/strict';
import {parsePairing,encodeFrame,textBody,request,waitForBox} from '../mobile/src/protocol.mjs';
const pair={v:1,id:'abc123',ssid:'AziBox-abc123',host:'192.168.4.1',key:'1234567890abcdef12345678',password:'1234567890abcdef12345678'};
test('QR accepts only versioned local box identity',()=>{
 assert.deepEqual(parsePairing(JSON.stringify(pair)),pair);
 for(const change of [{host:'evil.example'},{ssid:'Other'},{v:2},{password:'different'},{id:'../../x'}])assert.throws(()=>parsePairing(JSON.stringify({...pair,...change})));
 assert.throws(()=>parsePairing('null'));assert.throws(()=>parsePairing('bad'));
});
test('frame serialization matches firmware RGB and fixed size',()=>{
 const pixels=Array(64).fill('#000000');pixels[0]='#FF0088';const body=encodeFrame(pixels);
 assert.equal(body.length,384);assert.equal(body.slice(0,6),'ff0088');assert.throws(()=>encodeFrame(['#000000']));pixels[9]='invalid';assert.throws(()=>encodeFrame(pixels));
});
test('UTF8 limit applies to Cyrillic, not only character count',()=>{assert.equal(textBody('я'.repeat(80)).length,80);assert.throws(()=>textBody('я'.repeat(81)));});
test('API identifies the actual box and supplies key',async()=>{
 let observed;
 const state=await request(pair,'state',undefined,async(url,options)=>{observed={url,options};return {ok:true,json:async()=>({api:1,id:pair.id,led:false})};});
 assert.equal(state.id,pair.id);assert.equal(observed.options.headers['X-AziBox-Key'],pair.key);assert.equal(observed.options.method,'GET');
 await assert.rejects(request(pair,'state',undefined,async()=>({ok:true,json:async()=>({api:1,id:'other',led:false})})),/другой/);
 await assert.rejects(request(pair,'led?on=1','',async()=>({ok:false,status:401})),/устарело/);
});

test('joining waits for DHCP but does not retry wrong-device responses',async()=>{
 let calls=0;
 const state=await waitForBox(pair,3,async()=>{calls++;if(calls<3)throw new Error('Network not ready');return {ok:true,json:async()=>({api:1,id:pair.id,led:false})};},async()=>{});
 assert.equal(state.id,pair.id);assert.equal(calls,3);
 calls=0;
 await assert.rejects(waitForBox(pair,3,async()=>{calls++;return {ok:true,json:async()=>({api:1,id:'wrong',led:false})};},async()=>{}),/другой/);
 assert.equal(calls,1);
});

test('Wi-Fi failures produce actionable Russian messages without raw native details',async()=>{
 const {wifiErrorMessage}=await import('../mobile/src/wifi-errors.mjs');
 assert.match(wifiErrorMessage({code:'couldNotEnableWifi'}),/Включите Wi-Fi/);
 assert.match(wifiErrorMessage({code:'locationServicesOff'}),/геолокацию/);
 assert.match(wifiErrorMessage({code:'userDenied'}),/отменено/);
 assert.doesNotMatch(wifiErrorMessage({message:'secret native internals'}),/internals/);
});

test('Android scanner prefers raw payload over human-readable display text',async()=>{
 const {parseScannedPairing}=await import('../mobile/src/protocol.mjs');
 assert.deepEqual(parseScannedPairing({raw:JSON.stringify(pair),data:'AziBox connection'}),pair);
 assert.deepEqual(parseScannedPairing({data:JSON.stringify(pair)}),pair);
 assert.deepEqual(parseScannedPairing({raw:'',data:'\uFEFF '+JSON.stringify(pair)+'\n'}),pair);
 assert.throws(()=>parseScannedPairing({raw:'not a box',data:'not JSON'}));
 assert.deepEqual(parseScannedPairing({raw:JSON.stringify(pair),data:'another QR'}),pair);
});

test('bucket fill respects walls, diagonal separation and row edges without changing original',async()=>{
 const {floodFill}=await import('../mobile/src/paint.mjs');
 const f=Array(256).fill('#000000');for(let y=0;y<16;y++)f[y*16+8]='#ffffff';
 const out=floodFill(f,0,'#ff0000');assert.equal(out[7],'#ff0000');assert.equal(out[8],'#ffffff');assert.equal(out[9],'#000000');assert.equal(f[0],'#000000');
 const edge=Array(256).fill('#ffffff');edge[15]=edge[16]='#000000';assert.equal(floodFill(edge,15,'#ff0000')[16],'#000000');
 assert.deepEqual(floodFill(f,0,'#000000'),f);
});
test('color wheel converts RGB primaries, grayscale and mixed colors with byte precision',async()=>{
 const {hexHsv,hsvHex}=await import('../mobile/src/paint.mjs');
 for(const hex of ['#ff0000','#00ff00','#0000ff','#ffffff','#000000','#876543','#ff5577'])assert.equal(hsvHex(...hexHsv(hex)),hex);
});

test('API and connection readiness use installed transport for every command',async()=>{
 const {setRequestTransport}=await import('../mobile/src/protocol.mjs');const calls=[];
 setRequestTransport(async(url,options)=>{calls.push({url,options});return {ok:true,json:async()=>url.includes('/state')?{api:1,id:pair.id,led:false}:{ok:true}};});
 try {
  assert.equal((await waitForBox(pair)).id,pair.id);
  await request(pair,'text','Привет');await request(pair,'led?on=1','');
  assert.deepEqual(calls.map(c=>c.options.method),['GET','POST','POST']);
  assert.equal(calls[1].options.body,'Привет');assert.equal(calls[2].options.body,'');
  assert.ok(calls.every(c=>c.options.headers['X-AziBox-Key']===pair.key));
 } finally {setRequestTransport((...args)=>fetch(...args));}
});


test('VPN guidance is preserved and stops redundant connection retries',async()=>{
 const failure=Object.assign(new Error('Отключите VPN и попробуйте заново'),{code:'box_vpn_active'});let calls=0;
 await assert.rejects(waitForBox(pair,3,async()=>{calls++;throw failure;},async()=>{}),error=>error===failure);
 assert.equal(calls,1);
});

test('8 pixel fill does not wrap between rows',async()=>{const {floodFill}=await import('../mobile/src/paint.mjs');const f=Array(64).fill('#ffffff');f[7]=f[8]='#000000';assert.equal(floodFill(f,7,'#ff0000')[8],'#000000');});

test('compact TFT QR resolves only local AziBox identities',()=>{assert.deepEqual(parsePairing(`azibox://${pair.id}/${pair.key}`),pair);for(const bad of ['azibox://evil.example/key','azibox://abc123/short','https://abc123/'+pair.key])assert.throws(()=>parsePairing(bad));});

test('standard Wi-Fi QR joins the same box as application QR',()=>{assert.deepEqual(parsePairing(`WIFI:T:WPA;S:${pair.ssid};P:${pair.key};;`),pair);assert.throws(()=>parsePairing(`WIFI:T:nopass;S:${pair.ssid};;`));});
test('explicit connection claims application control but heartbeat does not',async()=>{const calls=[];const fetcher=async(url)=>{calls.push(url);return {ok:true,json:async()=>({api:1,id:pair.id,led:false})};};await waitForBox(pair,1,fetcher);await request(pair,'state',undefined,fetcher);assert.match(calls[0],/client=app&claim=1$/);assert.match(calls[1],/client=app$/);});

 test('matrix pairing uses public Wi-Fi credential and a separate confirmed key',()=>{const p={...pair,v:2,password:'azibox888'};assert.deepEqual(parsePairing(JSON.stringify(p)),p);assert.throws(()=>parsePairing(JSON.stringify({...p,password:'wrong'})));});
