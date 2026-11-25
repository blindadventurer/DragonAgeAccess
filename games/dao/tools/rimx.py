# Extract every resource of ERF V2.0 archives (.rim/.erf) whose name matches a regex.
# usage: python rimx.py <outdir> <regex> <archive>...
import struct, sys, os, re, glob
out, pat = sys.argv[1], re.compile(sys.argv[2])
os.makedirs(out, exist_ok=True)
for a in sys.argv[3:]:
    for p in glob.glob(a):
        d = open(p, 'rb').read()
        if d[:16].decode('utf-16le', 'replace') != 'ERF V2.0':
            continue
        n = struct.unpack_from('<I', d, 16)[0]; off = 32
        for i in range(n):
            name = d[off:off + 64].decode('utf-16le').rstrip('\0'); o, s = struct.unpack_from('<2I', d, off + 64); off += 72
            if pat.search(name):
                open(os.path.join(out, name), 'wb').write(d[o:o + s])
