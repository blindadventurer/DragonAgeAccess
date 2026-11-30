# Everything a location guide needs about plots, one line per flag: number, name, journal text,
# the game's markers (Plot Assist: +tag on, -tag off), who sets it (dlg owner / ncs script).
# usage (from games\dao): python -X utf8 tools\plotinfo.py <plot resref or glob> ...
#   PLOTINFO_TEXT=<n> prints up to n characters of each journal text (default 150).
#   e.g. python -X utf8 tools\plotinfo.py "pre100pt_*" lot100pt_sten
import sys, os, glob
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gff4 import G4
import tlk, ncsplot
sys.stdout.reconfigure(encoding='utf-8')
ROOT = os.path.join(HERE, '..')
T = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/modules/single player/data/talktables/singleplayer_ru-ru.tlk')
C = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/packages/core/data/talktables/core_ru-ru.tlk')


def tx(v):
    if isinstance(v, tuple) and v and v[0] == 'tlk':
        return ((T.get(v[1]) or C.get(v[1]) or '').replace('\n', ' ')).strip()
    return ''


files = sorted(set(f for a in sys.argv[1:] for f in glob.glob(os.path.join(ROOT, 'work', 'sp', 'plt_%s.plo' % a))))
plots = []
for f in files:
    top = G4(open(f, 'rb').read()).top()
    for pl in [v for v in top.values() if isinstance(v, dict)] + \
              [x for v in top.values() if isinstance(v, list) for x in v if isinstance(x, dict)]:
        plots.append(pl)
guids = {pl[13007].strip('\x00').upper(): pl[3].strip('\x00') for pl in plots}

name_of, sets, cur = {}, {}, None
for l in open(os.path.join(ROOT, 'data', 'steps.txt'), encoding='utf-8'):
    f = l.rstrip('\n').split('\t')
    if f[0] == 'G':
        name_of[f[1]] = f[3]
    elif f[0] == 'D':
        cur = f[1]
    elif f[0] == 'N' and len(f) > 4 and f[4] != '-':
        for a in f[4].split(','):
            p, fl = a.split(':')[:2]
            sets.setdefault((name_of.get(p, p), int(fl)), set()).add('dlg ' + cur)
for f in glob.glob(os.path.join(ROOT, 'work', 'sp', '*.ncs')):
    d = open(f, 'rb').read()
    if not any(g.encode() in d for g in guids):
        continue
    for g, fl, op, v in ncsplot.plot_refs(d):
        if op == 'set' and g in guids and fl is not None:
            sets.setdefault((guids[g], fl), set()).add('ncs ' + os.path.basename(f)[:-4])

for pl in plots:
    name = pl[3].strip('\x00')
    print('=== %s «%s»' % (name, tx(pl.get(13008))))
    for fl in pl.get(13000, []) or []:
        n = fl[13001]
        assist = ' '.join(('+' if a[13021] == 255 else '-') + (a[13020] or '').strip('\x00').lower() for a in fl.get(13019) or [])
        who = ', '.join(sorted(sets.get((name, n), ()))[:4])
        t = tx(fl.get(13004))
        print('  %3d %-40s %s%s%s' % (n, (fl.get(13002) or '').strip('\x00')[:40],
              ('[' + assist + '] ') if assist else '', ('{' + who + '} ') if who else '', t[:int(os.environ.get('PLOTINFO_TEXT', '150'))]))
