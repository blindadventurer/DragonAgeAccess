# Script command table of DAOrigins.exe (Steamless copy): every
#   PUSH "COMMAND_<NAME>"; PUSH handler; PUSH id; MOV ECX,ESI; CALL ScriptVM_RegisterCommand
# (0x64DD40, found in Ghidra 2026-11-25) -> id, handler address, name.
# usage: python cmdtable.py [exe] > ..\work\commands.txt
import struct, sys, os
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'work', 'DAOrigins.unpacked.exe')
REGISTER = 0x64DD40

pe = pefile.PE(EXE, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()


def cstr(va):
    off = va - base
    if off < 0 or off >= len(img):
        return None
    end = img.find(b'\0', off, off + 200)
    if end < 0:
        return None
    try:
        return img[off:end].decode('ascii')
    except UnicodeDecodeError:
        return None


rows = []
i = 0
while True:
    i = img.find(b'\x8b\xce\xe8', i + 1)
    if i < 0:
        break
    if i < 15 or img[i - 15] != 0x68 or img[i - 10] != 0x68 or img[i - 5] != 0x68:
        continue
    rel = struct.unpack_from('<i', img, i + 3)[0]
    if base + i + 7 + rel != REGISTER:
        continue
    name = cstr(struct.unpack_from('<I', img, i - 14)[0])
    handler = struct.unpack_from('<I', img, i - 9)[0]
    cid = struct.unpack_from('<I', img, i - 4)[0]
    if name:
        rows.append((cid, handler, name))
rows.sort()
for cid, handler, name in rows:
    print('%4d\t0x%06X\t%s' % (cid, handler, name))
print('# %d commands' % len(rows), file=sys.stderr)
