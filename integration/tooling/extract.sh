set -eu
mkdir -p captures
bash local.sh 'gzip -dc lab-usb/Y2-Apps-USB-rootfs.ext4.gz > /tmp/packed.img
sha256sum /tmp/packed.img
e2fsck -fn /tmp/packed.img
mkdir -p /build/extracted-usb
debugfs -R "rdump /usr/libexec/y2-apps /build/extracted-usb" /tmp/packed.img
debugfs -R "dump -p /usr/bin/reborn /build/extracted-usb/reborn" /tmp/packed.img
python3 - <<"PY"
import json,hashlib
from pathlib import Path
receipt=json.loads(Path("lab-usb/comparison.json").read_text())
assert hashlib.file_digest(open("/tmp/packed.img","rb"),"sha256").hexdigest()==receipt["root_sha256"]
for p,meta in receipt["files"].items():
    disk=Path("extracted-usb")/p.split("/",3)[-1]
    assert hashlib.file_digest(disk.open("rb"),"sha256").hexdigest()==meta["sha256"]
    assert oct(disk.stat().st_mode)==meta["mode"],(p,oct(disk.stat().st_mode),meta["mode"])
print("Post-compression extraction matches all files and modes.")
PY'
