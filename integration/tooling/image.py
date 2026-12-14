"""Build and compare a new regular ext4 file inside an offline container. No device I/O."""
import gzip, hashlib, json, os, re, shutil, stat, subprocess, sys, tempfile
from pathlib import Path
assert sys.flags.optimize == 0
build = Path('/build')
source = build/'orig.img'
client = Path('/apps/build/usb')
release = Path('/release/manifest.json')
staged = build/'lab-usb'
target = build/'reborn/target/armv7-unknown-linux-gnueabihf/release/reborn'
assert source.is_file() and not source.is_symlink() and source.stat().st_size==536870912
def digest(file):
    with file.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()
original_hash = '6f184b9af401f30d5f8d5d6879d5aa68ee11fc04aeb860147b469d1a5d59c3ef'
assert digest(release)=='e002724331eb89baed6829d47a6a2509924d705cb4b40e4632439866bb6d8782'
assert digest(source)==original_hash==json.loads(release.read_bytes())['payloads']['rootfs']['raw_sha256']
expected={'y2-start','y2-apps','OFL.txt'}
for folder,stem in [('OrbitBreak','orbit-break'),('WheelCheck','wheel-check')]:
    expected.update('Apps/'+folder+'.AppDir/'+file for file in ('AppRun','.DirIcon',stem+'.png',stem+'.desktop'))
assert {p.relative_to(client).as_posix() for p in client.rglob('*') if not p.is_dir()}==expected
assert not any(p.is_symlink() for p in client.rglob('*'))
staged.mkdir(exist_ok=True)
assert not staged.is_symlink()
def run(*args):
    p=subprocess.run(args,capture_output=True,text=True)
    if p.returncode:
        print(p.stdout,p.stderr)
        p.check_returncode()
    return p.stdout+p.stderr
def check(image):
    result=run('e2fsck','-fn',image)
    print(image.name,'PASS e2fsck -fn',result.splitlines()[-2],flush=True)
def extract(image,into):
    into.mkdir()
    log=run('debugfs','-R',f'rdump / {into}',image)
    for line in log.splitlines():
        # This container has no chown capability. The original owner IDs are checked on-image.
        if not (line.startswith('debugfs ') or 'Operation not permitted while changing ownership' in line):
            raise RuntimeError(line)
def tree(root):
    files={}
    for path in root.rglob('*'):
        mode=path.lstat().st_mode
        key='/'+path.relative_to(root).as_posix()
        data=os.readlink(path) if path.is_symlink() else digest(path) if stat.S_ISREG(mode) else None
        files[key]=(mode,data)
    return files
