"""DX-Ball yazı tiplerine Türkçe harfler ekler (cp1254 kodlarıyla).

Büyük, gölgeli yazı tiplerinde işaretler yazı tipinin kendi karakterlerinden üretilir:
  Ö Ü İ : '.' noktası üstte   Ç Ş : ',' virgülü altta   Ğ : 'U'nun küçültülmüşü üstte (breve)
Küçük piksel yazı tiplerinde işaretler harfin en parlak rengiyle piksel piksel çizilir.

Kullanım: py -3 araclar/turkce_font.py <özgün oyun klasörü> <çıktı klasörü> [önizleme.png]
"""
import sys, os, copy
sys.path.insert(0, os.path.dirname(__file__))
import sbk

CP = {'Ç': 0xC7, 'Ğ': 0xD0, 'İ': 0xDD, 'Ö': 0xD6, 'Ş': 0xDE, 'Ü': 0xDC,
      'ç': 0xE7, 'ğ': 0xF0, 'ı': 0xFD, 'ö': 0xF6, 'ş': 0xFE, 'ü': 0xFC}


def bul(sp, c):
    for s in sp:
        if s['ck'] == ord(c): return s
    raise KeyError(c)


def kirp(s):
    """Saydam kenarları atar (yalnız işaret parçaları için)."""
    ys = [y for y in range(s['h']) if any(s['px'][y])]
    xs = [x for x in range(s['w']) if any(s['px'][y][x] for y in range(s['h']))]
    y0, y1, x0, x1 = ys[0], ys[-1] + 1, xs[0], xs[-1] + 1
    return dict(w=x1 - x0, h=y1 - y0, ck=0, alt=0, px=[bytearray(r[x0:x1]) for r in s['px'][y0:y1]])


