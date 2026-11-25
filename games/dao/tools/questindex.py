# Quest index for Dragon Age: Origins: which people, objects and triggers move each
# journal quest on, read from the game's own files.
#   plots (.plo): GUID, resref, journal title, parent, flags with journal texts;
#   dialogues (.dlg): lines whose action sets a plot flag (owner = whoever has the
#     dialogue: creature DialogResRef, placeable Conversation);
#   scripts (.ncs): plot flags they set (ncsplot.py), owner = objects whose
#     EventScript it is;
#   areas (.are): where each tag stands (instance tag, template, position).
# usage: python -X utf8 questindex.py <extracted folder> <out report.txt> <out mod index.txt>
import glob, os, sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff4 import G4
from gff3 import GFF
import tlk
from ncsplot import plot_refs

DATA = r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition'
T = tlk.load(DATA + r'/modules/single player/data/talktables/singleplayer_ru-ru.tlk')
C = tlk.load(DATA + r'/packages/core/data/talktables/core_ru-ru.tlk')


# Add-ins keep their texts in their own talk tables (Awakening: addins\dao_prc_ep_1\...\
# dao_prc_ep_1_en-us.tlk and _c_en-us.tlk): QI_TLK=path;path loads them too. Only the
# report shows texts; a step counts when its journal text exists in any table.
EXTRA = [tlk.load(p) for p in os.environ.get('QI_TLK', '').split(';') if p]


def tx(v):
    if isinstance(v, tuple) and v and v[0] == 'tlk':
        s = T.get(v[1]) or C.get(v[1])
        for t in EXTRA:
            s = s or t.get(v[1])
        return (s or '').replace('\n', ' ').strip()
    return ''


def s0(v):
    return (v or '').strip('\x00') if isinstance(v, str) else ''


src, report, modout = sys.argv[1], sys.argv[2], sys.argv[3]
P = os.path.join

# ---- plots
plots = {}  # guid -> dict
for f in glob.glob(P(src, '*.plo')):
    top = G4(open(f, 'rb').read()).top()
    for pl in [v for v in top.values() if isinstance(v, dict)] + \
              [x for v in top.values() if isinstance(v, list) for x in v if isinstance(x, dict)]:
        g = s0(pl.get(13007))
        if not g:
            continue
        flags = {}
        for fl in pl.get(13000) or []:
            flags[fl.get(13001)] = (s0(fl.get(13002)), tx(fl.get(13004)), fl.get(13005) == 255)
        plots[g] = dict(name=s0(pl.get(3)), title=tx(pl.get(13008)), parent=s0(pl.get(13025)), flags=flags)
byname = {p['name']: g for g, p in plots.items()}

# ---- templates: dialogue / script -> template resref
dlg_tpl, scr_tpl, tpl_kind = defaultdict(set), defaultdict(set), {}
for ext, kind, dfield in (('utc', 'creature', 'DialogResRef'), ('utp', 'placeable', 'Conversation'),
                          ('utt', 'trigger', None)):
    for f in glob.glob(P(src, '*.' + ext)):
        try:
            t = GFF(open(f, 'rb').read()).struct(0)
        except Exception:
            continue
        r = os.path.splitext(os.path.basename(f))[0].lower()
        tpl_kind[r] = kind
        if dfield and t.get(dfield):
            dlg_tpl[t[dfield].lower()].add(r)
        if t.get('EventScript'):
            scr_tpl[t['EventScript'].lower()].add(r)

# ---- area transitions: template or instance variable PLC_AT_DEST_AREA_TAG / *DEST_AREA*
def dest_of(vars_):
    for v in vars_ or []:
        if 'DEST_AREA' in (v.get('Name') or '') and isinstance(v.get('Value'), str) and v['Value']:
            return v['Value'].lower()
    return ''


tpl_dest = {}
for ext in ('utp', 'utt'):
    for f in glob.glob(P(src, '*.' + ext)):
        try:
            t = GFF(open(f, 'rb').read()).struct(0)
        except Exception:
            continue
        dst = dest_of(t.get('VarTable'))
        if dst:
            tpl_dest[os.path.splitext(os.path.basename(f))[0].lower()] = dst
links = set()  # (area, exit tag, destination area)

# ---- areas: template -> [(area, tag, x, y)]
placed = defaultdict(list)
for f in glob.glob(P(src, '*.are')):
    a = os.path.splitext(os.path.basename(f))[0].lower()
    try:
        top = GFF(open(f, 'rb').read()).struct(0)
    except Exception:
        continue
    for lst in ('CreatureList', 'PlaceableList', 'TriggerList'):
        for o in top.get(lst, []) or []:
            tpl = (o.get('TemplateResRef') or '').lower()
            tag = (o.get('Tag') or '').lower()
            placed[tpl].append((a, tag, o.get('XPosition') or 0, o.get('YPosition') or 0))
            dst = dest_of(o.get('VarTable')) or tpl_dest.get(tpl, '')
            if dst and dst != a and dst != 'none' and tag:  # Awakening: 'none' on fire bases
                links.add((a, tag, dst))