with tempfile.TemporaryDirectory(dir='/tmp',prefix='lab-') as name:
    scratch=Path(name)
    check(source)
    raw=scratch/'experimental.ext4'
    shutil.copyfile(source,raw)
    assert raw.is_file() and not raw.is_symlink() and not os.path.samefile(raw,source)
    orig=scratch/'official'
    new=scratch/'modified'
    extract(source,orig)
    prev=tree(orig)
    scope='/usr/libexec/y2-apps'
    assert scope not in prev
    binary=scratch/'reborn'
    run('arm-linux-gnueabihf-strip','--strip-unneeded','-o',binary,target)
    outputs={'/usr/bin/reborn':binary}
    outputs.update({scope+'/'+name:client/name for name in sorted(expected)})
    dirs=[scope,scope+'/Apps',scope+'/Apps/OrbitBreak.AppDir',scope+'/Apps/WheelCheck.AppDir']
    cmd=[]
    modes={}
    for path in dirs:
        cmd.append('mkdir '+path)
        modes[path]=0o40755
    # This command list is only given to debugfs against the fresh scratch file.
    cmd.append('rm /usr/bin/reborn')
    for path,host in outputs.items():
        cmd.append(f'write {host} {path}')
        modes[path]=0o100755 if host.name in {'AppRun','y2-start','y2-apps','reborn'} else 0o100644
    for path,mode in modes.items():
        for key,val in [('mode','0%o'%mode),('uid',0),('gid',0)]:
            cmd.append(f'set_inode_field {path} {key} {val}')
    script=scratch/'inject'
    script.write_text('\n'.join(cmd)+'\n')
    log=run('debugfs','-w','-f',script,raw)
    (build/'ext4-usb.log').write_text(log)
    for line in log.splitlines():
        if line.strip() and not line.startswith(('debugfs ', 'debugfs:', 'Allocated inode:')):
            raise RuntimeError(repr(line[:220]))
    check(raw)
    extract(raw,new)
    current=tree(new)
    changed=sorted(k for k in prev if current.get(k)!=prev[k])
    added=sorted(set(current)-set(prev))
    assert changed==['/usr/bin/reborn'],changed
    assert set(added)==set(modes)-set(changed),added
    for path,mode in modes.items():
        assert current[path][0]==mode,(path,oct(current[path][0]))
        if path in outputs: assert current[path][1]==digest(outputs[path]),path
        info=run('debugfs','-R','stat '+path,raw)
        assert re.search(r'User:\s*0\s+Group:\s*0\b',info),info[:150]
    print('Tree comparison PASS',len(prev)-len(changed),'unchanged entries,',changed, 'replaced,',len(added),'added')
    print('Payload readback PASS',len(outputs),'SHA-256 digests, permissions and ownership verified')
    print('Settings round trip with final binary')
    Path('/tmp/ref').symlink_to(orig)
    run_test=run('python3','-u','/build/roundtrip.py',new/'usr/bin/reborn')
    print(run_test,flush=True)
    (staged/'session-checks.txt').write_text(run_test)
    for p in (orig,new):
        runner=['qemu-arm','-cpu','cortex-a7','-E','LD_BIND_NOW=1',p/'lib/ld-linux-armhf.so.3','--inhibit-cache','--library-path',f'{p}/lib:{p}/usr/lib']
        exe=p/'usr/bin/reborn'
        metadata=run('readelf','-d',exe)
        libs=sorted(re.findall(r'NEEDED.*?\[(.*?)\]',metadata))
        defaults=run(*runner,exe,'--default-settings')
        if p==orig: ref_defaults,ref_libs=defaults,libs
        else: assert defaults==ref_defaults and libs==ref_libs
    print('Settings defaults and',len(libs),'direct library dependencies identical')
    packed=scratch/'Y2-Apps-USB-rootfs.ext4.gz'
    value=digest(raw)
    with gzip.GzipFile(str(packed),'wb',mtime=0,compresslevel=6) as out, raw.open('rb') as data:
        shutil.copyfileobj(data,out,1024*1024)
    with gzip.open(packed,'rb') as check_gz:
        assert hashlib.file_digest(check_gz,'sha256').hexdigest()==value
    assert digest(source)==original_hash
    result=dict(kind='Unsigned local experiment for offline evaluation',firmware='1.0.0-beta.9.3.69',baseline=322,
      original_root_sha256=original_hash,root_sha256=value,root_bytes=raw.stat().st_size,artifact=packed.name,
      artifact_sha256=digest(packed),artifact_bytes=packed.stat().st_size,
      hardware_tested=False,ota_tested=False,unchanged_tree_entries=len(prev)-1,changed=changed,added=added,
      files={k:{'sha256':current[k][1],'mode':oct(current[k][0]),'owner':'0:0'} for k in outputs},
      official_reborn_sha256=prev['/usr/bin/reborn'][1],libraries=libs,session_schema=json.loads(defaults)['session_schema'])
    shutil.copyfile(packed,staged/packed.name)
    (staged/'comparison.json').write_text(json.dumps(result,indent=2,sort_keys=True)+'\n')
    print(packed.name,packed.stat().st_size,'bytes',digest(packed),'compressed and verified')
