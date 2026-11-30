# Checks games\dao\data\locguide.txt against the game's own quest markers (Plot Assist), for any
# module (2026-11-30): every journal flag of the module's plots (plt_<module>*.plo, plus the plots
# the guide names in P lines) whose assist list switches a tag on (13019 ASSI, 13021 = 255) must
# have a step that leads to that tag and either needs that flag or is tied to it by an
# "A;<plot>:<flag>;<step id>;<why>" line of locguide.txt (a flag set by the same script or line as
# a flag the step needs).
# usage (from games\dao): python tools\assistcheck.py <module> [more modules]
# Exit code 0 when every marker is covered.
import sys, glob, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
from gff4 import G4
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
mods = [m.lower() for m in sys.argv[1:]] or ['arl']
alias, steps, ties, gmods, raw_ties = {}, [], {}, set(), []
for line in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
    line = line.rstrip('\n')
    if line.startswith('P;'):
        _, a, r = line.split(';')[:3]
        alias[a] = r
    elif line.startswith('S;'):
        steps.append(line.split(';'))
    elif line.startswith('A;'):
        raw_ties.append(line.split(';'))

for f in raw_ties:  # aliases may come after the A line
    p, fl = f[1].split(':')
    ties.setdefault((alias.get(p, p), int(fl)), set()).add(f[2])


def toks(s):
    out = []
    if s == '-':
        return out
    for t in s.split(','):
        for a in t.split('|'):
            if a.startswith('!') or a.startswith('@') or ':' not in a:
                continue
            p, fl = a.split(':')
            out.append((alias.get(p, p), int(fl)))
    return out


def targets(s):
    return [t.split('@')[0].lower() for t in s[6].split(',') if t and t != '-']


files = set()
for m in mods:
    files |= set(glob.glob(os.path.join(ROOT, 'work', 'sp', 'plt_%s*.plo' % m)))
for r in alias.values():
    if not any(r.startswith(m) for m in mods):
        files |= set(glob.glob(os.path.join(ROOT, 'work', 'sp', 'plt_%s.plo' % r)))
bad = ok = 0
for f in sorted(files):
    top = G4(open(f, 'rb').read()).top()
    pls = [v for v in top.values() if isinstance(v, dict)] + \
          [x for v in top.values() if isinstance(v, list) for x in v if isinstance(x, dict)]
    for pl in pls:
        name = pl[3].strip('\x00')
        for fl in pl.get(13000, []) or []:
            for a in fl.get(13019) or []:
                if a[13021] != 255:
                    continue
                tag = a[13020].strip('\x00').lower()
                n = fl[13001]
                direct = [s[2] for s in steps if (name, n) in toks(s[4]) and tag in targets(s)]
                tied = [s[2] for s in steps if s[2] in ties.get((name, n), ()) and tag in targets(s)]
                if direct or tied:
                    ok += 1
                    print('OK      %-26s %3d %-22s %s' % (name, n, tag, ','.join(direct) or 'tied ' + ','.join(tied)))
                else:
                    bad += 1
                    near = [s[2] for s in steps if (name, n) in toks(s[4])]
                    print('NO STEP %-26s %3d %-22s (steps needing it: %s)' % (name, n, tag, ','.join(near) or '-'))
print('markers %d covered, %d missing' % (ok, bad))
sys.exit(1 if bad else 0)
