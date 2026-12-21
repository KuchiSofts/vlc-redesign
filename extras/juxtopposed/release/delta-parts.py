# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
"""Unpacks the three parts of every patch of a .vrdelta (see make-delta.py) into
files, for extras/juxtopposed/update-delta-windows.c, which applies them with
the Rust decoder as it is built for Windows.

  python delta-parts.py <delta> <out folder>

It writes <n>.control, <n>.diff and <n>.extra for each patch, and manifest.txt:
one line a patch, <n> TAB <size of the new file> TAB <path of the file in the
package>.
"""
import json, os, struct, sys, zlib

delta = open(sys.argv[1], 'rb').read()
out = sys.argv[2]
os.makedirs(out, exist_ok=True)
assert delta[:8] == b'VRDELTA1'
header_size = struct.unpack('<I', delta[8:12])[0]
header = json.loads(delta[12:12 + header_size])
blobs = delta[12 + header_size:]


def block(offset, length):
    raw = blobs[offset:offset + length]
    size = struct.unpack('>I', raw[:4])[0]
    data = zlib.decompress(raw[4:])
    assert len(data) == size
    return data


count = 0
with open(os.path.join(out, 'manifest.txt'), 'w', encoding='ascii', newline='\n') as manifest:
    for f in header['files']:
        if f.get('kind') != 'patch':
            continue
        c, d, e = f['parts']
        at = f['offset']
        for name, part in (('control', block(at, c)), ('diff', block(at + c, d)), ('extra', block(at + c + d, e))):
            open(os.path.join(out, '%d.%s' % (count, name)), 'wb').write(part)
        assert '\t' not in f['path']
        manifest.write('%d\t%d\t%s\n' % (count, f['size'], f['path']))
        count += 1
print('%d patches (%s -> %s)' % (count, header.get('from'), header.get('to')))
