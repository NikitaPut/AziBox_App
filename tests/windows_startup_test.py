"""Startup failures must be visible even when the browser or imports fail."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'windows-flasher/app'))
from bootstrap import run
from server import open_window

class StartupTests(unittest.TestCase):
    def test_success_does_not_create_failure_log(self):
        with tempfile.TemporaryDirectory() as folder:
            called=[]
            self.assertEqual(run(lambda:called.append(True),Path(folder)),0)
            self.assertEqual(called,[True])
            self.assertFalse((Path(folder)/'data/startup.log').exists())

    def test_error_survives_in_log_and_console(self):
        def fail():
            raise RuntimeError('test startup failure')
        with tempfile.TemporaryDirectory() as folder, redirect_stdout(StringIO()) as output:
            self.assertEqual(run(fail,Path(folder)),1)
            log=Path(folder)/'data/startup.log'
            self.assertIn('test startup failure',log.read_text(encoding='utf-8'))
            self.assertIn(str(log),output.getvalue())
            self.assertIn('test startup failure',output.getvalue())

    def test_import_failure_is_also_reported(self):
        with tempfile.TemporaryDirectory() as folder, patch.dict(sys.modules,{'server':None}), redirect_stdout(StringIO()):
            self.assertEqual(run(root=Path(folder)),1)
            self.assertIn('ModuleNotFoundError',(Path(folder)/'data/startup.log').read_text(encoding='utf-8'))

    def test_unwritable_log_does_not_hide_error(self):
        def fail():
            raise ValueError('visible even without a file')
        with tempfile.TemporaryDirectory() as folder, redirect_stdout(StringIO()) as output:
            (Path(folder)/'data').write_text('not a directory')
            self.assertEqual(run(fail,Path(folder)),1)
            self.assertIn('visible even without a file',output.getvalue())

    def test_failed_browser_launch_has_a_manual_url(self):
        for behavior in [False,RuntimeError('browser unavailable')]:
            kw={'side_effect':behavior} if isinstance(behavior,Exception) else {'return_value':behavior}
            with patch('server.webbrowser.open',**kw), redirect_stdout(StringIO()) as output:
                open_window('http://127.0.0.1:12345/?session=test')
                self.assertIn('http://127.0.0.1:12345/?session=test',output.getvalue())
                self.assertIn('Автоматически открыть браузер не удалось',output.getvalue())

if __name__=='__main__':
    unittest.main()
