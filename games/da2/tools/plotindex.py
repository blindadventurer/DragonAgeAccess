# Plot index of Dragon Age II from its own files (2026-11-30): what each plot's journal says,
# which tags the game marks for each journal entry (Plot Assist), and which conversations set
# its flags, with the people who own them and the areas they stand in.
# Sources: games\da2\work\sp (erf3.py of campaign_base\data\designerplots / conversations /
# areas / creatures / placeables .erf), the Russian text tables (tlk5.py).
# Files without a name in the ERF are named by FNV-1 64 of "name.ext" lower-case (see
# hashname), so a template or conversation is found from the name that refers to it.
# Output (tab separated):
#   G guid name title                       one plot
#   J guid flag text                        a journal entry (its flag number) and its text
#   A guid flag tag kind                    the game's marker: kind 2 on, 0 / 1 off
#   D dlg owner-tags areas owner-name       a conversation (its hash) and who owns it
#   S dlg line guid flag                    a conversation line that sets that flag
# usage: python -X utf8 games\da2\tools\plotindex.py games\da2\data\plots.txt
import sys, os, glob, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', '..', 'dao', 'tools'))
from gff4 import G4
from gff3 import GFF
import tlk5

SP = os.path.join(HERE, '..', 'work', 'sp')
GAME = r'F:/SteamLibrary/steamapps/common/Dragon Age II'
TLKS = [GAME + '/modules/campaign_base/data/talktables/campaign_base_ru-ru.tlk',
        GAME + '/modules/campaign_base/patch/campaign_base_ru-ru_p.tlk',
        GAME + '/packages/core/data/talktables/core_ru-ru.tlk']


def hashname(name):
    h = 0xcbf29ce484222325
    for c in name.lower().encode('ascii'):
        h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
        h ^= c
    return '%016x' % h


T = {}
for p in TLKS:
    if os.path.exists(p):
        for k, v in tlk5.load(p).items():
            if v:
                T[k] = v


def text(v):
    if isinstance(v, tuple) and v and v[0] == 'tlk':
        return (T.get(v[1]) or '').replace('\n', ' ').replace('\t', ' ').strip()
    return ''


def s0(v):
    return (v or '').strip('\x00') if isinstance(v, str) else ''


out = []
plots = {}
for f in sorted(glob.glob(os.path.join(SP, 'plt_*.plo'))):
    top = G4(open(f, 'rb').read()).top()
    g = s0(top.get(13000)).upper()
    name = s0(top.get(13002)) or s0(top.get(3))
    if not g:
        continue
    plots[g] = name
    out.append('G\t%s\t%s\t%s' % (g, name, text(top.get(13001))))
    for e in top.get(13300) or []:
        flag = e.get(13200)
        t = text(e.get(13303))
        if t:
            out.append('J\t%s\t%s\t%s' % (g, flag, t))
        for a in e.get(13320) or []:
            out.append('A\t%s\t%s\t%s\t%s' % (g, flag, s0(a.get(13321)).lower(), a.get(13322)))

# Templates: conversation and name of each creature / placeable template, by its hash.
def gff3(path):
    try:
        gg = GFF(open(path, 'rb').read())
        return gg, gg.struct(0)
    except Exception:
        return None, None

tpl_cache = {}
def template(tpl, ext):
    key = (tpl, ext)
    if key not in tpl_cache:
        path = os.path.join(SP, hashname(tpl + '.' + ext))
        gg, t = gff3(path) if os.path.exists(path) else (None, None)
        dlg = ''
        if t:
            for fld in ('ConversationResR', 'DialogResRef', 'Conversation'):
                if t.get(fld):
                    dlg = str(t[fld]).lower()
                    break
        tpl_cache[key] = (dlg, t)
    return tpl_cache[key]

dlg_tags, dlg_areas = collections.defaultdict(set), collections.defaultdict(set)
labels = collections.Counter()
for f in glob.glob(os.path.join(SP, '*.are')):
    gg, top = gff3(f)
    if not top:
        continue
    area = os.path.splitext(os.path.basename(f))[0].lower()
    for lst, ext in (('CreatureList', 'utc'), ('PlaceableList', 'utp')):
        for o in top.get(lst, []) or []:
            tpl = (o.get('TemplateResRef') or '').lower()
            tag = (o.get('Tag') or tpl).lower()
            dlg, t = template(tpl, ext)
            if t:
                labels.update(t.keys())
            if dlg:
                dlg_tags[dlg].add(tag)
                dlg_areas[dlg].add(area)

# Conversations: lines whose action sets a plot flag.
nconv = nset = 0
dlg_by_hash = {hashname(d + '.cnv'): d for d in dlg_tags}  # conversations are .cnv
for f in glob.glob(os.path.join(SP, '*')):
    base = os.path.basename(f)
    if '.' in base:
        continue
    with open(f, 'rb') as fh:
        head = fh.read(16)
    if head[8:16] != b'PC  CONV':
        continue
    nconv += 1
    try:
        top = G4(open(f, 'rb').read()).top()
    except Exception:
        continue
    d = dlg_by_hash.get(base, base)
    lines = []
    for i, ln in enumerate(top.get(30002) or []):
        act = ln.get(30203) or {}
        g = s0(act.get(30400)).upper()
        flag = act.get(30401)
        if g and isinstance(flag, int) and flag >= 0 and act.get(30402, 255) != 0:
            lines.append('S\t%s\t%d\t%s\t%d' % (d, i, g, flag))
    if lines:
        nset += len(lines)
        out.append('D\t%s\t%s\t%s' % (d, ','.join(sorted(dlg_tags.get(d, ()))), ','.join(sorted(dlg_areas.get(d, ())))))
        out.extend(lines)

with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as fo:
    fo.write('# Dragon Age II plot index (games\\da2\\tools\\plotindex.py); format in that file.\n')
    fo.write('\n'.join(out) + '\n')
kinds = collections.Counter(l.split('\t')[0] for l in out)
print('plots', len(plots), 'lines', dict(kinds), 'conversations', nconv, 'set lines', nset,
      'owned dialogues', len(dlg_tags), 'named', sum(1 for d in dlg_by_hash))
print('template labels sample', [k for k, _ in labels.most_common(12)])
