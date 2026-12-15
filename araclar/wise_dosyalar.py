"""DX-Ball 1.09 Wise paketinden dosyalari adlariyla cikarir (CRC denetimli).
Kullanim: py -3 -I wise_dosyalar.py <dxball19.exe> <cikti_klasoru>"""
import sys, zlib, os, re
d = open(sys.argv[1], 'rb').read(); out = sys.argv[2]; os.makedirs(out, exist_ok=True)
def ac(i):
    z = zlib.decompressobj(-15)
    try: data = z.decompress(d[i:i + 2_000_000])
    except zlib.error: return None
    if not z.eof: return None
    return data, i + (len(d[i:i + 2_000_000]) - len(z.unused_data))
# kurulum betigi: ilk akis
betik, _ = ac(0x6e51)
adlar = [x.decode().split('\\')[-1] for x in re.findall(rb'%MAINDIR%\\([A-Za-z0-9_!\-]+\.[A-Za-z]{3})\x00', betik.replace(b'%MAINDIR%\\', b'%MAINDIR%\\\\'))] or None
adlar = [m.decode() for m in re.findall(rb'%MAINDIR%\\([A-Za-z0-9_!\-]+\.[A-Za-z]{3})', betik)]
adlar = adlar[adlar.index('score.dat'):adlar.index('Unwise.exe') + 1]
# SCORE.DAT baslangicini bul, sonra her dosya: deflate + 4 bayt CRC32
i = d.find(zlib.compress(b'')[:0]) ; i = 0x1d837
sonuc = []
for ad in adlar:
    bulundu = None
    for j in range(i, min(i + 0x4000, len(d))):  # kucuk bosluklara izin ver
        r = ac(j)
        if r and len(r[0]) > 0 and int.from_bytes(d[r[1]:r[1] + 4], 'little') == zlib.crc32(r[0]):
            bulundu = (j, *r); break
    if not bulundu:
        print('BULUNAMADI', ad, hex(i)); break
    j, data, son = bulundu
    open(os.path.join(out, ad.upper()), 'wb').write(data)
    sonuc.append((ad.upper(), len(data), j - i))
    i = son + 4
for ad, n, bosluk in sonuc: print(f'{ad:14s} {n:8d}' + (f'  (bosluk {bosluk})' if bosluk else ''))
print(len(sonuc), '/', len(adlar))
