import ctypes, ctypes.wintypes as W, sys, pefile, time
pid = int(sys.argv[1]); fn = sys.argv[2]; dll = sys.argv[3] if len(sys.argv) > 3 else None
k = ctypes.WinDLL('kernel32', use_last_error=True)
psapi = ctypes.WinDLL('psapi', use_last_error=True)
k.OpenProcess.restype = W.HANDLE
k.VirtualAllocEx.restype = ctypes.c_void_p
k.VirtualAllocEx.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_size_t, W.DWORD, W.DWORD]
k.WriteProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]
k.CreateRemoteThread.restype = W.HANDLE
k.CreateRemoteThread.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p, W.DWORD, ctypes.c_void_p]
h = k.OpenProcess(0x1F0FFF, False, pid)
mods = (ctypes.c_void_p * 1024)(); need = W.DWORD()
psapi.EnumProcessModulesEx(h, mods, ctypes.sizeof(mods), ctypes.byref(need), 1)  # 32-bit
base = None
for i in range(need.value // ctypes.sizeof(ctypes.c_void_p)):
    name = ctypes.create_unicode_buffer(260)
    psapi.GetModuleBaseNameW(h, ctypes.c_void_p(mods[i]), name, 260)
    if name.value.lower() == 'kernel32.dll':
        base = mods[i]
pe = pefile.PE(r'C:\Windows\SysWOW64\kernel32.dll', fast_load=True)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
rva = [e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == fn.encode()][0]
addr = base + rva
arg = 0
if dll:
    buf = (dll + '\0').encode('utf-16-le')
    arg = k.VirtualAllocEx(h, None, len(buf), 0x3000, 4)
    k.WriteProcessMemory(h, arg, buf, len(buf), None)
print('kernel32', hex(base), fn, hex(addr))
t0 = time.time()
th = k.CreateRemoteThread(h, None, 0, addr, arg, 0, None)
print('thread', th, ctypes.get_last_error())
r = k.WaitForSingleObject(th, 8000)
code = W.DWORD(); k.GetExitCodeThread(th, ctypes.byref(code))
print('wait', r, 'exit', hex(code.value), round(time.time() - t0, 2))
