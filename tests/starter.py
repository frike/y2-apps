"""Exercise a clean ZIP without a checkout, player or personal signing key."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[1]
PYTHON = Path(sys.executable)
OPENSSL = os.getenv('OPENSSL', 'openssl')
ID = 'star-catch'
FILES = ['AppRun', ID + '.desktop', ID + '.png', 'banner.bmp']
PLAY = '''
import pygame as pg, runpy, sys
buttons = [pg.K_RETURN, pg.K_RIGHT, pg.K_SPACE, pg.K_RETURN, pg.K_ESCAPE]
events = iter([[], *[[pg.event.Event(pg.KEYDOWN, key=k)] for k in buttons]])
pg.event.get = lambda: next(events)
sys.argv = ['game.py', 'play']
runpy.run_path('game.py', run_name='__main__')
assert not pg.display.get_init()
'''


def run(*cmd, cwd, **env):
    subprocess.run(cmd, check=True, cwd=cwd, env={**os.environ, **env})


def check_package(folder, signed):
    names = FILES + ['SHA256SUMS'] + (['SHA256SUMS.sig'] if signed else [])
    assert sorted(p.name for p in folder.iterdir()) == sorted(names)
    lines = ''.join(f'{hashlib.sha256((folder / f).read_bytes()).hexdigest()}  {f}\n'
                    for f in FILES)
    assert (folder / 'SHA256SUMS').read_bytes() == lines.encode('ascii')
    assert (folder / 'banner.bmp').stat().st_size == 47718
    assert (folder / 'AppRun').stat().st_size <= 1048576
    if signed:
        assert (folder / 'SHA256SUMS.sig').stat().st_size == 64


def check_title(demo):
    preview = demo / 'build/preview.png'
    entry = demo / (ID + '.desktop')
    original = entry.read_bytes()
    with Image.open(preview) as image:
        before = image.convert('RGB')
    entry.write_bytes(original.replace(b'Name=Star Catch', b'Name=STAR CATCH'))
    run(PYTHON, 'game.py', 'test', cwd=demo)
    with Image.open(preview) as image:
        assert not ImageChops.difference(before, image.convert('RGB')).getbbox()
    entry.write_bytes(original.replace(b'Name=Star Catch', b'Name=' + b'W' * 19))
    run(PYTHON, 'game.py', 'test', cwd=demo)
    with Image.open(preview) as image:
        bounds = ImageChops.difference(before, image.convert('RGB')).getbbox()
    assert bounds and bounds[0] >= 20 and bounds[2] <= 460 and bounds[3] < 94, bounds
    entry.write_bytes(original)


def exercise(folder, launcher):
    run(PYTHON, 'tools/starter.py', '--check', cwd=ROOT)
    with ZipFile(ROOT / 'starter/y2-game-starter.zip') as archive:
        archive.extractall(folder)
    demo = folder / 'y2-game-starter'
    assert (demo / 'src/hosted.c').is_file() and not (folder / 'src').exists()
    run(PYTHON, 'game.py', 'test', cwd=demo)
    check_title(demo)
    run(PYTHON, 'game.py', 'sdk', cwd=demo)
    sdk = demo / 'build/y2linux' / ID
    manifest = json.loads((sdk / 'manifest.json').read_text())
    assert manifest['id'] == manifest['exec'] == ID and manifest['name'] == 'Star Catch'
    assert manifest['api'] == 2 and manifest['role'] == 'app' and manifest['permissions'] == []
    assert manifest['version'] == '1.0' and manifest['description'] == 'Catch the stars'
    assert (sdk / 'game.c').read_bytes().startswith(b'#define GAME_NAME "Star Catch"\n')
    assert (sdk / 'y2linux.c').is_file() and not (sdk / 'hosted.c').exists()
    run(PYTHON, '-c', PLAY, cwd=demo, SDL_VIDEODRIVER='dummy')
    run(PYTHON, 'game.py', 'arm', cwd=demo)
    unsigned = demo / 'build/unsigned' / (ID + '.AppDir')
    check_package(unsigned, False)
    samples = folder / 'samples'
    samples.mkdir()
    shutil.copytree(unsigned, samples / 'unsigned')
    # Keep both disposable keys outside the extracted project and Docker mounts.
    for tag in ('other', 'owner'):
        key = folder / (tag + '.pem')
        run(OPENSSL, 'genpkey', '-algorithm', 'Ed25519', '-out', key, cwd=folder)
        run(PYTHON, 'game.py', 'sign', '--key', key, cwd=demo)
        signed = demo / 'build/signed' / (ID + '.AppDir')
        check_package(signed, True)
        shutil.copytree(signed, samples / tag)
    check_package(unsigned, False)
    print('PASS desktop window loop, ARM build, two independent signers', flush=True)
    if not launcher:
        return
    # The disposable host must remain readable after dropping privileges.
    # All keys are already private and live outside all Docker mounts.
    os.umask(0o022)
    project = folder / 'host'
    for part in ('apps', 'src', 'tools', 'fonts', 'art'):
        shutil.copytree(ROOT / part, project / part, ignore=shutil.ignore_patterns('__pycache__'))
    run('sh', 'tools/build.sh', 'usb', cwd=project, Y2_SIGNING_KEY=str(key),
        PIL_PYTHON=str(PYTHON), PATH=str(PYTHON.parent) + os.pathsep + os.environ['PATH'])
    run('docker', 'run', '--rm', '--init', '--pull', 'never', '--network', 'none', '--read-only',
        '--tmpfs', '/tmp:rw,exec,nosuid,nodev,size=32m,mode=1777',
        '--tmpfs', '/media:rw,noexec,nosuid,nodev,size=12m,mode=0700',
        '--cap-drop', 'ALL', '--cap-add', 'SETUID', '--cap-add', 'SETGID',
        '--security-opt', 'no-new-privileges',
        '-v', f'{ROOT}/tests:/tests:ro', '-v', f'{project}/build/usb:/usr/libexec/y2-apps:ro',
        '-v', f'{samples}:/samples:ro', 'y2-emulator:322', 'timeout', '40s',
        'python3', '-B', '/tests/starter_player.py', cwd=folder)


if __name__ == '__main__':
    if sys.flags.optimize:
        sys.exit('Run tests without -O')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--launcher', action='store_true', help='Also use the offline ARM emulator')
    args = parser.parse_args()
    os.umask(0o077)
    with tempfile.TemporaryDirectory(prefix='y2 starter ') as tmp:
        # Refuse accidental fallback to the user's signing key during the test.
        os.environ['Y2_SIGNING_KEY'] = str(Path(tmp) / 'absent.pem')
        exercise(Path(tmp).resolve(), args.launcher)
