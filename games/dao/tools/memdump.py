# Read memory of the running Dragon Age: Origins from outside (ReadProcessMemory).
# usage: python memdump.py <expr> [size]   expr: hex address, or [hex] to dereference, e.g. "[c4c0ac]+d8"
import ctypes, ctypes.wintypes as W, struct, sys, subprocess, re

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

def ev(e):
    # innermost brackets first
    while '[' in e:
        e = re.sub(r'\[([^\[\]]+)\]', lambda m: '%x' % u32(ev(m.group(1))), e)
    return sum(int(t, 16) for t in e.split('+'))

if __name__ == '__main__':
    a = ev(sys.argv[1]); n = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x40
    d = rd(a, n)
    for i in range(0, n, 16):
        ws = struct.unpack_from('<4I', d.ljust(i + 16, b'\0'), i)
        fs = struct.unpack_from('<4f', d.ljust(i + 16, b'\0'), i)
        print('%08x +%03x  %s   %s' % (a + i, i, ' '.join('%08x' % w for w in ws), ' '.join('%10.3g' % f for f in fs)))
