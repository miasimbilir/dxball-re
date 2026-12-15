"""DX-Ball RE simgesi (kullanıcı seçimi 16.12.2026, "seçenek 2"): kendi çizimimiz.
32x32 piksel: üstte mor-altın "DX", altta altın-turuncu "RE", arada sol üstten gelip sağa inen,
izli gümüş top. Oyunun ya da başka bir uygulamanın logosundan alınmadı.
Çıktı: paket/mac/simge_1024.png (Mac: iconutil), paket/simge.ico (Windows exe).
Kullanım: py -3 -I araclar/simge_ciz.py paket"""
import sys, os, math
from PIL import Image, ImageDraw
G = 32
im = Image.new('RGBA', (G, G)); p = im.load()
for y in range(G):
    for x in range(G): p[x, y] = (24 + y // 4, 8, 34 + y // 2, 255)
def harf(desen, x0, y0, ust, alt, o=2):
    for j, s in enumerate(desen):
        for i, c in enumerate(s):
            if c == '#':
                for dy in range(o):
                    for dx in range(o):
                        t = (j * o + dy) / (len(desen) * o)
                        p[x0 + i * o + dx, y0 + j * o + dy] = tuple(int(a * (1 - t) + b * t) for a, b in zip(ust, alt)) + (255,)
def top(cx, cy, r):
    for y in range(int(cy - r - 1), int(cy + r + 2)):
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            if math.hypot(x + .5 - cx, y + .5 - cy) <= r:
                k = math.hypot(x + .5 - (cx - r * .45), y + .5 - (cy - r * .45)) / (1.9 * r)
                v = int(250 - 150 * min(1, k))
                p[x, y] = (v, v, min(255, v + 18), 255)
    p[int(cx - r * .45), int(cy - r * .45)] = (255, 255, 255, 255)
MOR = ((255, 214, 120), (130, 70, 230)); TUR = ((255, 214, 90), (230, 90, 30))
harf(["####.", "#...#", "#...#", "#...#", "####."], 4, 2, *MOR)
harf(["#...#", ".#.#.", "..#..", ".#.#.", "#...#"], 18, 2, *MOR)
harf(["####.", "#...#", "####.", "#..#.", "#...#"], 4, 21, *TUR)
harf(["#####", "#....", "####.", "#....", "#####"], 18, 21, *TUR)
for k, (x, y) in enumerate([(11, 15), (7, 14), (3, 13)]):
    v = 170 - k * 45; p[x, y] = (v, v, v + 30, 255); p[x + 1, y] = (v - 20, v - 20, v + 10, 255)
top(16.0, 16.5, 3.2)

def yuvarlat(b, r):
    m = Image.new('L', b.size, 0); ImageDraw.Draw(m).rounded_rectangle([0, 0, b.size[0] - 1, b.size[1] - 1], radius=r, fill=255)
    b = b.copy(); b.putalpha(m); return b
cikti = sys.argv[1]
os.makedirs(os.path.join(cikti, 'mac'), exist_ok=True)
b = yuvarlat(im.resize((832, 832), Image.NEAREST), 185)
son = Image.new('RGBA', (1024, 1024)); son.paste(b, (96, 96), b)
son.save(os.path.join(cikti, 'mac', 'simge_1024.png'))
ico = yuvarlat(im.resize((256, 256), Image.NEAREST), 56)
ico.save(os.path.join(cikti, 'simge.ico'), sizes=[(256, 256), (64, 64), (48, 48), (32, 32), (16, 16)])
im.save(os.path.join(cikti, 'simge_32.png'))
print('tamam')

# --- Logo: saydam zeminde "DX-BALL RE" (simgeyle aynı piksel harfler), RecompLauncher sayfasında arka planın üstünde
H = {'D': ["####.", "#...#", "#...#", "#...#", "####."], 'X': ["#...#", ".#.#.", "..#..", ".#.#.", "#...#"],
     '-': [".....", ".....", "####.", ".....", "....."], 'B': ["####.", "#...#", "####.", "#...#", "####."],
     'A': [".###.", "#...#", "#####", "#...#", "#...#"], 'L': ["#....", "#....", "#....", "#....", "#####"],
     'R': ["####.", "#...#", "####.", "#..#.", "#...#"], 'E': ["#####", "#....", "####.", "#....", "#####"], ' ': ["...", "...", "...", "...", "..."]}
yazi = "DX-BALL RE"
gen = sum(len(H[c][0]) + 1 for c in yazi) - 1
L = Image.new('RGBA', (gen, 5), (0, 0, 0, 0)); lp = L.load(); x = 0
for k, c in enumerate(yazi):
    d = H[c]
    for j, s in enumerate(d):
        for i, ch in enumerate(s):
            if ch == '#':
                t = j / 4.0
                u, a2 = (MOR if k < 7 else TUR)   # DX-BALL mor, RE turuncu
                lp[x + i, j] = tuple(int(a * (1 - t) + b * t) for a, b in zip(u, a2)) + (255,)
    x += len(d[0]) + 1
olcek = 24
L = L.resize((gen * olcek, 5 * olcek), Image.NEAREST)
kenar = Image.new('RGBA', (L.width + 2 * olcek, L.height + 2 * olcek), (0, 0, 0, 0))
golge = Image.new('RGBA', L.size, (0, 0, 0, 0)); golge.putalpha(L.getchannel('A').point(lambda v: 150 if v else 0))
kenar.paste(golge, (olcek + olcek // 3, olcek + olcek // 3), golge); kenar.paste(L, (olcek, olcek), L)
kenar.save(os.path.join(cikti, 'logo_saydam.png')); print('logo', kenar.size)
