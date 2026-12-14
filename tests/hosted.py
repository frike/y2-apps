"""Offline Linux interaction checks. Run under a non-root UID in an isolated container."""
import hashlib
import os
from pathlib import Path
import select
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import zlib

from transport import App as Client, capture as save, BACK, SELECT, PLAY
HOME = Path(sys.argv[1])
CAPTURES = Path(sys.argv[2]) if len(sys.argv) > 2 else None
assert sys.flags.optimize == 0 and os.geteuid() != 0

def capture(name, data):
    save(name, data, CAPTURES)

def App():
    return Client(HOME / 'y2-apps')

app = App()
menu = app.frame()
capture('Launcher', menu)
assert app.still()
app.send(SELECT)
ready = app.frame()
assert ready != menu
app.send(PLAY)
frames = [app.frame() for _ in range(21)]
assert len(set(map(lambda data: hashlib.sha256(data).digest(), frames))) >= 10
capture('Orbit-Break', frames[-1])
app.send(BACK)
app.until_frame(menu)
app.send(8, 1, True)
second = app.frame()
assert second != menu
app.send(SELECT)
wheel = app.frame()
app.send(8, -4, True)
assert app.frame() != wheel
app.send(8, 7, True)
app.frame()
for key in (165, 163, 28, 164):
    app.send(key)
    app.send(key, 0)
for _ in range(15):
    last = app.frame()
    if app.still():
        break
assert last != wheel and app.still()
capture('Wheel-Check', last)
app.send(BACK)
app.until_frame(second)
app.send(BACK)
app.finish(0)
print('PASS 480x360 frames, idle, gameplay, wheel, buttons, both returns and normal exit')

# End only the launcher child we just started, inside the private PID namespace.
app = App()
app.frame()
app.send(SELECT)
app.frame()
pid = app.child.pid
children = Path(f'/proc/{pid}/task/{pid}/children').read_text().split()
assert len(children) == 1
child = int(children[0])
assert Path(f'/proc/{child}/status').read_text().split('PPid:')[1].split()[0] == str(pid)
os.kill(child, signal.SIGKILL)
assert app.child.wait(timeout=4) == 3
app.socket.close()
print('PASS the launcher ends the stream after an AppRun crash')

app = App()
app.frame()
app.socket.sendall(bytes(7))
app.socket.shutdown(socket.SHUT_WR)
assert app.child.wait(timeout=4) != 0
app.socket.close()
print('PASS an incomplete control packet closes the session')

with tempfile.TemporaryDirectory() as work:
    clone = Path(work)/'copy'
    shutil.copytree(HOME, clone)
    subprocess.run([clone/"y2-apps", "--self-test"], capture_output=True, check=True)
    desktop = next((clone/'Apps'/'WheelCheck.AppDir').glob('*.desktop'))
    desktop.write_bytes(desktop.read_bytes()+b'\n')
    assert subprocess.run([clone/'y2-apps', '--self-test'], capture_output=True).returncode != 0
print('PASS a changed desktop entry was rejected')
