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
    deadline=time.monotonic()+15
    while True:
        try:state=call('state');break
        except Exception:
            if time.monotonic()>deadline:raise
            time.sleep(1)
    assert state['id']==pair['id'];report['identity']='pass'
    try:call('state',key=False);raise AssertionError('Wrong key accepted')
    except urllib.error.HTTPError as e:assert e.code==401
    report['authentication']='pass'
    for value in [1,0,1,0]:
        call(f'led?on={value}','');assert call('state')['led']==bool(value);time.sleep(.3)
    report['led_commands']='pass'
    if not saved_only:
        call('text','Привет, AziBox!');report['text_write']='pass'
        for slot,color in [(0,'ff0088'),(1,'0088ff')]:
            call(f'frame?slot={slot}',color*256);call(f'save?slot={slot}','')
    else:
        report['pairing_after_reset']='pass'
    call('play?count=2&ms=500','');assert call('state')['playing'];report['frames_after_reset' if saved_only else 'frames_save_play']='pass'
    call('stop','');assert not call('state')['playing'];report['stop']='pass'
    report['heap_after']=call('state')['heap']
finally:
    try:nm('connection','up','uuid',previous);report['host_network_restored']=True
    finally:
        subprocess.run(['nmcli','connection','delete',name],capture_output=True,text=True,timeout=15)
        (root/'releases/hardware-test.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
