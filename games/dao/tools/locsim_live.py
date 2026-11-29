# Runs the story stages of tools\locsim.py through the mod's own code in the running game
# (dev server "locsim <area> <plot:flag,...>", core\src\scan_locguide.cpp LocSimText). From games\dao:
#   python tools\locsim_live.py      (the game running with the dev build)
import sys, socket, importlib.util
sys.stdout.reconfigure(encoding='utf-8')
spec = importlib.util.spec_from_file_location('ls', 'tools/locsim.py')
src = open('tools/locsim.py', encoding='utf-8').read()
stages = eval(src[src.index('stages=[') + 7: src.index(']\nbad=0') + 1], {'V': 'arl100ar_redcliffe_village'})
def dev(line):
    s = socket.create_connection(('127.0.0.1', 27071), timeout=15); s.sendall((line + '\n').encode())
    d = b''
    while True:
        c = s.recv(65536)
        if not c: break
        d += c
    return d.decode('utf-8')
F = []; bad = 0
for name, fl, area, want in stages:
    F += fl
    out = dev('locsim %s %s' % (area, ','.join(F)))
    got = out.split('main:')[1].split('\n')[0].split()
    ok = got == want; bad += not ok
    print('OK ' if ok else 'BAD', '%-16s %-28s %s' % (name, area, ' '.join(got) or '-'), '' if ok else '(want %s)' % ' '.join(want))
print('bad stages:', bad)
