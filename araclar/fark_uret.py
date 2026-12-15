"""Eski bir DXBALL.EXE'den 1.09 veri görüntüsünü kuran fark tablosunu üretir.

Programın 1.09'dan istediği tek şey dosyadaki 0x13C00-0x19400 aralığı (.rdata 0x1000 +
.data'nın ilk değerli 0x4800 baytı = 22 528 bayt). Bu araç o aralığı eski EXE'deki
parçalardan kopyalama komutlarıyla kurar; eski EXE'de bulunmayan baytlar (çoğu adres
tabloları, sabitler, "V 1.09" gibi metinler) tabloya yazılır. Sonuç C başlığı olur;
program oyuncunun eski EXE'sini SHA-256 ile tanır, tabloyu uygular, çıkan görüntüyü
yine SHA-256 ile denetler.

Kullanım: py -3 araclar/fark_uret.py <eski DXBALL.EXE> <1.09 DXBALL.EXE> <ad> <çıktı.h>
örnek:    py -3 araclar/fark_uret.py ".../1.07/DXBALL.EXE" indirilen/dxball-1.09/DXBALL.EXE 107 src/oyun/fark_107.h
"""
import sys, hashlib

ESKI, YENI, AD, CIKTI = sys.argv[1:5]
a = open(ESKI, 'rb').read()
b = open(YENI, 'rb').read()
assert hashlib.sha256(b).hexdigest().startswith('191c113582e1f310'), '1.09 DXBALL.EXE değil'
img = b[0x13C00:0x19400]

K = 8
idx = {}
for i in range(len(a) - K + 1):
    idx.setdefault(a[i:i + K], []).append(i)

ops = []          # ('K', kaynak, uzunluk) / ('Y', baytlar)
i = 0
lit = bytearray()
def lit_bosalt():
    global lit
    if lit:
        ops.append(('Y', bytes(lit))); lit = bytearray()
while i < len(img):
    best_j, best_L = None, 0
    for j in idx.get(img[i:i + K], [])[:64]:
        L = K
        while i + L < len(img) and j + L < len(a) and img[i + L] == a[j + L]:
            L += 1
        if L > best_L:
            best_j, best_L = j, L
    if best_j is not None and best_L >= 12:
        lit_bosalt(); ops.append(('K', best_j, best_L)); i += best_L
    else:
        lit.append(img[i]); i += 1
lit_bosalt()

# yeniden kur ve denetle
out = bytearray()
for o in ops:
    if o[0] == 'K': out += a[o[1]:o[1] + o[2]]
    else: out += o[1]
assert bytes(out) == img

# kodlama: 'K' -> 0x01 kaynak(u32) uzunluk(u16); 'Y' -> 0x02 uzunluk(u16) baytlar; son 0x00
enc = bytearray()
for o in ops:
    if o[0] == 'K': enc += bytes([1]) + o[1].to_bytes(4, 'little') + o[2].to_bytes(2, 'little')
    else: enc += bytes([2]) + len(o[1]).to_bytes(2, 'little') + o[1]
enc += b'\0'
yazilan = sum(len(o[1]) for o in ops if o[0] == 'Y')

with open(CIKTI, 'w', encoding='utf-8', newline='\n') as f:
    f.write('/* Üretildi: araclar/fark_uret.py. Elle değiştirme.\n')
    f.write(' * DX-Ball %s DXBALL.EXE -> 1.09 veri görüntüsü (22 528 bayt).\n' % AD)
    f.write(' * %d komut: %d bayt eski EXE\'den kopya, %d bayt tablodan. */\n' % (len(ops), len(img) - yazilan, yazilan))
    f.write('#define FARK_%s_BOY %d\n' % (AD, len(a)))
    f.write('#define FARK_%s_SHA "%s"\n' % (AD, hashlib.sha256(a).hexdigest()))
    f.write('static const unsigned char FARK_%s[%d] = {\n' % (AD, len(enc)))
    for k in range(0, len(enc), 20):
        f.write('    ' + ','.join('%d' % x for x in enc[k:k + 20]) + ',\n')
    f.write('};\n')
print('%d komut, %d bayt tablo, kodlanmış %d bayt, görüntü SHA %s' % (len(ops), yazilan, len(enc), hashlib.sha256(img).hexdigest()))
