import struct, sys, glob, os
for a in sys.argv[2:]:
    for p in glob.glob(a):
        d = open(p, 'rb').read()
        if d[:16].decode('utf-16le', 'replace') != 'ERF V2.0':
            continue
        n = struct.unpack_from('<I', d, 16)[0]; off = 32
        for i in range(n):
            name = d[off:off + 64].decode('utf-16le').rstrip('\0'); o, s = struct.unpack_from('<2I', d, off + 64); off += 72
            if sys.argv[1].lower() in name.lower():
                print(os.path.basename(p), name, s)
