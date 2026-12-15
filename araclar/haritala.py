"""DXBALL.EXE'yi özyinelemeli olarak söker, işlevleri ve çağrı grafiğini çıkarır.

Kullanım: py -3 -I araclar/haritala.py <DXBALL.EXE> <çıktı klasörü>
Çıktılar:
  islevler.txt  : her işlev için adres, boy, çağırdıkları, kullandığı API'ler ve metinler
  sokum/<adres>.asm : her işlevin sökümü (etiketli)
"""
import sys, os, struct, collections
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

exe, out = sys.argv[1], sys.argv[2]
os.makedirs(os.path.join(out, 'sokum'), exist_ok=True)
pe = pefile.PE(exe)
BASE = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
text = next(s for s in pe.sections if s.Name.startswith(b'.text'))
T0 = BASE + text.VirtualAddress
T1 = T0 + text.Misc_VirtualSize

def in_text(a): return T0 <= a < T1
def in_img(a): return BASE <= a < BASE + len(img)

# İçe aktarım tablosu: IAT adresi -> "DLL!işlev"
iat = {}
for e in pe.DIRECTORY_ENTRY_IMPORT:
    for i in e.imports:
        iat[i.address] = e.dll.decode().split('.')[0].upper() + '!' + (i.name.decode() if i.name else f'#{i.ordinal}')

def cstr(a, mx=80):
    """a adresinde yazdırılabilir bir C dizgesi varsa döndürür."""
    if not in_img(a) or in_text(a): return None
    o = a - BASE; b = img[o:o + mx + 1]
    n = b.find(b'\0')
    if n < 4: return None
    s = b[:n]
    if all(32 <= c < 127 or c in (9, 10, 13) for c in s): return s.decode()
    return None

md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True

funcs = {}          # başlangıç -> bilgi
queue = [BASE + pe.OPTIONAL_HEADER.AddressOfEntryPoint]
# .data içindeki işlev göstericisi tabloları da köktür
_d = next(s for s in pe.sections if s.Name.startswith(b'.data'))
for _o in range(_d.VirtualAddress, _d.VirtualAddress + _d.SizeOfRawData - 3, 4):
    _v = struct.unpack_from('<I', img, _o)[0]
    if in_text(_v) and _v not in queue: queue.append(_v)
seen_fn = set(queue)

def jumptable(insn, blk_insns):
    """jmp dword ptr [reg*4 + tablo] biçimindeki switch tablolarını çözer."""
    op = insn.operands[0]
    if op.type != X86_OP_MEM or op.mem.scale != 4 or op.mem.base != 0 or not in_img(op.mem.disp) or in_text(op.mem.disp) and False:
        return []
    t = op.mem.disp; hedefler = []
    for k in range(256):
        o = t - BASE + 4 * k
        if o + 4 > len(img): break
        v = struct.unpack_from('<I', img, o)[0]
        if not in_text(v): break
        hedefler.append(v)
    return hedefler

STARTS = set()   # bilinen işlev başları: bunlara atlayış kuyruk çağrısıdır

def uzak_giris(src, t):
    """Uzaktaki, 16 bayt hizalı ve öncesi ret/dolgu olan atlayış hedefi ayrı bir işlevdir."""
    if not in_text(t) or t % 16 or abs(t - src) < 0x100: return False
    o = t - BASE
    return img[o - 1] in (0xC3, 0x90, 0xCC) or img[o - 3] == 0xC2

def analyze(start):
    blocks = set(); todo = [start]; insns = {}
    calls = set(); apis = set(); strs = set(); datarefs = set()
    while todo:
        a = todo.pop()
        if a in insns or not in_text(a): continue
        o = a - BASE
        for insn in md.disasm(bytes(img[o:o + 0x4000]), a):
            if insn.address in insns: break
            insns[insn.address] = insn
            m = insn.mnemonic
            for op in insn.operands:
                v = op.imm if op.type == X86_OP_IMM else (op.mem.disp if op.type == X86_OP_MEM and op.mem.base == 0 else None)
                if v is None: continue
                v &= 0xffffffff
                if v in iat: apis.add(iat[v])
                else:
                    s = cstr(v)
                    if s: strs.add((v, s))
                    elif in_img(v) and not in_text(v) and v >= BASE + 0x15000: datarefs.add(v)
                    elif op.type == X86_OP_IMM and in_text(v) and m in ('push', 'mov'):
                        calls.add(v)  # olasi geri cagirma (WindowProc vb.)
            if m == 'call':
                op = insn.operands[0]
                if op.type == X86_OP_IMM and in_text(op.imm): calls.add(op.imm)
            if m == 'jmp' or (m.startswith('j') and m != 'jmp'):
                op = insn.operands[0]
                if op.type == X86_OP_IMM:
                    if (op.imm in STARTS or (m == 'jmp' and uzak_giris(insn.address, op.imm))) and op.imm != start:
                        calls.add(op.imm)          # kuyruk çağrısı: izleme
                    else:
                        todo.append(op.imm)
                elif m == 'jmp':
                    for t in jumptable(insn, insns):
                        if (t in STARTS or uzak_giris(insn.address, t)) and t != start: calls.add(t)
                        else: todo.append(t)
                if m == 'jmp': break
            if m in ('ret', 'retn', 'int3', 'hlt'): break
            if m == 'call' and insn.operands[0].type == X86_OP_MEM and iat.get(insn.operands[0].mem.disp, '').endswith(('ExitProcess', 'RtlUnwind_', 'TerminateProcess')):
                break
    return insns, calls, apis, strs, datarefs

