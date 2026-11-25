# Generic dumper for Dragon Age GFF V4.0 files (.plo, .dlg, ...). Labels are numbers.
# usage: python gff4.py <file> [maxdepth]
import struct, sys

class G4:
    def __init__(self, b):
        self.b = b
        assert b[:8] == b'GFF V4.0', b[:8]
        self.ftype = b[12:20].decode()
        self.nst, self.do = struct.unpack_from('<2I', b, 0x14)
        self.st = []
        for i in range(self.nst):
            typ, nf, fo, size = struct.unpack_from('<4s3I', b, 0x1C + 16 * i)
            fl = [struct.unpack_from('<IHHI', b, fo + 12 * j) for j in range(nf)]
            self.st.append((typ.decode(), fl, size))

    def u32(self, o): return struct.unpack_from('<I', self.b, o)[0]

    def ecstr(self, off):
        if off == 0xFFFFFFFF: return None
        n = self.u32(self.do + off)
        return self.b[self.do + off + 4: self.do + off + 4 + 2 * n].decode('utf-16le', 'replace')

    def value(self, t, flags, at):
        islist, isstruct, isref = flags & 0x8000, flags & 0x4000, flags & 0x2000
        if islist:
            off = self.u32(at)
            if off == 0xFFFFFFFF: return []
            n = self.u32(self.do + off); p = self.do + off + 4; out = []
            for i in range(n):
                if isstruct and not isref:
                    out.append(self.struct(t, p)); p += self.st[t][2]
                elif isstruct and isref:
                    o = self.u32(p); out.append(self.struct(t, self.do + o) if o != 0xFFFFFFFF else None); p += 4
                else:
                    v, sz = self.prim(t, p); out.append(v); p += sz
            return out
        if isstruct:
            if isref:
                o = self.u32(at)
                return self.struct(t, self.do + o) if o != 0xFFFFFFFF else None
            return self.struct(t, at)
        return self.prim(t, at)[0]

    def prim(self, t, p):
        b = self.b
        if t == 0: return b[p], 1
        if t == 1: return struct.unpack_from('<b', b, p)[0], 1
        if t == 2: return struct.unpack_from('<H', b, p)[0], 2
        if t == 3: return struct.unpack_from('<h', b, p)[0], 2
        if t == 4: return self.u32(p), 4
        if t == 5: return struct.unpack_from('<i', b, p)[0], 4
        if t in (6, 7): return struct.unpack_from('<q', b, p)[0], 8
        if t == 8: return round(struct.unpack_from('<f', b, p)[0], 2), 4
        if t == 9: return struct.unpack_from('<d', b, p)[0], 8
        if t == 10: return tuple(round(x, 2) for x in struct.unpack_from('<3f', b, p)), 12
        if t == 14: return self.ecstr(self.u32(p)), 4
        if t == 17:
            sid, so = struct.unpack_from('<2I', b, p)
            return ('tlk', sid, self.ecstr(so) if so != 0xFFFFFFFF else None), 8
        if t == 12 or t == 13 or t == 15: return struct.unpack_from('<4f', b, p), 16
        if t == 16: return 'matrix', 64
        if t == 0xFFFF:  # generic: type id, flags, then a data offset
            gt, gf, go = struct.unpack_from('<HHI', b, p)
            if go == 0xFFFFFFFF:
                return None, 8
            if gf & 0x4000 and not gf & 0x8000:  # a struct stored at the offset
                return self.struct(gt, self.do + go), 8
            return self.value(gt, gf & ~0x2000, self.do + go), 8
        return ('t%d' % t, self.u32(p)), 4

    def struct(self, si, at):
        typ, fl, size = self.st[si]
        d = {'_': typ}
        for label, t, flags, off in fl:
            d[label] = self.value(t, flags, at + off)
        return d

    def top(self):
        return self.struct(0, self.do)

def show(v, ind=0, maxd=12):
    pad = '  ' * ind
    if isinstance(v, dict):
        print(pad + '{' + v.get('_', ''))
        for k, x in v.items():
            if k == '_': continue
            if isinstance(x, (dict, list)) and x:
                print(pad + ' %s:' % k); show(x, ind + 1, maxd)
            else:
                print(pad + ' %s: %r' % (k, x))
    elif isinstance(v, list):
        for x in v: show(x, ind + 1, maxd)
    else:
        print(pad + repr(v))

if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    g = G4(open(sys.argv[1], 'rb').read())
    print(g.ftype, [s[0] for s in g.st])
    show(g.top())
