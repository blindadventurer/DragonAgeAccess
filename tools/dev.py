# Client of the mod's dev server (core\src\devserver.h): asks the running game.
# usage: python tools\dev.py [dao|da2] <command ...>      e.g.  dev.py dao fade
#        python tools\dev.py dao help
# The server exists only with bin_ship\scripts\<Mod>\dev.txt (deploy.ps1 writes it).
import socket, sys

PORTS = {'dao': 27071, 'da2': 27072}
args = sys.argv[1:]
game = 'dao'
if args and args[0] in PORTS:
    game = args.pop(0)
line = ' '.join(args) or 'help'
try:
    s = socket.create_connection(('127.0.0.1', PORTS[game]), timeout=15)
except OSError as e:
    sys.exit('no dev server on %s (game not running, mod not in dev mode, or still loading): %s' % (game, e))
s.sendall((line + '\n').encode('utf-8'))
data = b''
while True:
    try:
        chunk = s.recv(65536)
    except socket.timeout:
        data += b'\n(timeout)'
        break
    if not chunk:
        break
    data += chunk
s.close()
sys.stdout.buffer.write(data)
