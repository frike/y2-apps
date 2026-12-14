"""Test on disposable app copies. The signed package stays untouched."""
from pathlib import Path
import subprocess
import shutil
import tempfile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import catalog

source = Path('build/mac/Y2 Apps.app/Contents')


def check(contents, success):
    out = subprocess.run([contents / 'MacOS/Y2Apps', '--self-test'], text=True,
                         capture_output=True, timeout=30)
    assert (out.returncode == 0) == success, out
    assert ('Orbit Break verified' if success else 'Orbit Break blocked') in out.stdout, out
    assert 'Wheel Check verified' in out.stdout, out


check(source, True)
for case in ('entry', 'image', 'binary', 'mode', 'removed', 'symlink', 'unexpected'):
    with tempfile.TemporaryDirectory() as temp:
        dest = Path(temp) / 'Contents'
        shutil.copytree(source, dest)
        apps = dest / 'Resources/Apps'
        folder = apps / 'OrbitBreak.AppDir'
        entry = folder / 'orbit-break.desktop'
        if case == 'entry':
            entry.write_text(entry.read_text().replace('Exec=AppRun', 'Exec=untrusted'))
            try:
                catalog.load(folder)
            except ValueError:
                pass
            else:
                raise AssertionError('unapproved Exec was accepted')
        elif case == 'image':
            (folder / 'orbit-break.png').write_bytes(b'changed')
        elif case == 'binary':
            (folder / 'AppRun').write_bytes(b'changed')
        elif case == 'mode':
            (folder / 'AppRun').chmod(0o666)
        elif case == 'removed':
            folder.rename(apps / 'Moved.AppDir')
        elif case == 'symlink':
            icon = folder / '.DirIcon'
            icon.unlink()
            icon.symlink_to(folder / 'orbit-break.png')
        elif case == 'unexpected':
            shutil.copytree(folder, apps / 'Extra.AppDir')
            (apps / 'Extra.AppDir/AppRun').write_bytes(b'unapproved')
        check(dest, case == 'unexpected')
        print(case, 'OK')
