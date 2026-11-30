# The game's quest markers (Plot Assist) of some plots, one line per marker that switches a tag on:
#   <plot>:<flag> +<tag> @<areas where the tag is placed> off:<flags that switch it off> | <journal title>
# The table a location guide's marker steps are written from (goal 5, 2026-11-30). Mind that an
# "off" flag may be set BEFORE the marker's flag (an ACCEPTED that hides a person who is marked
# again on RETURN): drop such flags from a step's conditions.
# usage (from games\dao): python -X utf8 tools\marktable.py "orz*" [more plot globs]
import sys, os, glob, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.stdout.reconfigure(encoding='utf-8')
from gff4 import G4
from gff3 import GFF
import tlk
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
T = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/modules/single player/data/talktables/singleplayer_ru-ru.tlk')
C = tlk.load(r'F:/SteamLibrary/steamapps/common/Dragon Age Ultimate Edition/packages/core/data/talktables/core_ru-ru.tlk')
def tx(v):
    if isinstance(v, tuple) and v and v[0] == 'tlk': return ((T.get(v[1]) or C.get(v[1]) or '').replace('\n',' ')).strip()
    return ''
placed = {}
for f in glob.glob(os.path.join(R,'work','sp','*.are')):
    try: top = GFF(open(f,'rb').read()).struct(0)
    except Exception: continue
    a = os.path.basename(f)[:-4]
    for l in ('CreatureList','PlaceableList','WaypointList','TriggerList'):
        for o in top.get(l,[]) or []:
            placed.setdefault((o.get('Tag') or '').lower(), set()).add(a)
for f in sorted(set(x for a in sys.argv[1:] for x in glob.glob(os.path.join(R, "work", "sp", "plt_%s.plo" % a)))):
    top = G4(open(f,'rb').read()).top()
    pls = [v for v in top.values() if isinstance(v, dict)] + [x for v in top.values() if isinstance(v, list) for x in v if isinstance(x, dict)]
    for pl in pls:
        name = pl[3].strip('\x00'); fls = pl.get(13000, []) or []
        rem = {}
        for fl in fls:
            for a in fl.get(13019) or []:
                if a[13021] != 255: rem.setdefault((a[13020] or '').strip('\x00').lower(), []).append(fl[13001])
        for fl in fls:
            for a in fl.get(13019) or []:
                if a[13021] == 255:
                    tag = (a[13020] or '').strip('\x00').lower()
                    t = tx(fl.get(13004)); m = re.search(r'<emp>(.*?)</emp>', t)
                    print('%s:%d +%s @%s off:%s | %s' % (name, fl[13001], tag, ','.join(sorted(placed.get(tag, ['-']))), ','.join(map(str, rem.get(tag, []))), m.group(1) if m else t[:90]))
