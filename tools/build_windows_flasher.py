#!/usr/bin/env python3
"""Build a self-contained Windows x64 ZIP from pinned upstream components."""
import argparse
import hashlib
import html
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'windows-flasher'

def sha(path):
    with open(path, 'rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def inline(value):
    value = html.escape(value)
    value = re.sub(r'`([^`]+)`', r'<code>\1</code>', value)
    value = re.sub(r'\*\*([^*]+)\*\*', r'<strong>\1</strong>', value)
    return re.sub(r'\[([^\]]+)\]\(([^)]+)\)', r'<a href="\2">\1</a>', value)

def manual_html(text):
    """Render the deliberately small Markdown subset used by this manual."""
    lines = text.splitlines()
    out, paragraph, list_type = [], [], None
    def flush():
        if paragraph:
            out.append('<p>' + inline(' '.join(paragraph)) + '</p>')
            paragraph.clear()
    def close_list():
        nonlocal list_type
        if list_type:
            out.append('</' + list_type + '>')
            list_type = None
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        i += 1
        if not line:
            flush(); close_list(); continue
        if line.startswith('|'):
            flush(); close_list(); rows = [line]
            while i < len(lines) and lines[i].strip().startswith('|'):
                rows.append(lines[i].strip()); i += 1
            out.append('<table>')
            for n, row in enumerate(rows):
                if n == 1 and set(row) <= set('|-: '):
                    continue
                tag = 'th' if n == 0 else 'td'
                out.append('<tr>' + ''.join('<'+tag+'>'+inline(c.strip())+'</'+tag+'>' for c in row.strip('|').split('|')) + '</tr>')
            out.append('</table>'); continue
        image = re.fullmatch(r'!\[([^\]]*)\]\(([^)]+)\)', line)
        if image:
            flush(); close_list()
            src = image[2].replace('images/', 'guide-images/')
            out.append('<figure><img src="'+html.escape(src, quote=True)+'" alt="'+html.escape(image[1], quote=True)+'"></figure>')
            continue
        heading = re.match(r'^(#{1,3}) (.*)', line)
        if heading:
            flush(); close_list(); n = len(heading[1]); out.append(f'<h{n}>'+inline(heading[2])+f'</h{n}>'); continue
        item = re.match(r'^(?:- |([0-9]+)\. )(.*)', line)
        if item:
            flush(); kind = 'ol' if item[1] else 'ul'
            if kind != list_type:
                close_list(); out.append('<'+kind+'>'); list_type = kind
            out.append('<li>'+inline(item[2])+'</li>'); continue
        close_list(); paragraph.append(line)
    flush(); close_list()
    css = 'body{font:16px/1.65 "Segoe UI",Arial,sans-serif;color:#222;max-width:940px;margin:35px auto;padding:0 28px}h1{font-size:32px;line-height:1.2}h2{font-size:23px;margin-top:36px}a{color:#222}code{font-size:.92em;background:#f3f3f3;padding:2px 5px;border-radius:4px}li{margin:7px 0}figure{margin:24px 0}img{width:100%;height:auto;border:1px solid #ccc;border-radius:8px}table{border-collapse:collapse;width:100%;font-size:14px}th,td{padding:10px;border:1px solid #ccc;text-align:left}th{background:#eee}@media print{body{font-size:11px;padding:0}h2{break-after:avoid}img{max-height:240mm;object-fit:contain}a{color:inherit}}'
    return '<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Прошивка AziBox на Windows</title><style>'+css+'</style><body>'+''.join(out)+'</body></html>'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cache', type=Path, default=ROOT / '.build-tools/windows-flasher')
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    components = json.loads((APP / 'components.json').read_text())
    archives = {}
    for item in components:
        target = args.cache / item['name']
        if not target.exists():
            temp = target.with_suffix('.download')
            print('Download:', item['name'], flush=True)
            urllib.request.urlretrieve(item['url'], temp)
            if sha(temp) != item['sha256']:
                raise ValueError('Upstream checksum mismatch: ' + item['name'])
            temp.replace(target)
        if sha(target) != item['sha256']:
            raise ValueError('Cached archive checksum mismatch: ' + str(target))
        archives[item['name']] = target
    (APP / 'runtime').mkdir(exist_ok=True)
    (APP / 'vendor').mkdir(exist_ok=True)
    if (APP / 'firmware').exists():
        shutil.rmtree(APP / 'firmware')
    (APP / 'firmware').mkdir()
    with zipfile.ZipFile(archives['python-3.12.10-embed-amd64.zip']) as z:
        for info in z.infolist():
            path = PurePosixPath(info.filename)
            if path.is_absolute() or '..' in path.parts:
                raise ValueError('Unsafe ZIP entry')
        z.extractall(APP / 'runtime')
    (APP / 'runtime/python312._pth').write_bytes(b'python312.zip\r\n.\r\n../app\r\n')
    with zipfile.ZipFile(archives['esptool-v4.8.1-win64.zip']) as z:
        for name, target in [('esptool.exe', 'esptool.exe'), ('LICENSE', 'esptool-LICENSE.txt'), ('README.md', 'esptool-README.md')]:
            (APP / 'vendor' / target).write_bytes(z.read('esptool-win64/' + name))
    shutil.copy2(archives['esptool-source-v4.8.1.zip'], APP / 'vendor/esptool-source-4.8.1.zip')
    manifest = json.loads((APP / 'manifest.json').read_text())
    for item in manifest['firmware'].values():
        original = ROOT / 'releases' / Path(item['file']).name
        if sha(original) != item['sha256'] or original.stat().st_size != item['size']:
            raise ValueError('Firmware differs from manifest: ' + str(original))
        shutil.copy2(original, APP / item['file'])
    if sha(APP / manifest['esptool']['file']) != manifest['esptool']['sha256']:
        raise ValueError('esptool differs from manifest')
    images = APP / 'guide-images'
    if images.exists():
        shutil.rmtree(images)
    images.mkdir()
    for path in (APP / 'images').glob('*.png'):
        shutil.copy2(path, images / path.name)
    (APP / 'Инструкция.html').write_text(manual_html((APP / 'Прошивка Windows.md').read_text()), encoding='utf-8')
    files = []
    for path in APP.rglob('*'):
        rel = path.relative_to(APP)
        if not path.is_file() or '__pycache__' in rel.parts or 'data' in rel.parts or path.suffix == '.pyc' or path.name == 'CHECKSUMS.txt':
            continue
        files.append(path)
    files.sort()
    checksums = APP / 'CHECKSUMS.txt'
    checksums.write_text(''.join(sha(p)+'  '+p.relative_to(APP).as_posix()+'\n' for p in files), encoding='utf-8')
    files.append(checksums)
    output = ROOT / ('releases/AziBox-Windows-Flasher-' + manifest['package_version'] + '.zip')
    with zipfile.ZipFile(output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for path in files:
            z.write(path, 'AziBox-Windows-Flasher/' + path.relative_to(APP).as_posix())
    print(str(output))
    print('Bytes:', output.stat().st_size, 'SHA256:', sha(output))

if __name__ == '__main__':
    main()
