# Simulates games\dao\data\locguide.txt over the Redcliffe story stages (the rules of
# core\src\scan_locguide.cpp): python tools\locsim.py data\locguide.txt (from games\dao).
# Every stage flag has its setter in the game files (tools\flagsetters.py, tools\ncsplot.py, 2026-11-29).
# Simulates locguide.txt (same rules as core\src\scan_locguide.cpp) over story stages.
import sys
sys.stdout.reconfigure(encoding='utf-8')
alias={}; steps=[]
for l in open(sys.argv[1],encoding='utf-8'):
    l=l.rstrip('\n')
    if l.startswith('P;'): _,a,r=l.split(';'); alias[a]=r
    if l.startswith('S;'): steps.append(l.split(';'))
def holds(cond, flags, area):
    if cond=='-': return True
    for tok in cond.split(','):
        ok=False
        for a in tok.split('|'):
            neg=a.startswith('!'); a=a.lstrip('!')
            if a.startswith('@'): v=area.startswith(a[1:])
            else:
                p,f=a.split(':'); v=(alias.get(p,p),int(f)) in flags
            if v!=neg: ok=True; break
        if not ok: return False
    return True
def opens(flags, area):
    return [s[2] for s in steps if s[1]=='main' and holds(s[4],flags,area) and (s[5]=='-' or not holds(s[5],flags,area))]
F=set()
def add(*xs):
    for x in xs:
        p,f=x.split(':'); F.add((alias.get(p,p),int(f)))
V='arl100ar_redcliffe_village'
stages=[
 ('arrival', ['eamon:0','eamon:9','eamon:14'], V, ['tomas']),
 ('after Tomas', ['prep:0'], 'arl110ar_chantry', ['teagan']),
 ('after Teagan', ['prep:1','prep:7','militia:29','perth:1'], V, ['murdock','perth']),
 ('after Murdock', ['talk:22','militia:0'], V, ['owen','perth']),
 ('Owen works', ['militia:2'], 'arl120ar_blacksmith', ['militiaready','perth']),
 ('Murdock told', ['militia:28'], V, ['perth']),
 ('Perth ready', ['perth:0'], V, ['ready']),
 ('night', ['prep:21','siege:25'], 'arl101ar_redcliffe_night', ['night1']),
 ('second wave', ['siege:23'], 'arl101ar_redcliffe_night', ['night2']),
 ('morning', ['siege:0'], V, ['after']),
 ('meet at mill', ['mill:0'], V, ['mill']),
 ('Isolde came', ['mill:1'], V, ['ring']),
 ('ring, village', ['castle:4'], V, ['castle1']),
 ('windmill', [], 'arl190ar_windmill', ['castle2']),
 ('dungeon', [], 'arl210ar_castle_dungeon', ['castle3']),
 ('main hall scene', ['castle:15'], 'arl220ar_castle_main_floor', ['choice']),
 ('chose Circle', ['demon:10'], 'arl220ar_castle_main_floor', ['circle1']),
 ('mages came', ['demon:4'], 'arl220ar_castle_main_floor', ['circle2']),
 ('ritual ready', ['demon:28'], 'arl220ar_castle_main_floor', ['fade0']),
 ('in the Fade', ['fade:11'], 'arl300ar_fade', ['fade1']),
 ('demon beaten', ['fade:14'], 'arl220ar_castle_main_floor', ['cureplan']),
 ('urn quest', ['eamon:3'], 'arl220ar_castle_main_floor', ['urn']),
 ('urn found', ['eamon:12'], 'arl220ar_castle_main_floor', ['cure']),
 ('cured', ['eamon:1'], 'arl220ar_castle_main_floor', ['landsmeet']),
 ('landsmeet', ['eamon:6'], 'arl220ar_castle_main_floor', []),
]
bad=0
for name,fl,area,want in stages:
    add(*fl); got=opens(F,area)
    mark='OK ' if got==want else 'BAD'
    bad+=got!=want
    print(mark,'%-16s %-28s %s'%(name,area,' '.join(got) or '-'), '' if got==want else '(want %s)'%' '.join(want))
print('bad stages:',bad)
