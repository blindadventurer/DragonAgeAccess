# Step index for the live quest guide (core\src\scan_steps.cpp): every conversation as a
# small graph of the lines that test or set plot flags, so the mod can tell from the
# game's live flags which conversation a person would have now and which steps it moves.
#   .plo: GUID, name, flags with journal text;
#   .dlg (GFF V4 CONV): 12000 start lines in the game's order (the first whose condition
#     holds is played), 12002 lines, each NTRY / RPLY with 12208 condition and 12209
#     action {12300 plot GUID, 12301 flag, 12302 255 set / 0 clear}, 12400 children;
#   owners: .utc DialogResRef / .utp Conversation, tags from the .are instances and the
#     template resref.
# The mod plays a conversation as the game does: the first start line whose condition
# holds, then every player reply whose condition holds, and after a reply the first NPC
# line whose condition holds. Flags 256+ and plots not in memory count as holding.
# usage: python -X utf8 stepindex.py <out steps.txt> <extracted folder> [more folders]
import glob, os, sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff4 import G4
from gff3 import GFF
import tlk

DATA = r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition'
TLKS = [tlk.load(DATA + r'/modules/single player/data/talktables/singleplayer_ru-ru.tlk'),
        tlk.load(DATA + r'/packages/core/data/talktables/core_ru-ru.tlk')]
# Awakening's texts (QI_TLK as in questindex.py): a step counts when its text exists anywhere.
TLKS += [tlk.load(p) for p in os.environ.get('QI_TLK', '').split(';') if p]


def text(v):
    if not (isinstance(v, tuple) and v and v[0] == 'tlk'):
        return ''
    for t in TLKS:
        x = (t.get(v[1]) or '').strip('\x00').strip()
        if x:
            return x.replace('\n', ' ').replace('\t', ' ')
    return ''


def locname(g, field):
    # GFF V3 CExoLocString (type 12): size, strref, count at the field data offset.
    import struct as _s
    v = field[1] if isinstance(field, tuple) and field and field[0] == 'type12' else None
    if v is None:
        return ''
    ref = _s.unpack_from('<I', g.b, g.fdo + v + 4)[0]
    return text(('tlk', ref)) if ref != 0xFFFFFFFF else ''


def has_text(v):
    return isinstance(v, tuple) and v and v[0] == 'tlk' and any((t.get(v[1]) or '').strip() for t in TLKS)

out_path, srcs = sys.argv[1], sys.argv[2:]
P = os.path.join


def s0(v):
    return (v or '').strip('\x00') if isinstance(v, str) else ''


def files(ext):
    for s in srcs:
        yield from glob.glob(P(s, '*.' + ext))


# ---- plots
plots = {}  # GUID -> (name, journal flags)
for f in files('plo'):
    top = G4(open(f, 'rb').read()).top()
    for pl in [v for v in top.values() if isinstance(v, dict)] + \
              [x for v in top.values() if isinstance(v, list) for x in v if isinstance(x, dict)]:
        g = s0(pl.get(13007)).upper()
        if not g:
            continue
        jf = sorted(fl.get(13001) for fl in pl.get(13000) or []
                    if has_text(fl.get(13004)))
        plots[g] = (s0(pl.get(3)), jf, text(pl.get(13008)))
gidx = {g: i for i, g in enumerate(sorted(plots))}

# ---- owners: dialogue -> tags
tpl_dlg, tpl_name = {}, {}
for ext, field in (('utc', 'DialogResRef'), ('utp', 'Conversation')):
    for f in files(ext):
        try:
            gg = GFF(open(f, 'rb').read())
            t = gg.struct(0)
        except Exception:
            continue
        if t.get(field):
            r = os.path.splitext(os.path.basename(f))[0].lower()
            tpl_dlg[r] = t[field].lower()
            tpl_name[r] = locname(gg, t.get('LocName'))
dlg_tags, dlg_areas, dlg_name = defaultdict(set), defaultdict(set), {}
area_name = {}
for tpl, d in tpl_dlg.items():
    dlg_tags[d].add(tpl)
    if tpl_name.get(tpl) and d not in dlg_name:
        dlg_name[d] = tpl_name[tpl]