# ---- who sets which flag: (guid, flag) -> set of (template, how); who reads or sets a plot
setters = defaultdict(set)
touch = defaultdict(set)  # guid -> templates whose dialogue or script uses the plot
for f in glob.glob(P(src, '*.dlg')):
    d = os.path.splitext(os.path.basename(f))[0].lower()
    try:
        top = G4(open(f, 'rb').read()).top()
    except Exception:
        continue
    hits = set()

    def walk(v):
        if isinstance(v, dict):
            act = v.get(12209)
            if isinstance(act, dict) and s0(act.get(12300)):
                hits.add((s0(act.get(12300)), act.get(12301)))
            for x in v.values():
                walk(x)
        elif isinstance(v, list):
            for x in v:
                walk(x)
    walk(top)
    conds = set()

    def walkc(v):
        if isinstance(v, dict):
            c = v.get(12208)
            if isinstance(c, dict) and s0(c.get(12300)):
                conds.add(s0(c.get(12300)))
            for x in v.values():
                walkc(x)
        elif isinstance(v, list):
            for x in v:
                walkc(x)
    walkc(top)
    for g in conds | {h[0] for h in hits}:
        for tpl in dlg_tpl.get(d, ()) or ():
            touch[g].add(tpl)
    for g, fl in hits:
        for tpl in dlg_tpl.get(d, ()) or ():
            setters[(g, fl)].add((tpl, 'разговор'))
        if not dlg_tpl.get(d):
            setters[(g, fl)].add(('dlg:' + d, 'разговор'))
for f in glob.glob(P(src, '*.ncs')):
    s = os.path.splitext(os.path.basename(f))[0].lower()
    for g, fl, op, val in plot_refs(open(f, 'rb').read()):
        for tpl in scr_tpl.get(s, ()) or ():
            touch[g].add(tpl)
        if op == 'set' and val:
            for tpl in scr_tpl.get(s, ()) or ():
                setters[(g, fl)].add((tpl, 'скрипт'))

# ---- per journal quest: its plot and child plots whose flags carry journal text
children = defaultdict(list)
for g, p in plots.items():
    if p['parent']:
        children[p['parent']].append(g)

def skip(a, t):
    # debug areas and objects, party members (gen00fl_*: they stand everywhere)
    return a.startswith('zz') or t.startswith('zz') or t.startswith('gen00fl_') or not t


mod_lines = set()
with open(report, 'w', encoding='utf-8') as out:
    for g, p in sorted(plots.items(), key=lambda kv: kv[1]['name']):
        steps = [(n, fl) for n, fl in sorted(p['flags'].items(), key=lambda kv: kv[0]) if fl[1] and not fl[2]]
        if not steps:
            continue
        out.write('=== %s  «%s»%s\n' % (p['name'], p['title'],
                                          '  (часть ' + plots[p['parent']]['name'] + ')' if p['parent'] in plots else ''))
        for n, (fname, text, defined) in steps:
            who = setters.get((g, n), set())
            out.write('  %3d %s: %s\n' % (n, fname, text[:160]))
            for tpl, how in sorted(who):
                where = placed.get(tpl, [])
                tags = sorted({(a, t) for a, t, x, y in where})
                out.write('        <- %s %s (%s) %s\n' % (how, tpl, tpl_kind.get(tpl, '?'),
                                                       ', '.join('%s:%s' % at for at in tags[:4])))
                for a, t in tags:
                    if not skip(a, t):
                        mod_lines.add('\t'.join(('S', p['name'], str(n), t, a, how)))


for g, p in plots.items():
    if p['parent'] in plots:
        mod_lines.add('\t'.join(('P', p['name'], plots[p['parent']]['name'])))
    areas = set()
    for tpl in touch.get(g, ()):
        for a, t, x, y in placed.get(tpl, []):
            if not skip(a, t):
                areas.add(a)
    for a in areas:
        mod_lines.add('\t'.join(('R', p['name'], a)))
for a, t, dst in links:
    if not a.startswith('zz') and not dst.startswith('zz'):
        mod_lines.add('\t'.join(('L', a, t, dst)))
with open(modout, 'w', encoding='utf-8') as o:
    o.write('# Quest index (games\\dao\\tools\\questindex.py, from the game files):\n')
    o.write('# P plot parent | R plot area (its people, objects or triggers stand there)\n')
    o.write('# S plot flag tag area how (sets a journal step) | L area exit-tag destination-area\n')
    for l in sorted(mod_lines):
        o.write(l + '\n')
print(len(plots), 'plots,', len(setters), 'flag setters,', len(mod_lines), 'mod lines')
