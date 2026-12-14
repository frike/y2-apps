"""Cross-check the USB thumbnail decoder on Mac with the same six icons."""
import ctypes
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from PIL import Image


def check(f):
    for path in sorted(Path('apps').glob('*/*.png')):
        raw = path.read_bytes()
        dest = ctypes.create_string_buffer(84 * 84 * 4)

        def decode(data, size=len(dest)):
            return f(ctypes.create_string_buffer(data), len(data), dest, size)

        assert not decode(raw[:-1]) and not decode(raw, len(dest) - 1)
        damaged = bytearray(raw)
        damaged[len(raw) // 2] ^= 1
        assert not decode(bytes(damaged))
        assert decode(raw)
        with Image.open(path) as image:
            source = image.convert('RGBA').load()
            for y in range(84):
                for x in range(84):
                    patch = [source[2 + 3*x + i, 2 + 3*y + j] for i in range(3) for j in range(3)]
                    alpha = sum(p[3] for p in patch)
                    rgb = [(sum(p[k]*p[3] for p in patch) + alpha//2) // max(1, alpha)
                           for k in range(3)]
                    start = (y*84 + x)*4
                    assert dest[start:start+4] == bytes([*rgb, (alpha+4)//9]), (path, x, y)
        print(path.name, 'OK')


if __name__ == '__main__':
    assert sys.flags.optimize == 0
    zig = ['zig'] if shutil.which('zig') else [os.environ.get('ZIG_PYTHON', sys.executable), '-m', 'ziglang']
    with tempfile.TemporaryDirectory() as temp:
        obj = Path(temp) / 'icons.o'
        lib = Path(temp) / 'icons.dylib'
        subprocess.run([*zig, 'build-obj', 'src/hash.zig', '-fPIC', '-O', 'ReleaseSmall',
                        f'-femit-bin={obj}'], check=True)
        subprocess.run(['cc', '-dynamiclib', obj, '-o', lib], check=True)
        decoder = ctypes.CDLL(str(lib)).app_icon
        decoder.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t]
        decoder.restype = ctypes.c_int
        check(decoder)
