set -eu
mkdir -p /tmp/ref
debugfs -R 'rdump / /tmp/ref' orig.img >/tmp/ext.log 2>&1
head -8 /tmp/ext.log
ls -ld /tmp/ref/lib /tmp/ref/usr/lib /tmp/ref/lib/ld*; readelf -d /tmp/ref/usr/bin/reborn | grep NEEDED
mkdir -p stock-lib
python3 - <<'PY'
import os,re,shutil,subprocess
from pathlib import Path
for base in ('/tmp/ref/usr/lib','/tmp/ref/lib'):
 if Path(base).is_symlink(): continue
 for p in Path(base).glob('*.so*'):
  if p.is_symlink() or not p.is_file(): continue
  x=re.search(r'SONAME.*?\[(.*?)\]',subprocess.run(['readelf','-d',str(p)],capture_output=True,text=True).stdout)
  if not x: continue
  name=x.group(1)
  if '/' in name: continue
  file=Path('stock-lib')/name
  shutil.copy(p,file)
  if '.so.' in name:
   alias=Path('stock-lib')/(name.split('.so.')[0]+'.so')
   if not alias.exists():alias.symlink_to(name)
PY
ls stock-lib/*blk* stock-lib/*libc.so* stock-lib/*ld-linux*
qemu-arm -cpu cortex-a7 -L /tmp/ref -E LD_LIBRARY_PATH=/lib:/usr/lib -E LD_BIND_NOW=1 /tmp/ref/usr/bin/reborn --version
