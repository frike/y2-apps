import argparse
import configparser
import json
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build/y2linux'
GAME_VERSION = '1.1'
SHARED = ('platform.h', 'common.c', 'y2linux.c', 'pixels.h', 'type.h', 'pocket.h')


def apps():
    for folder in ('wheel', 'snake', 'downhill', 'maze', 'courier', 'orbit'):
        source = ROOT / 'apps' / folder
        entry, = source.glob('*.desktop')
        yield source, entry, 'frike-' + entry.stem, '1.0' if folder == 'wheel' else GAME_VERSION


def project(app, entry, icon, glyphs, arcade, version='1.0', credit=''):
    config = configparser.ConfigParser(interpolation=None)
    config.read(entry, encoding='utf-8')
    info = config['Desktop Entry']
    manifest = {
        'schema': 1, 'id': app.name, 'name': info['Name'], 'version': version,
        'api': 2, 'role': 'app', 'exec': app.name, 'description': info['Comment'] + credit,
        'permissions': [],
    }
    app.mkdir(parents=True)
    for name in SHARED + (('arcade.h', 'arcade.inc') if arcade else ()):
        shutil.copyfile(ROOT / 'src' / name, app / name)
    for name in ('glyphs.h', 'titles.h'):
        shutil.copyfile(glyphs / name, app / name)
    shutil.copyfile(icon, app / 'icon.png')
    shutil.copyfile(ROOT / 'fonts/ChakraPetch-OFL.txt', app / 'LICENSE-font.txt')
    shutil.copyfile(ROOT / 'docs/sdk-license.txt', app / 'LICENSE-sdk.txt')
    (app / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    (app / 'screenshots.txt').write_text('shot start\nselect\nwheel 2\nwait 240\nshot play\nend\n')


def prepare():
    BUILD.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD) as temp:
        work = Path(temp)
        subprocess.run([sys.executable, 'tools/type.py', work / 'glyphs.h'], cwd=ROOT, check=True)
        for source, entry, app_id, version in apps():
            app = work / 'src' / app_id
            project(app, entry, entry.with_suffix('.png'), work, arcade=source.name not in ('wheel', 'orbit'),
                    version=version, credit='' if source.name == 'wheel' else ' · by A.Smalko')
            for path in source.iterdir():
                if path.suffix in ('.c', '.h', '.inc'):
                    shutil.copyfile(path, app / path.name)
        replace(work / 'src', BUILD / 'src')
    print(f'SDK projects in {BUILD / "src"}')


def replace(source, target):
    if target.exists():
        target.rename(source.with_name('.previous'))
    source.rename(target)


def pack(sdk):
    tool = sdk.resolve() / 'y2app'
    if not tool.is_file():
        raise SystemExit('Pass the Y2Linux sdk directory containing y2app.')
    if not (BUILD / 'src').is_dir():
        raise SystemExit('Run python3 tools/y2linux.py prepare first.')
    with tempfile.TemporaryDirectory(dir=BUILD) as temp:
        work = Path(temp)
        bundle = work / 'Y2-Apps-Beta10.zip'
        with zipfile.ZipFile(bundle, 'w') as archive:
            for name in ('START-HERE.txt', 'BUILD-Y2-APPS.txt'):
                archive.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)),
                                 (ROOT / 'docs' / name).read_bytes(), zipfile.ZIP_DEFLATED)
            for _, _, app_id, version in apps():
                project = BUILD / 'src' / app_id
                subprocess.run([sys.executable, tool, 'pack', project], check=True)
                out = project / 'build'
                shutil.copytree(out / app_id, work / 'Apps' / app_id)
                with zipfile.ZipFile(out / f'{app_id}-{version}.zip') as package:
                    for entry in package.infolist():
                        archive.writestr(entry, package.read(entry))
        replace(work / 'Apps', BUILD / 'Apps')
        bundle.replace(BUILD / bundle.name)
    print(f'Copy the folders inside {BUILD / "Apps"} to Apps on the player.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('prepare')
    commands.add_parser('pack').add_argument('sdk', type=Path)
    args = parser.parse_args()
    if args.command == 'prepare':
        prepare()
    else:
        pack(args.sdk)
