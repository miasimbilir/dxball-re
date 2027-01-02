"""Draws DX-Ball RE's own board pack (boards/dx-ball-re.bds). Every board here is original.
Usage: py -3 araclar/make_boards.py
Only the left half is written down; the right half is its mirror image.
. empty   r red  G green  B blue  V violet  C cyan  O orange  P crimson  K pink  M magenta
T teal  D dark green  L lime  Y gold  S sky   W grey (3 hits)  # solid  ? hidden  * explosive  x turns solid"""
import os
TILE = dict(zip('.r#Wgkp?*GBVCOPKMTDLYxS', range(23)))
BOARDS = {
'Sunrise': '''
..........
........YY
......YYOO
.....YOOOO
....YOOrrr
...YOOrrrr
...YOrrrPP
..YOOrrPPP
SSSSSSSSSS
BBSSBBSSBB
.BB..BB..B''',
'Tulips': '''
..........
...K.K....
..KKKKK..P
..KKMKK.PP
...KMK..PP
....D....P
..D.D.D..D
...DDD..DD
....D....D
LLLLLLLLLL
GGGGGGGGGG''',
'Fuses': '''
..........
BBBBBBBBBB
BSSSS*SSSS
BS...*....
BS.*****..
BS.*VVV*..
BS.*V*V***
BS.*VVV*..
BS.*****..
BSSSS*SSSS
BBBBBBBBBB''',
'Invader': '''
..........
....GG....
.....GG...
....GGGGGG
...GGrGGGG
..GGGrGGGG
..GGGGGGGG
..G.GGGGGG
..G.GG....
.....GG.GG
..........''',
'Vault': '''
..........
#########.
#WWWWWWW#.
#WYYYYYW#.
#WY***YWWW
#WY*r*YWWW
#WY***YWWW
#WYYYYYW#.
#WWWWWWW#.
####.####.
..........''',
'Waves': '''
CC......CC
SCC....CCS
BSCC..CCSB
.BSCCCCSB.
..BSCCSB..
VV.BSSB..V
MVV.BB..VV
KMVV...VVM
.KMVV.VVMK
..KMVVVMK.
...KMVMK..''',
'Lantern': '''
.........#
........YY
.......YOO
......YOrr
.....YOr**
.....YOr**
.....YOr**
......YOrr
.......YOO
........YY
.....?????
.........r''',
'Pine Forest': '''
..........
....G.....
...GGG...D
..GGLGG.DD
...GLG..DD
..GGLGG.DD
.GGLLLGGDD
...GLG.DDD
.GGLLLGDDD
GGGLLLGGDD
....O....O
SSSSSSSSSS''',
'Pinwheel': '''
..........
PPPPP....C
.PPPP...CC
..PPP..CCC
...PP.CCCC
....P#####
YYYY#.....
.YYY#..***
..YY#..*V*
...Y#..***
....##....
..........''',
'Fish': '''
..........
O...OOOOO.
OO.OOYYYOO
OOOOYYYYYY
rOOYYYYYYY
rrOYYY?YYY
rOOYYYYYYY
OOOOYYYYYY
OO.OOYYYOO
O...OOOOO.
..S.....S.
SSSSSSSSSS''',
'Bricklayer': '''
WWWWWWWWWW
rr#rrrr#rr
OOOOOOOOOO
Y#YYYY#YYY
GGGGGGGGGG
CC#CCCC#CC
BBBBBBBBBB
V#VVVV#VVV
MMMMMMMMMM
....xx....
..........''',
'Finale': '''
r........*
Or......*V
YOr....*VM
GYOr..*VMK
CGYOr*VMKW
BCGYO#MKWW
CGYOr*VMKW
GYOr..*VMK
YOr....*VM
Or......*V
r........*
..xx..xx..''',
}
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = bytearray()
for name, art in BOARDS.items():
    rows = art.strip('\n').split('\n')
    assert all(len(r) == 10 for r in rows) and len(rows) <= 14, name
    b = bytearray(400)
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            b[y * 20 + x] = b[y * 20 + 19 - x] = TILE[c]
    assert any(v not in (0, 2) for v in b), name
    # every breakable brick must be reachable from below without breaking a solid one
    seen, todo = set(), [(x, 19) for x in range(20)]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 20 and 0 <= y < 20): continue
        seen.add((x, y))
        if b[y * 20 + x] not in (2, 21): todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    closed = [(i % 20, i // 20) for i in range(400) if b[i] not in (0, 2) and (i % 20, i // 20) not in seen]
    assert not closed, (name, closed)
    out += b
os.makedirs(os.path.join(root, 'boards'), exist_ok=True)
open(os.path.join(root, 'boards', 'dx-ball-re.bds'), 'wb').write(out)
print(len(BOARDS), 'boards,', len(out), 'bytes')
