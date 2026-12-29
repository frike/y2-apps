import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

BUILD = Path(__file__).resolve().parents[1] / 'build/y2linux'
IDS = {'frike-' + slug for slug in ('snake', 'maze-escape', 'orbit-break', 'space-courier', 'downhill', 'wheel-check')}
QEMU = ['qemu-arm', '-cpu', 'cortex-a7', '-L', '/usr/arm-linux-gnueabihf']


def check_package():
    folders = list((BUILD / 'Apps').iterdir())
    assert {d.name for d in folders} == IDS
    with zipfile.ZipFile(BUILD / 'Y2-Apps-Beta10.zip') as archive:
        expected = {'START-HERE.txt', 'BUILD-Y2-APPS.txt'}
        for name in expected:
            assert archive.read(name) == (Path(__file__).resolve().parents[1] / 'docs' / name).read_bytes()
        for folder in folders:
            manifest = json.loads((folder / 'manifest.json').read_text())
            assert manifest['id'] == manifest['exec'] == folder.name
            assert manifest['role'] == 'app' and manifest['permissions'] == []
            assert manifest['api'] == 2 and manifest['schema'] == 1
            game = folder.name != 'frike-wheel-check'
            assert manifest['version'] == ('1.1' if game else '1.0')
            assert manifest['description'].endswith('by A.Smalko') == game
            assert (b'by A.Smalko' in (folder / folder.name).read_bytes()) == game
            assert {p.name for p in folder.iterdir()} == {
                folder.name, 'icon.png', 'manifest.json', 'LICENSE-font.txt', 'LICENSE-sdk.txt'
            }
            for path in folder.iterdir():
                name = path.relative_to(BUILD).as_posix()
                assert archive.read(name) == path.read_bytes()
                expected.add(name)
        assert sorted(expected) == sorted(archive.namelist())


def check_app(sdk, app_id):
    binary = BUILD / 'Apps' / app_id / app_id
    project = BUILD / 'src' / app_id
    subprocess.run([*QEMU, binary, '--self-test'], check=True, timeout=15)
    original = subprocess.check_output([*QEMU, binary, '--preview'], timeout=15)
    steps = ('shot start; select; wheel 2; wheel -1; previous; next; wait 150; shot play; '
             'dark; wait 80; shot off; light; wait 80; shot awake; wait 100; shot still; '
             'play; wait 80; shot resumed; back; shot missed; end')
    with tempfile.TemporaryDirectory(dir=BUILD) as temp:
        shots = Path(temp)
        subprocess.run([sys.executable, sdk / 'y2app', 'sim', project, '--shots', shots,
                        '--script', steps], check=True, timeout=90)
        images = {p.stem: p.read_bytes() for p in shots.glob('*.png')}
        assert set(images) == {'start', 'play', 'off', 'awake', 'still', 'resumed'}
        assert images['start'] != images['play'] != images['off']
        assert images['awake'] == images['still'] != images['resumed']
        if app_id != 'frike-wheel-check':
            assert images['play'] != images['awake']
        env = dict(os.environ, Y2_SIM_SCRIPT='shot frame; dark; wait 50; shot black; end',
                   Y2_SIM_SHOTS=temp, ASAN_OPTIONS='detect_leaks=0')
        subprocess.run([project / 'build/sim/app'], env=env, check=True, timeout=5)
        assert (shots / 'black.ppm').read_bytes() == b'P6\n480 360\n255\n' + bytes(480 * 360 * 3)
        assert (shots / 'frame.ppm').read_bytes() == original, app_id
    print(f'{app_id} ARM and simulator frames match. Input, sleep, wake and exit passed.', flush=True)


if __name__ == '__main__':
    check_package()
    for app_id in sorted(IDS):
        check_app(Path(sys.argv[1]).resolve(), app_id)
