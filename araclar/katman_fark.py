"""Türkçe katmanın oyundan türeyen dosyalarını (SBK yazı tipleri, PCX resimler) fark tablosuna çevirir.

Pakete hazır Türkçe dosya konmaz: program ilk açılışta bu tabloyu oyuncunun kendi
dosyalarına uygulayıp katmanı kayıt klasöründe kurar. Tabloda yalnız oyunun dosyasında
bulunmayan baytlar (bizim çizdiğimiz pikseller) ve "şuradan şu kadar kopyala" komutları var.
Her dosya için desteklenen her kaynak sürümü (1.07, 1.09) ayrı denenir; aynı kaynak
dosyası tek kez yazılır. Çıktı dosyasının SHA-256'sı da tabloda; program kurduğunu denetler.

Kullanım: py -3 -I araclar/katman_fark.py <katman klasörü> <çıktı.h> <oyun klasörü 1> [<oyun klasörü 2> ...]
örnek:    py -3 -I araclar/katman_fark.py ceviri/veri src/oyun/katman_fark.h indirilen/dxball-1.09 <1.07 klasörü>
"""
import sys, os, hashlib

ARGS = [a for a in sys.argv[1:] if not a.startswith('--ad=')]
DIZI = next((a[5:] for a in sys.argv[1:] if a.startswith('--ad=')), 'KATMAN_FARK')   # ör. --ad=KATMAN_FARK_FR
KATMAN, CIKTI, KAYNAKLAR = ARGS[0], ARGS[1], ARGS[2:]
DOSYALAR = sorted(f for f in os.listdir(KATMAN) if f.upper().endswith(('.SBK', '.PCX')))

def bul(klasor, ad):
    for f in os.listdir(klasor):
        if f.upper() == ad.upper(): return os.path.join(klasor, f)
    return None

def fark(src, dst, K=8, MIN=8):
    idx = {}
    for i in range(len(src) - K + 1): idx.setdefault(src[i:i + K], []).append(i)
    ops, lit, i = [], bytearray(), 0
    def bosalt():
        nonlocal lit
        while lit:
            p = bytes(lit[:65535]); ops.append(('Y', p)); lit = lit[65535:]
    while i < len(dst):
        bj, bl = None, 0
        for j in idx.get(dst[i:i + K], [])[:32]:
            L = K
            while i + L < len(dst) and j + L < len(src) and dst[i + L] == src[j + L] and L < 65535: L += 1
            if L > bl: bj, bl = j, L
        if bl >= MIN: bosalt(); ops.append(('K', bj, bl)); i += bl
        else: lit.append(dst[i]); i += 1
    bosalt()
    out = bytearray()
    for o in ops: out += src[o[1]:o[1] + o[2]] if o[0] == 'K' else o[1]
    assert bytes(out) == dst
    enc = bytearray()
    for o in ops:
        if o[0] == 'K': enc += bytes([1]) + o[1].to_bytes(4, 'little') + o[2].to_bytes(2, 'little')
        else: enc += bytes([2]) + len(o[1]).to_bytes(2, 'little') + o[1]
    return bytes(enc + b'\0'), sum(len(o[1]) for o in ops if o[0] == 'Y')

# biçim: dosya sayısı(u8); her dosya: ad uzunluğu(u8) ad, çıktı boyu(u32), çıktı SHA(32),
#        kaynak sayısı(u8); her kaynak: kaynak boyu(u32), kaynak SHA(32), tablo boyu(u32), tablo
blob = bytearray([len(DOSYALAR)])
rapor = []
for ad in DOSYALAR:
    dst = open(os.path.join(KATMAN, ad), 'rb').read()
    blob += bytes([len(ad)]) + ad.encode() + len(dst).to_bytes(4, 'little') + hashlib.sha256(dst).digest()
    gorulen, varyant = set(), []
    for k in KAYNAKLAR:
        p = bul(k, ad)
        if not p: continue
        src = open(p, 'rb').read(); h = hashlib.sha256(src).digest()
        if h in gorulen: continue
        gorulen.add(h)
        enc, yaz = fark(src, dst)
        varyant.append((len(src), h, enc)); rapor.append('%-12s kaynak %s: tablo %d bayt, yeni %d bayt' % (ad, h.hex()[:12], len(enc), yaz))
    blob += bytes([len(varyant)])
    for n, h, enc in varyant: blob += n.to_bytes(4, 'little') + h + len(enc).to_bytes(4, 'little') + enc

with open(CIKTI, 'w', encoding='utf-8', newline='\n') as f:
    f.write('/* Üretildi: araclar/katman_fark.py. Elle değiştirme.\n * Çeviri katmanı (%s): ' % KATMAN)
    f.write(', '.join(DOSYALAR) + '\n * oyuncunun dosyalarından kurulur (ek_katman.c). */\n')
    f.write('static const unsigned char %s[%d] = {\n' % (DIZI, len(blob)))
    for k in range(0, len(blob), 24): f.write('    ' + ','.join('%d' % x for x in blob[k:k + 24]) + ',\n')
    f.write('};\n')
print('\n'.join(rapor)); print('toplam', len(blob), 'bayt')
