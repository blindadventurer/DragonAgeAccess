# Reader for Dragon Age: Origins talk tables (GFF V4.0, TLK V0.2, plain UTF-16 strings).
# usage: python tlk.py <file.tlk> [regex | id ...]
import struct, sys, re

def load(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'GFF ' and d[12:16] == b'TLK ', d[:24]
    nstructs, dataoff = struct.unpack_from('<2I', d, 0x14)
    structs = []
    for i in range(nstructs):
        typ, nf, foff, size = struct.unpack_from('<4s3I', d, 0x1C + 16 * i)
        fields = [struct.unpack_from('<3I', d, foff + 12 * j) for j in range(nf)]
        structs.append((typ, fields, size))
    # top struct: one field, a list of STRN structs stored inline
    lstoff = struct.unpack_from('<I', d, dataoff)[0]
    n = struct.unpack_from('<I', d, dataoff + lstoff)[0]
    strn = structs[1]
    idf = [f for f in strn[1]][0]
    stf = [f for f in strn[1]][1]
    out = {}
    base = dataoff + lstoff + 4
    for i in range(n):
        e = base + i * strn[2]
        sid = struct.unpack_from('<I', d, e + idf[2])[0]
        so = struct.unpack_from('<I', d, e + stf[2])[0]
        if so == 0xFFFFFFFF:
            out[sid] = ''
            continue
        ln = struct.unpack_from('<I', d, dataoff + so)[0]
        out[sid] = d[dataoff + so + 4: dataoff + so + 4 + 2 * ln].decode('utf-16le', 'replace')
    return out

if __name__ == '__main__':
    t = load(sys.argv[1])
    sys.stdout.reconfigure(encoding='utf-8')
    print(len(t), 'strings')
    for a in sys.argv[2:]:
        if a.isdigit():
            print(a, t.get(int(a)))
        else:
            r = re.compile(a, re.I)
            for k, v in t.items():
                if r.search(v): print(k, v[:200].replace('\n', ' | '))
