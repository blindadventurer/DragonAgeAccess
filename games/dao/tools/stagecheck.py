# Every flag set at a story stage of data\locstages.txt must have a setter in the game files:
# a conversation line that sets it (data\steps.txt N lines) or a compiled script (.ncs in
# work\sp and work\ep1, tools\ncsplot.py) that calls SetPlot with it (2026-11-30, goal 1).
# usage (from games\dao): python tools\stagecheck.py [module ...]
# Exit code 0 when every stage flag has a setter.
import sys, os, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import locsim, ncsplot
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')

alias, steps = locsim.load_guide()
guid_of, name_of = {}, {}
dlg_sets = {}  # (plot name, flag) -> [dialogue]
cur = None
for l in open(os.path.join(ROOT, 'data', 'steps.txt'), encoding='utf-8'):
    f = l.rstrip('\n').split('\t')
    if f[0] == 'G':
        guid_of[f[3]] = f[2].upper()
        name_of[f[1]] = f[3]
    elif f[0] == 'D':
        cur = f[1]
    elif f[0] == 'N' and len(f) > 4 and f[4] != '-':
        for a in f[4].split(','):
            p, fl = a.split(':')[:2]
            dlg_sets.setdefault((name_of.get(p, p), int(fl)), []).append(cur)

want = set()
for m, name, area, fl, _ in locsim.load_stages(sys.argv[1:]):
    for x in fl:
        p, f = x.split(':')
        want.add((alias.get(p, p), int(f)))

ncs_sets = {}
need_guids = {guid_of.get(p) for p, _ in want}
for f in glob.glob(os.path.join(ROOT, 'work', 'sp', '*.ncs')) + glob.glob(os.path.join(ROOT, 'work', 'ep1', '*.ncs')):
    d = open(f, 'rb').read()
    if not any(g and g.encode() in d for g in need_guids):
        continue
    for g, fl, op, v in ncsplot.plot_refs(d):
        if op == 'set' and fl is not None:
            ncs_sets.setdefault((g, fl), []).append(os.path.basename(f))

bad = 0
for p, f in sorted(want):
    d = sorted(set(dlg_sets.get((p, f), [])))
    s = sorted(set(ncs_sets.get((guid_of.get(p, ''), f), [])))
    if d or s:
        print('OK      %-28s %3d  %s' % (p, f, ', '.join(['dlg ' + x for x in d[:3]] + ['ncs ' + x for x in s[:3]])))
    else:
        bad += 1
        print('NO SETTER %-26s %3d' % (p, f))
print('stage flags %d, without a setter %d' % (len(want), bad))
sys.exit(1 if bad else 0)
