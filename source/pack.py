#!/usr/bin/env python3
# Packs a test program for the RT-900 BT into a file that the radio's update mode takes: pack.py program.bin name out.bin
# The radio fetches the program from it, keeps it beside its firmware and starts it once from the memory. Nothing of the maker is in it.
import struct, sys
T = []
for i in range(256):
    c = i << 8
    for _ in range(8): c = ((c << 1) ^ 0x1021 if c & 0x8000 else c << 1) & 0xffff
    T.append(c)
def crc(b, c=0):
    for v in b: c = (c << 8 & 0xffff) ^ T[c >> 8 ^ v]
    return c
def keyed(b, n, key=0xffff, addr=False):  # the chip's scrambling: a running key, from the start again every n bytes
    o = bytearray(b)
    for i in range(0, len(b), n):
        k = (key ^ i >> 2) & 0xffff if addr else key
        for j in range(i, min(i + n, len(b))): o[j] ^= k & 255; k = ((k << 1) ^ (0x1021 if k & 0x8000 else 0)) & 0xffff
    return bytes(o)
def head(b): return crc(b).to_bytes(2, 'little') + b
def entry(name, at, n, data, kind, res=255, last=0): return head(struct.pack('<HIIBBH16s', crc(data), at, n, kind, res, last, name.encode()))
def lz4(b):  # a plain LZ4 block
    o = bytearray(); seen = {}; i = a = 0; n = len(b)
    def put(lit, off=0, m=0):
        l = len(lit); k = m - 4 if off else 0; o.append(min(l, 15) << 4 | min(k, 15))
        if l >= 15: l -= 15; o.extend(b'\xff' * (l // 255) + bytes([l % 255]))
        o.extend(lit)
        if off:
            o.extend(off.to_bytes(2, 'little'))
            if k >= 15: k -= 15; o.extend(b'\xff' * (k // 255) + bytes([k % 255]))
    while i < n - 12:
        w = b[i:i + 4]; p = seen.get(w); seen[w] = i
        if p is None or i - p > 65535: i += 1; continue
        m = 4
        while i + m < n - 5 and b[p + m] == b[i + m]: m += 1
        put(b[a:i], i - p, m)
        for j in range(i + 1, min(i + m, n - 4)): seen[b[j:j + 4]] = j
        i += m; a = i
    put(b[a:]); return bytes(o)
AT = 0x9000   # where the program runs
def program(raw, name='uart_user.bin'):
    raw = raw.ljust(-(-len(raw) // 4) * 4, b'\0'); o = b''
    for i in range(0, len(raw), 4096): p = lz4(raw[i:i + 4096]); o += struct.pack('<II', len(p), len(raw[i:i + 4096])) + p
    return raw, o
def testfile(raw, title):
    'title: one line, such as "MIKA test 1 for the RT-900 BT". Only the program is in the file: no image of a firmware, so it can never replace one'
    raw, pk = program(raw); ld = head(struct.pack('<HIII16s', crc(raw), len(raw), AT, 0, b'uart_user.bin')) + pk
    parts = [('ota.bin', entry('uart_user.bin', 32, len(ld), ld, 0x41, 0, 1) + ld), ('mika.txt', title.encode() + b'\n')]
    pos = 0x400; body = b''; ents = b''
    for i, (n, b) in enumerate(parts):
        ents += keyed(head(struct.pack('<HIIII', i, crc(b), pos, len(b), len(b)).ljust(62, b'\0') + n.encode().ljust(16, b'\0')), 80); b = b.ljust(-(-len(b) // 32) * 32, b'\xff'); body += b; pos += len(b)
    h = struct.pack('<HIHHI', 0, pos, len(parts), 4, 512) + b'AC695X'.ljust(48, b'\0')
    return (keyed(head(h), 64) + ents).ljust(0x400, b'\xff') + body
if __name__ == '__main__': open(sys.argv[3], 'wb').write(testfile(open(sys.argv[1], 'rb').read(), sys.argv[2])); print(sys.argv[3], len(open(sys.argv[3], 'rb').read()), 'bytes')
