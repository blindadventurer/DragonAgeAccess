# Plot flags a compiled Dragon Age: Origins script (.ncs) reads or sets.
# A plot call pushes its arguments last first: ... CONSTI value, CONSTI flag,
# CONSTS "<plot GUID>", then JSR to the script's own WR_SetPlot / WR_GetPlot copy
# (told apart by the log text "SetPlot [" / "GetPlot [" those wrappers carry).
# usage: python ncsplot.py <file.ncs> ...
import re, struct, sys

GUID = re.compile(rb'\x04\x05\x00\x20([0-9A-F]{32})')


def plot_refs(d):
    """[(guid, flag, op, value)] with op 'set', 'get' or '?'; value for sets (else None)."""
    out = []
    for m in GUID.finditer(d):
        s = m.start()
        if s < 6 or d[s - 6:s - 4] != b'\x04\x03':
            out.append((m.group(1).decode(), None, '?', None))
            continue
        flag = struct.unpack_from('>i', d, s - 4)[0]
        value = None
        if s >= 12 and d[s - 12:s - 10] == b'\x04\x03':
            value = struct.unpack_from('>i', d, s - 10)[0]
        op = '?'
        e = m.end()
        if d[e:e + 2] == b'\x1e\x00':
            target = e + struct.unpack_from('>i', d, e + 2)[0]
            win = d[target:target + 1500]
            gs, ss = win.find(b'GetPlot ['), win.find(b'SetPlot [')
            if ss >= 0 and (gs < 0 or ss < gs):
                op = 'set'
            elif gs >= 0:
                op = 'get'
        out.append((m.group(1).decode(), flag, op, value if op == 'set' else None))
    return out


if __name__ == '__main__':
    for f in sys.argv[1:]:
        for r in plot_refs(open(f, 'rb').read()):
            print(f, *r)
