"""Visible startup boundary: catch import/runtime failures and keep a local log."""
from datetime import datetime
from pathlib import Path
import sys
import traceback

ROOT = Path(__file__).resolve().parents[1]

def run(entry=None, root=ROOT):
    try:
        if entry is None:
            from server import main
            entry = main
        entry()
        return 0
    except Exception:
        detail = traceback.format_exc()
        path = Path(root) / 'data/startup.log'
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open('a', encoding='utf-8') as stream:
                stream.write(f'\n{datetime.now().isoformat(timespec="seconds")} Python {sys.version}\n{detail}')
            print(f'\nНе удалось запустить AziBox. Журнал ошибки: {path}', flush=True)
        except OSError:
            print('\nНе удалось записать журнал. Перенесите распакованную папку, например, в C:\\AziBox.', flush=True)
        print(detail, flush=True)
        return 1

if __name__ == '__main__':
    sys.exit(run())