while queue:
    f = queue.pop()
    insns, calls, apis, strs, datarefs = analyze(f)
    funcs[f] = dict(insns=insns, calls=calls, apis=apis, strs=strs, datarefs=datarefs)
    for c in calls:
        if c not in seen_fn: seen_fn.add(c); queue.append(c)

# Ulaşılamayan kod: işlev başı kalıbı (push ebp; mov ebp,esp ya da sub esp) arayıp ekle
covered = set()
for f in funcs.values(): covered.update(f['insns'])
raw = bytes(img[T0 - BASE:T1 - BASE])
added = True
while added:
    added = False
    for k in range(len(raw) - 3):
        a = T0 + k
        if a in covered or a in funcs: continue
        if raw[k:k + 3] == b'\x55\x8b\xec' and (k == 0 or raw[k - 1] in (0xc3, 0xcc, 0x90) or raw[k - 3] == 0xc2):
            insns, calls, apis, strs, datarefs = analyze(a)
            funcs[a] = dict(insns=insns, calls=calls, apis=apis, strs=strs, datarefs=datarefs, kok=True)
            covered.update(insns); added = True
            for c in calls:
                if c not in funcs:
                    i2 = analyze(c); funcs[c] = dict(insns=i2[0], calls=i2[1], apis=i2[2], strs=i2[3], datarefs=i2[4]); covered.update(i2[0])

# İkinci geçiş: tüm işlev başları bilinirken yeniden çözümle (kuyruk çağrılarını ayır)
for tur in range(4):
    STARTS = set(funcs)
    yeni = {}
    for f in sorted(funcs):
        insns, calls, apis, strs, datarefs = analyze(f)
        yeni[f] = dict(insns=insns, calls=calls, apis=apis, strs=strs, datarefs=datarefs, kok=funcs[f].get('kok'))
        for c in calls:
            if c not in funcs and c not in yeni and in_text(c):
                i2 = analyze(c); yeni[c] = dict(insns=i2[0], calls=i2[1], apis=i2[2], strs=i2[3], datarefs=i2[4])
    degisti = set(yeni) != set(funcs)
    funcs = yeni
    if not degisti: break

callers = collections.defaultdict(set)
for f, i in funcs.items():
    for c in i['calls']: callers[c].add(f)

with open(os.path.join(out, 'islevler.txt'), 'w', encoding='utf-8') as fo:
    for f in sorted(funcs):
        i = funcs[f]; n = sum(x.size for x in i['insns'].values())
        fo.write(f"\n=== sub_{f:06x}  boy={n}  komut={len(i['insns'])}  cagiran={len(callers[f])}{'  (koksuz)' if i.get('kok') else ''}\n")
        if i['calls']: fo.write('  cagirir: ' + ' '.join(f'sub_{c:06x}' for c in sorted(i['calls'])) + '\n')
        if i['apis']: fo.write('  api: ' + ' '.join(sorted(i['apis'])) + '\n')
        for a, s in sorted(i['strs']): fo.write(f'  metin {a:06x}: {s!r}\n')
        if i['datarefs']: fo.write('  veri: ' + ' '.join(f'{d:06x}' for d in sorted(i['datarefs'])[:24]) + (' ...' if len(i['datarefs']) > 24 else '') + '\n')
        with open(os.path.join(out, 'sokum', f'sub_{f:06x}.asm'), 'w', encoding='utf-8') as fa:
            for a in sorted(i['insns']):
                x = i['insns'][a]; ek = ''
                for op in x.operands:
                    v = op.imm if op.type == X86_OP_IMM else (op.mem.disp if op.type == X86_OP_MEM and op.mem.base == 0 else None)
                    if v is None: continue
                    v &= 0xffffffff
                    if v in iat: ek += '  ; ' + iat[v]
                    elif v in funcs: ek += f'  ; sub_{v:06x}'
                    else:
                        s = cstr(v)
                        if s: ek += f'  ; {s[:60]!r}'
                fa.write(f'{a:06x}  {x.mnemonic:6s} {x.op_str}{ek}\n')

tot = sum(sum(x.size for x in i['insns'].values()) for i in funcs.values())
print(f'islev: {len(funcs)}  kapsanan bayt: {tot} / {T1 - T0}')
