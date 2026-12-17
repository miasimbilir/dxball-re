"""HIGHSCOR.PCX'teki "High Score" başlığını Türkçe "Yüksek Skor" ile değiştirir.

Paletteki tonlar: mor panel 64-79, yeşil dolgu 48 (parlak, ortada) .. 63, siyah kenar 31.
1) Eski yazı panelden silinir: her yazı pikseli, aynı satırdaki en yakın sol ve sağ mor
   piksellerin ton değerleri arasında doğrusal ara değerle doldurulur.
2) Yeni yazı bir TrueType yazı tipinden 4 kat büyük çizilip eşiklenir (palet ayrık, yumuşatma yok),
   2 px siyah kenar eklenir, dolgu y'ye göre yeşil geçişle boyanır.
Kullanım: py -3 araclar/yuksek_skor_baslik.py <HIGHSCOR.PCX> <çıktı.pcx|png> [yazı tipi] [boy] [metin]
"""
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

MOR0, MOR1, YESIL0, YESIL1, SIYAH = 64, 79, 48, 63, 31
PANEL = (160, 8, 480, 120)
YAZI_Y = (34, 96)          # özgün yazının dolgu satırları (geçişin ölçeği)
ORTA_Y = 61                # en parlak satır


def sil(im):
    px = im.load(); x0, y0, x1, y1 = PANEL
    for y in range(y0, y1):
        mor = [x for x in range(x0, x1) if MOR0 <= px[x, y] <= MOR1]
        if not mor: continue
        for x in range(x0, x1):
            v = px[x, y]
            if MOR0 <= v <= MOR1 or not (v == SIYAH or YESIL0 <= v <= YESIL1): continue
            sol = max((m for m in mor if m < x), default=None); sag = min((m for m in mor if m > x), default=None)
            if sol is None: px[x, y] = px[sag, y]
            elif sag is None: px[x, y] = px[sol, y]
            else:
                a, b = px[sol, y], px[sag, y]
                px[x, y] = round(a + (b - a) * (x - sol) / (sag - sol))


def maske(metin, yol, boy, olc=4):
    f = ImageFont.truetype(yol, boy * olc)
    l, t, r, b = f.getbbox(metin)
    m = Image.new('L', (r - l + 8 * olc, b - t + 8 * olc), 0)
    ImageDraw.Draw(m).text((4 * olc - l, 4 * olc - t), metin, font=f, fill=255)
    m = m.resize((m.width // olc, m.height // olc), Image.LANCZOS)
    return m.point(lambda v: 255 if v >= 128 else 0)


def yaz(im, metin, yol, boy):
    m = maske(metin, yol, boy)
    kenar = m.filter(ImageFilter.MaxFilter(3))        # 1 px kenar (özgündeki gibi)
    x0, y0, x1, y1 = PANEL
    ox = x0 + (x1 - x0 - kenar.width) // 2
    oy = y0 + (y1 - y0 - kenar.height) // 2
    px = im.load(); mp = m.load(); kp = kenar.load()
    ust, alt = oy + 2, oy + m.height - 2
    for y in range(kenar.height):
        for x in range(kenar.width):
            X, Y = ox + x, oy + y
            if not (x0 <= X < x1 and y0 <= Y < y1): continue
            if mp[x, y]:
                # dolgu: ortada 48, kenarlara doğru 56'ya kadar koyulaşır (özgündeki gibi)
                orta = (ust + alt) / 2; yari = max(1, (alt - ust) / 2)
                px[X, Y] = YESIL0 + min(9, round(abs(Y - orta) / yari * 8))
            elif kp[x, y]:
                px[X, Y] = SIYAH
    return kenar.size


if __name__ == '__main__':
    src, out = sys.argv[1], sys.argv[2]
    font = sys.argv[3] if len(sys.argv) > 3 else r'C:\Windows\Fonts\MTCORSVA.TTF'   # kullanıcı seçimi (15.12.2026)
    boy = int(sys.argv[4]) if len(sys.argv) > 4 else 62
    metin = sys.argv[5] if len(sys.argv) > 5 else 'Yüksek Skor'   # fr: Meilleurs Scores, es: Récords
    im = Image.open(src)
    sil(im)
    print('boyut', yaz(im, metin, font, boy))
    if out.lower().endswith('.pcx'):
        sys.path.insert(0, os.path.dirname(__file__)); import pcx_yaz
        pcx_yaz.yaz(src, im, out)
    else:
        im.convert('RGB').save(out)
