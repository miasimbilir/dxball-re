"""Oyun kodunun eriştiği genel değişkenleri, tabloları ve CRT çağrılarını çıkarır.

Kullanım: py -3 araclar/veri_haritasi.py <DXBALL.EXE> cozumleme
Çıktı: cozumleme/veri.txt      (adres, boyut, erişim türleri, kullanan işlevler, ilk baytlar)
       cozumleme/crt.txt       (oyunun çağırdığı CRT işlevleri ve çağıranlar)
       cozumleme/cakisma.txt   (birbirine binen işlev aralıkları)
"""
import sys, os, re, glob, collections, struct
import pefile

exe, out = sys.argv[1], sys.argv[2]
pe = pefile.PE(exe)
img = pe.get_memory_mapped_image()
BASE = 0x400000
GAME_END = 0x40df30
D0, D1 = 0x415000, 0x437290
INIT_END = 0x41a800          # .data'nın dosyada saklanan (ilk değerli) kısmı
IAT_END = 0x4151a0

refs = collections.defaultdict(lambda: dict(sizes=set(), idx=False, addr_of=False, funcs=set(), base_off=set()))
crt = collections.defaultdict(set)
ranges = {}

for f in sorted(glob.glob(os.path.join(out, 'sokum', 'sub_*.asm'))):
    fa = int(os.path.basename(f)[4:10], 16)
    lines = open(f, encoding='utf-8').read().splitlines()
    addrs = [int(l.split()[0], 16) for l in lines if l.strip()]
    if addrs: ranges[fa] = (min(addrs), max(addrs))
    if fa >= GAME_END: continue
    for l in lines:
        body = l.split(';')[0]
        for m in re.finditer(r'(byte|word|dword|qword|tbyte|xmmword)? ?ptr \[([^\]]+)\]', body):
            size, expr = m.group(1), m.group(2)
            for h in re.findall(r'0x[0-9a-f]+', expr):
                v = int(h, 16)
                if D0 <= v < D1 and v >= IAT_END:
                    r = refs[v]; r['sizes'].add(size); r['funcs'].add(fa)
                    if re.search(r'e[a-z]{2}', expr): r['idx'] = True
        # adresin kendisi değer olarak kullanılıyor (push 0x41..., mov reg, 0x41..., lea)
        m = re.match(r'\s*\S+\s+(push|mov|lea|cmp|add|sub)\s+(.*)', body)
        if m:
            for h in re.findall(r'(?<![\[+*] )(?<!\[)0x[0-9a-f]{6}\b', m.group(2)):
                v = int(h, 16)
                if D0 <= v < D1 and v >= IAT_END and 'ptr [' not in m.group(2).split(h)[0][-12:]:
                    refs[v]['addr_of'] = True; refs[v]['funcs'].add(fa)
        m = re.match(r'\s*\S+\s+call\s+0x([0-9a-f]+)', body)
        if m and int(m.group(1), 16) >= GAME_END:
            crt[int(m.group(1), 16)].add(fa)

def cstr(a):
    o = a - BASE; b = img[o:o + 64]; n = b.find(b'\0')
    if n >= 2 and all(32 <= c < 127 for c in b[:n]): return b[:n].decode()
    return None

keys = sorted(refs)
with open(os.path.join(out, 'veri.txt'), 'w', encoding='utf-8') as fo:
    fo.write('# adres  bosluk  boyutlar  [i=indisli a=adresi alinir]  ilk_deger  islevler\n')
    for i, a in enumerate(keys):
        r = refs[a]
        gap = (keys[i + 1] if i + 1 < len(keys) else D1) - a
        init = a < INIT_END
        ilk = ''
        if init:
            s = cstr(a)
            ilk = repr(s) if s else img[a - BASE:a - BASE + min(gap, 16)].hex(' ')
        else:
            ilk = 'bss'
        fl = ('i' if r['idx'] else '-') + ('a' if r['addr_of'] else '-')
        sz = ','.join(sorted(x or '?' for x in r['sizes'])) or '-'
        fo.write(f"{a:06x} {gap:6d} {sz:14s} {fl} {ilk[:60]:60s} {' '.join(f'{x:06x}' for x in sorted(r['funcs']))}\n")

with open(os.path.join(out, 'crt.txt'), 'w', encoding='utf-8') as fo:
    for a in sorted(crt):
        fo.write(f"sub_{a:06x}  cagiran: {' '.join(f'{x:06x}' for x in sorted(crt[a]))}\n")

with open(os.path.join(out, 'cakisma.txt'), 'w', encoding='utf-8') as fo:
    rs = sorted(ranges.items())
    for i, (a, (lo, hi)) in enumerate(rs):
        for b, (lo2, hi2) in rs[i + 1:]:
            if lo2 > hi: break
            fo.write(f"sub_{a:06x} [{lo:06x}-{hi:06x}]  ile  sub_{b:06x} [{lo2:06x}-{hi2:06x}]\n")
print('degisken', len(keys), 'crt', len(crt))