for f in files('are'):
    try:
        ga = GFF(open(f, 'rb').read())
        top = ga.struct(0)
    except Exception:
        continue
    a = os.path.splitext(os.path.basename(f))[0].lower()
    area_name[a] = locname(ga, top.get('Name'))
    for lst in ('CreatureList', 'PlaceableList'):
        for o in top.get(lst, []) or []:
            tpl = (o.get('TemplateResRef') or '').lower()
            tag = (o.get('Tag') or '').lower()
            if tpl in tpl_dlg and tag:
                dlg_tags[tpl_dlg[tpl]].add(tag)
                dlg_areas[tpl_dlg[tpl]].add(a)


def plotref(c, want_set_only=False):
    if not isinstance(c, dict):
        return None
    g = s0(c.get(12300)).upper()
    if not g or g not in gidx:
        return None
    fl = c.get(12301)
    if not isinstance(fl, int) or fl < 0:
        return None
    val = 1 if c.get(12302) == 255 else 0
    return (gidx[g], fl, val)


lines_out = []
ndlg = nnodes = 0
for f in sorted(files('dlg')):
    d = os.path.splitext(os.path.basename(f))[0].lower()
    tags = sorted(t for t in dlg_tags.get(d, ()) if not t.startswith('zz'))
    if not tags:
        continue
    try:
        top = G4(open(f, 'rb').read()).top()
    except Exception:
        continue
    lines = top.get(12002) or []
    starts = [i for i in (top.get(12000) or []) if isinstance(i, int) and 0 <= i < len(lines)]
    cond, act, kids = {}, {}, {}
    for i, ln in enumerate(lines):
        if not isinstance(ln, dict):
            continue
        c, a = plotref(ln.get(12208)), plotref(ln.get(12209))
        if a and a[1] >= 128:
            a = None  # defined flags are script-computed, never set
        if c:
            cond[i] = c
        if a and a[2] == 1:
            act[i] = a
        kids[i] = [k for k in (ln.get(12400) or []) if isinstance(k, int) and 0 <= k < len(lines)]
    if not act:
        continue  # sets nothing: never a step
    # Every line reachable from the starts is kept: the game plays the FIRST start (and
    # the first NPC line among a reply's children) whose condition holds, so a line with
    # no condition still matters for that order.
    graph, todo = {}, list(starts)
    while todo:
        i = todo.pop()
        if i in graph:
            continue
        graph[i] = kids.get(i, [])
        todo.extend(graph[i])
    if not any(i in act for i in graph):
        continue
    ndlg += 1
    areas = sorted(x for x in dlg_areas.get(d, ()) if not x.startswith('zz'))
    lines_out.append('D\t%s\t%s\t%s\t%s\t%s' % (d, ','.join(tags), ','.join(map(str, starts)), ','.join(areas) or '-',
                                              dlg_name.get(d, '')))
    for i in sorted(graph):
        c = '%d:%d:%d' % cond[i] if i in cond else '-'
        a = '%d:%d' % act[i][:2] if i in act else '-'
        kind = 'R' if isinstance(lines[i], dict) and lines[i].get('_') == 'RPLY' else 'E'
        lines_out.append('N\t%d\t%s\t%s\t%s\t%s' % (i, kind, c, a, ','.join(map(str, graph[i])) or '-'))
        nnodes += 1

with open(out_path, 'w', encoding='utf-8', newline='\n') as o:
    o.write('# Step index (games\\dao\\tools\\stepindex.py, from the game files): live quest guide.\n')
    o.write('# G idx GUID plot journal-flags title | A area name | D dialogue tags starts areas owner-name | N line E(npc)/R(player) cond(plot:flag:want) act(plot:flag) kids\n')
    for g, i in sorted(gidx.items(), key=lambda x: x[1]):
        o.write('G\t%d\t%s\t%s\t%s\t%s\n' % (i, g, plots[g][0], ','.join(map(str, plots[g][1])), plots[g][2]))
    for a in sorted(area_name):
        if area_name[a]:
            o.write('A\t%s\t%s\n' % (a, area_name[a]))
    o.write('\n'.join(lines_out) + '\n')
print('plots', len(plots), 'dialogues', ndlg, 'nodes', nnodes)
