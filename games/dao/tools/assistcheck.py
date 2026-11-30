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
        if alias.get(a, r) != r:  # see locsim.load_guide
            sys.exit('locguide.txt: alias %s is %s and again %s' % (a, alias[a], r))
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


# Where each tag is placed in the checked modules' areas: a marker placed in none of them belongs
# to another location's guide; one placed only in areas a G line hands to another guide (the
# Fade guide in cir3*) is that guide's (2026-11-30, goal 3).
from gff3 import GFF
handoff = [l.split(';')[1].lower() for l in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8')
           if l.startswith('G;')]
# A tag placed in no area of the game at all (orz200pt_dagna 0 names the dialogue cir200_greagoir
# as its tag, 2026-11-30) is a marker the game cannot show: NOWHERE, skipped.
placed, anywhere = {}, set()
for f in glob.glob(os.path.join(ROOT, 'work', 'sp', '*.are')):
    try:
        top = GFF(open(f, 'rb').read()).struct(0)
    except Exception:
        continue
    for lst in ('CreatureList', 'PlaceableList', 'WaypointList', 'TriggerList'):
        for o in top.get(lst, []) or []:
            anywhere.add((o.get('Tag') or '').lower())
for m in mods:
    for f in glob.glob(os.path.join(ROOT, 'work', 'sp', m + '*.are')):
        area = os.path.basename(f)[:-4].lower()
        try:
            top = GFF(open(f, 'rb').read()).struct(0)
        except Exception:
            continue
        for lst in ('CreatureList', 'PlaceableList', 'WaypointList', 'TriggerList'):
            for o in top.get(lst, []) or []:
                placed.setdefault((o.get('Tag') or '').lower(), set()).add(area)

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
                tag = (a[13020] or '').strip('\x00').lower()
                n = fl[13001]
                direct = [s[2] for s in steps if (name, n) in toks(s[4]) and tag in targets(s)]
                tied = [s[2] for s in steps if s[2] in ties.get((name, n), ()) and tag in targets(s)]
                where = placed.get(tag, set())
                ours = any(name.startswith(m) for m in mods)
                if not (direct or tied):
                    if tag not in anywhere:
                        print('NOWHERE %-26s %3d %-22s (placed in no area of the game)' % (name, n, tag))
                        continue
                    if (where and all(any(w.startswith(h) for h in handoff) for w in where)) or \
                            (not where and any(tag.startswith(h) for h in handoff)):
                        print('HANDOFF %-26s %3d %-22s (%s)' % (name, n, tag, ' '.join(sorted(where)) or 'by its tag'))
                        continue
                    if not where and not ours:
                        print('ELSEWHERE %-24s %3d %-22s (a plot of another location, tag not placed in %s)' % (
                            name, n, tag, ' '.join(mods)))
                        continue
                if direct or tied:
                    ok += 1
                    print('OK      %-26s %3d %-22s %s' % (name, n, tag, ','.join(direct) or 'tied ' + ','.join(tied)))
                else:
                    bad += 1
                    near = [s[2] for s in steps if (name, n) in toks(s[4])]
                    print('NO STEP %-26s %3d %-22s (steps needing it: %s)' % (name, n, tag, ','.join(near) or '-'))
print('markers %d covered, %d missing' % (ok, bad))
sys.exit(1 if bad else 0)
