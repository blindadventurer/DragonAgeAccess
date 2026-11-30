# Runs the story stages of data\locstages.txt through the mod's own code in the running game
# (dev server "locsim <area> <plot:flag,...>", core\src\scan_locguide.cpp LocSimText): only a
# read, nothing is changed in the game. From games\dao, the game running with the dev build:
#   python tools\locsim_live.py [module ...]
# Exit code 0 when every stage opens exactly its expected main steps; 2 when no game answers.
import sys, os, socket
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import locsim
sys.stdout.reconfigure(encoding='utf-8')


def dev(line):
    s = socket.create_connection(('127.0.0.1', 27071), timeout=15)
    s.sendall((line + '\n').encode())
    d = b''
    while True:
        c = s.recv(65536)
        if not c:
            break
        d += c
    return d.decode('utf-8')


try:
    dev('ping')
except OSError as e:
    print('no game: %s' % e)
    sys.exit(2)
F, mod, bad = [], None, 0
for m, name, area, fl, want in locsim.load_stages(sys.argv[1:]):
    if m != mod:
        F, mod = [], m
    F += fl
    out = dev('locsim %s %s' % (area, ','.join(F)))
    got = out.split('main:')[1].split('\n')[0].split()
    ok = got == want
    bad += not ok
    print('OK ' if ok else 'BAD', '%-4s %-18s %-28s %s' % (m, name, area, ' '.join(got) or '-'),
          '' if ok else '(want %s)' % ' '.join(want))
print('bad stages:', bad)
sys.exit(1 if bad else 0)
