from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import tomllib
import unittest

ROOT = Path(__file__).resolve().parents[1]


class PrepareTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix='y2 build ')
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for name in ('integration/prepare.sh', 'integration/tooling/linker',
                     'integration/tooling/Dockerfile', 'integration/tooling/rust.toml', 'tools/build.sh'):
            target = self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, target)
        self.bin = self.root / 'bin'
        self.bin.mkdir()
        for name in ('cp', 'dirname', 'grep', 'mkdir', 'mktemp', 'shasum'):
            (self.bin / name).symlink_to(shutil.which(name))
        for name in ('git', 'curl', 'unzip'):
            self.stub(name, 'exit 99')
        self.stub('uname', 'if [ "$1" = -s ]; then echo "$OS"; else echo "$CPU"; fi')
        self.stub('openssl', 'echo "OpenSSL 3.0"')
        self.stub('docker', '''
case "$1 $2" in
    "info --format") echo "$ENGINE" ;;
    "image inspect") [ "$3" = y2-local-cross:322 ] && echo "$IMAGE" ;;
    "build -t") exit 0 ;;
    *) exit 99 ;;
esac''')
        self.stub('python3', '''
case "$1 $2" in
    "-c "*) exec "$PYTHON" "$@" ;;
    "-m venv") mkdir -p "$3/bin"; echo "export VIRTUAL_ENV=$3" > "$3/bin/activate" ;;
    "-m pip") exit 0 ;;
    "fetch_rust.py "*) echo "Rust host $2"; exit 42 ;;
    *) exit 99 ;;
esac''')

    def stub(self, name, body):
        path = self.bin / name
        path.write_text('#!/bin/sh\n' + body + '\n')
        path.chmod(0o755)

    def prepare(self, *args, system='Linux', cpu='x86_64', image='amd64', engine='linux'):
        env = dict(PATH=str(self.bin), HOME=str(self.root), PYTHON=sys.executable,
                   OPENSSL='openssl', OS=system, CPU=cpu, IMAGE=image, ENGINE=engine)
        return subprocess.run([shutil.which('bash'), 'integration/prepare.sh', *args],
                              cwd=self.root, env=env, text=True, capture_output=True)

    def test_check_only(self):
        for system, cpu in [('Linux', 'x86_64'), ('Linux', 'aarch64'),
                            ('Darwin', 'arm64'), ('Darwin', 'x86_64')]:
            result = self.prepare('--check', system=system, cpu=cpu)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn('No update was built.', result.stdout)
            self.assertFalse((self.root / 'build').exists())

    def test_preflight_stops(self):
        for opt in [dict(system='MINGW64_NT'), dict(cpu='i686'), dict(engine='windows')]:
            self.assertNotEqual(self.prepare('--check', **opt).returncode, 0)
        self.assertNotEqual(self.prepare('--unknown').returncode, 0)
        (self.root / 'integration/tooling/linker').chmod(0o644)
        self.assertIn('non-executable', self.prepare('--check').stderr)
        self.assertFalse((self.root / 'build').exists())

    def test_rust_matches_container(self):
        manifest = tomllib.loads((self.root / 'integration/tooling/rust.toml').read_text())
        for image, host in [('arm64', 'aarch64-unknown-linux-gnu'), ('amd64', 'x86_64-unknown-linux-gnu')]:
            result = self.prepare(image=image)
            self.assertEqual(result.returncode, 42, result.stderr)
            self.assertIn('Rust host ' + host, result.stdout)
            for package in ('rustc', 'cargo', 'rust-std', 'rustfmt-preview', 'clippy-preview'):
                self.assertIn(host, manifest['pkg'][package]['target'])
        self.assertIn('Expected an arm64 or amd64', self.prepare(image='386').stderr)


if __name__ == '__main__':
    unittest.main()
