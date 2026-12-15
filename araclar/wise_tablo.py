"""DX-Ball 1.09 Wise kurulum paketindeki (dxball19.exe) dosyaların yerlerini C tablosuna yazar.
Program (--prepare) bu tabloyla paketi ÇALIŞTIRMADAN açar: her dosya ham deflate akışı + 4 bayt CRC32.
Kullanım: py -3 -I araclar/wise_tablo.py indirilen/zip/dxball19.exe src/oyun/wise_tablo.h"""
import sys, zlib, re, hashlib
d = open(sys.argv[1], 'rb').read()
def ac(i):
    z = zlib.decompressobj(-15)
    try: data = z.decompress(d[i:i + 2_000_000])
    except zlib.error: return None
    if not z.eof: return None
    return data, i + (len(d[i:i + 2_000_000]) - len(z.unused_data))
betik, _ = ac(0x6e51)
adlar = [m.decode() for m in re.findall(rb'%MAINDIR%\\([A-Za-z0-9_!\-]+\.[A-Za-z]{3})', betik)]
adlar = adlar[adlar.index('score.dat'):adlar.index('Unwise.exe') + 1]
i = 0x1d837; tablo = []
for ad in adlar:
    for j in range(i, min(i + 0x4000, len(d))):
        r = ac(j)
        if r and len(r[0]) > 0 and int.from_bytes(d[r[1]:r[1] + 4], 'little') == zlib.crc32(r[0]):
            tablo.append((ad.upper(), j, len(r[0]), zlib.crc32(r[0]))); i = r[1] + 4; break
    else: sys.exit('bulunamadı ' + ad)
with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
    f.write('/* Üretildi: araclar/wise_tablo.py. DX-Ball 1.09 kurulum paketi (dxball19.exe) içindeki dosyalar. */\n')
    f.write('#define WISE_BOY %d\n#define WISE_SHA "%s"\n' % (len(d), hashlib.sha256(d).hexdigest()))
    f.write('typedef struct { const char *ad; unsigned ofs, boy, crc; } WiseDosya;\n')
    f.write('static const WiseDosya WISE_DOSYALAR[] = {\n')
    for ad, j, n, c in tablo: f.write('    { "%s", 0x%x, %d, 0x%08xu },\n' % (ad, j, n, c))
    f.write('};\n')
print(len(tablo), 'dosya')
