"""Sign locally built hosted ARM AppDirs. A signer approves native code, not just artwork."""
from pathlib import Path
import hashlib
import os
import re
import stat
import subprocess
import sys
from PIL import Image
from catalog import load, require

DEFAULT = Path.home() / ('Library/Application Support/Y2 Apps Lab/Signing/owner.pem'
                         if sys.platform == 'darwin' else '.config/y2-apps/owner.pem')
OPENSSL = os.environ.get('OPENSSL', 'openssl')


def openssl(*args):
    return subprocess.check_output([OPENSSL, *args])


def public_key(key):
    mode=key.lstat()
    require(stat.S_ISREG(mode.st_mode) and not mode.st_mode & 0o077 and
            mode.st_uid == os.getuid(), 'Expected a private signing key owned by this user')
    data=openssl('pkey','-in',key,'-pubout','-outform','DER')
    require(len(data)==44 and data[:12]==bytes.fromhex('302a300506032b6570032100'),
            'Expected an Ed25519 key')
    return data[12:]


def prepare(folder, banner_path=None):
    """Create the canonical four-file manifest without reading a private key."""
    app, files=load(folder)
    slug=app['Icon']
    require(re.fullmatch('[a-z0-9-]{1,32}',slug) and folder.name==slug+'.AppDir', folder)
    require(re.fullmatch('[A-Za-z0-9 -]{1,21}', app['Comment']), 'Use a short objective')
    require(files[0].stat().st_size<=1024**2, 'AppRun exceeds the hosted limit')
    header=files[0].read_bytes()[:20]
    require(header[:6]==b'\x7fELF\1\1' and header[16:20]==b'\2\0\x28\0', 'Expected ARM ELF')
    require(files[1].stat().st_size<=2048 and files[2].stat().st_size<=131072,'Asset too large')
    art=folder/'banner.bmp'
    with Image.open(banner_path or Path('art')/(slug+'.png')) as im:
        require(im.size==(440,106), 'Expected a 440 x 106 banner')
        banner=im.convert('RGB').quantize(colors=256)
        banner.putpalette(bytes(banner.getpalette()).ljust(768,b'\0'))
        banner.save(art, format='BMP')
    require(art.stat().st_size==1078+440*106,'Expected an indexed BMP')
    sums=folder/'SHA256SUMS'
    raw=''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n'
                for p in [*files[:3],art]).encode('ascii')
    sums.write_bytes(raw)
    return sums


def sign(folder, key, banner_path=None):
    sums = prepare(folder, banner_path)
    sig=folder/'SHA256SUMS.sig'
    sig.write_bytes(openssl('pkeyutl','-sign','-inkey',key,'-rawin','-in',sums))
    require(len(sig.read_bytes())==64,'Unexpected signature length')
    openssl('pkeyutl','-verify','-inkey',key,'-rawin','-in',sums,'-sigfile',sig)
    print('Signed and verified',folder.name)


if __name__=='__main__':
    source,dest=map(Path,sys.argv[1:])
    key=Path(os.environ.get('Y2_SIGNING_KEY',DEFAULT))
    public=public_key(key)
    dest.write_text('static const unsigned char owner[32]={'+','.join(map(str,public))+'};\n')
    for folder in sorted(source.glob('*.AppDir')):
        sign(folder,key)
