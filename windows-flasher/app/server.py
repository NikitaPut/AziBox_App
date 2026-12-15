"""A loopback-only, session-protected browser window for the Windows flasher."""
import json
import os
from pathlib import Path
import secrets
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit, parse_qs
import webbrowser
from core import Flasher

ROOT = Path(__file__).resolve().parents[1]

def open_window(url):
    print('Прошивальщик запущен. Если браузер не открылся, скопируйте этот адрес в его адресную строку:', flush=True)
    print(url, flush=True)
    try:
        if not webbrowser.open(url):
            print('Автоматически открыть браузер не удалось. Используйте адрес выше.', flush=True)
    except Exception:
        print('Автоматически открыть браузер не удалось. Используйте адрес выше.', flush=True)

def serve(flasher, port=0, open_browser=True, ready=None):
    token = secrets.token_urlsafe(32)
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def respond(self, code, data, content_type='application/json; charset=utf-8'):
            if not isinstance(data, bytes):
                data = json.dumps(data, ensure_ascii=False).encode('utf-8')
            self.send_response(code)
            self.send_header('Content-Type', content_type)
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.send_header('X-Content-Type-Options', 'nosniff')
            self.send_header('X-Frame-Options', 'DENY')
            self.send_header('Content-Security-Policy', "default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'")
            self.end_headers()
            self.wfile.write(data)

        def authorized(self):
            host = f'127.0.0.1:{self.server.server_port}'
            origin = self.headers.get('Origin')
            return self.headers.get('Host') == host and origin in (None, 'http://' + host) and \
                secrets.compare_digest(self.headers.get('X-AziBox-Session', ''), token)

        def do_GET(self):
            parsed = urlsplit(self.path)
            if self.headers.get('Host') != f'127.0.0.1:{self.server.server_port}':
                return self.respond(403, {'error': 'Недоступный адрес'})
            if parsed.path == '/':
                page_token = parse_qs(parsed.query).get('session', [''])[0]
                if page_token and not secrets.compare_digest(page_token, token):
                    return self.respond(403, {'error': 'Откройте программу через Запустить.cmd'})
                return self.respond(200, (ROOT / 'app/index.html').read_bytes(), 'text/html; charset=utf-8')
            if parsed.path in ('/app.js', '/style.css'):
                kind = 'text/javascript' if parsed.path.endswith('js') else 'text/css'
                return self.respond(200, (ROOT / 'app' / parsed.path[1:]).read_bytes(), kind + '; charset=utf-8')
            if not self.authorized():
                return self.respond(403, {'error': 'Перезапустите программу'})
            if parsed.path == '/api/status':
                return self.respond(200, flasher.snapshot())
            if parsed.path == '/api/config':
                return self.respond(200, {'firmware': {k: {'label': v['label'], 'version': v['version']}
                    for k, v in flasher.manifest['firmware'].items()}})
            if parsed.path == '/api/ports':
                try:
                    return self.respond(200, flasher.scanner())
                except Exception:
                    return self.respond(500, {'error': 'Не удалось прочитать список COM-портов.'})
            return self.respond(404, {'error': 'Страница не найдена'})

        def do_POST(self):
            if not self.authorized():
                return self.respond(403, {'error': 'Недоступный запрос'})
            try:
                size = int(self.headers.get('Content-Length', '0'))
                if size < 0 or size > 4096:
                    return self.respond(413, {'error': 'Слишком большой запрос'})
                data = json.loads(self.rfile.read(size) or b'{}')
                if self.path == '/api/start':
                    return self.respond(200, flasher.start(data.get('ports'), data.get('firmware', 'matrix')))
                if self.path == '/api/stop':
                    flasher.request_stop()
                    return self.respond(200, flasher.snapshot())
                if self.path == '/api/backups':
                    folder = ROOT / 'data/backups'
                    folder.mkdir(parents=True, exist_ok=True)
                    if os.name == 'nt':
                        os.startfile(str(folder))
                    return self.respond(200, {'ok': True})
                if self.path == '/api/exit':
                    if flasher.snapshot()['busy']:
                        raise ValueError('Сначала дождитесь завершения прошивки.')
                    self.respond(200, {'ok': True})
                    threading.Thread(target=self.server.shutdown, daemon=True).start()
                    return
                self.respond(404, {'error': 'Команда не найдена'})
            except (ValueError, KeyError, TypeError) as error:
                self.respond(400, {'error': str(error)})
            except Exception:
                self.respond(500, {'error': 'Не удалось выполнить действие. Перезапустите программу.'})

    server = ThreadingHTTPServer(('127.0.0.1', port), Handler)
    url = f'http://127.0.0.1:{server.server_port}/?session={token}'
    if ready:
        ready(url, server)
    if os.name == 'nt' and not ready:
        (ROOT / 'data').mkdir(exist_ok=True)
        (ROOT / 'data/session.json').write_text(json.dumps({'url': url}), encoding='utf-8')
    if open_browser:
        open_window(url)
    try:
        server.serve_forever()
    finally:
        server.server_close()
        flasher.pool.shutdown(wait=True)

def main():
    if os.name != 'nt':
        raise RuntimeError('Для запуска используйте Windows 10 или 11, 64 бита.')
    import ctypes
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.CreateMutexW.argtypes = [ctypes.c_void_p, ctypes.c_bool, ctypes.c_wchar_p]
    kernel.CreateMutexW.restype = ctypes.c_void_p
    instance = kernel.CreateMutexW(None, False, 'Local\\AziBoxBatchFlasher')
    if not instance:
        raise RuntimeError('Не удалось запустить программу. Попробуйте ещё раз.')
    if ctypes.get_last_error() == 183:
        try:
            url = json.loads((ROOT / 'data/session.json').read_text(encoding='utf-8'))['url']
            parsed = urlsplit(url)
            if parsed.scheme != 'http' or parsed.hostname != '127.0.0.1':
                raise ValueError()
            open_window(url)
        except Exception as error:
            raise RuntimeError('Программа уже запущена. Найдите её открытое окно с адресом браузера.') from error
        return
    try:
        serve(Flasher(ROOT))
    finally:
        kernel.CloseHandle.argtypes = [ctypes.c_void_p]
        kernel.CloseHandle(instance)

if __name__ == '__main__':
    from bootstrap import run
    sys.exit(run(main))
