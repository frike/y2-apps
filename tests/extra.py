"""Use an independent copy of the wheel utility to exercise a third menu entry."""
from pathlib import Path
import tempfile
import subprocess
import shutil
import os

with tempfile.TemporaryDirectory() as tmp:
    source = Path('build/mac/Y2 Apps.app/Contents/Resources/Apps/WheelCheck.AppDir')
    extra = Path(tmp) / 'ZDemo.AppDir'
    shutil.copytree(source, extra)
    (extra / 'wheel-check.png').rename(extra / 'test.png')
    entry = extra / 'wheel-check.desktop'
    (extra / 'test.desktop').write_text(entry.read_text().replace(
        'Wheel Check', 'Test Utility').replace('wheel-check', 'test'))
    entry.unlink()
    subprocess.run(['tools/build.sh', 'mac', str(extra)], check=True,
                   env={**os.environ, 'UI_CHECK': '1'})
    binary = Path('build/mac-check/Y2 Apps.app/Contents/MacOS/Y2Apps')
    out = subprocess.check_output([binary, '--self-test'], text=True, timeout=35)
    assert 'Test Utility verified' in out and out.count(' verified') == 7, out
    print(out)
