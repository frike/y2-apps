import gzip
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import stage_update as update


class StagingTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        self.release, self.lab = root / 'original', root / 'lab-usb'
        self.release.mkdir()
        self.lab.mkdir()
        self.output = root / 'local-update'
        self.raw = b'local system'
        self.image = self.lab / update.IMAGE
        self.image.write_bytes(gzip.compress(self.raw))
        self.boot = self.release / 'BOOTIMG.img'
        self.boot.write_bytes(b'original boot')
        self.profile = self.release / update.KEEP
        self.profile.write_bytes(b'preserve')
        self.report = dict(baseline=322, firmware='1.0.0-beta.9.3.69',
                           original_root_sha256=update.ORIGINAL, root_bytes=len(self.raw),
                           artifact=update.IMAGE, artifact_sha256=update.digest(self.image),
                           root_sha256=hashlib.sha256(self.raw).hexdigest())
        fake = patch.multiple(update, BOOT=update.digest(self.boot), SIZE=len(self.raw),
                              PROFILE=update.digest(self.profile), audit=lambda path: None)
        fake.start()
        self.addCleanup(fake.stop)

    def stage(self):
        (self.lab / 'comparison.json').write_text(json.dumps(self.report))
        return update.stage(self.release, self.lab)

    def test_existing_files_stay_intact(self):
        (self.release / 'Y2DATA.img').write_bytes(b'data')
        self.assertEqual(self.stage(), self.output)
        self.assertEqual({p.name for p in self.output.iterdir()},
                         {'BOOTIMG.img', update.KEEP, 'Y2ROOT.img'})
        self.assertEqual((self.output / 'Y2ROOT.img').read_bytes(), self.raw)
        with self.assertRaises(ValueError):
            self.stage()

    def test_wrong_version_and_hashes(self):
        for key in ('baseline', 'artifact', 'root_bytes', 'original_root_sha256',
                    'artifact_sha256', 'root_sha256'):
            with self.subTest(key=key), patch.dict(self.report, {key: 'wrong'}):
                with self.assertRaises(ValueError):
                    self.stage()
                self.assertFalse(self.output.exists())

    def test_bad_inputs(self):
        for path in (self.image, self.boot, self.profile):
            data = path.read_bytes()
            path.write_bytes(b'changed')
            with self.assertRaises(ValueError):
                self.stage()
            self.assertFalse(self.output.exists())
            path.write_bytes(data)

    def test_wrong_length(self):
        for raw in (self.raw[:-1], self.raw + b'!'):
            self.image.write_bytes(gzip.compress(raw))
            self.report.update(artifact_sha256=update.digest(self.image),
                               root_sha256=hashlib.sha256(raw).hexdigest())
            with self.assertRaises(ValueError):
                self.stage()
            self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
