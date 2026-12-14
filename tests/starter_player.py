"""Run in the offline emulator with its own empty media tmpfs."""
import os
from pathlib import Path
import shutil
import subprocess
from transport import App, BACK, PLAY, SELECT, SIZE

assert os.getuid() == 0 and not list(Path('/media').iterdir())
assert any(row.split()[1:3] == ['/media', 'tmpfs'] for row in open('/proc/mounts'))
dest = Path('/media/internal/music/Apps/star-catch.AppDir')
start = Path('/usr/libexec/y2-apps/y2-start')


def menu():
    app = App(start)
    result = app.frame()
    app.send(BACK)
    app.finish(0)
    return result


empty = menu()
for kind in ['unsigned', 'other']:
    shutil.copytree(Path('/samples') / kind, dest)
    assert menu() == empty
    shutil.rmtree(dest)
print('PASS unsigned and unrelated signing keys skipped')
shutil.copytree('/samples/owner', dest)
app = App(start)
assert app.frame() != empty
app.send(8, 1, True)
selected = app.frame()
app.send(SELECT)
ready = app.frame()
# Same binfmt diagnostic for an unlinked file as the USB integration test.
if ready.startswith(b'Could not resolve /dev/fd/'):
    line, sep, ready = ready.partition(b'\n')
    assert sep and line[len(b'Could not resolve /dev/fd/'):].isdigit()
    while len(ready) < SIZE:
        data = app.socket.recv(SIZE - len(ready))
        assert data
        ready += data
assert app.still() and ready != selected and len(ready) == SIZE
binary = Path('/tmp/star-catch-preview')
shutil.copyfile(dest / 'AppRun', binary)
binary.chmod(0o755)
options = dict(user=65534, group=65534, extra_groups=(), timeout=6)
subprocess.run([binary, '--self-test'], check=True, **options)
ppm = subprocess.check_output([binary, '--preview'], **options)
header = b'P6\n480 360\n255\n'
assert ppm.startswith(header)
for channel in range(3):
    assert ready[channel::4] == ppm[len(header) + channel::3]
app.send(SELECT)
app.send(SELECT, 0)
app.send(8, 1, True)
assert len(set(app.frame() for _ in range(6))) > 1
app.send(PLAY)
for _ in range(15):
    paused = app.frame()
    if app.still():
        break
assert app.still() and paused != ready
app.send(BACK)
app.until_frame(selected)
app.send(BACK)
app.finish(0)
print('PASS owner-signed Star Catch launches, moves, pauses and returns to the selected icon')
