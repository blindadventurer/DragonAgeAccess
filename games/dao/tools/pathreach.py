# Flood fill over the live path grid with the game's own step rule (PathMap_CanStep 0xA455C0):
# from a cell with terrain < 9 to a 4-neighbour with terrain < 8 and height difference <= 0.5 m.
# usage: python pathreach.py <out.png> <startx,starty> [x,y ...]  (reports whether each point is reachable)
import sys, struct, runpy
sys.argv = [sys.argv[0], sys.argv[1] + '.raw.png'] + sys.argv[2:]
g = runpy.run_path(__file__.replace('pathreach.py', 'pathmap.py'))
cells, heights, rows, cols, cellof = g['cells'], g['heights'], g['rows'], g['cols'], g['cellof']
out = sys.argv[1][:-len('.raw.png')]
pts = [tuple(map(float, a.split(','))) for a in sys.argv[2:]]
import os
BLOCK = [tuple(map(float, b.split(','))) for b in os.environ.get('BLOCK', '').split(';') if b]
blocked = set()
for bx, by, br in BLOCK:
    r0, c0 = cellof(bx, by); n = int(br / 0.5) + 1
    for rr in range(r0 - n, r0 + n + 1):
        for cc in range(c0 - n, c0 + n + 1):
            if ((rr - r0) ** 2 + (cc - c0) ** 2) * 0.25 <= br * br: blocked.add((rr, cc))
def t(r, c): return 8 if (r, c) in blocked else cells[r * cols + c] & 0xF
def step(r, c, r2, c2):
    if not (0 <= r2 < rows and 0 <= c2 < cols): return False
    if t(r, c) >= 9 or t(r2, c2) >= 8: return False
    return abs(heights[r * cols + c] - heights[r2 * cols + c2]) / 16 <= 0.5
def nearest_free(r, c):
    for d in range(0, 8):
        for rr in range(r - d, r + d + 1):
            for cc in range(c - d, c + d + 1):
                if 0 <= rr < rows and 0 <= cc < cols and t(rr, cc) < 8: return rr, cc
sr, sc = nearest_free(*cellof(*pts[0]))
seen = bytearray(rows * cols); seen[sr * cols + sc] = 1; q = [(sr, sc)]
while q:
    r, c = q.pop()
    for dr, dc in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        r2, c2 = r + dr, c + dc
        if 0 <= r2 < rows and 0 <= c2 < cols and not seen[r2 * cols + c2] and step(r, c, r2, c2):
            seen[r2 * cols + c2] = 1; q.append((r2, c2))
print('reachable cells', sum(seen))
for x, y in pts[1:]:
    r, c = cellof(x, y)
    near = nearest_free(r, c)
    ok = near and seen[near[0] * cols + near[1]]
    print('%.1f,%.1f reachable %s' % (x, y, bool(ok)))
from PIL import Image
im = Image.new('RGB', (cols, rows)); px = im.load()
for r in range(rows):
    for c in range(cols):
        v = t(r, c)
        col = (120, 200, 120) if seen[r * cols + c] else (230, 230, 230) if v < 7 else (200, 200, 60) if v == 7 else (200, 60, 200) if v == 8 else (30, 30, 30)
        px[c, rows - 1 - r] = col
for x, y in pts:
    r, c = cellof(x, y)
    for dr in range(-2, 3):
        for dc in range(-2, 3):
            if 0 <= r + dr < rows and 0 <= c + dc < cols: px[c + dc, rows - 1 - (r + dr)] = (230, 40, 40)
im.resize((cols * 3, rows * 3), Image.NEAREST).save(out)
print('saved', out)
