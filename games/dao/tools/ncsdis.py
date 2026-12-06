# Disassembler for compiled Dragon Age: Origins scripts (.ncs, big-endian, NWN-style
# opcodes). Engine calls print as ACTION <routine> <argc>; strings in full.
# usage: python ncsdis.py <file.ncs> [start end]   (byte offsets, default all)
import struct, sys

NAMES = {0x01: 'CPDOWNSP', 0x02: 'RSADD', 0x03: 'CPTOPSP', 0x04: 'CONST', 0x05: 'ACTION', 0x06: 'LOGAND',
         0x07: 'LOGOR', 0x08: 'INCOR', 0x09: 'EXCOR', 0x0A: 'BOOLAND', 0x0B: 'EQUAL', 0x0C: 'NEQUAL', 0x0D: 'GEQ',
         0x0E: 'GT', 0x0F: 'LT', 0x10: 'LEQ', 0x11: 'SHL', 0x12: 'SHR', 0x13: 'USHR', 0x14: 'ADD', 0x15: 'SUB',
         0x16: 'MUL', 0x17: 'DIV', 0x18: 'MOD', 0x19: 'NEG', 0x1A: 'COMP', 0x1B: 'MOVSP', 0x1C: 'STORESTATEALL',
         0x1D: 'JMP', 0x1E: 'JSR', 0x1F: 'JZ', 0x20: 'RETN', 0x21: 'DESTRUCT', 0x22: 'NOT', 0x23: 'DECISP',
         0x24: 'INCISP', 0x25: 'JNZ', 0x26: 'CPDOWNBP', 0x27: 'CPTOPBP', 0x28: 'DECIBP', 0x29: 'INCIBP',
         0x2A: 'SAVEBP', 0x2B: 'RESTOREBP', 0x2C: 'STORESTATE', 0x2D: 'NOP'}


def dis(d, start=13, end=None):
    end = end or len(d)
    i = 13
    out = []
    while i < len(d):
        op, t = d[i], d[i + 1]
        n = NAMES.get(op, '?%02X' % op)
        a = ''
        j = i + 2
        if op in (0x01, 0x03, 0x26, 0x27):
            a = '%d %d' % struct.unpack_from('>ih', d, j); j += 6
        elif op == 0x04:
            if t == 3 or t == 6: a = str(struct.unpack_from('>i', d, j)[0]); j += 4
            elif t == 4: a = '%g' % struct.unpack_from('>f', d, j)[0]; j += 4
            elif t == 5:
                L = struct.unpack_from('>H', d, j)[0]; a = repr(d[j + 2:j + 2 + L].decode('latin-1')); j += 2 + L
            else: a = 't%d %s' % (t, d[j:j + 4].hex()); j += 4
        elif op == 0x05:
            a = 'routine %d argc %d' % (struct.unpack_from('>H', d, j)[0], d[j + 2]); j += 3
        elif op in (0x0B, 0x0C) and t == 0x24:
            a = 'size %d' % struct.unpack_from('>H', d, j)[0]; j += 2
        elif op in (0x1B, 0x1D, 0x1E, 0x1F, 0x25, 0x28, 0x29):
            v = struct.unpack_from('>i', d, j)[0]; j += 4
            a = str(v) + (' -> %d' % (i + v) if op in (0x1D, 0x1E, 0x1F, 0x25) else '')
        elif op in (0x23, 0x24):
            a = '%d' % struct.unpack_from('>i', d, j)[0]; j += 4
        elif op == 0x21:
            a = '%d %d %d' % struct.unpack_from('>hhh', d, j); j += 6
        elif op == 0x2C:
            a = '%d %d' % struct.unpack_from('>ii', d, j); j += 8
        if start <= i < end:
            out.append('%6d %-13s t%02X %s' % (i, n, t, a))
        i = j
    return out


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    s = int(sys.argv[2]) if len(sys.argv) > 2 else 13
    e = int(sys.argv[3]) if len(sys.argv) > 3 else None
    print('\n'.join(dis(d, s, e)))
