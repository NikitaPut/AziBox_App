"""Local ESP8266 batch flashing. No erase_flash or filesystem image is used."""
from __future__ import annotations
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import threading
import time
import uuid

FLASH_SIZE = 4 * 1024 * 1024
PORT = re.compile(r"COM[1-9][0-9]{0,3}\Z")

def digest(path):
    with open(path, 'rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def enumerate_ports():
    if os.name != 'nt':
        return []
    import winreg
    ports = set()
    try:
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DEVICEMAP\SERIALCOMM') as key:
            for i in range(winreg.QueryInfoKey(key)[1]):
                value = winreg.EnumValue(key, i)[1]
                if isinstance(value, str) and PORT.fullmatch(value.upper()):
                    ports.add(value.upper())
    except FileNotFoundError:
        pass
    return [{'port': p, 'name': 'Последовательный USB-порт'} for p in sorted(ports, key=lambda p: int(p[3:]))]

class Flasher:
    def __init__(self, root, runner=None, scanner=None):
        self.root = Path(root)
        self.manifest = json.loads((self.root / 'manifest.json').read_text(encoding='utf-8'))
        self.lock = threading.RLock()
        self.rows = []
        self.busy = False
        self.stop = threading.Event()
        self.run_id = ''
        self.scanner = scanner or enumerate_ports
        self.runner = runner or self._run
        self.pool = concurrent.futures.ThreadPoolExecutor(max_workers=5)
        self.screenshots = False
        self.validate_files()

    def validate_files(self):
        for item in self.manifest['firmware'].values():
            path = self.root / item['file']
            if path.stat().st_size != item['size'] or digest(path) != item['sha256']:
                raise ValueError('Файл прошивки повреждён. Распакуйте комплект заново.')
            if path.read_bytes()[0] != 0xE9 or path.stat().st_size > 1024 * 1024:
                raise ValueError('В комплекте находится неподходящая прошивка.')
        tool = self.manifest['esptool']
        if digest(self.root / tool['file']) != tool['sha256']:
            raise ValueError('Файл esptool повреждён. Распакуйте комплект заново.')

    def snapshot(self):
        with self.lock:
            return json.loads(json.dumps({'busy': self.busy, 'rows': self.rows,
                'run_id': self.run_id, 'stopping': self.stop.is_set(), 'example': self.screenshots}))

    def update(self, row, **values):
        with self.lock:
            row.update(values)

    def log(self, row, line):
        with self.lock:
            row['log'].append(line.rstrip()[:600])
            row['log'] = row['log'][-160:]

    def start(self, ports, firmware):
        if not isinstance(ports, list) or not ports or len(ports) > 5 or \
           any(not isinstance(p, str) or not PORT.fullmatch(p) for p in ports) or len(set(ports)) != len(ports):
            raise ValueError('Выберите от одной до пяти разных плат.')
        if firmware not in self.manifest['firmware']:
            raise ValueError('Выберите прошивку из комплекта.')
        available = {p['port'] for p in self.scanner()}
        if not set(ports) <= available:
            raise ValueError('Один из портов исчез. Проверьте кабели и обновите список.')
        with self.lock:
            if self.busy:
                raise ValueError('Дождитесь завершения текущей прошивки.')
            self.validate_files()
            if shutil.disk_usage(self.root).free < len(ports) * FLASH_SIZE + 32 * 1024 * 1024:
                raise ValueError('Недостаточно места для резервных копий. Освободите хотя бы 64 МБ.')
            self.run_id = time.strftime('%Y%m%d-%H%M%S') + '-' + uuid.uuid4().hex[:6]
            folder = self.root / 'data' / 'backups' / self.run_id
            folder.mkdir(parents=True, exist_ok=False)
            self.rows = [{'port': p, 'state': 'waiting', 'stage': 'Ожидает начала', 'percent': 0,
                          'error': '', 'log': [], 'backup': '', 'backup_sha256': ''} for p in ports]
            self.stop.clear()
            self.busy = True
            # The selected image is fixed for this batch even if the page changes.
            rows = self.rows
            futures = [self.pool.submit(self._worker, row, firmware, folder) for row in rows]
            threading.Thread(target=self._finish, args=(futures, folder, rows, firmware), daemon=True).start()
        return self.snapshot()

    def _finish(self, futures, folder, rows, firmware):
        try:
            for future in futures:
                future.result()
        finally:
            with self.lock:
                try:
                    (folder / 'result.json').write_text(json.dumps({'firmware': firmware,
                        'version': self.manifest['firmware'][firmware]['version'], 'boards': rows},
                        ensure_ascii=False, indent=2), encoding='utf-8')
                except OSError:
                    for row in rows:
                        row['log'].append('Не удалось записать общий журнал; результаты видны в окне.')
                self.busy = False

    def request_stop(self):
        with self.lock:
            if self.busy:
                self.stop.set()

    def _worker(self, row, firmware, folder):
        try:
            image = self.root / self.manifest['firmware'][firmware]['file']
            self.update(row, state='working', stage='Проверяем плату', percent=3)
            info = self.runner(row, 115200, ['flash_id'], 45)
            if not re.search(r'Detected flash size:\s*4\s*MB', info, re.I):
                raise RuntimeError('Нужна Wemos ESP8266 с памятью 4 МБ. Запись не началась.')
            if self.stop.is_set():
                self.update(row, state='stopped', stage='Остановлено до записи')
                return
            backup = folder / (row['port'] + '.bin')
            partial = backup.with_suffix('.part')
            self.update(row, stage='Сохраняем резервную копию', percent=8)
            baud = 460800
            try:
                self.runner(row, baud, ['read_flash', '0x0', '0x400000', str(partial)], 600)
            except RuntimeError:
                partial.unlink(missing_ok=True)
                self.log(row, 'Повторяем чтение на скорости 115200.')
                baud = 115200
                self.runner(row, baud, ['read_flash', '0x0', '0x400000', str(partial)], 900)
            if partial.stat().st_size != FLASH_SIZE:
                raise RuntimeError('Резервная копия неполная. Запись не началась.')
            backup_hash = digest(partial)
            partial.replace(backup)
            self.update(row, backup=str(backup), backup_sha256=backup_hash, percent=55)
            if self.stop.is_set():
                self.update(row, state='stopped', stage='Остановлено до записи')
                return
            self.update(row, stage='Записываем прошивку', percent=60)
            self.runner(row, baud, ['write_flash', '--flash_mode', 'keep', '--flash_freq', 'keep',
                                  '--flash_size', 'keep', '0x0', str(image)], 300)
            self.update(row, stage='Сверяем записанные данные', percent=92)
            self.runner(row, baud, ['verify_flash', '0x0', str(image)], 240)
            self.update(row, state='done', stage='Готово — данные проверены', percent=100)
        except Exception as error:
            self.log(row, str(error))
            message = str(error) if 'Нужна Wemos' in str(error) or 'копия' in str(error) else \
                'Не удалось завершить. Проверьте кабель, питание и закройте программы, занявшие порт.'
            self.update(row, state='error', stage='Не прошита', error=message)

    def _run(self, row, baud, args, timeout):
        command = [str(self.root / self.manifest['esptool']['file']), '--chip', 'esp8266',
                   '--port', row['port'], '--baud', str(baud), '--before', 'default_reset',
                   '--after', 'hard_reset'] + args
        flags = subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
        process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            stdin=subprocess.DEVNULL, creationflags=flags, bufsize=0, start_new_session=os.name != 'nt')
        timed_out = threading.Event()
        def terminate_tree():
            if process.poll() is not None:
                return
            if os.name == 'nt':
                subprocess.run(['taskkill.exe', '/PID', str(process.pid), '/T', '/F'],
                    stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                    creationflags=subprocess.CREATE_NO_WINDOW, timeout=20)
            else:
                try:
                    os.killpg(process.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
        def expire():
            timed_out.set()
            terminate_tree()
        timer = threading.Timer(timeout, expire)
        timer.start()
        output = []
        try:
            for raw in process.stdout:
                line = raw.decode('utf-8', errors='replace').strip()
                output.append(line)
                self.log(row, line)
            status = process.wait()
            if timed_out.is_set():
                raise RuntimeError('Истекло время ожидания платы.')
            if status:
                raise RuntimeError('Ошибка esptool: ' + '\n'.join(output[-4:]))
            return '\n'.join(output)
        finally:
            timer.cancel()
            if process.poll() is None:
                terminate_tree()
                process.wait()
            process.stdout.close()
