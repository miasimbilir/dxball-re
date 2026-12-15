"""Wise kurulum paketindeki deflate akislarini cikarir (programi calistirmadan).
Kullanim: py -3 -I wise_ac.py <kurulum.exe> <cikti_klasoru>"""
import sys, zlib, os
d = open(sys.argv[1], 'rb').read()
out = sys.argv[2]; os.makedirs(out, exist_ok=True)
i = 0x6e00; n = 0
while i < len(d) - 4:
    z = zlib.decompressobj(-15)
    try:
        data = z.decompress(d[i:i + 4_000_000])
    except zlib.error:
        i += 1; continue
    if not z.eof or len(data) < 16:
        i += 1; continue
    used = len(d[i:i + 4_000_000]) - len(z.unused_data)
    tag = 'PE' if data[:2] == b'MZ' else ''
    p = os.path.join(out, f'{n:03d}_{i:06x}{("_" + tag) if tag else ""}.bin')
    open(p, 'wb').write(data)
    print(f'{n:3d} ofs={i:#08x} sikisik={used:7d} acik={len(data):8d} {data[:12]!r}')
    n += 1; i += used
