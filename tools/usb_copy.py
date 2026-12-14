"""Verify every signature before opening the MTP session."""
import argparse, hashlib, subprocess, re, os
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('action',choices=['copy','verify'])
p.add_argument('folders',type=Path,nargs='+')
p.add_argument('--helper',type=Path,required=True)
p.add_argument('--public-key',type=Path,default=Path.home()/'Library/Application Support/Y2 Apps Lab/Signing/owner.pub')
cfg=p.parse_args()
root=cfg.folders[0].resolve().parent
ids=[]
for folder in cfg.folders:
    if folder.is_symlink() or folder.resolve().parent!=root or not re.fullmatch('[a-z0-9-]{1,32}[.]AppDir',folder.name):
        raise SystemExit('Pass regular AppDirs from a single Apps folder.')
    slug=folder.stem
    names=['AppRun',slug+'.desktop',slug+'.png','banner.bmp']
    if any((folder/f).is_symlink() or not (folder/f).is_file() or (folder/f).stat().st_size>1048576 for f in [*names,'SHA256SUMS','SHA256SUMS.sig']):
        raise SystemExit('Missing or oversized game file')
    sums=folder/'SHA256SUMS'
    raw=''.join(f'{hashlib.sha256((folder/name).read_bytes()).hexdigest()}  {name}\n' for name in names).encode('ascii')
    if sums.read_bytes()!=raw: raise SystemExit('Package checksum mismatch')
    subprocess.run([os.environ.get('OPENSSL','openssl'),'pkeyutl','-verify','-pubin','-inkey',cfg.public_key,
                    '-rawin','-in',sums,'-sigfile',folder/'SHA256SUMS.sig'],check=True)
    ids.append(slug)
subprocess.run([cfg.helper.resolve(),cfg.action,*ids],cwd=root,check=True)
