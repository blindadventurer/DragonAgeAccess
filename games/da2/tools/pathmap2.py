# Read the pathfinding grids of the running Dragon Age II (Steam build) from outside
# with ReadProcessMemory: proof for games\da2\src\navgrid.cpp.
# Layout from the decrypted dump (games\da2\work\DragonAge2.dump.exe, 2026-11-25, capstone):
#   app = *(0xD54494); P = *(app + 0x148); X = *P is the pathfinder
#   0x841C50 (thiscall P): X = *P; holder = find(X, area key at position +0x20)
#     (0x77B3A0, hash map: end node = *(X + 0x18), value at node + 0x10); grid = *holder
#   grid: +0 originX, +4 originY, +0x10 cols, +0x14 rows, +0x18 cell, +0x20 offset,
#     +0x24 u8 cells, +0x28 s16 heights (GetTerrain 0x83BFF0, WorldToRow 0x83C2E0,
#     HeightDiff near 0x83C1F0)
# The list walk below (node +0 next, value +0x10) is a HYPOTHESIS: it prints what it finds.
# usage: python pathmap2.py
import ctypes, ctypes.wintypes as W, struct, sys, subprocess

k = ctypes.WinDLL('kernel32', use_last_error=True)
k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t,
                                ctypes.POINTER(ctypes.c_size_t)]


def find_pid(name='DragonAge2.exe'):
    out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq ' + name, '/FO', 'CSV', '/NH'],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.strip('"').split('","')
        if len(p) > 1 and p[0].lower() == name.lower():
            return int(p[1])
    sys.exit('game not running')


h = k.OpenProcess(0x0010 | 0x0400, False, find_pid())


def rd(addr, n):
    buf = ctypes.create_string_buffer(n)
    got = ctypes.c_size_t()
    if not k.ReadProcessMemory(h, ctypes.c_void_p(addr), buf, n, ctypes.byref(got)) or got.value != n:
        raise OSError('read %x+%d failed %d' % (addr, n, ctypes.get_last_error()))
    return buf.raw


def u32(a):
    return struct.unpack('<I', rd(a, 4))[0]


app = u32(0xD54494)
P = u32(app + 0x148)
X = u32(P)
print('app %x P %x X %x' % (app, P, X))
print('X words', ' '.join('%08x' % v for v in struct.unpack('<12I', rd(X, 48))))
end = u32(X + 0x18)
print('end node %x: %s' % (end, ' '.join('%08x' % v for v in struct.unpack('<6I', rd(end, 24)))))
n = u32(end)
seen = 0
while n and n != end and seen < 64:
    seen += 1
    words = struct.unpack('<6I', rd(n, 24))
    holder = words[4]
    try:
        g = u32(holder)
        hdr = rd(g, 0x2C)
        ox, oy = struct.unpack_from('<2f', hdr, 0)
        cols, rows = struct.unpack_from('<2i', hdr, 0x10)
        cell, = struct.unpack_from('<f', hdr, 0x18)
        off, = struct.unpack_from('<f', hdr, 0x20)
        pc, ph = struct.unpack_from('<2I', hdr, 0x24)
        hist = {}
        if 0 < cols * rows < 4096 * 4096:
            for b in rd(pc, cols * rows):
                hist[b & 0xF] = hist.get(b & 0xF, 0) + 1
        print('node %x key %x %x grid %x origin %.1f %.1f %dx%d cell %.2f off %.2f cells %x heights %x terrain %s'
              % (n, words[2], words[3], g, ox, oy, cols, rows, cell, off, pc, ph, sorted(hist.items())))
    except OSError as e:
        print('node %x words %s: %s' % (n, ' '.join('%08x' % v for v in words), e))
    n = words[0]
print('nodes', seen)

# Picture of the last grid read (walkable white, blocked grey, outside black).
if len(sys.argv) > 1 and seen:
    from PIL import Image
    img = Image.new('L', (cols, rows))
    px = img.load()
    data = rd(pc, cols * rows)
    for r in range(rows):
        for c in range(cols):
            t = data[r * cols + c] & 0xF
            px[c, rows - 1 - r] = 255 if t < 8 else (110 if t < 12 else 0)
    img.save(sys.argv[1])
    print('saved', sys.argv[1])
