# Writer for Dragon Age: Origins talk tables (GFF V4.0 TLK V0.2), built on an
# existing file: keeps its header, struct table and entry list, replaces the
# strings. usage (as a module): write(src_path, dst_path, {id: text})
import struct

def write(src, dst, new):
    d = open(src, 'rb').read()
    assert d[:4] == b'GFF ' and d[12:16] == b'TLK '
    nstructs, dataoff = struct.unpack_from('<2I', d, 0x14)
    structs = []
    for i in range(nstructs):
        typ, nf, foff, size = struct.unpack_from('<4s3I', d, 0x1C + 16 * i)
        structs.append(([struct.unpack_from('<3I', d, foff + 12 * j) for j in range(nf)], size))
    lstoff = struct.unpack_from('<I', d, dataoff)[0]
    n = struct.unpack_from('<I', d, dataoff + lstoff)[0]
    fields, size = structs[1]
    idf, stf = fields[0], fields[1]
    base = dataoff + lstoff + 4
    end = base + n * size
    out = bytearray(d[:end])
    for i in range(n):
        e = base + i * size
        sid = struct.unpack_from('<I', d, e + idf[2])[0]
        so = struct.unpack_from('<I', d, e + stf[2])[0]
        if so == 0xFFFFFFFF:
            continue
        ln = struct.unpack_from('<I', d, dataoff + so)[0]
        old = d[dataoff + so + 4: dataoff + so + 4 + 2 * ln].decode('utf-16le')
        text = new.get(sid, old)
        if old.endswith('\x00') and not text.endswith('\x00'):
            text += '\x00'
        struct.pack_into('<I', out, e + stf[2], len(out) - dataoff)
        out += struct.pack('<I', len(text)) + text.encode('utf-16le')
    open(dst, 'wb').write(bytes(out))
