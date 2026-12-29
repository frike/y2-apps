"""Build a single game from source. Only 'sign' takes an explicit owner key."""
import argparse
import configparser
import ctypes as ct
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

HERE = Path(__file__).resolve().parent
# The download has its own src, fonts and tools. Also run directly in a checkout.
SDK = HERE if (HERE / 'src/arcade.h').is_file() else HERE.parent
OUT = HERE / 'build'
sys.path.insert(0, str(SDK / 'tools'))
import sign
import y2linux
from catalog import require


def metadata():
    files = list(HERE.glob('*.desktop'))
    require(len(files) == 1, 'Keep exactly one .desktop file next to game.c')
    entry = files[0]
    slug = entry.stem
    require(re.fullmatch('[a-z0-9-]{1,32}', slug) and slug not in ('wheel-check', 'orbit-break'),
            'Choose an unused lowercase game ID (up to 32 letters, digits or hyphens)')
    config = configparser.ConfigParser(interpolation=None, delimiters=('=',))
    config.optionxform = str
    raw = entry.read_bytes()
    require(len(raw) <= 2048 and b'\r' not in raw and raw.startswith(b'[Desktop Entry]\n'),
            'Use an ASCII desktop entry with LF line endings')
    config.read_string(raw.decode('ascii'))
    fields = config['Desktop Entry']
    title = fields['Name']
    require(re.fullmatch('[A-Za-z0-9 -]{1,19}', title) and title not in ('Orbit Break', 'Wheel Check'),
            'Invalid or reserved game name')
    require(re.fullmatch('[A-Za-z0-9 -]{1,21}', fields['Comment']), 'Invalid game hint')
    require((fields['Icon'], fields['Exec'], fields['Type']) == (slug, 'AppRun', 'Application'),
            'Check Icon, Exec and Type in the desktop file')
    for key in ('Icon', 'Name', 'Comment', 'Type', 'Exec'):
        require(f'{key}={fields[key]}' in raw.decode('ascii').splitlines(),
                f'Use exactly {key}=value without extra spaces')
    return entry, title


def compile_game(tmp, title, arm):
    subprocess.run([sys.executable, SDK / 'tools/type.py', tmp / 'glyphs.h', title], cwd=SDK, check=True)
    flags = ['-O2', '-Wall', '-Wextra', '-Wno-unused-parameter', '-I', SDK / 'src', '-I', tmp,
             f'-DGAME_NAME="{title}"',
             SDK / 'src/common.c', HERE / 'game.c']
    if arm:
        zig = [sys.executable, '-m', 'ziglang'] if not os.getenv('ZIG') else [os.environ['ZIG']]
        cmd = [*zig, 'cc', '-target', 'arm-linux-musleabihf', '-mcpu=cortex_a7', '-s',
               '-static', '-DY2_HOSTED', SDK / 'src/hosted.c']
    else:
        cmd = [os.getenv('CC', 'cc'), '-DY2_DESKTOP', '-fPIC',
               '-dynamiclib' if sys.platform == 'darwin' else '-shared']
    target = tmp / ('AppRun' if arm else 'game.so')
    subprocess.run([*cmd, *flags, '-o', target], check=True)
    return target


class Event(ct.Structure):
    _fields_ = [('key', ct.c_int), ('x', ct.c_int), ('y', ct.c_int)]


