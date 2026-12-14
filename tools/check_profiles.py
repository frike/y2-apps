"""Offline inspection for the Y2Linux Beta 9.3.69 distribution. No device I/O."""
from pathlib import Path
import hashlib
import json
import re
import sys

FULL = 'MT6582_Android_scatter.txt'
KEEP = 'MT6582_preserve_data_scatter.txt'
KNOWN_MANIFEST = '81b50f2fa51d3de10ddd500d389c70bb2f76716d154eb5be47cac87fa7adf497'


def check(ok, msg):
    if not ok:
        raise ValueError(msg)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def entries(raw):
    blocks = re.split(r'(?m)^- partition_index:', raw.decode())[1:]
    result = {}
    for block in blocks:
        pairs = re.findall(r'(?m)^[ \t]+([a-z_]+):[ \t]+(\S+)', block)
        item = dict(pairs)
        name = item['partition_name']
        check(len(item) == len(pairs) and name not in result, 'duplicate fields')
        check(item['is_download'] in ['true', 'false'], 'unexpected flag')
        result[name] = item
    check(len(result) == 21, 'partition count')
    return result


def selection(items):
    return {k for k, v in items.items() if v['is_download'] == 'true'}


def require_system_only(items):
    check(selection(items) == {'BOOTIMG', 'ANDROID'}, 'not system-only')
    check(items['BOOTIMG']['file_name'] == 'BOOTIMG.img' and
          items['ANDROID']['file_name'] == 'Y2ROOT.img', 'unexpected image mapping')


def audit(root):
    checksums = {name: h for h, name in (line.split(None, 1)
                 for line in (root / 'SHA256SUMS').read_text().splitlines() if line)}

    def get(name):
        p = root / name
        check(p.is_file() and not p.is_symlink() and p.stat().st_size <= 1024**2, name)
        data = p.read_bytes()
        check(sha(data) == checksums[name], 'bad checksum for ' + name)
        return data

    raw = get('manifest.json')
    check(sha(raw) == KNOWN_MANIFEST, 'not the original local release manifest')
    m = json.loads(raw)
    print('Release', m['release_version'], 'sequence', m['update_sequence'])
    print('Y2Linux', m['build_git_commit'])
    print('Reborn', m['reborn_source_commit'])
    print('Original package has an owner key:', bool(m['debug_access']['authorized_public_key_sha256']))
    profiles = {}
    for name in (FULL, KEEP):
        blob = get(name)
        profile = m['profiles'][name]
        check(sha(blob) == profile['sha256'], 'manifest mismatch')
        rows = entries(blob)
        check(selection(rows) == set(profile['selected_partitions']), 'selection mismatch')
        profiles[name] = rows
        print(name, 'selected', ', '.join(k for k in rows if k in selection(rows)))
    a, b = profiles[FULL], profiles[KEEP]
    check(set(a) == set(b), 'partition names differ')
    check(selection(a) == {'BOOTIMG','RECOVERY','ANDROID','USRDATA'}, 'unexpected first install')
    require_system_only(b)
    fields = ['linear_start_addr', 'physical_start_addr', 'partition_size', 'region']
    for k in a:
        check(all(a[k][f] == b[k][f] for f in fields), 'layout changed: ' + k)
    print('All 21 partition positions, sizes and regions agree between profiles.')
    addressing = json.loads(get('metadata/storage-addressing.json'))
    plan = json.loads(get('metadata/readback-plan.json'))
    check(m['storage_addressing'] == addressing, 'address contract')
    targets = {p['partition']: p for p in plan['target_readbacks']}
    extents = {}
    for payload in m['payloads']:
        k = payload['target_partition']
        r = targets[k]
        x = b[k]
        start, size = int(x['physical_start_addr'], 0), int(x['partition_size'], 0)
        check(x['region'] == r['region'] == 'EMMC_USER', 'wrong storage region')
        check(start == payload['absolute_start_bytes'] == r['stock_logical_start_bytes'], k)
        check(size == payload['maximum_size_bytes'] == r['size_bytes'], k)
        check(payload['raw']['size_bytes'] <= size, 'oversized payload')
        physical = start + addressing['logical_to_native_user_offset_sectors'] * addressing['logical_sector_bytes']
        check(physical == r['physical_start_bytes'] == addressing['targets'][k]['native_user_start_bytes'], k)
        extents[k] = (physical, physical + size)
    data_start, data_end = extents['USRDATA']
    check(data_end - data_start == 800 * 1024**2, 'unexpected data length')
    check(all(extents[k][1] <= data_start for k in selection(b)), 'overlaps settings')
    print('The system-only profile excludes the full 800 MiB Y2DATA range, RECOVERY and media.')
    for bad in [a, {**b, 'USRDATA': {**b['USRDATA'], 'is_download': 'true'}},
                {**b, 'ANDROID': {**b['ANDROID'], 'file_name': 'Y2DATA.img'}}]:
        try:
            require_system_only(bad)
        except ValueError:
            continue
        raise ValueError('negative test failed')
    print('Guard rejected the first-install profile, an added data write and a wrong image mapping.')
    print('Scope: package metadata only. No device, image payload or real readback tested.')


if __name__ == '__main__':
    audit(Path(sys.argv[1]))
