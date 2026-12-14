from pathlib import Path
import concurrent.futures, subprocess, hashlib, tomllib,sys
m=tomllib.loads(Path('rust.toml').read_text())
def get(p):
    host='armv7-unknown-linux-gnueabihf' if p=='arm' else sys.argv[1]
    d=m['pkg']['rust-std' if p=='arm' else p]['target'][host]
    url=d['xz_url']
    assert url.startswith('https://static.rust-lang.org/dist/2026-10-01/')
    dst=Path('downloads')/url.split('/')[-1]
    if not dst.exists() or hashlib.sha256(dst.read_bytes()).hexdigest()!=d['xz_hash']:
        subprocess.run(['curl','-fsSL','--retry','2','--max-time','120','-o',dst,url],check=True)
    assert hashlib.sha256(dst.read_bytes()).hexdigest()==d['xz_hash']
    print(dst,'verified',flush=True)
Path('downloads').mkdir(exist_ok=True)
with concurrent.futures.ThreadPoolExecutor(5) as pool:list(pool.map(get,['rustc','cargo','rust-std','arm','rustfmt-preview','clippy-preview']))