def preview(binary, title, test):
    game = ct.CDLL(str(binary))
    game.app_pixels.restype = ct.c_void_p
    game.app_animating.restype = ct.c_bool
    game.app_event.argtypes = [Event]
    for fn in (game.app_init, game.app_event, game.app_step):
        fn.restype = None
    if test:
        game.app_init()
        data = ct.string_at(game.app_pixels(), 480 * 360 * 4)
        Image.frombytes('RGBA', (480, 360), data).save(OUT / 'preview.png')
        require(game.app_test() == 0, 'Game test failed')
        print('Saved build/preview.png')
        return

    import pygame as pg
    # Key values follow the Key enum in src/platform.h.
    buttons = {pg.K_LEFT: 0, pg.K_RIGHT: 1, pg.K_RETURN: 2, pg.K_SPACE: 3, pg.K_ESCAPE: 4}
    closing = ct.c_int.in_dll(game, 'close_requested')
    pg.display.init()
    pg.display.set_caption(title)
    screen = pg.display.set_mode((960, 720))
    clock = pg.time.Clock()
    game.app_init()
    carry = 0
    dirty = True
    while not closing.value:
        elapsed = clock.tick(30)
        if elapsed > 200:
            game.app_event(Event(8))  # BLUR
            elapsed = 0
        carry = carry + elapsed * 120 if game.app_animating() else 0
        while carry >= 1000:
            game.app_step()
            dirty = True
            carry -= 1000
        for event in pg.event.get():
            dirty = True
            if event.type == pg.QUIT:
                closing.value = 1
            elif event.type in (pg.KEYDOWN, pg.KEYUP) and event.key in buttons:
                game.app_event(Event(buttons[event.key], int(event.type == pg.KEYDOWN)))
            elif event.type == pg.MOUSEWHEEL:
                game.app_event(Event(5, event.x or -event.y))
            elif event.type == pg.WINDOWFOCUSLOST:
                game.app_event(Event(8))
        if dirty and not closing.value:
            data = ct.string_at(game.app_pixels(), 480 * 360 * 4)
            frame = pg.image.frombuffer(data, (480, 360), 'RGBA')
            screen.blit(pg.transform.scale(frame, screen.get_size()), (0, 0))
            pg.display.flip()
            dirty = False
    pg.quit()


def sdk_project(tmp, entry, title):
    require(entry.stem[0].isalnum(), 'Start the Y2Linux game ID with a letter or digit')
    subprocess.run([sys.executable, SDK / 'tools/type.py', tmp / 'glyphs.h', title], cwd=SDK, check=True)
    app = tmp / 'src' / entry.stem
    y2linux.project(app, entry, HERE / 'icon.png', tmp, arcade=True)
    prefix = f'#define GAME_NAME "{title}"\n'.encode('ascii')
    (app / 'game.c').write_bytes(prefix + (HERE / 'game.c').read_bytes())
    dest = OUT / 'y2linux' / app.name
    dest.parent.mkdir(exist_ok=True)
    y2linux.replace(app, dest)
    print('Y2Linux SDK project', dest.relative_to(HERE))


def build(tmp, entry, title, key):
    if key:
        sign.public_key(key)
    slug = entry.stem
    app = tmp / (slug + '.AppDir')
    app.mkdir()
    compile_game(tmp, title, True).rename(app / 'AppRun')
    shutil.copyfile(entry, app / entry.name)
    icon = app / (slug + '.png')
    with Image.open(HERE / 'icon.png') as im:
        require(im.size == (256, 256), 'Expected a 256 x 256 PNG')
        im.convert('RGBA').save(icon)
    shutil.copyfile(icon, app / '.DirIcon')
    banner = HERE / 'banner.png'
    if key:
        sign.sign(app, key, banner)
    else:
        sign.prepare(app, banner)
    (app / '.DirIcon').unlink()
    # Keep unsigned and signed packages separate. Never reuse an old signature.
    parent = OUT / ('signed' if key else 'unsigned')
    parent.mkdir(exist_ok=True)
    dest = parent / app.name
    if dest.exists():
        require(dest.is_dir() and not dest.is_symlink(), 'Unexpected output path')
        dest.rename(tmp / 'previous')
    app.rename(dest)
    print('Ready to copy' if key else 'Unsigned development build', dest.relative_to(HERE))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('test', help='Run game checks and save one frame')
    commands.add_parser('play', help='Play on the desktop')
    commands.add_parser('sdk', help='Prepare a project for the official Beta 10 SDK')
    commands.add_parser('arm', help='Build a game for the legacy Games launcher')
    owner = commands.add_parser('sign', help='Rebuild reviewed source and sign it for your launcher')
    owner.add_argument('--key', required=True, type=Path, help='Existing owner Ed25519 private key')
    args = parser.parse_args()
    entry, title = metadata()
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as directory:
        tmp = Path(directory)
        if args.command in ('test', 'play'):
            preview(compile_game(tmp, title, False), title, args.command == 'test')
        elif args.command == 'sdk':
            sdk_project(tmp, entry, title)
        else:
            build(tmp, entry, title, getattr(args, 'key', None))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError, configparser.Error, subprocess.CalledProcessError) as error:
        sys.exit(f'Build stopped. {error}')
