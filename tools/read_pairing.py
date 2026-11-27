#!/usr/bin/env python3
"""Read pairing information without printing the access key to logs."""
import json,time,sys
from pathlib import Path
import serial,qrcode
root=Path(__file__).resolve().parents[1]
output=root/'.local'
output.mkdir(exist_ok=True)
with serial.Serial(sys.argv[1],115200,timeout=1) as device:
    end=time.monotonic()+30
    while time.monotonic()<end:
        device.write(b'?')
        line=device.readline().decode('utf-8',errors='replace').strip()
        if not line.startswith('PAIRING: '):continue
        data=json.loads(line[9:])
        assert data['v']==1 and data['host']=='192.168.4.1'
        assert data['ssid']=='AziBox-'+data['id']
        assert len(data['key'])==24 and data['key']==data['password']
        target=output/'pairing.json'
        target.write_text(json.dumps(data,indent=2)+'\n');target.chmod(0o600)
        qrcode.make(json.dumps(data,separators=(',',':'))).save(output/'pairing.png')
        (output/'pairing.png').chmod(0o600)
        print(json.dumps({'id':data['id'],'ssid':data['ssid'],'serial_pairing':'pass','qr':str(output/'pairing.png')},ensure_ascii=False))
        break
    else:raise SystemExit('Нет ответа PAIRING от прошивки за 30 секунд')
