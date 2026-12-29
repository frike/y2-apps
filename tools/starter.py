"""Export an allowlisted, standalone game project. Ignore all build directories."""
import argparse
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
NAME = 'y2-game-starter'
ZIP = ROOT / 'starter' / (NAME + '.zip')
EXAMPLE = ('README.md', 'game.c', 'game.py', 'star-catch.desktop', 'icon.png', 'banner.png',
           'preview.png')
SHARED = ('fonts/ChakraPetch-SemiBold.ttf', 'fonts/ChakraPetch-Bold.ttf', 'fonts/ChakraPetch-OFL.txt',
          'src/arcade.h', 'src/arcade.inc', 'src/common.c',
          'src/hosted.c', 'src/pixels.h', 'src/platform.h', 'src/type.h', 'src/pocket.h',
          'src/y2linux.c', 'docs/sdk-license.txt', 'tools/y2linux.py',
          'tools/catalog.py', 'tools/sign.py', 'tools/type.py')


def sources():
    for path in (*EXAMPLE, *SHARED):
        source = (ROOT / 'starter' if path in EXAMPLE else ROOT) / path
        if source.is_symlink() or not source.resolve().is_relative_to(ROOT):
            raise ValueError(f'Unexpected file location for {path}')
        yield NAME + '/' + path, source.read_bytes()


def check():
    with ZipFile(ZIP) as archive:
        expected = dict(sources())
        if archive.namelist() != list(expected) or archive.testzip() is not None:
            raise ValueError('Invalid starter archive')
        for path, data in expected.items():
            if archive.read(path) != data:
                raise ValueError(f'Stale download. Rebuild {path} with tools/starter.py')
    print(f'{len(expected)} starter files match their sources')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    if not parser.parse_args().check:
        with ZipFile(ZIP, 'w') as archive:
            for name, data in sources():
                info = ZipInfo(name)
                info.external_attr = 0o100644 << 16
                archive.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)
    check()
