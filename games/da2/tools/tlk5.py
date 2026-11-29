# Dragon Age II text tables: GFF V4.0 "TLK V0.5" (HTLK), Huffman-coded.
#   19006 HSTR list {19004 string id, 19005 bit offset into the data}
#   19007 tree: int32 pairs, node i -> children nodes[2i] (bit 0), nodes[2i+1] (bit 1);
#         a negative value is a leaf, the character -1 - value; the root is the last pair
#   19008 data: uint32 words, bits read from the lowest up
#   A string ends at character 0.
# usage: import tlk5; T = tlk5.load(path); T.get(id)
#        python tlk5.py <file.tlk> <id> ...   prints those strings
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'dao', 'tools'))
from gff4 import G4


def load(path):
    top = G4(open(path, 'rb').read()).top()
    strs, nodes, data = top[19006], top[19007], top[19008]
    root = len(nodes) // 2 - 1
    total = len(data) * 32
    out = {}
    for s in strs:
        sid, bit = s[19004], s[19005]
        chars = []
        while bit < total and len(chars) < 20000:
            n = root
            while n >= 0:
                b = (data[bit >> 5] >> (bit & 31)) & 1
                bit += 1
                n = nodes[2 * n + b]
            c = -1 - n
            if c == 0:
                break
            chars.append(chr(c))
        out[sid] = ''.join(chars)
    return out


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    T = load(sys.argv[1])
    print(len(T), 'strings')
    for a in sys.argv[2:]:
        print(a, T.get(int(a)))
