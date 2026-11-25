# Dump the placed objects of Dragon Age .are files: kind, tag, template, position, active.
import sys, glob, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff3 import GFF
for p in sys.argv[1:]:
    for f in sorted(glob.glob(p)):
        top = GFF(open(f, 'rb').read()).struct(0)
        print('=====', os.path.basename(f), 'layout', top.get('Layout'), 'script', top.get('ScriptResRefID'))
        for lst, kind in (('PlaceableList', 'P'), ('TriggerList', 'T'), ('WaypointList', 'W'), ('CreatureList', 'C'), ('StoreList', 'S')):
            for o in top.get(lst, []):
                extra = ''
                for k in ('Active', 'Interactive', 'Usable', 'MapNoteType', 'MapNoteVisible', 'Locked', 'Script'):
                    if k in o and o[k] not in ('', 0, None):
                        extra += ' %s=%s' % (k, o[k])
                print('%s %-34s %-34s %8.1f %8.1f %6.1f%s' % (kind, o.get('Tag'), o.get('TemplateResRef'),
                      o.get('XPosition', 0) or 0, o.get('YPosition', 0) or 0, o.get('ZPosition', 0) or 0, extra))
        if '-v' in os.environ.get('AREDUMP', ''):
            for v in top.get('VarTable', []):
                print('  var', v)
