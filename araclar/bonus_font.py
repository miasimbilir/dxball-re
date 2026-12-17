"""Ana menü bonus tablosundaki (MAINMENU.PCX) piksel yazı tipini resmin kendisinden çıkarır.

Her etiket satırı: üst kenar t, büyük harf 7 px (t..t+6), alt uzantı t+7..t+8. Harfler boş sütunlarla ayrılır.
"""
from PIL import Image

RENK = 17
SATIRLAR = [  # (x0, x1, üst, metin)
    (70, 152, 271, 'Expand'), (70, 152, 280, 'Paddle'), (70, 152, 301, 'Thru'), (70, 152, 310, 'Brick'),
    (70, 152, 334, 'Set-Off'), (70, 152, 343, 'Exploding'), (70, 152, 371, 'FireBall'),
    (70, 152, 395, 'Shooting'), (70, 152, 404, 'Paddle'), (70, 152, 426, 'Grab'), (70, 152, 435, 'Paddle'),
    (195, 280, 270, 'Shrink'), (195, 280, 279, 'Paddle'), (195, 280, 303, 'Extra'), (195, 280, 312, 'Life'),
    (195, 280, 333, 'Level'), (195, 280, 342, 'Warp'), (195, 280, 365, 'Zap'), (195, 280, 374, 'Bricks'),
    (195, 280, 395, 'Slow'), (195, 280, 404, 'Ball'), (195, 280, 426, 'Multiply'), (195, 280, 435, 'Exploding'),
    (318, 420, 271, 'Split'), (318, 420, 280, 'Ball'), (318, 420, 302, 'Kill'), (318, 420, 311, 'Paddle'),
    (318, 420, 333, 'Shrink'), (318, 420, 342, 'Ball'), (318, 420, 364, 'Fast'), (318, 420, 373, 'Ball'),
    (318, 420, 395, 'Super'), (318, 420, 404, 'Shrink'), (318, 420, 426, 'Falling'), (318, 420, 435, 'Bricks'),
]
H = 9   # satır yüksekliği (7 + 2 alt uzantı)


def cikar(pcx):
    im = Image.open(pcx); px = im.load()
    glifler = {}
    uyari = []
    for x0, x1, t, metin in SATIRLAR:
        # bu satırın alt uzantısı bir sonraki satıra taşmasın: yalnız t..t+8
        dolu = [any(px[x, y] == RENK for y in range(t, t + H)) for x in range(x0, x1)]
        parcalar = []; x = 0
        while x < len(dolu):
            if dolu[x]:
                b = x
                while x < len(dolu) and dolu[x]: x += 1
                parcalar.append((x0 + b, x0 + x))
            else:
                x += 1
        harfler = [c for c in metin if c != ' ']
        if len(parcalar) != len(harfler):
            uyari.append(f'{metin}@{t}: {len(parcalar)} parça, {len(harfler)} harf'); continue
        for (a, b), c in zip(parcalar, harfler):
            g = [[1 if px[xx, y] == RENK else 0 for xx in range(a, b)] for y in range(t, t + H)]
            if c not in glifler: glifler[c] = g
    return glifler, uyari


if __name__ == '__main__':
    import sys
    g, u = cikar(sys.argv[1])
    print(''.join(sorted(g)))
    for x in u: print('UYARI', x)


# ------------------------------------------------------------------ eksik harfler (resmin stilinde)
def _d(*satirlar):
    return [[1 if ch == '#' else 0 for ch in s] for s in list(satirlar) + ['.' * len(satirlar[0])] * (H - len(satirlar))]

EK = {
    'R': _d('#####.', '##..##', '##..##', '#####.', '##.##.', '##..##', '##..##'),
    'D': _d('#####.', '##..##', '##..##', '##..##', '##..##', '##..##', '#####.'),
    'A': _d('.####.', '##..##', '##..##', '######', '##..##', '##..##', '##..##'),
    'Y': _d('##..##', '##..##', '##..##', '.####.', '..##..', '..##..', '..##..'),
    'C': _d('.#####', '##....', '##....', '##....', '##....', '##....', '.#####'),
    'H': _d('##..##', '##..##', '##..##', '######', '##..##', '##..##', '##..##'),
    'm': _d('.......', '.......', '######.', '##.#.##', '##.#.##', '##.#.##', '##.#.##'),
    'z': _d('......', '......', '######', '...##.', '..##..', '.##...', '######'),
    'I': _d('####', '.##.', '.##.', '.##.', '.##.', '.##.', '####'),
}
UST = {}   # büyük harfin üstüne taşan işaretler: harf -> (satır -2.. -1 desenleri)


