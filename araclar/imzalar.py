"""Oyun işlevlerinin bağımsız değişken sayısını ve dönüş değeri kullanılıp kullanılmadığını tahmin eder.
Kullanım: py -3 araclar/imzalar.py cozumleme  -> cozumleme/imzalar.txt"""
import sys, os, re, glob, collections
out = sys.argv[1]; GAME_END = 0x40dbf0
argc = collections.defaultdict(set); usesret = collections.defaultdict(bool); retn = {}
files = sorted(glob.glob(os.path.join(out, 'sokum', 'sub_*.asm')))
for f in files:
    fa = int(os.path.basename(f)[4:10], 16)
    L = [[x.strip() for x in (l.split(';')[0].split(None, 2) + ['', ''])[:3]] for l in open(f, encoding='utf-8')]
    for a, m, o in L:
        if m == 'ret' and o: retn[fa] = int(o, 0) // 4
    if fa >= GAME_END: continue
    for i, (a, m, o) in enumerate(L):
        mm = re.match(r'0x([0-9a-f]+)$', o)
        if m == 'call' and mm:
            t = int(mm.group(1), 16)
            n = 0
            for a2, m2, o2 in L[i + 1:i + 3]:
                k = re.match(r'esp, (0x[0-9a-f]+|\d+)$', o2)
                if m2 == 'add' and k: n = int(k.group(1), 0) // 4; break
            argc[t].add(n)
            for a2, m2, o2 in L[i + 1:i + 5]:
                if re.search(r'\b(eax|ax|al)\b', o2) and not re.match(r'(eax|ax|al),', o2) or (m2 in ('test', 'cmp') and re.search(r'\b(eax|ax|al)\b', o2)):
                    usesret[t] = True; break
                if re.match(r'(eax), ', o2) and m2 in ('mov', 'xor', 'pop', 'lea'): break
                if m2 in ('call', 'ret', 'jmp'): break
with open(os.path.join(out, 'imzalar.txt'), 'w', encoding='utf-8') as fo:
    fo.write('# islev  arg_sayisi(cagiranlarda gorulen)  donus_kullaniliyor  [stdcall ret N]\n')
    for f in files:
        fa = int(os.path.basename(f)[4:10], 16)
        if fa >= GAME_END: continue
        n = retn.get(fa)
        fo.write(f"sub_{fa:06x}  args={sorted(argc.get(fa, {'?'}), key=str)}  donus={'evet' if usesret[fa] else 'hayir'}{'  stdcall=' + str(n) if n else ''}\n")
