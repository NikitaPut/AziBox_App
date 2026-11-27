#!/usr/bin/env python3
"""Temporary host Wi-Fi test. Always restore the previous connection."""
import json,subprocess,time,urllib.request,urllib.error,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pair=json.loads((root/'.local/pairing.json').read_text())
iface='wlp0s20f3';name='azibox-smoke-252a2e'
def nm(*args):
    r=subprocess.run(['nmcli','--wait','20',*args],capture_output=True,text=True,timeout=30)
    if r.returncode:raise RuntimeError('NetworkManager operation failed: '+r.stderr.strip())
    return r.stdout.strip()
previous=nm('-g','GENERAL.CON-UUID','device','show',iface)
saved_only="--saved" in sys.argv
report=json.loads((root/'releases/hardware-test.json').read_text()) if saved_only else {}
http=urllib.request.build_opener(urllib.request.ProxyHandler({}))
def call(path,body=None,key=True):
    req=urllib.request.Request('http://192.168.4.1/v1/'+path,data=None if body is None else body.encode(),headers={'X-AziBox-Key':pair['key'] if key else 'wrong','Content-Type':'text/plain; charset=utf-8'})
    with http.open(req,timeout=5) as response:return json.load(response)
try:
    nm('connection','add','type','wifi','ifname',iface,'con-name',name,'ssid',pair['ssid'],'connection.autoconnect','no','wifi-sec.key-mgmt','wpa-psk','wifi-sec.psk',pair['password'])
    nm('connection','up',name)
    state=call('state');assert state['id']==pair['id'] and 'snake' in state['games'] and state.get('frameSide')==25;report['identity_and_game_capability']='pass'
    start=call('game?action=start&ms=800','');assert start['active'] and len(start['cells'])==3
    call('game?action=input&dir=0','');time.sleep(.85);state=call('game?action=ping','');assert state['cells'][0]==287
    report['start_direction_and_tick']='pass'
    paused=call('game?action=pause','');time.sleep(.9);state=call('game?action=ping','');assert state['paused'] and state['cells']==paused['cells'];report['pause']='pass'
    call('game?action=resume','');time.sleep(2.8);state=call('game');assert state['paused'];report['lost_connection_autopause']='pass'
    for _ in range(5):
        call('game?action=start&ms=500','');call('game?action=stop','')
    assert not call('game')['active'];report['restart_stop']='pass'
    call('led?on=1','');assert call('state')['led'];call('led?on=0','');report['led_regression']='pass';report['heap_after']=call('state')['heap']
finally:
    try:nm('connection','up','uuid',previous);report['host_network_restored']=True
    finally:
        subprocess.run(['nmcli','connection','delete',name],capture_output=True,text=True,timeout=15)
        (root/'releases/hardware-0.2.1.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
