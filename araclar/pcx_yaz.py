"""Özgün PCX'in başlığını ve paletini koruyarak yeni piksellerle PCX yazar (8 bit, RLE)."""


def yaz(ozgun_yol, piksel_resmi, cikti_yol):
    d = open(ozgun_yol, 'rb').read()
    baslik, palet = d[:128], d[-769:]
    assert palet[0] == 0x0C
    w = (d[8] | d[9] << 8) - (d[4] | d[5] << 8) + 1
    h = (d[10] | d[11] << 8) - (d[6] | d[7] << 8) + 1
    bpl = d[66] | d[67] << 8
    px = piksel_resmi.load()
    out = bytearray(baslik)
    for y in range(h):
        satir = bytes(px[x, y] if x < w else 0 for x in range(bpl))
        i = 0
        while i < len(satir):
            c = satir[i]; n = 1
            while i + n < len(satir) and satir[i + n] == c and n < 63: n += 1
            if n > 1 or c >= 0xC0: out += bytes([0xC0 | n, c])
            else: out.append(c)
            i += n
    out += palet
    open(cikti_yol, 'wb').write(out)
