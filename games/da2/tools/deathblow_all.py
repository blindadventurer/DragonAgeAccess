# Dragon Age II: creatureranks.gda with fDeathblow = 1.0 for every rank (player 2026-11-30:
# "увеличить шансы ... максимально"). The game's combat script reads fDeathblow (a core script of
# packages\core\data\scripts.erf holds the string), as in Origins (combat_h). Game values: Critter
# 0.2, Normal 0.2, Lieutenant 0.75, Boss / Elite Boss / Player 1.0.
# usage: python games\da2\tools\deathblow_all.py <creatureranks.gda in> <out.gda>
#   the input is the game's own table (erf3.py of packages\core\data\2da.rim -> games\da2\work\2da)
import struct, sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'dao', 'tools'))
import g2da

src, dst = sys.argv[1], sys.argv[2]
d = bytearray(open(src, 'rb').read())
cols, rf, rows = g2da.read(bytes(d), ['id', 'label', 'fdeathblow'])
ci = cols.index('fdeathblow')
lab, typ, fo = rf[ci]
assert typ & 0xFFFF == 8, 'fdeathblow is not a float'
for base, r in rows:
    if r[0] in (1, 2, 3):  # Critter, Normal, Lieutenant
        struct.pack_into('<f', d, base + fo, 1.0)
open(dst, 'wb').write(d)
cols, rf, rows = g2da.read(open(dst, 'rb').read(), ['id', 'label', 'fdeathblow'])
for base, r in rows:
    print(r[0], r[1], r[ci])
