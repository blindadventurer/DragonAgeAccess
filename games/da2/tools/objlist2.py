# The engine object list of the running Dragon Age II, read from outside (proof for the
# scanner's object source). GetObjectManager 0x90C680 = mov eax,[global]; the lookup
# 0x8A23C0 -> 0x9157A0(id, 1) as in Origins (0x4D5EB0). HYPOTHESIS: Origins' layout,
# a Visual C++ 2008 stdext::hash_map at the manager: list head +8, size +0xC, node +0 next,
# +8 key (id), +0xC value.
# usage: python objlist2.py <global address of the manager pointer, hex>
import ctypes, ctypes.wintypes as W, struct, sys, subprocess
k = ctypes.WinDLL('kernel32', use_last_error=True)
k.OpenProcess.restype = W.HANDLE
k.ReadProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
out = subprocess.run(['tasklist', '/FI', 'IMAGENAME eq DragonAge2.exe', '/FO', 'CSV', '/NH'], capture_output=True, text=True).stdout
pid = int(out.strip().split('","')[1])
h = k.OpenProcess(0x0010 | 0x0400, False, pid)
def rd(a, n):
    b = ctypes.create_string_buffer(n); g = ctypes.c_size_t()
    if not k.ReadProcessMemory(h, ctypes.c_void_p(a), b, n, ctypes.byref(g)): raise OSError(hex(a))
    return b.raw
def u32(a): return struct.unpack('<I', rd(a, 4))[0]
m = u32(int(sys.argv[1], 16))
print('manager %x words %s' % (m, ' '.join('%08x' % v for v in struct.unpack('<10I', rd(m, 40)))))
head = u32(m + 0x1C); size = u32(m + 0x20)
print('head %x size %d' % (head, size))
n = u32(head); ids = []
while n != head and len(ids) < 100000:
    ids.append(u32(n + 8)); n = u32(n)
print('listed', len(ids), 'ids min', min(ids) if ids else None, 'max', max(ids) if ids else None, 'over 8000:', sum(i > 8000 for i in ids))
