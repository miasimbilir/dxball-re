"""Windows yayın paketi (RecompLauncher biçimi): taşınabilir ZIP, kurulum programı yok.
İçerik: dxball.exe, SDL3.dll, tr|fr|es/METINLER.TXT, GeneralUser-GS.sf2, Lisanslar/, recomplauncher.json, OKUBENI.txt.
Oyun dosyaları ve oyundan türeyen dosyalar GİRMEZ (Türkçe yazı tipleri/resimler ilk açılışta oyuncunun
dosyalarından kurulur). Paket aracı yasak dosya görürse durur.
Kullanım: py -3 -I araclar/paketle-windows.py   ->  paket/cikti/DX-Ball-RE-<sürüm>-windows-x64.zip"""
import os, re, sys, zipfile, hashlib
KOK = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(KOK)
surum = re.search(r'#define DXB_SURUM\s+"([^"]+)"', open('src/oyun/surum.h', encoding='utf-8').read()).group(1)
OKUBENI = f"""DX-Ball RE {surum}
A recompilation of DX-Ball 1.09 (1996-1998, Michael P. Welch) for today's PCs, with Turkish, French and Spanish translations (French and Spanish still need a native speaker's review).

You need your own copy of DX-Ball 1.07 or 1.09 (the game folder, its .zip, or the original
dxball19.exe setup file). No game files are included here.

With RecompLauncher: add the recomp, point it at your copy, press Play.
By hand: run  dxball.exe --prepare --game=<your copy>  once, then start dxball.exe.

Boards: pick DX BALL RE (12 new boards) in the settings, or put your own .bds files in saves/boards.
F9 saves a screenshot.

Recomp and translations: MiAsimBilir. DX-Ball (c) 1996-1998 Michael P. Welch.
Third-party: SDL3 (zlib), TinySoundFont (MIT), GeneralUser GS (see Lisanslar/).
"""
dosyalar = [
    ('build/Release/dxball.exe', 'dxball.exe'),
    ('build/Release/SDL3.dll', 'SDL3.dll'),
    ('ceviri/veri/METINLER.TXT', 'tr/METINLER.TXT'),
    ('ceviri/diller/fr/METINLER.TXT', 'fr/METINLER.TXT'),
    ('ceviri/diller/es/METINLER.TXT', 'es/METINLER.TXT'),
    ('ucuncu/generaluser-gs/GeneralUser-GS.sf2', 'GeneralUser-GS.sf2'),
    ('paket/lisanslar/TinySoundFont-MIT.txt', 'Lisanslar/TinySoundFont-MIT.txt'),
    ('paket/lisanslar/GeneralUser-GS-LICENSE.txt', 'Lisanslar/GeneralUser-GS-LICENSE.txt'),
    ('ucuncu/sdl3/licenses/SDL3/LICENSE.txt', 'Lisanslar/SDL3-zlib.txt'),
    ('boards/dx-ball-re.bds', 'boards/dx-ball-re.bds'),   # kendi çizdiğimiz bölümler (araclar/make_boards.py)
    ('paket/windows/recomplauncher.json', 'recomplauncher.json'),
]
# oyun dosyası denetimi: hiçbir paket dosyası oyunun (1.07/1.09) dosyalarıyla aynı olmamalı
oyun = set()
for k in ['indirilen/dxball-1.09'] + sys.argv[1:]:
    for f in os.listdir(k): oyun.add(hashlib.sha256(open(os.path.join(k, f), 'rb').read()).hexdigest())
for kaynak, _ in dosyalar:
    if hashlib.sha256(open(kaynak, 'rb').read()).hexdigest() in oyun: sys.exit('DUR: oyun dosyası pakette: ' + kaynak)
os.makedirs('paket/cikti', exist_ok=True)
cikti = f'paket/cikti/DX-Ball-RE-{surum}-windows-x64.zip'
with zipfile.ZipFile(cikti, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for kaynak, hedef in dosyalar: z.write(kaynak, hedef)
    z.writestr('OKUBENI.txt', OKUBENI)
veri = open(cikti, 'rb').read()
print(cikti, len(veri), 'bayt, sha256', hashlib.sha256(veri).hexdigest())
