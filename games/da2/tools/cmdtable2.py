# Script command table of Dragon Age II from the decrypted dump (games\da2\work\DragonAge2.dump.exe,
# pe-sieve 2026-11-25). Unlike Origins there are no "COMMAND_" names: the game fills an array
# of handlers, one "mov dword ptr [reg + id*4], handler" each, with reg loaded by
# "mov reg, [esi + 0xC]" just before. Handlers take their arguments with the VM stack pops
# 0x9199A0 int, 0x9199F0 float, 0x919AF0 string, 0x919D40 object (types array +0x1A30,
# values +0x1A34, count +0x1A20 of the VM).
# usage: python cmdtable2.py [dump] > ..\work\commands.txt     (id <tab> handler)
import struct, sys, os
import pefile

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'work', 'DragonAge2.dump.exe')
pe = pefile.PE(EXE, fast_load=True)
img = pe.get_memory_mapped_image()
text_end = 0x7D7000
table = {}
for i in range(0x1000, text_end - 10):
    if img[i] == 0xC7 and 0x80 <= img[i + 1] <= 0x87 and img[i + 1] != 0x84:
        off, imm = struct.unpack_from('<II', img, i + 2)
        if off % 4 == 0 and off < 0x1000 and 0x401000 <= imm < 0xBD7000 and img[i - 3] == 0x8B and img[i - 1] == 0x0C:
            table.setdefault(off // 4, imm)
for cid, h in sorted(table.items()):
    print('%4d\t0x%06X' % (cid, h))
print('# %d commands' % len(table), file=sys.stderr)
