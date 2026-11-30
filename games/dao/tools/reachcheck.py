# Route check of a location guide (2026-11-30, goal 1 of ЦЕЛИ.txt), from the game files only:
#   1. every step target tag stands in the .are of the area the step names (tag@area), or, with
#      no area, in some .are of the module;
#   2. a target in another area is reached from every area the step can be open in (its @ / !@
#      conditions, else every area of the module in the index) by a chain of the index's exits
#      (data\quests.txt L lines), and every exit of the chain is a real placeable or trigger with
#      that tag in the .are of the area it leaves;
#   3. every locked door on the chain (the .are InitialState 1 = Closed_Locked of
#      statecnt_door / statecnt_areatransition, or the template's KeyRequired 1) is named in the
#      step's text (how to get through: "дверь", "ключ", "кольц", "откройте", "взлом") or by an
#      "X;<door tag>;<how>" line of locguide.txt.
# The live part (dev "plan id" to every loaded target) needs the game; it is not run here.
# usage (from games\dao): python tools\reachcheck.py <module> [more modules]
# Exit code 0 when nothing fails.
import sys, os, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff3 import GFF
import locsim
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
mods = [m.lower() for m in sys.argv[1:]] or ['arl']
WAYS = ('двер', 'ключ', 'кольц', 'откройте', 'взлом', 'через')

alias, steps = locsim.load_guide()
notes = {}
for l in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
    if l.startswith('X;'):
        f = l.rstrip('\n').split(';')
        notes[f[1].lower()] = f[2]

tpl_cache = {}
def template(name):
    if name not in tpl_cache:
        p = os.path.join(ROOT, 'work', 'sp', name + '.utp')
        try:
            tpl_cache[name] = GFF(open(p, 'rb').read()).struct(0) if os.path.exists(p) else {}
        except Exception:
            tpl_cache[name] = {}
    return tpl_cache[name]

objs = {}  # area -> {tag: (kind, locked)}
def area_objs(area):
    if area not in objs:
        d = {}
        p = os.path.join(ROOT, 'work', 'sp', area + '.are')
        if os.path.exists(p):
            top = GFF(open(p, 'rb').read()).struct(0)
            for lst, kind in (('PlaceableList', 'P'), ('TriggerList', 'T'), ('CreatureList', 'C'), ('WaypointList', 'W')):
                for o in top.get(lst, []) or []:
                    tag = (o.get('Tag') or '').lower()
                    locked = False
                    if kind == 'P':
                        t = template((o.get('TemplateResRef') or '').lower())
                        locked = o.get('InitialState') == 1 or t.get('KeyRequired') == 1
                    d.setdefault(tag, (kind, locked))
        objs[area] = d
    return objs[area]

links = collections.defaultdict(list)  # area -> [(exit tag, dest)]
for l in open(os.path.join(ROOT, 'data', 'quests.txt'), encoding='utf-8'):
    f = l.rstrip('\n').split('\t')
    if f[0] == 'L' and len(f) >= 4:
        links[f[1].lower()].append((f[2].lower(), f[3].lower()))

def in_mod(a):
    return any(a.startswith(m) for m in mods)

mod_areas = sorted({a for a in links if in_mod(a)} | {d for a in links for _, d in links[a] if in_mod(d)})
all_mod_are = [os.path.splitext(os.path.basename(p))[0] for m in mods for p in glob.glob(os.path.join(ROOT, 'work', 'sp', m + '*.are'))]

# The exits a route goes round when it can, as the guide does (V lines of locguide.txt from
# tools\exitflags.py; core\src\scan_locguide.cpp ExitToward): 1 locked, 2 inactive.
avoid = {}
for l in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
    if l.startswith('V;'):
        f = l.rstrip('\n').split(';')
        avoid[(f[1].lower(), f[2].lower())] = 2 if f[3] == 'inactive' else 1


