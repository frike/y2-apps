"""Run only with the private, empty /media tmpfs provided by tests/usb.sh."""
from pathlib import Path
import os, shutil, subprocess, sys
from transport import App, capture, BACK, SELECT, PLAY

assert sys.flags.optimize == 0 and os.getuid()==0
assert any(line.split()[1:3]==['/media','tmpfs'] for line in open('/proc/mounts'))
assert not list(Path('/media').iterdir())
INTERNAL=Path('/media/internal/music/Apps')
SD=Path('/media/sd/Apps')
ORIG=Path('/packages/Apps')
START=Path('/usr/libexec/y2-apps/y2-start')
OUT=Path('/tmp/shots')
os.umask(0o077)
for folder in (INTERNAL,SD,OUT): folder.mkdir(parents=True)
names=['Orbit-Break','Downhill','Maze-Escape','Snake','Space-Courier','Wheel-Check']
def check_user(pid):
    fields=Path(f'/proc/{pid}/status').read_text().splitlines()
    for name in ['Uid:','Gid:']:
        assert next(row for row in fields if row.startswith(name)).split()[1:]==['65534']*4
    assert 'Groups:' in [r.strip() for r in fields]
    assert 'NoNewPrivs:\t1' in fields
def install(folder,where=INTERNAL):
    dest=where/folder.name
    dest.mkdir(mode=0o700)
    for f in folder.iterdir():
        if f.name!='.DirIcon':
            (dest/f.name).write_bytes(f.read_bytes())
    return dest
def menu():
    game=App(START)
    first=game.frame()
    check_user(game.child.pid)
    game.send(BACK); game.finish(0)
    return first
initial=menu()
print('PASS unprivileged launcher starts without /Apps content')
source=ORIG/'snake.AppDir'
for f in source.iterdir():
    if f.name.startswith('.'): continue
    copy=install(source)
    raw=(copy/f.name).read_bytes()
    (copy/f.name).write_bytes(bytes([raw[0]^1])+raw[1:])
    assert menu()==initial, f
    (copy/f.name).unlink()
    assert menu()==initial, f
    (copy/f.name).symlink_to(f)
    assert menu()==initial, f
    shutil.rmtree(copy)
print('PASS rejected damaged, incomplete or symlinked packages for each of the 6 files')
folder=install(source)
one=menu()
assert one!=initial, 'signature rejected for genuine game'
install(source,SD)
assert menu()==one
shutil.rmtree(folder)
assert menu()==one
print('PASS same signed app on internal and SD appears once')
for folder in ORIG.iterdir():
    if folder!=source and folder.is_dir(): install(folder)
game=App(START)
first=game.frame()
check_user(game.child.pid)
assert first!=one and game.still()
capture('Launcher',first,OUT)
# Tamper with the media after opening the launcher. Only the authenticated
# in-memory version can launch until the next session.
(SD/source.name/'AppRun').write_bytes(b'transfer in progress')
menus=[first]
for i,name in enumerate(names):
    if i:
        game.send(8,1,True)
        menus.append(game.frame())
        assert menus[i]!=menus[i-1]
    if i==3: capture('More-Games',menus[i],OUT)
    game.send(SELECT)
    ready=game.frame()
    # Docker binfmt's QEMU prints one diagnostic on stdout when realpath
    # sees the intentionally unlinked snapshot. No QEMU on the physical Y2.
    if 1<=i<=4 and ready.startswith(b'Could not resolve /dev/fd/'):
        line,sep,ready=ready.partition(b'\n')
        assert sep and line[len(b'Could not resolve /dev/fd/'):].isdigit()
        while len(ready)<480*360*4:
            chunk=game.socket.recv(480*360*4-len(ready))
            assert chunk
            ready+=chunk
    assert ready!=menus[i] and game.still(), name
    pid=game.child.pid
    children=Path(f'/proc/{pid}/task/{pid}/children').read_text().split()
    assert len(children)==1
    check_user(int(children[0]))
    capture(name+'-Start',ready,OUT)
    if i<5:
        game.send(SELECT)
        game.send(SELECT,0)
        frames=[game.frame() for _ in range(1 if i==2 else 8)]
        if i==2:
            while not game.still(): frames.append(game.frame())
        game.send(8,3,True)
        for _ in range(1 if i==2 else 4): frames.append(game.frame())
        if 0<i<5:
            game.send(SELECT)
            game.send(SELECT,0)
        for _ in range(8): frames.append(game.frame())
        assert len(set(frames))>1, name
        capture(name,frames[-1],OUT)
        game.send(PLAY)
        for _ in range(10):
            paused=game.frame()
            if game.still(): break
        assert game.still() and paused!=ready
        capture(name+'-Pause',paused,OUT)
    else:
        game.send(8,3,True)
        capture(name,game.frame(),OUT)
    game.send(BACK)
    game.until_frame(menus[-1])
    print('PASS',name,'controls, idle and exact return')
game.send(BACK); game.finish(0)
assert menu()!=first
assert not list(Path('/tmp').glob('y2-run-*'))
print('PASS isolated snapshot, rescan, no temporary executable left')
