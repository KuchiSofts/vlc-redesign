# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
"""Applies a .vrdelta to a copy of VLC Redesign (see make-delta.py), as the
app does, to check a release's deltas before publishing them.

  python apply-delta.py <delta> <folder of the old version> [--check <folder of the new version>]

Every new file is checked against its SHA-256 before the folder is
changed; --check also compares each result with the new release's file.
"""
import hashlib, json, os, struct, sys, zlib


def quncompress(block):
    size = struct.unpack('>I', block[:4])[0]
    data = zlib.decompress(block[4:])
    assert len(data) == size, 'bad block size'
    return data


BLOCK = 4096
ZEROS = bytes(BLOCK)


def bspatch(old, control, diff, extra, size):
    new = bytearray(size)
    newpos = oldpos = di = ei = 0
    for i in range(0, len(control), 24):
        x, y, z = struct.unpack_from('<qqq', control, i)
        if x < 0 or y < 0 or newpos + x + y > size:
            raise ValueError('corrupt patch')
        # x bytes: the old ones plus the difference (a block of the old file
        # with no difference is copied as it is: most of them, and a byte at
        # a time took a minute for the Qt plugin's 58 MB)
        for k in range(0, x, BLOCK):
            n = min(BLOCK, x - k)
            d = diff[di + k:di + k + n]
            if 0 <= oldpos + k and oldpos + k + n <= len(old):
                o = old[oldpos + k:oldpos + k + n]
                if d == ZEROS[:n]:
                    new[newpos + k:newpos + k + n] = o
                else:
                    new[newpos + k:newpos + k + n] = bytes((a + b) & 0xFF for a, b in zip(d, o))
            else:
                for j in range(n):
                    o = old[oldpos + k + j] if 0 <= oldpos + k + j < len(old) else 0
                    new[newpos + k + j] = (d[j] + o) & 0xFF
        newpos += x
        oldpos += x
        di += x
        new[newpos:newpos + y] = extra[ei:ei + y]
        newpos += y
        ei += y
        oldpos += z
    if newpos != size:
        raise ValueError('patch too short')
    return bytes(new)


def read(path):
    data = open(path, 'rb').read()
    if data[:8] != b'VRDELTA1':
        raise ValueError('not a VLC Redesign delta')
    n = struct.unpack_from('<I', data, 8)[0]
    header = json.loads(data[12:12 + n])
    return header, memoryview(data)[12 + n:]


def main():
    delta, folder = sys.argv[1], sys.argv[2]
    check = sys.argv[sys.argv.index('--check') + 1] if '--check' in sys.argv else None
    header, blobs = read(delta)
    results = {}
    for e in header['files']:
        o = e['offset']
        if e['kind'] == 'full':
            data = quncompress(bytes(blobs[o:o + e['length']]))
        else:
            old = open(os.path.join(folder, e['path']), 'rb').read()
            if hashlib.sha256(old).hexdigest() != e['old_sha256']:
                raise SystemExit(f'{e["path"]}: not the file this patch applies to')
            c, d, x = e['parts']
            data = bspatch(old, quncompress(bytes(blobs[o:o + c])), quncompress(bytes(blobs[o + c:o + c + d])),
                           quncompress(bytes(blobs[o + c + d:o + c + d + x])), e['size'])
        if hashlib.sha256(data).hexdigest() != e['sha256']:
            raise SystemExit(f'{e["path"]}: wrong SHA-256 after applying')
        if check and open(os.path.join(check, e['path']), 'rb').read() != data:
            raise SystemExit(f'{e["path"]}: differs from the new release')
        results[e['path']] = data
    for rel, data in results.items():
        # a file in a folder the old release lacks (0.3.0's locale\ for 0.2.x),
        # as the app's updater makes its folders (make_parents)
        os.makedirs(os.path.dirname(os.path.join(folder, rel)), exist_ok=True)
        open(os.path.join(folder, rel), 'wb').write(data)
    written = {rel.lower() for rel in results}
    for rel in header['removed']:
        # (a file renamed in its case only is the new one, as the app's
        # updater skips it)
        if rel.lower() in written:
            continue
        p = os.path.join(folder, rel)
        if os.path.exists(p):
            os.remove(p)
    if check:
        compare_trees(folder, check)
    print(f'{header["from"]} -> {header["to"]}: {len(results)} files written, {len(header["removed"])} removed, all checked')


def compare_trees(folder, check):
    """The whole folder, after the removals, against the new release: the same
    files (whatever their case, as on Windows), each the same, byte for byte"""
    import importlib.util
    spec = importlib.util.spec_from_file_location('make_delta', os.path.join(os.path.dirname(__file__), 'make-delta.py'))
    make_delta = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(make_delta)
    have = {rel.lower(): path for rel, path in make_delta.package_files(folder).items()}
    want = {rel.lower(): path for rel, path in make_delta.package_files(check).items()}
    missing, extra = sorted(want.keys() - have.keys()), sorted(have.keys() - want.keys())
    if missing or extra:
        raise SystemExit(f'not the new release: {len(missing)} files missing {missing[:5]}, '
                         f'{len(extra)} left over {extra[:5]}')
    for rel in want:
        # (every byte, as the update helper checks a copy in Program Files
        # against the release's list: a file that differs only in its time
        # stamp is not the release's either)
        if open(have[rel], 'rb').read() != open(want[rel], 'rb').read():
            raise SystemExit(f'{rel}: differs from the new release')


if __name__ == '__main__':
    main()
