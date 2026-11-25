# Summary of .plo files: plot name, journal name, each flag with its journal text.
import sys, glob, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff4 import G4
import tlk
sys.stdout.reconfigure(encoding='utf-8')
T = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/modules/single player/data/talktables/singleplayer_ru-ru.tlk')
C = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/packages/core/data/talktables/core_ru-ru.tlk')
def tx(v):
    if isinstance(v, tuple) and v and v[0] == 'tlk':
        s = T.get(v[1]) or C.get(v[1])
        return (s or '').replace('\n', ' ').strip()
    return ''
for f in sorted(glob.glob(sys.argv[1])):
    top = G4(open(f, 'rb').read()).top()
    plots = []
    for k, v in top.items():
        if isinstance(v, dict): plots.append(v)
        elif isinstance(v, list): plots += [x for x in v if isinstance(x, dict)]
    for plot in plots:
        name = plot.get(3, '').strip('\x00')
        jn = ''
        for kk, vv in plot.items():
            if isinstance(vv, tuple) and vv[0] == 'tlk': jn = tx(vv)
        print('=== %s  %s' % (name, jn))
        for fl in plot.get(13000, []) or []:
            t = tx(fl.get(13004))
            print('  %3s %-44s %s' % (fl.get(13001), (fl.get(13002) or '').strip('\x00'), t[:400]))