def olcekle(s, w, h):
    return dict(w=w, h=h, ck=0, alt=0, px=[bytearray(s['px'][y * s['h'] // h][x * s['w'] // w] for x in range(w)) for y in range(h)])


def birlestir(taban, parcalar, ck):
    """parcalar: (işaret, dx, dy) — dy tabanın üst kenarına göre (negatif: yukarı)."""
    x0 = min([0] + [dx for _, dx, _ in parcalar]); y0 = min([0] + [dy for _, _, dy in parcalar])
    x1 = max([taban['w']] + [dx + m['w'] for m, dx, _ in parcalar]); y1 = max([taban['h']] + [dy + m['h'] for m, _, dy in parcalar])
    w, h = x1 - x0, y1 - y0
    px = [bytearray(w) for _ in range(h)]
    for m, dx, dy in [(taban, 0, 0)] + parcalar:
        for y in range(m['h']):
            for x in range(m['w']):
                v = m['px'][y][x]
                if v: px[y + dy - y0][x + dx - x0] = v
    # Taban çizgisi: altta kalan fazlalık alt değerinden düşülür (çizimde alt yukarı kaydırır)
    alt_fazla = y1 - taban['h']
    return dict(w=w, h=h, ck=ck, alt=taban['alt'] - alt_fazla, px=px)


def buyuk_harfler(sp, bosluk, palet=None, krom=False, azami=None, alt_azami=None):
    """alt_azami: çengelin taban çizgisinin altına en çok kaç px inebileceği (kayan yazıda ekran/şerit sınırı)."""
    """azami: üst işaretin en fazla yüksekliği (satır aralığı dar yazı tiplerinde üst satıra binmesin)."""
    nokta = kirp(bul(sp, '.')); virgul = kirp(bul(sp, ','))
    U = kirp(bul(sp, 'U'))
    if azami and nokta['h'] > azami:
        nokta = olcekle(nokta, max(3, nokta['w'] * 2 // 3), azami)
    yeni = []
    def ust_nokta(c, iki):
        t = bul(sp, c)
        if iki:
            nk = nokta
            ara = max(2, t['w'] // 5)
            if 2 * nk['w'] + ara > t['w'] - 2:          # sığmıyor: noktayı orantılı küçült
                dw = max(2, (t['w'] - 2 - ara) // 2)
                nk = olcekle(nk, dw, max(2, min(nk['h'], nk['h'] * dw // nk['w'])))
            g = t['w'] - 2 * nk['w']
            d = max(1, g // 3)
            return birlestir(t, [(nk, d, -nk['h'] - bosluk), (nk, t['w'] - d - nk['w'], -nk['h'] - bosluk)], 0)
        return birlestir(t, [(nokta, (t['w'] - nokta['w']) // 2, -nokta['h'] - bosluk)], 0)
    for c, k in (('Ö', 'O'), ('Ü', 'U')):
        g = ust_nokta(k, True); g['ck'] = CP[c]; yeni.append(g)
    g = ust_nokta('I', False); g['ck'] = CP['İ']; yeni.append(g)
    for c, k in (('Ç', 'C'), ('Ş', 'S')):
        t = bul(sp, k)
        if krom:   # krom virgülü iri bir damla: %65'e küçültülür (kullanıcı tercihi, 15.12.2026)
            v = olcekle(virgul, max(3, virgul['w'] * 65 // 100), max(3, virgul['h'] * 65 // 100))
            g = birlestir(t, [(v, (t['w'] - v['w']) // 2, t['h'] - v['h'] // 3)], CP[c])
        elif alt_azami is not None:
            # çengel küçültülüp harfe gömülür: altı en çok alt_azami px taşar
            vh = min(virgul['h'], alt_azami + 5); vw = max(4, virgul['w'] * vh // virgul['h'])
            v = olcekle(virgul, vw, vh)
            g = birlestir(t, [(v, (t['w'] - v['w']) // 2, t['h'] + t['alt'] + alt_azami - vh)], CP[c])
        else:
            g = birlestir(t, [(virgul, (t['w'] - virgul['w']) // 2, t['h'] - virgul['h'] // 3)], CP[c])
        yeni.append(g)
    t = bul(sp, 'G')
    br = olcekle(U, max(3, U['w'] * 11 // 20), max(2, U['h'] * 7 // 20))
    if azami and br['h'] > azami:
        br = olcekle(U, max(3, U['w'] * 11 // 20), azami)
    g = birlestir(t, [(br, (t['w'] - br['w']) // 2, -br['h'] - bosluk)], CP['Ğ']); yeni.append(g)
    return yeni


def parlak(s):
    from collections import Counter
    c = Counter(v for r in s['px'] for v in r if v)
    return c.most_common(1)[0][0]


def piksel_isaret(taban, desen, ust, renk=None):
    """desen: satır dizileri ('#' dolu). ust=True ise üstte 1 satır boşlukla, değilse altta."""
    r = renk or parlak(taban)
    m = dict(w=len(desen[0]), h=len(desen), ck=0, alt=0, px=[bytearray(r if ch == '#' else 0 for ch in satir) for satir in desen])
    dx = (taban['w'] - m['w'] + 1) // 2
    dy = -m['h'] - 1 if ust else taban['h']
    return birlestir(taban, [(m, dx, dy)], 0)


def kucuk_harfler(sp, buyuk_desenler, kucuk_desenler):
    yeni = []
    for harfler, desenler in ((('Ö', 'O'), ('Ü', 'U'), ('İ', 'I'), ('Ç', 'C'), ('Ş', 'S'), ('Ğ', 'G')), buyuk_desenler), \
                             ((('ö', 'o'), ('ü', 'u'), ('ç', 'c'), ('ş', 's'), ('ğ', 'g')), kucuk_desenler):
        for c, k in harfler:
            try: t = bul(sp, k)
            except KeyError: continue
            ust = c.upper() in 'ÖÜİĞ' and c not in 'ç'
            if c in 'ğ':   # g'nin kuyruğu aşağıda; breve üstte
                ust = True
            g = piksel_isaret(t, desenler[c.upper()], ust); g['ck'] = CP[c]; yeni.append(g)
    # ı: i'nin noktasız hali (üstteki nokta satırlarını sil)
    try:
        i = copy.deepcopy(bul(sp, 'i'))
        # ilk dolu satır grubunu (nokta) ve ardındaki boşluğu at
        y = 0
        while y < i['h'] and any(i['px'][y]): y += 1
        while y < i['h'] and not any(i['px'][y]): y += 1
        if 0 < y < i['h']:
            i = dict(w=i['w'], h=i['h'] - y, ck=CP['ı'], alt=i['alt'], px=i['px'][y:])
            yeni.append(i)
    except KeyError:
        pass
    return yeni


DESEN_SYS = {  # sysfont (10 px)
    'Ö': ['#.#'], 'Ü': ['#.#'], 'İ': ['#'], 'Ç': ['.#', '#.'], 'Ş': ['.#', '#.'], 'Ğ': ['#..#', '.##.'],
}
DESEN_SYS_K = {'Ö': ['#.#'], 'Ü': ['#.#'], 'Ç': ['.#', '#.'], 'Ş': ['.#', '#.'], 'Ğ': ['#..#', '.##.']}
DESEN_S = {  # sfont (6 px)
    'Ö': ['#.#'], 'Ü': ['#.#'], 'İ': ['#'], 'Ç': ['#'], 'Ş': ['#'], 'Ğ': ['#.#'],
}

FONTLAR = {
    'THEFONT.SBK': ('buyuk', 3, 'MAINMENU.PCX'),
    'CHISEL2.SBK': ('buyuk', 2, 'INTRO.PCX'),
    'CANDY.SBK':   ('buyuk', 1, 'INTRO.PCX'),     # satırlar 20 px aralıklı, harf 16 px: işaret en çok 2 px
    'SYSFONT.SBK': ('kucuk', DESEN_SYS, 'HIGHSCOR.PCX'),
    'SFONT.SBK':   ('kucuk', DESEN_S, 'MAINMENU.PCX'),
}


def uret(kaynak, hedef):
    os.makedirs(hedef, exist_ok=True)
    sonuc = {}
    for ad, (tur, par, pcx) in FONTLAR.items():
        sp = sbk.oku(os.path.join(kaynak, ad))
        son = sp.pop() if sp and sp[-1]['ck'] == 0 and sp[-1]['w'] == 1 else None   # sondaki 1x1 boş sprite
        ek = buyuk_harfler(sp, par, sbk.pcx_palet(os.path.join(kaynak, pcx)), ad == 'THEFONT.SBK', 2 if ad == 'CANDY.SBK' else None,
                           4 if ad == 'CHISEL2.SBK' else None) if tur == 'buyuk' else kucuk_harfler(sp, par, DESEN_SYS_K if ad == 'SYSFONT.SBK' else par)
        sp += ek
        if son: sp.append(son)
        assert len(sp) < 0xfe, ad
        sbk.yaz(os.path.join(hedef, ad), sp)
        sonuc[ad] = (sp, ek, pcx)
    return sonuc


def onizle(sonuc, kaynak, cikti):
    from PIL import Image, ImageDraw
    satirlar = []
    ornek = {'THEFONT.SBK': 'ÇĞİÖŞÜ GÖRÜŞÜRÜZ', 'CHISEL2.SBK': 'ÇĞİÖŞÜ HOŞ GELDİN',
             'CANDY.SBK': 'ÇĞİÖŞÜ YAPIMCI: MİKE', 'SYSFONT.SBK': 'ÇĞİÖŞÜ çğıöşü Işık Gölge',
             'SFONT.SBK': 'ÇĞİÖŞÜ çğıöşü Türkçe çeviri'}
    for ad, (sp, ek, pcx) in sonuc.items():
        pal = sbk.pcx_palet(os.path.join(kaynak, pcx))
        harita = {s['ck']: s for s in sp}
        metin = ornek[ad].encode('cp1254')
        tavan = max(s['h'] + max(0, s['alt']) for s in sp); taban_alt = max(0, -min(s['alt'] for s in sp))
        H = tavan + taban_alt + 8
        W = sum((harita[c]['w'] + 2) if c in harita else 10 for c in metin) + 20
        im = Image.new('RGB', (W, H), (0, 0, 0))
        x = 10; y = tavan + 4
        for c in metin:
            s = harita.get(c)
            if not s: x += 10; continue
            top = y - s['h'] - s['alt']
            for yy in range(s['h']):
                for xx in range(s['w']):
                    v = s['px'][yy][xx]
                    if v: im.putpixel((x + xx, top + yy), pal[v])
            x += s['w'] + 2
        olc = 2 if tavan > 20 else 4
        satirlar.append(im.resize((im.width * olc, im.height * olc), Image.NEAREST))
    W = max(i.width for i in satirlar); H = sum(i.height for i in satirlar) + 10 * len(satirlar)
    out = Image.new('RGB', (W, H), (25, 25, 30)); y = 0
    for i in satirlar: out.paste(i, (0, y)); y += i.height + 10
    out.save(cikti)


if __name__ == '__main__':
    s = uret(sys.argv[1], sys.argv[2])
    for ad, (sp, ek, _) in s.items(): print(ad, len(sp), 'sprite, eklenen', len(ek))
    if len(sys.argv) > 3: onizle(s, sys.argv[1], sys.argv[3])
