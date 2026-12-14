"""Start upstream, lab and upstream again on one disposable data directory."""
import hashlib, json, os, socket, sqlite3, subprocess, sys, tempfile, time, wave
from pathlib import Path
assert sys.flags.optimize == 0
root=Path('/tmp/ref')
reference=root/'usr/bin/reborn'
lab=Path(sys.argv[1])
runner=['qemu-arm','-cpu','cortex-a7','-L',str(root),'-E','LD_LIBRARY_PATH=/lib:/usr/lib','-E','LD_BIND_NOW=1']
def request(command):
    with socket.socket(socket.AF_UNIX) as s:
        s.settimeout(8)
        # A Unix socket filename can exist between bind and listen.
        deadline=time.monotonic()+3
        while True:
            try:
                s.connect(str(sock))
                break
            except (FileNotFoundError, ConnectionRefusedError):
                if time.monotonic()>=deadline: raise
                time.sleep(.025)
        s.sendall(json.dumps(dict(version=1,id=1,command=dict(op=command))).encode()+b'\n')
        response=json.loads(s.makefile('rb').read())
        assert response['ok'],response
        return response['result']
def run(binary,label,scan=False):
    sock.unlink(missing_ok=True)
    proc=subprocess.Popen([*runner,str(binary),'--headless','--socket',str(sock),'--data-dir',str(data),'--music-dir',str(music)])
    try:
        until=time.monotonic()+15
        while not sock.is_socket():
            assert time.monotonic()<until and proc.poll() is None, (label,proc.poll())
            time.sleep(.05)
        if scan: request('scan')
        for n in range(50):
            status=request('status')
            lib=status['library']
            if not lib['scanning'] and lib['tracks_loaded']==1: break
            time.sleep(.12)
        print(label,status['build_id'],lib, 'headless',status['graphics']['headless'],flush=True)
        assert not lib['error'] and lib['tracks_loaded']==1,lib
        assert status['graphics']['headless']
    finally:
        if proc.poll() is None: proc.terminate()
        try: rc=proc.wait(12)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
            raise
    assert rc == 0,(label,rc)
    assert not list(data.rglob('*.rejected-*'))
    with sqlite3.connect(f"file:{data}/library.db?mode=ro",uri=True) as db:
        assert db.execute('pragma integrity_check').fetchall()==[('ok',)]
        tables=db.execute("select name from sqlite_master where type='table' order by name").fetchall()
        assert ('tracks',) in tables,tables
        ids=db.execute('SELECT id FROM tracks ORDER BY id').fetchall()
        assert len(ids)==1
    state=json.loads(saved.read_bytes())
    assert state['schema']==3
    return state,ids
with tempfile.TemporaryDirectory() as d:
    base=Path(d)
    data, music, sock=base/'player',base/'music',base/'control.sock'
    saved=data/'state/session.json'
    music.mkdir()
    with wave.open(str(music/'Fixture.wav'),'wb') as audio:
        audio.setparams((1,2,44100,0,'NONE','not compressed'))
        audio.writeframes(bytes(44100*2*12))
    state,orig_ids=run(reference,'stock',True)
    fields=dict(volume=37,brightness=68,balance=3,
                home_order=['radio','music','search','playlists'],
                home_hidden=['videos'],home_pins=['albums'])
    state['model']['settings'].update(fields)
    saved.write_text(json.dumps(state))
    before,_=run(reference,'stock with saved settings')
    settings=before['model']['settings']
    assert all(settings[k]==v for k,v in fields.items()),{k:settings[k] for k in fields}
    for executable,label in ((lab,'experimental'), (reference,'back to stock')):
        state,ids=run(executable,label)
        after=state['model']['settings']
        diff=[k for k in set(after)|set(settings) if after.get(k)!=settings.get(k)]
        assert after==settings and ids==orig_ids,(diff,ids,orig_ids)
        print(label,'PASS',len(after),'settings match, SQLite OK, same test track ID, schema 3, no rejected sessions')
    # A user can move Games or hide it. Older builds should preserve the unknown key.
    settings=state['model']['settings']
    settings['home_order'].insert(1,'y2_apps')
    settings['home_hidden'].append('y2_apps')
    saved.write_text(json.dumps(state))
    for binary,label in ((lab,'custom Home'),(reference,'stock after customization'),(lab,'restored Home')):
        restored,ids=run(binary,label)
        assert restored['model']['settings']==settings and ids==orig_ids, label
        print(label,'PASS Games visibility and order preserved, SQLite OK')
