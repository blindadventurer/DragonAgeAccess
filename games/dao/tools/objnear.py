# List engine objects of the running Origins near a world point, from outside (read-only),
# through the object manager hash list (games\dao\src\objects.cpp, ListIds):
#   manager *(0xC2BE24); list head node [m+8]; node +0 next, +8 id, +0xC handle; object = [handle+0xC].
# usage: python objnear.py x,y radius [dumpbytes]
import sys, struct, math, runpy
g = runpy.run_path(__file__.replace('objnear.py', 'memdump.py'), run_name='lib')
rd, u32 = g['rd'], g['u32']
x0, y0 = map(float, sys.argv[1].split(',')); rad = float(sys.argv[2]); dump = int(sys.argv[3], 0) if len(sys.argv) > 3 else 0
m = u32(0xC2BE24); head = u32(m + 8); size = u32(m + 0xC)
n = u32(head); steps = 0
while n != head and steps < size + 2:
    steps += 1
    oid, val = struct.unpack("<2I", rd(n + 8, 8))
    try: obj = u32(val + 0xC)
    except OSError: n = u32(n); continue
    try:
        x, y, z = struct.unpack('<3f', rd(obj + 0x120, 12))
    except OSError:
        n = u32(n); continue
    if math.isfinite(x) and math.hypot(x - x0, y - y0) <= rad:
        vt = u32(obj)
        print('id %d obj %x vt %x pos %.2f %.2f %.2f' % (oid, obj, vt, x, y, z))
        if dump:
            d = rd(obj, dump)
            for i in range(0, dump, 16):
                print('  +%03x %s' % (i, ' '.join('%08x' % w for w in struct.unpack_from('<4I', d, i))))
    n = u32(n)
print('objects', steps)
