"""Veri bölümünde gösterici (pointer) tutan dword yuvalarını sezgisel olarak bulur.

Bir yuva gösterici sayılır, eğer:
  - [G]'den yüklenen yazmaç sonraki birkaç komutta bellek tabanı olarak kullanılıyorsa
    ([reg], [reg+..]) ya da 'call reg' / 'call [reg+..]' ile çağrılıyorsa (COM), veya
  - [G]'ye, malloc/new/fopen/LocalAlloc/GlobalLock/MapViewOfFile gibi bir çağrının
    dönüş değeri (eax) hemen yazılıyorsa, veya
  - yuvanın adresi (push 0x..) DirectDraw/DirectSound oluşturma çağrısına çıktı olarak veriliyorsa.
Dizi yuvaları ([reg*4+G]) da aynı kurallarla taban adresinde işaretlenir.

Kullanım: py -3 araclar/gosterici_yuvalari.py cozumleme  -> cozumleme/pslot.txt
"""
import sys, os, re, glob, collections

out = sys.argv[1]
GAME_END = 0x40dbf0
D0, D1 = 0x4151a0, 0x437290
ALLOC = {'40df40', '40e2f0', '40e190'}          # new, malloc, fopen
ALLOC_API = ('LocalAlloc', 'GlobalLock', 'MapViewOfFile', 'GlobalAlloc', 'CreateFileA', 'midiStreamOpen')
slots = collections.defaultdict(set)

for f in sorted(glob.glob(os.path.join(out, 'sokum', 'sub_*.asm'))):
    fa = int(os.path.basename(f)[4:10], 16)
    if fa >= GAME_END: continue
    L = [l.split(';') for l in open(f, encoding='utf-8').read().splitlines()]
    ins = [(x[0].split(None, 2) + ['', ''])[:3] for x in L]
    com = [x[1].strip() if len(x) > 1 else '' for x in L]
    for i, (a, m, ops) in enumerate(ins):
        mm = re.match(r'(e[a-z]{2}), dword ptr \[(?:(e[a-z]{2})\*4 \+ )?(0x[0-9a-f]+)\]$', ops)
        if m == 'mov' and mm:
            reg, g = mm.group(1), int(mm.group(3), 16)
            if not (D0 <= g < D1): continue
            for j in range(i + 1, min(i + 8, len(ins))):
                _, m2, o2 = ins[j]
                mb = re.search(r'\[' + reg + r'(?: ([+-]) (0x[0-9a-f]+|\d+))?\]', o2)
                if mb and m2 != 'lea' and not o2.startswith(reg + ',') and (not mb.group(2) or int(mb.group(2), 0) < 0x10000):
                    slots[g].add(f'taban@{a}'); break
                if m2 == 'call' and (o2 == reg or o2.startswith('dword ptr [' + reg)):
                    slots[g].add(f'cagri@{a}'); break
                if re.match(reg + r',', o2) and m2 in ('mov', 'lea', 'xor', 'pop'): break
        mm = re.match(r'dword ptr \[(?:e[a-z]{2}\*4 \+ )?(0x[0-9a-f]+)\], eax$', ops)
        if m == 'mov' and mm and i > 0:
            g = int(mm.group(1), 16)
            if not (D0 <= g < D1): continue
            for j in range(i - 1, max(i - 4, -1), -1):
                _, m2, o2 = ins[j]
                if m2 == 'call':
                    t = o2.replace('0x', '')
                    if t in ALLOC or any(api in com[j] for api in ALLOC_API):
                        slots[g].add(f'ayir@{a}')
                    break
        mm = re.match(r'(0x[0-9a-f]{6})$', ops)
        if m == 'push' and mm:
            g = int(mm.group(1), 16)
            if D0 <= g < D1:
                for j in range(i + 1, min(i + 6, len(ins))):
                    if ins[j][1] == 'call':
                        # COM çıktı parametresi: Create*/GetAttachedSurface (palet verisi gibi girdiler hariç)
                        if 'DirectDrawCreate' in com[j] or 'DSOUND' in com[j] or re.match(r'dword ptr \[e[a-z]{2} \+ 0x(10|14|18|30|c)\]', ins[j][2]):
                            slots[g].add(f'cikti@{a}')
                        break

slots.pop(0x42c148, None)   # palet girdileri (SetEntries'e veri), gösterici değil
with open(os.path.join(out, 'pslot.txt'), 'w', encoding='utf-8') as fo:
    fo.write('# gösterici yuvası adresi  kanıt\n')
    for g in sorted(slots):
        fo.write(f'{g:06x}  {" ".join(sorted(slots[g])[:4])}\n')
print(len(slots), 'yuva')
