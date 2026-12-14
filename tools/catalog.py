"""Build the allowlist from reviewed, self-contained AppDirs on the developer Mac."""
import configparser
import hashlib
from pathlib import Path
import re
import shutil
import sys

from PIL import Image


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def array(data):
    return '{' + ','.join(str(v) for v in data) + '}'


def load(folder):
    require(folder.is_dir() and not folder.is_symlink() and
            re.fullmatch(r'[A-Za-z0-9_-]{1,60}\.AppDir', folder.name), folder)
    entries = list(folder.glob('*.desktop'))
    require(len(entries) == 1, 'Expected one desktop entry')
    desktop = entries[0]
    require(not desktop.is_symlink() and desktop.is_file() and
            desktop.stat().st_size <= 16384, desktop)
    cfg = configparser.ConfigParser(interpolation=None, delimiters=('=',), strict=True)
    cfg.optionxform = str
    cfg.read_string(desktop.read_text(encoding='utf8'))
    require(cfg.sections() == ['Desktop Entry'] and not cfg.defaults(), 'Expected one group')
    app = cfg['Desktop Entry']
    require(app.get('Type') == 'Application' and app.get('Exec') == 'AppRun', 'Unsupported entry')
    flags = ('Hidden', 'NoDisplay', 'Terminal', 'DBusActivatable')
    require(all(app.get(k, 'false') == 'false' for k in flags), 'Unsupported flags')
    title = app['Name']
    require(re.fullmatch('[A-Za-z0-9 -]{1,19}', title), title)
    icon = app['Icon']
    require(re.fullmatch('[a-z0-9-]{1,60}', icon) and icon == desktop.stem, icon)
    png = folder / (icon + '.png')
    files = [folder / 'AppRun', desktop, png, folder / '.DirIcon']
    for path in files:
        require(path.is_file() and not path.is_symlink() and
                0 < path.stat().st_size <= 8 * 1024**2, path)
    require(png.read_bytes() == files[-1].read_bytes(), 'Icon mismatch')
    return app, files


def include(source, root, target):
    """Import only the four files in this prototype's AppDir subset."""
    _, files = load(source)
    with files[0].open('rb') as binary:
        header = binary.read(20)
    if target == 'arm':
        require(header[:6] == b'\x7fELF\x01\x01' and header[18:20] == b'\x28\0', 'Expected ARM ELF')
    else:
        require(header[:4] in (b'\xcf\xfa\xed\xfe', b'\xca\xfe\xba\xbe'), 'Expected native Mach-O')
    dest = root / source.name
    dest.mkdir()
    for path in files:
        out = dest / path.name
        shutil.copyfile(path, out)
        out.chmod(0o755 if path.name == 'AppRun' else 0o644)


def record(folder):
    app, files = load(folder)
    # Decorative art belongs to the launcher. New apps only need a standard icon.
    with Image.open(files[2]) as im:
        require(im.format == 'PNG' and im.size == (256, 256), 'Expected 256px PNG')
        pixels = im.convert('RGBA').resize((66, 66), Image.Resampling.LANCZOS).tobytes()
    category = 'Game' if 'Game' in app.get('Categories', '').split(';') else 'Utility'
    icon=app['Icon']
    if icon in ('orbit-break','wheel-check'):
        category = 'Break the bricks' if icon=='orbit-break' else 'Test the controls'
    elif re.fullmatch(r'[A-Za-z0-9 -]{1,21}', app.get('Comment','')):
        category = app['Comment']
    info = ','.join('{"' + p.name + '",' + array(hashlib.sha256(p.read_bytes()).digest()) + '}'
                    for p in files)
    theme = Path('art') / (app['Icon'] + '.png')
    artwork = 'NULL'
    if theme.is_file():
        with Image.open(theme) as banner:
            require(banner.size == (440, 106), 'Bad banner size')
            data = banner.convert('RGB').quantize(colors=256)
            palette = bytes(data.getpalette()).ljust(768, b'\0')
            artwork = '&(const Banner){' + array(palette) + ',' + array(data.tobytes()) + '}'
    return ('{"' + folder.name + '","' + app['Name'] + '","' + category + '",{' +
            info + '},' + array(pixels) + ',' + artwork + '}')


if __name__ == '__main__':
    root, output = map(Path, sys.argv[1:3])
    target = sys.argv[3]
    for extra in sys.argv[4:]:
        include(Path(extra), root, target)
    folders = sorted(root.glob('*.AppDir'), key=lambda f: (
        0 if f.stem == 'OrbitBreak' else 2 if f.stem == 'WheelCheck' else 1, f.name.lower()))
    require(0 < len(folders) <= 32, 'Bad catalog size')
    items = [record(f) for f in folders]
    output.write_text('static const App builtin[]={\n' + ',\n'.join(items) + '\n};\n')
