# Downloads an IGN wiki walkthrough as plain text, one file per page, in the index's order,
# for Claude's own reading (quest order, who to talk to, where to go). The text is IGN's: it
# stays in games\<game>\work\walkthrough (git-ignored), never in the mod or the repository.
# usage: python tools\walkthrough.py <wiki slug> <index page> <out dir>
#   e.g. python tools\walkthrough.py dragon-age-origins Walkthrough games\dao\work\walkthrough
import sys, os, re, json, time, html, urllib.request, urllib.parse

UA = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0 Safari/537.36'
SKIP = re.compile(r'(Cheats|Achievements|Trophies|topcontributors|Q_%26_A|Special:|File:|Category:)', re.I)


def get(url):
    req = urllib.request.Request(url, headers={'User-Agent': UA})
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return r.read().decode('utf-8', 'replace')
        except Exception as e:
            err = e
            time.sleep(2 + attempt * 3)
    raise err


def next_data(page):
    m = re.search(r'<script id="__NEXT_DATA__"[^>]*>(.*?)</script>', page, re.S)
    return json.loads(m.group(1)) if m else None


def elements(node, out):
    # Every WikiPageElement's html, in document order.
    if isinstance(node, dict):
        if node.get('__typename') == 'WikiPageElement' and isinstance(node.get('values'), dict):
            h = node['values'].get('html')
            if isinstance(h, str):
                out.append(h)
        for v in node.values():
            elements(v, out)
    elif isinstance(node, list):
        for v in node:
            elements(v, out)


def to_text(h):
    h = re.sub(r'<(script|style)[^>]*>.*?</\1>', '', h, flags=re.S)
    h = re.sub(r'<br\s*/?>', '\n', h)
    h = re.sub(r'</(p|li|h\d|tr|div|table)>', '\n', h)
    h = re.sub(r'<li[^>]*>', '- ', h)
    h = re.sub(r'<h(\d)[^>]*>', lambda m: '\n' + '#' * int(m.group(1)) + ' ', h)
    h = re.sub(r'<[^>]+>', '', h)
    h = html.unescape(h)
    h = re.sub(r'[ \t]+', ' ', h)
    return re.sub(r'\n\s*\n+', '\n\n', h).strip()


def main():
    slug, index, out = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out, exist_ok=True)
    base = 'https://www.ign.com/wikis/%s/' % slug
    page = get(base + index)
    links, seen = [], set()
    for href in re.findall(r'href="(/wikis/%s/[^"#?]+)"' % re.escape(slug), page):
        name = href.split('/wikis/%s/' % slug, 1)[1]
        if name in seen or SKIP.search(name):
            continue
        seen.add(name)
        links.append(name)
    print(len(links), 'pages')
    with open(os.path.join(out, 'index.txt'), 'w', encoding='utf-8') as f:
        for i, n in enumerate(links):
            f.write('%03d %s\n' % (i, urllib.parse.unquote(n)))
    for i, n in enumerate(links):
        path = os.path.join(out, '%03d_%s.txt' % (i, re.sub(r'[^\w().,-]+', '_', urllib.parse.unquote(n))[:80]))
        if os.path.exists(path) and os.path.getsize(path) > 0:
            continue
        try:
            d = next_data(get(base + n))
        except Exception as e:
            print('FAIL', n, e)
            continue
        parts = []
        elements(d, parts)
        text = to_text('\n'.join(parts))
        with open(path, 'w', encoding='utf-8') as f:
            f.write('# ' + urllib.parse.unquote(n).replace('_', ' ') + '\n' + base + n + '\n\n' + text + '\n')
        print('%03d %6d %s' % (i, len(text), n))
        time.sleep(0.7)


main()
