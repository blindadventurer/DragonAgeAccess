# Coverage of a location guide against the IGN walkthrough (2026-11-30, goal 1 of ЦЕЛИ.txt):
# every person, door, object or side quest the walkthrough mentions in a location must be a
# target of a step in locguide.txt or be listed in games\dao\NOTEBOOK.md as skipped on purpose.
#   Vocabulary: the tags of creatures and placeables placed in the location's .are files
#   (games\dao\work\sp\<module>*.are), split into words after the tag's prefix
#   (arl140ip_dresser_bevin -> dresser, bevin). Generic words that name many objects (door,
#   chest, barrel...) count too: they must be covered or skipped like any other.
#   A mention is such a word that the walkthrough writes as a name (capitalised, not after a
#   sentence end) at least once, or one of OBJECTS (things a quest is done with).
#   Covered: some step of locguide.txt targets a tag that holds the word.
#   Skipped: a line "- skip <module> <word>: <reason>" in games\dao\NOTEBOOK.md.
# usage (from games\dao): python tools\coverage.py <module> <walkthrough page glob> [more globs]
#   e.g. python tools\coverage.py arl "work\walkthrough\08[4-9]_*" "work\walkthrough\09*"
# Exit code 0 when every mention is covered or skipped, 1 otherwise.
import sys, os, re, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gff3 import GFF
sys.stdout.reconfigure(encoding='utf-8')

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')
module, pages = sys.argv[1].lower(), sys.argv[2:]

# Tag words of the location.
words = collections.defaultdict(set)  # word -> tags
# Areas a G line of locguide.txt hands to another guide (the Circle Tower's Fade, cir3*: the Fade
# guide) are not this guide's to cover.
handoff = [l.split(';')[1].lower() for l in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8')
           if l.startswith('G;')]
for f in glob.glob(os.path.join(ROOT, 'work', 'sp', module + '*.are')):
    if any(os.path.basename(f).lower().startswith(h) for h in handoff):
        continue
    try:
        top = GFF(open(f, 'rb').read()).struct(0)
    except Exception:
        continue
    for lst in ('CreatureList', 'PlaceableList'):
        for o in top.get(lst, []) or []:
            tag = (o.get('Tag') or '').lower()
            if not tag:
                continue
            parts = tag.split('_')
            for w in parts[1:]:
                if len(w) >= 3 and w.isalpha():
                    words[w].add(tag)

# Steps' targets.
targets = set()
for line in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
    if line.startswith('S;'):
        f = line.rstrip('\n').split(';')
        for t in f[6].split(','):
            if t and t != '-':
                targets.add(t.split('@')[0].lower())
covered_words = set()
cur_mod = ''
for line in open(os.path.join(ROOT, 'data', 'locguide.txt'), encoding='utf-8'):
    if line.startswith('M;'):
        cur_mod = line.split(';')[1].lower()
    if line.startswith('S;') and cur_mod == module:
        for t in line.rstrip('\n').split(';')[6].split(','):
            if not t or t == '-':
                continue
            for part in t.lower().split('@'):  # the tag and the area it stands in
                for w in part.split('_')[1:]:
                    covered_words.add(w)
OBJECTS = {'chest', 'door', 'lever', 'dresser', 'barrel', 'barrels', 'trap', 'key', 'note', 'letter',
           'ring', 'amulet', 'board', 'passage', 'gate', 'urn', 'book', 'phylactery', 'statue', 'altar'}

# Skips in the notebook.
skips = {}
for line in open(os.path.join(ROOT, 'NOTEBOOK.md'), encoding='utf-8'):
    m = re.match(r'\s*- skip (\w+) (\w+): (.+)', line)
    if m and m.group(1).lower() == module:
        skips[m.group(2).lower()] = m.group(3).strip()

# Mentions in the walkthrough.
mentions = collections.Counter()
names = set()
files = sorted(set(p for g in pages for p in glob.glob(os.path.join(ROOT, g) if not os.path.isabs(g) else g)))
def base(w):
    w = w.lower()
    for cand in (w, w[:-1] if w.endswith('s') else None, w[:-2] if w.endswith('es') else None):
        if cand and cand in words:
            return cand
    return None
for p in files:
    raw = open(p, encoding='utf-8').read()
    for m in re.finditer(r'(?<=[a-z,;:()] )([A-Z][a-z]+)', raw):  # capitalised inside a sentence
        b = base(m.group(1))
        if b:
            names.add(b)
    for w in re.findall(r'[A-Za-z]+', raw):
        b = base(w)
        if b and (b in names or b in OBJECTS):
            mentions[b] += 1
# names found on later pages count on earlier ones too: count again with the full set
mentions = collections.Counter()
for p in files:
    for w in re.findall(r'[A-Za-z]+', open(p, encoding='utf-8').read()):
        b = base(w)
        if b and (b in names or b in OBJECTS):
            mentions[b] += 1

bad = 0
for w, n in sorted(mentions.items(), key=lambda x: -x[1]):
    if w in covered_words:
        state = 'step'
    elif w in skips:
        state = 'skip: ' + skips[w]
    else:
        state = 'MISSING'
        bad += 1
    print('%-14s %3d  %-8s %s' % (w, n, state if state != 'MISSING' else 'MISSING', ', '.join(sorted(words[w])[:3])))
print('pages %d, mentions %d, missing %d' % (len(files), len(mentions), bad))
sys.exit(1 if bad else 0)
