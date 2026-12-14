"""Prepare local files for an existing baseline 322 installation. No device I/O."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import tempfile

from check_profiles import KEEP, audit, check

BOOT = 'aa372ec77edd3393dc2c5f575798dbca442e5002b51c532d2c112dd52ca2cc4b'
PROFILE = 'efb04b860e6a1e907e25d407bdb3f98d29b1da7651b0dbe55a2dd679ddd1e9e3'
ORIGINAL = '6f184b9af401f30d5f8d5d6879d5aa68ee11fc04aeb860147b469d1a5d59c3ef'
SIZE = 512 * 1024 * 1024
IMAGE = 'Y2-Apps-USB-rootfs.ext4.gz'


def digest(path):
    check(path.is_file() and not path.is_symlink(), f'Expected a regular file at {path}')
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def stage(release, lab):
    audit(release)
    report = json.loads((lab / 'comparison.json').read_bytes())
    check(report['baseline'] == 322 and report['firmware'] == '1.0.0-beta.9.3.69'
          and report['original_root_sha256'] == ORIGINAL and report['root_bytes'] == SIZE
          and report['artifact'] == IMAGE, 'Expected a baseline 322 host build')
    check(digest(lab / IMAGE) == report['artifact_sha256'], 'Compressed host checksum mismatch')
    boot = release / 'BOOTIMG.img'
    check(digest(boot) == BOOT, 'Unexpected boot image')
    target = lab.parent / 'local-update'
    check(not target.exists() and not target.is_symlink(), f'Already exists: {target}')
    with tempfile.TemporaryDirectory(dir=lab.parent) as temp:
        folder = Path(temp) / 'files'
        folder.mkdir(mode=0o700)
        out = folder / 'Y2ROOT.img'
        with gzip.open(lab / IMAGE, 'rb') as source, out.open('xb') as dest:
            while chunk := source.read(1024 * 1024):
                check(dest.tell() + len(chunk) <= SIZE, 'Oversized host image')
                dest.write(chunk)
        check(out.stat().st_size == SIZE and digest(out) == report['root_sha256'],
              'Host size or checksum mismatch')
        (folder / 'BOOTIMG.img').write_bytes(boot.read_bytes())
        check(digest(folder / 'BOOTIMG.img') == BOOT, 'Boot copy failed')
        (folder / KEEP).write_bytes((release / KEEP).read_bytes())
        check(digest(folder / KEEP) == PROFILE, 'Unexpected update profile')
        folder.rename(target)
    return target


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('release', type=Path, help='Extracted original first-install directory')
    parser.add_argument('lab', type=Path, help='The lab-usb directory from your own successful rebuild')
    args = parser.parse_args()
    try:
        path = stage(args.release, args.lab)
    except (OSError, ValueError, KeyError, TypeError, EOFError) as error:
        parser.exit(1, f'Staging stopped: {error}\n')
    print(f'Local, unsigned update files in {path.resolve()}')
    print('No player was checked or written. Read Part 1 of docs/play-on-y2.md before continuing.')
