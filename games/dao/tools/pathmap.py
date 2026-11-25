# Read the pathfinding grid of the running Dragon Age: Origins (Steam build, Steamless exe)
# from outside with ReadProcessMemory and save it as a picture.
# Layout from Ghidra (games\dao\NOTEBOOK.md, Proven facts, Path grid):
#   pathfinder singleton *(0xC4C0AC); map = **(pf + 0xD8)
#   map +0x00 float originX, +0x04 originY, +0x20 cols, +0x24 rows, +0x30 float cell,
#       +0x38 float offset, +0x3C u8 cells[rows*cols], +0x40 s16 heights (1/16 m)
#   row = (y - off - originY) / cell + 0.5, col = (x - off - originX) / cell + 0.5
#   cell & 0xF = terrain (< 8 walkable, 7 costly edge, 9 outside), cell >> 6 = occupancy
# usage: python pathmap.py <out.png> [x,y ...]   (world points to report and mark)
import ctypes, ctypes.wintypes as W, struct, sys, subprocess

k = ctypes.WinDLL('kernel32', use_last_error=True)
k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]

def find_pid(name='DAOrigins.exe'):
    out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq ' + name, '/FO', 'CSV', '/NH'], capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.strip('"').split('","')
        if len(p) > 1 and p[0].lower() == name.lower():
            return int(p[1])
    sys.exit('game not running')

h = k.OpenProcess(0x0010 | 0x0400, False, find_pid())

def rd(addr, n):
    buf = ctypes.create_string_buffer(n); got = ctypes.c_size_t()
    if not k.ReadProcessMemory(h, ctypes.c_void_p(addr), buf, n, ctypes.byref(got)) or got.value != n:
        raise OSError('read %x+%d failed %d' % (addr, n, ctypes.get_last_error()))
    return buf.raw

def u32(a): return struct.unpack('<I', rd(a, 4))[0]

pf = u32(0xC4C0AC)
# pf+0: std::map {?, head, size} of area key -> holder; holder+0 = grid (FUN_00a486a0)
mp = u32(pf); head = u32(mp + 4); size = u32(mp + 8)
grids = []
def walk(n, depth=0):
    if n == head or depth > 40: return
    walk(u32(n), depth + 1)
    key, holder = struct.unpack('<2I', rd(n + 12, 8))
    g = u32(holder)
    cols, rows = struct.unpack('<2i', rd(g + 0x20, 8))
    grids.append((cols * rows, key, g)); print('area key %x grid %x %dx%d' % (key, g, cols, rows))
    walk(u32(n + 8), depth + 1)
walk(u32(head + 4))
m = max(grids)[2]
hdr = rd(m, 0x48)
ox, oy = struct.unpack_from('<2f', hdr, 0)
cols, rows = struct.unpack_from('<2i', hdr, 0x20)
cell, = struct.unpack_from('<f', hdr, 0x30)
off, = struct.unpack_from('<f', hdr, 0x38)
pc, ph = struct.unpack_from('<2I', hdr, 0x3C)
print('pf %x map %x origin %.2f %.2f cols %d rows %d cell %.3f off %.3f cells %x heights %x' % (pf, m, ox, oy, cols, rows, cell, off, pc, ph))
print('header', ' '.join('%08x' % v for v in struct.unpack('<18I', hdr)))
cells = rd(pc, cols * rows)
heights = struct.unpack('<%dh' % (cols * rows), rd(ph, cols * rows * 2)) if ph else None
hist = {}
for b in cells: hist[b & 0xF] = hist.get(b & 0xF, 0) + 1
print('terrain histogram', sorted(hist.items()))
occ = sum(1 for b in cells if b >> 6)
print('occupied cells', occ)

def cellof(x, y):
    return int((y - off - oy) / cell + 0.5), int((x - off - ox) / cell + 0.5)

pts = []
for a in sys.argv[2:]:
    x, y = map(float, a.split(','))
    r, c = cellof(x, y); pts.append((r, c))
    if 0 <= r < rows and 0 <= c < cols:
        b = cells[r * cols + c]
        ring = ''.join('%x' % (cells[rr * cols + cc] & 0xF) if 0 <= rr < rows and 0 <= cc < cols else '-'
                       for rr in range(r - 2, r + 3) for cc in range(c - 2, c + 3))
        print('%s -> row %d col %d byte %02x terrain %d occ %d height %.2f  5x5 %s' % (a, r, c, b, b & 0xF, b >> 6,
              heights[r * cols + c] / 16 if heights else 0, ring))
    else:
        print(a, '-> outside grid', r, c)

from PIL import Image
im = Image.new('RGB', (cols, rows))
pal = {}
px = im.load()
for r in range(rows):
    for c in range(cols):
        b = cells[r * cols + c]; t = b & 0xF
        col = (230, 230, 230) if t < 7 else (160, 160, 60) if t == 7 else (30, 30, 30)
        if b >> 6: col = (60, 120, 230)
        px[c, rows - 1 - r] = col
for r, c in pts:
    for dr in range(-2, 3):
        for dc in range(-2, 3):
            if 0 <= r + dr < rows and 0 <= c + dc < cols: px[c + dc, rows - 1 - (r + dr)] = (230, 40, 40)
im = im.resize((cols * 3, rows * 3), Image.NEAREST)
im.save(sys.argv[1])
print('saved', sys.argv[1])
