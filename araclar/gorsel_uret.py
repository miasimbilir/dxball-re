"""Launcher/GitHub görselleri (kendi çizimimiz + oyunun bizim recomp'umuzdaki ekran görüntüleri).
Çıktılar paket/gorsel/: poster_600x900.png (kitaplık kapağı), arkaplan_1920x1080.png (sayfa arka planı),
grid_920x430.png, sosyal_1280x640.png (GitHub Social preview), banner_1280x320.png (README).
Kullanım: py -3 -I araclar/gorsel_uret.py"""
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageEnhance
K = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(K)
O = 'paket/gorsel'; os.makedirs(O, exist_ok=True)
logo = Image.open('paket/logo_saydam.png').convert('RGBA')
simge = Image.open('paket/simge_32.png').convert('RGBA')
oyun = Image.open('depo/images/game.png').convert('RGB')
crt = Image.open('depo/images/crt.png').convert('RGB')
giris = Image.open('depo/images/intro.png').convert('RGB')
def font(b):
    for f in ['C:/Windows/Fonts/segoeuib.ttf', 'C:/Windows/Fonts/arialbd.ttf']:
        if os.path.exists(f): return ImageFont.truetype(f, b)
    return ImageFont.load_default()
def zemin(w, h):
    im = Image.new('RGB', (w, h)); d = ImageDraw.Draw(im)
    for y in range(h):
        t = y / h; d.line([(0, y), (w, y)], fill=(int(28 + 20 * t), int(8 + 4 * t), int(40 + 50 * t)))
    return im
def bulanik(src, w, h, karart=0.35):
    s = src.resize((w, int(src.height * w / src.width)), Image.LANCZOS)
    if s.height < h: s = src.resize((int(src.width * h / src.height), h), Image.LANCZOS)
    x = (s.width - w) // 2; y = (s.height - h) // 2
    s = s.crop((x, y, x + w, y + h)).filter(ImageFilter.GaussianBlur(10))
    return ImageEnhance.Brightness(s).enhance(karart)
def yapistir(dst, im, x, y): dst.paste(im, (x, y), im if im.mode == 'RGBA' else None)
def olcekli_logo(w):
    return logo.resize((w, int(logo.height * w / logo.width)), Image.NEAREST)
def simge_b(b): return simge.resize((b, b), Image.NEAREST)

# poster 600x900
p = zemin(600, 900); p.paste(bulanik(oyun, 600, 900, 0.30))
yapistir(p, simge_b(256), 172, 60)
L = olcekli_logo(520); yapistir(p, L, 40, 360)
d = ImageDraw.Draw(p); f = font(28)
t = "1996 · recompiled"; d.text((300 - d.textlength(t, font=f) / 2, 465), t, font=f, fill=(230, 200, 255))
k = crt.resize((480, 360), Image.LANCZOS); p.paste(k, (60, 520))
p.save(O + '/poster_600x900.png')
# arka plan 1920x1080: CRT oyun ekranı ortada, bulanık kopyası zeminde
a = bulanik(crt, 1920, 1080, 0.40)
c = crt.resize((1040, 780), Image.LANCZOS)
a.paste(c, ((1920 - 1040) // 2, (1080 - 780) // 2))
a.save(O + '/arkaplan_1920x1080.png')
# grid 920x430
g = zemin(920, 430); g.paste(bulanik(oyun, 920, 430, 0.35))
yapistir(g, simge_b(256), 40, 87)
L = olcekli_logo(560); yapistir(g, L, 330, 170)
g.save(O + '/grid_920x430.png')
# sosyal 1280x640
s = zemin(1280, 640); s.paste(bulanik(giris, 1280, 640, 0.28))
yapistir(s, simge_b(288), 80, 176)
L = olcekli_logo(800); yapistir(s, L, 420, 200)
d = ImageDraw.Draw(s); f = font(40)
d.text((440, 340), "DX-Ball (1996) recompiled for today's PCs", font=f, fill=(240, 220, 255))
d.text((440, 400), "with a CRT filter and a Turkish translation", font=font(32), fill=(210, 190, 235))
s.save(O + '/sosyal_1280x640.png')
# banner 1280x320
b = zemin(1280, 320); b.paste(bulanik(oyun, 1280, 320, 0.35))
yapistir(b, simge_b(224), 60, 48)
L = olcekli_logo(860); yapistir(b, L, 330, 110)
b.save(O + '/banner_1280x320.png')
print('tamam')
