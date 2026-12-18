"""Flash workflow tests with a simulated USB transport; never open real ports."""
import hashlib
import zipfile
from pathlib import Path
import queue
import sys
import tempfile
import threading
import time
import unittest
import urllib.request
import urllib.error
import json

ROOT = Path(__file__).resolve().parents[1] / 'windows-flasher'
sys.path.insert(0, str(ROOT / 'app'))
from core import Flasher, FLASH_SIZE
from server import serve

def fixture(folder):
    folder = Path(folder)
    manifest = json.loads((ROOT / 'manifest.json').read_text())
    for item in list(manifest['firmware'].values()) + [manifest['esptool']]:
        dest = folder / item['file']
        dest.parent.mkdir(parents=True, exist_ok=True)
        archive = ROOT.parent / 'releases' / ('AziBox-Windows-Flasher-' + manifest['package_version'] + '.zip')
        if archive.is_file():
            with zipfile.ZipFile(archive) as release:
                payload = release.read('AziBox-Windows-Flasher/' + item['file'])
        else:
            payload = (ROOT / item['file']).read_bytes()
        if hashlib.sha256(payload).hexdigest() != item['sha256']:
            raise ValueError('Test dependency hash mismatch: ' + item['file'])
        dest.write_bytes(payload)
    (folder / 'manifest.json').write_text(json.dumps(manifest))
    return folder

def wait_done(f):
    deadline = time.monotonic() + 15
    while f.snapshot()['busy'] and time.monotonic() < deadline:
        time.sleep(.01)
    if f.snapshot()['busy']:
        raise AssertionError('Batch did not finish')
    return f.snapshot()

class FakeRunner:
    def __init__(self, failed_port=None, fail_phase=None, size=4, barrier=None):
        self.failed_port = failed_port
        self.fail_phase = fail_phase
        self.size = size
        self.barrier = barrier
        self.calls = []
        self.lock = threading.Lock()

    def __call__(self, row, baud, args, timeout):
        with self.lock:
            self.calls.append((row['port'], baud, args[0]))
        if args[0] == 'flash_id' and self.barrier:
            self.barrier.wait(timeout=5)
        if row['port'] == self.failed_port and args[0] == self.fail_phase:
            raise RuntimeError('Simulated serial failure')
        if args[0] == 'flash_id':
            return f'Detected flash size: {self.size}MB'
        if args[0] == 'read_flash':
            Path(args[-1]).write_bytes(b'\0' * FLASH_SIZE)
        return 'Hash of data verified.'

class WorkflowTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = fixture(self.temp.name)
        self.runner = FakeRunner()
        self.f = Flasher(self.root, self.runner,
            lambda: [{'port': f'COM{i}', 'name': 'USB'} for i in range(3, 9)])

    def tearDown(self):
        self.f.pool.shutdown(wait=True)
        self.temp.cleanup()

    def test_five_boards_really_run_in_parallel_and_verify_after_backup(self):
        self.runner.barrier = threading.Barrier(5)
        self.f.start(['COM3', 'COM4', 'COM5', 'COM6', 'COM7'], 'matrix')
        state = wait_done(self.f)
        self.assertEqual([r['state'] for r in state['rows']], ['done'] * 5)
        for row in state['rows']:
            phases = [x[2] for x in self.runner.calls if x[0] == row['port']]
            self.assertEqual(phases, ['flash_id', 'read_flash', 'write_flash', 'verify_flash'])
            self.assertEqual(Path(row['backup']).stat().st_size, FLASH_SIZE)
            self.assertEqual(hashlib.sha256(Path(row['backup']).read_bytes()).hexdigest(), row['backup_sha256'])
        self.assertEqual(len({r['backup'] for r in state['rows']}), 5)

    def test_one_failed_port_does_not_stop_other_boards(self):
        self.runner.failed_port = 'COM4'
        self.runner.fail_phase = 'read_flash'
        self.f.start(['COM3', 'COM4', 'COM5'], 'matrix')
        rows = wait_done(self.f)['rows']
        self.assertEqual([r['state'] for r in rows], ['done', 'error', 'done'])
        self.assertNotIn(('COM4', 115200, 'write_flash'), self.runner.calls)
        self.assertNotIn(('COM4', 460800, 'write_flash'), self.runner.calls)

    def test_wrong_flash_size_never_reads_or_writes(self):
        self.runner.size = 2
        self.f.start(['COM3'], 'matrix')
        self.assertEqual(wait_done(self.f)['rows'][0]['state'], 'error')
        self.assertEqual([c[2] for c in self.runner.calls], ['flash_id'])

    def test_verification_failure_is_not_marked_as_success(self):
        self.runner.failed_port, self.runner.fail_phase = 'COM3', 'verify_flash'
        self.f.start(['COM3'], 'matrix')
        row = wait_done(self.f)['rows'][0]
        self.assertEqual(row['state'], 'error')
        self.assertTrue(row['backup'])

    def test_reject_invalid_disappeared_duplicate_or_too_many_ports(self):
        for ports in [[], ['COM3', 'COM3'], ['COM3;calc.exe'], ['COM99'],
                      ['COM3', 'COM4', 'COM5', 'COM6', 'COM7', 'COM8']]:
            with self.assertRaises(ValueError):
                self.f.start(ports, 'matrix')
        self.assertFalse(self.runner.calls)

    def test_corrupted_firmware_cannot_start(self):
        image = self.root / self.f.manifest['firmware']['matrix']['file']
        image.write_bytes(b'bad image')
        with self.assertRaises(ValueError):
            self.f.start(['COM3'], 'matrix')
        self.assertFalse(self.runner.calls)

    def test_partial_backup_never_allows_write(self):
        original = self.runner
        def runner(row, baud, args, timeout):
            result = original(row, baud, args, timeout)
            if args[0] == 'read_flash':
                Path(args[-1]).write_bytes(b'partial')
            return result
        self.f.runner = runner
        self.f.start(['COM3'], 'matrix')
        self.assertEqual(wait_done(self.f)['rows'][0]['state'], 'error')
        self.assertFalse(any(c[2] == 'write_flash' for c in original.calls))

    def test_stop_during_backup_never_starts_write(self):
        original = self.runner
        def runner(row, baud, args, timeout):
            result = original(row, baud, args, timeout)
            if args[0] == 'read_flash':
                self.f.request_stop()
            return result
        self.f.runner = runner
        self.f.start(['COM3'], 'matrix')
        row = wait_done(self.f)['rows'][0]
        self.assertEqual(row['state'], 'stopped')
        self.assertTrue(row['backup'])
        self.assertFalse(any(c[2] == 'write_flash' for c in original.calls))

    def test_second_batch_rejected_while_first_is_running(self):
        entered = threading.Event()
        release = threading.Event()
        original = self.runner
        def runner(row, baud, args, timeout):
            if args[0] == 'flash_id':
                entered.set()
                release.wait(4)
            return original(row, baud, args, timeout)
        self.f.runner = runner
        self.f.start(['COM3'], 'matrix')
        self.assertTrue(entered.wait(2))
        try:
            with self.assertRaises(ValueError):
                self.f.start(['COM4'], 'matrix')
        finally:
            release.set()
        self.assertEqual(wait_done(self.f)['rows'][0]['state'], 'done')

    def test_bad_fast_backup_retries_at_safe_speed(self):
        original = self.runner
        def runner(row, baud, args, timeout):
            if args[0] == 'read_flash' and baud == 460800:
                original.calls.append((row['port'], baud, args[0]))
                raise RuntimeError('bad cable at high baud')
            return original(row, baud, args, timeout)
        self.f.runner = runner
        self.f.start(['COM3'], 'matrix')
        self.assertEqual(wait_done(self.f)['rows'][0]['state'], 'done')
        self.assertIn(('COM3', 115200, 'write_flash'), original.calls)

class HTTPTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.f = Flasher(fixture(self.temp.name), FakeRunner(), lambda: [{'port': 'COM3', 'name': 'USB'}])
        ready = queue.Queue()
        self.thread = threading.Thread(target=serve, args=(self.f,), kwargs={
            'open_browser': False, 'ready': lambda url, server: ready.put((url, server))}, daemon=True)
        self.thread.start()
        url, self.server = ready.get(timeout=5)
        self.base, self.token = url.split('/?session=')
        self.http = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    def tearDown(self):
        self.server.shutdown()
        self.thread.join(5)
        self.temp.cleanup()

    def request(self, path, data=None, auth=True, origin=None, host=None):
        headers = {'Content-Type': 'application/json'}
        if auth:
            headers['X-AziBox-Session'] = self.token
        if origin:
            headers['Origin'] = origin
        if host:
            headers['Host'] = host
        req = urllib.request.Request(self.base + path, data=None if data is None else json.dumps(data).encode(), headers=headers)
        return self.http.open(req, timeout=5)

    def test_requires_session_and_rejects_cross_site_origin_or_host(self):
        for options in [{'auth': False}, {'origin': 'https://example.com'}, {'host': 'attacker.test'}]:
            with self.assertRaises(urllib.error.HTTPError) as ctx:
                self.request('/api/start', {'ports': ['COM3'], 'firmware': 'matrix'}, **options)
            self.assertEqual(ctx.exception.code, 403)
        self.assertFalse(self.f.snapshot()['rows'])

    def test_http_batch_and_status(self):
        with self.request('/api/start', {'ports': ['COM3'], 'firmware': 'matrix'}) as response:
            self.assertEqual(response.status, 200)
        wait_done(self.f)
        with self.request('/api/status') as response:
            self.assertEqual(json.load(response)['rows'][0]['state'], 'done')

    def test_refreshed_page_loads_shell_but_data_still_requires_token(self):
        with self.request('/', auth=False) as response:
            self.assertIn('Прошивка AziBox'.encode(), response.read())
        with self.assertRaises(urllib.error.HTTPError) as ctx:
            self.request('/api/status', auth=False)
        self.assertEqual(ctx.exception.code, 403)

if __name__ == '__main__':
    unittest.main(verbosity=2)