def route(src, dst):
    """The guide's route: first one with only usable exits, then with locked ones, then any."""
    for allow in (0, 1, 2):
        prev = {src: None}
        q = collections.deque([src])
        while q:
            a = q.popleft()
            if a == dst:
                break
            for ex, d in links.get(a, []):
                if avoid.get((a, ex), 0) > allow:
                    continue
                if dst.endswith('_night') and d + '_night' == dst:
                    d = dst  # the day area's exits lead to its night variant at night (see reach)
                if d not in prev:
                    prev[d] = (a, ex)
                    q.append(d)
        if dst in prev:
            break
    if dst not in prev:
        return None
    path, cur = [], dst
    while prev[cur]:
        a, ex = prev[cur]
        path.append((a, ex, cur))
        cur = a
    return list(reversed(path))

def reach(src):
    # At night (pre100ar_kings_camp_night) the index's exits to the day area (pre100ar_kings_camp)
    # lead to the night variant: the game swaps the area by the story, the .are links stay.
    night = src.endswith('_night')
    seen, q = {src}, collections.deque([src])
    while q:
        a = q.popleft()
        for _, d in links.get(a, []):
            if night and d + '_night' in all_areas:
                d = d + '_night'
            if d not in seen:
                seen.add(d)
                q.append(d)
    return seen

stages = locsim.load_stages(mods)
all_areas = set(links) | {d for a in links for _, d in links[a]}


def origins(s):
    """Where the party can stand while the step is open: for a main step every area it opens in at
    a story stage (data/locstages.txt) and every area walkable from there by the index's exits;
    for a side step every area walkable from its target's area and back."""
    out = set()
    if s[1] == 'main':
        flags, mod = set(), None
        for m, name, area, fl, want in stages:
            if m != mod:
                flags, mod = set(), m
            for x in fl:
                p, f = x.split(':')
                flags.add((alias.get(p, p), int(f)))
            if m.split('/')[0] == s[8] and s[2] in locsim.opens(steps, alias, flags, area, m.split('/')[0]):
                out |= reach(area)
    if not out:
        for t in s[6].split(','):
            if '@' in t:
                a = t.split('@')[1].lower()
                out |= {o for o in reach(a) if a in reach(o)}
    pos, neg = [], []
    for tok in s[4].split(','):
        alts = tok.split('|')
        if len(alts) == 1 and alts[0].startswith('@'):
            pos.append(alts[0][1:])
        if len(alts) == 1 and alts[0].startswith('!@'):
            neg.append(alts[0][2:])
    return sorted(a for a in out if (not pos or any(a.startswith(p) for p in pos)) and
                  not any(a.startswith(n) for n in neg))

bad = checked = 0
def fail(msg):
    global bad
    bad += 1
    print('FAIL', msg)

for s in steps:
    tg = [t for t in s[6].split(',') if t and t != '-']
    if not tg or not any(in_mod(t.split('@')[1]) if '@' in t else True for t in tg):
        continue
    mod_step = s[8] in mods  # the step's location (its M line)
    if not mod_step:
        continue
    for t in tg:
        tag, _, area = t.lower().partition('@')
        checked += 1
        if tag.startswith('gen00fl_') and not area:
            continue  # a companion: travels with the party, placed in no .are of its own (goal 7)
        if area:
            if tag not in area_objs(area):
                fail('%s: %s not in %s.are' % (s[2], tag, area))
                continue
        else:
            if not any(tag in area_objs(a) for a in all_mod_are):
                fail('%s: %s in no %s area' % (s[2], tag, '/'.join(mods)))
            continue  # no area: the target is where the party is (a fight, a scene)
        for o in origins(s):
            if o == area:
                continue
            r = route(o, area)
            if r is None:
                fail('%s: no way from %s to %s (%s)' % (s[2], o, area, tag))
                continue
            for a, ex, d in r:
                if ex not in area_objs(a):
                    fail('%s: exit %s of %s is not in its .are' % (s[2], ex, a))
                    continue
                kind, locked = area_objs(a)[ex]
                if locked and ex not in notes and not any(w in s[7].lower() for w in WAYS):
                    fail('%s: locked %s on the way %s -> %s, the step does not say how' % (s[2], ex, o, area))
print('targets checked %d, failures %d' % (checked, bad))
sys.exit(1 if bad else 0)
