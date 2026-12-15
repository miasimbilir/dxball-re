"""DX-Ball .sbk (sprite bankası) okuma/yazma ve önizleme.

Biçim: int32 sayı; her sprite: int32 en, int32 boy, uint8 karakter kodu (ck),
int32 alt (taban çizgisi kayması), en*boy bayt 8 bit piksel (satırlar alttan üste).
Renkler, o ekranda yüklü PCX'in paletinden gelir; 0 saydam.

Kullanım:
  py -3 araclar/sbk.py dok <dosya.sbk>                       # sprite listesi
  py -3 araclar/sbk.py onizle <dosya.sbk> <paletli.pcx> <cikti.png> [olcek]
"""
import sys, struct


def oku(yol):
    d = open(yol, 'rb').read()
    n = struct.unpack_from('<i', d, 0)[0]
    p = 4; sp = []
    for _ in range(n):
        w, h = struct.unpack_from('<ii', d, p); ck = d[p + 8]; alt = struct.unpack_from('<i', d, p + 9)[0]
        p += 13
        ham = d[p:p + w * h]; p += w * h
        satirlar = [ham[(h - 1 - y) * w:(h - y) * w] for y in range(h)]   # üstten alta
        sp.append(dict(w=w, h=h, ck=ck, alt=alt, px=[bytearray(s) for s in satirlar]))
    return sp


def yaz(yol, sp):
    out = bytearray(struct.pack('<i', len(sp)))
    for s in sp:
        out += struct.pack('<ii', s['w'], s['h']) + bytes([s['ck']]) + struct.pack('<i', s['alt'])
        for y in range(s['h'] - 1, -1, -1):
            out += bytes(s['px'][y])
    open(yol, 'wb').write(out)


def pcx_palet(yol):
    d = open(yol, 'rb').read()
    assert d[-769] == 0x0C
    p = d[-768:]
    return [tuple(p[3 * i:3 * i + 3]) for i in range(256)]


def onizle(sp, palet, cikti, olcek=2, sutun=16):
    from PIL import Image, ImageDraw
    hw = max(s['w'] for s in sp) + 4; hh = max(s['h'] for s in sp) + 14
    satir = (len(sp) + sutun - 1) // sutun
    im = Image.new('RGB', (sutun * hw, satir * hh), (40, 40, 48))
    dr = ImageDraw.Draw(im)
    for i, s in enumerate(sp):
        ox, oy = (i % sutun) * hw + 2, (i // sutun) * hh + 12
        c = chr(s['ck']) if 32 < s['ck'] < 127 else f"{s['ck']:02x}"
        dr.text((ox, oy - 11), c, fill=(255, 255, 0))
        for y in range(s['h']):
            for x in range(s['w']):
                v = s['px'][y][x]
                if v: im.putpixel((ox + x, oy + y), palet[v])
    im = im.resize((im.width * olcek, im.height * olcek), Image.NEAREST)
    im.save(cikti)


if __name__ == '__main__':
    k = sys.argv[1]
    sp = oku(sys.argv[2])
    if k == 'dok':
        print(len(sp), 'sprite')
        print(' '.join((chr(s['ck']) if 32 < s['ck'] < 127 else f"<{s['ck']:02x}>") + f"{s['w']}x{s['h']}" + (f"a{s['alt']}" if s['alt'] else '') for s in sp))
    elif k == 'onizle':
        onizle(sp, pcx_palet(sys.argv[3]), sys.argv[4], int(sys.argv[5]) if len(sys.argv) > 5 else 2)