def _kopya(g): return [r[:] for r in g]


def _ust(g, desen):          # desen ortalanarak 0. satıra
    g = _kopya(g); w = len(g[0]); dx = (w - len(desen)) // 2
    for i, ch in enumerate(desen):
        if ch == '#': g[0][dx + i] = 1
    return g


def _alt(g, desenler, y0=7):  # çengel: y0 ve y0+1 satırları
    g = _kopya(g); w = len(g[0])
    for k, desen in enumerate(desenler):
        dx = (w - len(desen)) // 2
        for i, ch in enumerate(desen):
            if ch == '#': g[y0 + k][dx + i] = 1
    return g


def turkce(glifler):
    g = dict(glifler); g.update(EK)
    g['ü'] = _ust(g['u'], '##..##')
    g['ö'] = _ust(g['o'], '##..##')
    # Çengel tek satır: alttaki etiket satırıyla arada bir boş satır kalsın
    g['ç'] = _alt(g['c'], ['..##..'])
    g['ş'] = _alt(g['s'], ['..##..'])
    g['Ş'] = _alt(g['S'], ['..##..'])
    i = _kopya(g['i']); i[0] = [0] * len(i[0]); g['ı'] = i
    gg = _kopya(g['g']); w = len(gg[0])
    for x, v in enumerate('.#..#.'.center(w, '.')): gg[0][x] = 1 if v == '#' else 0
    for x, v in enumerate('..##..'.center(w, '.')): gg[1][x] = max(gg[1][x], 1 if v == '#' else 0)
    g['ğ'] = gg
    g['Ç'] = _alt(g['C'], ['..##..'])
    g['İ'] = _kopya(g['I']); UST['İ'] = ['.##.']     # nokta harfin 2 satır üstünde (-2)
    return g


def latin(glifler):
    """Fransızca / İspanyolca etiketler için: N V q ve vurgulu küçük harfler."""
    g = turkce(glifler)
    g['N'] = _d('##..##', '###.##', '######', '##.###', '##..##', '##..##', '##..##')
    g['V'] = _d('##..##', '##..##', '##..##', '##..##', '##..##', '.####.', '..##..')
    g['q'] = [list(reversed(r)) for r in g['p']]
    g['j'] = [[1 if ch == '#' else 0 for ch in r] for r in ('..##', '....', '..##', '..##', '..##', '..##', '..##', '..##', '###.')]
    def ust(taban, satirlar):
        b = _kopya(g[taban]); w = len(b[0])
        for k, desen in enumerate(satirlar):
            for x, v in enumerate(desen.center(w, '.')): b[k][x] = 1 if v == '#' else 0
        return b
    for c, k in (('é', 'e'), ('á', 'a'), ('ó', 'o'), ('ú', 'u')): g[c] = ust(k, ['...##.'])
    for c, k in (('è', 'e'), ('à', 'a')): g[c] = ust(k, ['.##...'])
    for c, k in (('ê', 'e'), ('â', 'a'), ('ô', 'o'), ('û', 'u')): g[c] = ust(k, ['..##..', '.#..#.'])
    g['î'] = [[0] + r[:] + [0] for r in g['ı']]; g['î'][0] = [0, 1, 1, 0]; g['î'][1] = [1, 0, 0, 1]
    g['í'] = _kopya(g['ı']); g['í'][0] = [0, 1]
    g['ñ'] = ust('n', ['.##..#', '#..##.'])
    return g


ARALIK, BOSLUK = 2, 5


def yaz(px, x, t, metin, g, renk=RENK):
    for c in metin:
        if c == ' ': x += BOSLUK; continue
        b = g[c]
        for yy in range(H):
            for xx, v in enumerate(b[yy]):
                if v: px[x + xx, t + yy] = renk
        for k, desen in enumerate(UST.get(c, [])):
            for xx, ch in enumerate(desen):
                if ch == '#': px[x + xx, t - 2 + k] = renk
        x += len(b[0]) + ARALIK
    return x


def genislik(metin, g):
    w = 0
    for c in metin:
        w += BOSLUK if c == ' ' else len(g[c][0]) + ARALIK
    return w - ARALIK


