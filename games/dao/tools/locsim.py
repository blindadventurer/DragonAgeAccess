# Simulates games\dao\data\locguide.txt over the story stages of data\locstages.txt (the rules
# of core\src\scan_locguide.cpp) for one module or all. Every stage flag has its setter in the
# game files (tools\stagecheck.py). Prefer tools\locsim_live.py, which runs the same stages
# through the mod's own code in the running game.
# usage (from games\dao): python tools\locsim.py [module ...]
# Exit code 0 when every stage opens exactly its expected main steps.
import sys, os
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def load_guide():
    # Each step gets its location (the M line above it) as element 8.
    alias, steps, module = {}, [], ''
    for l in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
        l = l.rstrip('\n')
        if l.startswith('M;'):
            module = l.split(';')[1].lower()
        if l.startswith('P;'):
            _, a, r = l.split(';')[:3]
            # The game's loader resolves an alias line by line, these tools once for the file:
            # one alias for two plots would make them judge another plot (code review 2026-11-30).
            if alias.get(a, r) != r:
                sys.exit('locguide.txt: alias %s is %s and again %s' % (a, alias[a], r))
            alias[a] = r
        if l.startswith('S;'):
            steps.append(l.split(';')[:8] + [module])
    return alias, steps


def load_stages(mods=None):
    out = []
    for l in open(os.path.join(ROOT, 'data', 'locstages.txt'), encoding='utf-8'):
        l = l.rstrip('\n')
        if not l.startswith('T;'):
            continue
        f = l.split(';')
        if mods and f[1].split('/')[0] not in mods:
            continue
        out.append((f[1], f[2], f[3], [x for x in f[4].split(',') if x], f[5].split()))
    return out


def holds(cond, flags, area, alias):
    if cond == '-':
        return True
    for tok in cond.split(','):
        ok = False
        for a in tok.split('|'):
            neg = a.startswith('!')
            a = a.lstrip('!')
            if a.startswith('@'):
                v = area.startswith(a[1:])
            else:
                p, f = a.split(':')
                v = (alias.get(p, p), int(f)) in flags
            if v != neg:
                ok = True
                break
        if not ok:
            return False
    return True


def opens(steps, alias, flags, area, module=None):
    return [s[2] for s in steps if s[1] == 'main' and (module is None or s[8] == module) and
            holds(s[4], flags, area, alias) and
            (s[5] == '-' or not holds(s[5], flags, area, alias))]


if __name__ == '__main__':
    alias, steps = load_guide()
    bad = 0
    flags, mod = set(), None
    for m, name, area, fl, want in load_stages(sys.argv[1:]):
        if m != mod:
            flags, mod = set(), m
        for x in fl:
            p, f = x.split(':')
            flags.add((alias.get(p, p), int(f)))
        got = opens(steps, alias, flags, area, m.split('/')[0])
        ok = got == want
        bad += not ok
        print('OK ' if ok else 'BAD', '%-4s %-18s %-28s %s' % (m, name, area, ' '.join(got) or '-'),
              '' if ok else '(want %s)' % ' '.join(want))
    print('bad stages:', bad)
    sys.exit(1 if bad else 0)
