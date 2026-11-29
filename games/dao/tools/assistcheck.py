# Checks games\dao\data\locguide.txt against the game's own quest markers (Plot Assist):
# every journal flag of plt_arl*.plo whose assist list switches a tag on (13019 ASSI, 13021 = 255)
# should have a step that needs that flag and leads to that tag. Run from games\dao:
#   python tools\assistcheck.py
import sys,glob
sys.path.insert(0,'tools')
from gff4 import G4
sys.stdout.reconfigure(encoding='utf-8')
alias={}; steps=[]
for line in open('data/locguide.txt',encoding='utf-8'):
    line=line.rstrip('\n')
    if line.startswith('P;'): _,a,r=line.split(';'); alias[a]=r
    if line.startswith('S;'):
        f=line.split(';'); steps.append(f)
def toks(s):
    out=[]
    if s=='-': return out
    for t in s.split(','):
        for a in t.split('|'):
            if a.startswith('!') or a.startswith('@') or ':' not in a: continue
            p,fl=a.split(':'); out.append((alias.get(p,p),int(fl)))
    return out
for f in sorted(glob.glob('work/sp/plt_arl*.plo')):
    top=G4(open(f,'rb').read()).top()
    pls=[v for v in top.values() if isinstance(v,dict)]+[x for v in top.values() if isinstance(v,list) for x in v if isinstance(x,dict)]
    for pl in pls:
        name=pl[3].strip('\x00')
        for fl in pl.get(13000,[]) or []:
            for a in fl.get(13019) or []:
                if a[13021]!=255: continue
                tag=a[13020].strip('\x00').lower(); n=fl[13001]
                hits=[s[2] for s in steps if (name,n) in toks(s[4]) and any(t.split('@')[0].lower()==tag for t in s[6].split(','))]
                near=[s[2] for s in steps if (name,n) in toks(s[4])]
                print('%-26s %3d %-22s -> %s %s'%(name,n,tag,'OK '+','.join(hits) if hits else 'NO STEP', '' if hits else '(steps needing it: %s)'%','.join(near)))