# Türkçe etiketler: (özgün ilk satır üst kenarı, sütun x0, x1, [satırlar])
ETIKETLER = [
    (271, 70, 152, ['Geniş', 'Raket']), (301, 70, 152, ['Delgeç']), (334, 70, 152, ['Fitil']),
    (371, 70, 152, ['Ateş Topu']), (395, 70, 152, ['Silahlı', 'Raket']), (426, 70, 152, ['Mıknatıslı', 'Raket']),
    (270, 195, 280, ['Dar', 'Raket']), (303, 195, 280, ['Ekstra', 'Can']), (333, 195, 280, ['Bölüm', 'Atla']),
    (365, 195, 280, ['Tuğla', 'Eritici']), (395, 195, 280, ['Yavaş', 'Top']), (426, 195, 280, ['Patlayıcı', 'Yayılır']),
    (271, 318, 495, ['Çift', 'Top']), (302, 318, 495, ['Raket', 'Patlar']), (333, 318, 495, ['Küçük', 'Top']),
    (364, 318, 495, ['Hızlı', 'Top']), (395, 318, 495, ['Cüce', 'Raket']), (426, 318, 495, ['Tavan', 'İner']),
]
# Fransızca ve İspanyolca (17.12.2026): aynı sıra, aynı yerler
ETIKETLER_DIL = {
    'fr': [['Grande', 'Raquette'], ['Balle', 'Perçante'], ['Mèche'], ['Boule', 'de Feu'], ['Raquette', 'Canon'],
           ['Raquette', 'Aimantée'], ['Petite', 'Raquette'], ['Vie', 'en Plus'], ['Saut de', 'Niveau'],
           ['Briques', 'Fragiles'], ['Balle', 'Lente'], ['Explosion', 'en Chaîne'], ['Balles', 'Multiples'],
           ['Raquette', 'Détruite'], ['Petite', 'Balle'], ['Balle', 'Rapide'], ['Mini', 'Raquette'], ['Plafond', 'qui Descend']],
    'es': [['Paleta', 'Ancha'], ['Bola', 'Taladro'], ['Mecha'], ['Bola de', 'Fuego'], ['Paleta', 'Armada'],
           ['Paleta', 'Imantada'], ['Paleta', 'Estrecha'], ['Vida', 'Extra'], ['Salto de', 'Nivel'],
           ['Ladrillos', 'Frágiles'], ['Bola', 'Lenta'], ['Explosión', 'en Cadena'], ['Bolas', 'Múltiples'],
           ['Paleta', 'Destruida'], ['Bola', 'Pequeña'], ['Bola', 'Rápida'], ['Mini', 'Paleta'], ['Techo', 'que Baja']],
}
TEK_SATIR_OZGUN = {371}   # FireBall özgünde tek satır


def cevir(kaynak_pcx, dil='tr'):
    """Özgün menü resmini açar, etiketleri o dildekilerle değiştirir; PIL resmi döner."""
    glifler, uyari = cikar(kaynak_pcx)
    assert not uyari, uyari
    g = turkce(glifler) if dil == 'tr' else latin(glifler)
    etiketler = ETIKETLER if dil == 'tr' else [(t, x0, x1, ETIKETLER_DIL[dil][i]) for i, (t, x0, x1, _) in enumerate(ETIKETLER)]
    im = Image.open(kaynak_pcx); px = im.load()
    for t, x0, x1, satirlar in etiketler:
        ozgun_iki = t not in TEK_SATIR_OZGUN
        alt, ust = (t - 2, t + 2 * H) if ozgun_iki else (t - 2, t + H)
        bas = min(x for x in range(x0, x1) for y in range(t, t + H) if px[x, y] == RENK)
        for y in range(alt, ust):
            for x in range(x0, x1):
                if px[x, y] == RENK: px[x, y] = 0
        for metin in satirlar:
            if bas + genislik(metin, g) > x1 + 3:
                raise ValueError(f'{metin!r} sığmıyor: {bas + genislik(metin, g)} > {x1}')
        if len(satirlar) == 1:
            ty = t + 4 if ozgun_iki else t
            yaz(px, bas, ty, satirlar[0], g)
        else:
            # İ'nin noktası üst satırdaki harfe yapışmasın: ikinci satır 1 px aşağı
            yaz(px, bas, t, satirlar[0], g); yaz(px, bas, t + H + (1 if 'İ' in satirlar[1] else 0), satirlar[1], g)
    return im
