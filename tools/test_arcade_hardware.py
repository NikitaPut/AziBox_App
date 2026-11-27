#!/usr/bin/env python3
"""Exercise game endpoints, never modify stored drawings; restore host Wi-Fi."""
import json,subprocess,time,urllib.request,urllib.error,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pair=json.loads((root/'.local/pairing.json').read_text())
iface='wlp0s20f3';name='azibox-arcade-test';report={'version':'0.3.0','games':{}}
def nm(*args):
 r=subprocess.run(['nmcli','--wait','20',*args],capture_output=True,text=True,timeout=30)
 if r.returncode:raise RuntimeError(r.stderr.strip())
 return r.stdout.strip()
previous=nm('-g','GENERAL.CON-UUID','device','show',iface)
http=urllib.request.build_opener(urllib.request.ProxyHandler({}))
def call(path,body=None,key=True):
 req=urllib.request.Request('http://192.168.4.1/v1/'+path,data=None if body is None else body.encode(),headers={'X-AziBox-Key':pair['key'] if key else 'invalid','Content-Type':'text/plain'})
 with http.open(req,timeout=7) as r:return json.load(r)
def snapshot():
 return [hashlib.sha256(json.dumps(call('frame?slot='+str(i)),sort_keys=True).encode()).hexdigest() for i in range(8)]
try:
 if name not in nm('-g','NAME','connection','show').splitlines():nm('connection','add','connection.permissions','user:nikita','type','wifi','ifname',iface,'con-name',name,'ssid',pair['ssid'],'connection.autoconnect','no','wifi-sec.key-mgmt','wpa-psk','wifi-sec.psk',pair['password'])
 nm('connection','up',name)
 state=call('state');assert state['firmware']=='0.3.0';report['heap_before']=state['heap'];before=snapshot()
 try:call('state',key=False);raise AssertionError('Authentication bypass')
 except urllib.error.HTTPError as e:assert e.code==401
 for game in state['games']:
  s=call('game?action=start&name='+game+'&ms=500','');assert s['game']==game and s['active'] and len(s['pixels'])==625
  for d in [0,1,4,3,5,2]:
   call('game?action=input&dir='+str(d),'');time.sleep(.08)
  paused=call('game?action=pause','');saved=call('game/save');assert saved['game']==game and saved['data']
  call('game?action=stop','');loaded=call('game/load',saved['data']);assert loaded['pixels']==paused['pixels'] and loaded['paused'] and loaded['score']==paused['score']
  if not loaded['over']:
   call('game?action=resume','');time.sleep(2.8);assert call('game')['paused']
  try:call('game/load','ff');raise AssertionError('Malformed save accepted')
  except urllib.error.HTTPError as e:assert e.code==400
  call('game?action=stop','');report['games'][game]='start/input/pause/save/restore/autopause: pass'
 assert before==snapshot();report['drawings_unchanged']=True;report['heap_after']=call('state')['heap'];call('qr','')
finally:
 try:nm('connection','up','uuid',previous);report['host_network_restored']=True
 finally:
  subprocess.run(['nmcli','connection','delete',name],capture_output=True,timeout=20)
  (root/'releases/hardware-0.3.0.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(report,ensure_ascii=False,indent=2))
