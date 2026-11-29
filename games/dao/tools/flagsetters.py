# Who sets a plot flag in a conversation (data\steps.txt): owner, line, condition, flags set.
# usage (from games\dao): python tools\flagsetters.py arl100pt_siege_prep:7 ...   Script setters: tools\ncsplot.py.
# Who sets each flag of the Redcliffe stages: dialogue owner, line, the flags set on that line.
import sys
sys.stdout.reconfigure(encoding='utf-8')
idx={}; name={}; dlg=None; sets=[]  # (owner, line, [flags])
for l in open('data/steps.txt',encoding='utf-8'):
    f=l.rstrip('\n').split('\t')
    if f[0]=='G': idx[f[1]]=f[3]
    elif f[0]=='D': dlg=f[1]
    elif f[0]=='N' and f[4]!='-':
        acts=[]
        for a in f[4].split(','):
            p,fl=a.split(':')[:2]; acts.append('%s:%s'%(idx.get(p,p),fl))
        sets.append((dlg,f[1],f[2],f[3],acts))
want=sys.argv[1:]
for w in want:
    print('==',w)
    for d,n,k,c,acts in sets:
        if w in acts:
            cc=[]
            if c!='-':
                for x in c.split(','):
                    p,fl,v=x.split(':'); cc.append(('' if v=='1' else '!')+'%s:%s'%(idx.get(p,p),fl))
            print('   %-28s line %-4s %s if %s sets %s'%(d,n,k,' '.join(cc) or '-',' '.join(acts)))
