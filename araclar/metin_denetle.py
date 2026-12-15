"""METINLER.TXT'teki her metnin, bölümünde belirtilen yazı tipinde bulunan karakterlerle
yazılabildiğini ve 640 piksele sığdığını denetler.
Kullanım: py -3 araclar/metin_denetle.py ceviri/veri
"""
import sys, os, re
sys.path.insert(0, os.path.dirname(__file__))
import sbk

kat = sys.argv[1]
fontlar = {}
yazitipi = None
hata = 0
for no, satir in enumerate(open(os.path.join(kat, 'METINLER.TXT'), encoding='utf-8-sig'), 1):
    satir = satir.rstrip('\r\n')
    m = re.match(r'#\s*\[yazitipi:\s*(\w+)\]', satir)
    if m:
        yazitipi = m.group(1).upper() + '.SBK'
        if yazitipi not in fontlar:
            fontlar[yazitipi] = {s['ck']: s for s in sbk.oku(os.path.join(kat, yazitipi))}
        continue
    if not satir.strip() or satir.startswith('#') or '=' not in satir: continue
    anahtar, deger = satir.split('=', 1)
    if deger.startswith(' '): deger = deger[1:]
    if anahtar.strip() == '0x4168b0':
        genislik = None            # kayan yazı: genişlik sınırı yok
    else:
        genislik = 0
    f = fontlar[yazitipi]
    eksik = set()
    for ch in deger.encode('cp1254', errors='replace'):
        if ch == 32:
            if genislik is not None: genislik += f[min(f)]['w'] // 2 if f else 4
            continue
        s = f.get(ch)
        if not s: eksik.add(bytes([ch]).decode('cp1254', errors='replace'))
        elif genislik is not None: genislik += s['w'] + 1
    if eksik:
        print(f'{no}: {anahtar.strip()} [{yazitipi}] eksik karakter: {" ".join(sorted(eksik))}'); hata += 1
    if genislik is not None and genislik > 600:
        print(f'{no}: {anahtar.strip()} [{yazitipi}] uzun: {genislik} piksel'); hata += 1
print('sorun yok' if not hata else f'{hata} sorun')
