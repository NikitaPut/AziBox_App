#!/usr/bin/env python3
"""Read this project's firmware pairing payload and create a local QR image."""
import argparse,json,time
from pathlib import Path
import serial
import qrcode
parser=argparse.ArgumentParser(description='Создать QR AziBox из данных Wemos по USB')
parser.add_argument('port',help='Например /dev/ttyUSB0')
parser.add_argument('--out',default='pairing.local.png')
args=parser.parse_args()
with serial.Serial(args.port,115200,timeout=1) as port:
    deadline=time.monotonic()+20
    while time.monotonic()<deadline:
        port.write(b'?')
        line=port.readline().decode('utf-8',errors='replace').strip()
        if not line.startswith('PAIRING: '):continue
        payload=json.loads(line.removeprefix('PAIRING: '))
        if payload.get('v')!=1 or payload.get('host')!='192.168.4.1':raise SystemExit('Несовместимые данные')
        output=Path(args.out)
        qrcode.make(json.dumps(payload,separators=(',',':'))).save(output)
        output.chmod(0o600)
        print(f'QR для {payload["ssid"]} сохранён: {output.resolve()}')
        break
    else:raise SystemExit('Нет ответа. Нужна новая прошивка AziBox, порт 115200. Проверьте порт и закройте другие USB-мониторы.')
