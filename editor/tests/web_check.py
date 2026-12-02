"""Static check of the editor page: every element id the scripts look up exists, every server route
they call exists, every area module has its section, every file the page loads is there.

    python editor/tests/web_check.py        (exit 1 and a list when something does not fit)
Also runs as a unit test with the others (python -m unittest discover -s editor/tests).
"""
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
EDITOR = os.path.dirname(HERE)
WEB = os.path.join(EDITOR, "web")
sys.path.insert(0, EDITOR)
import server  # noqa: E402


def read(name):
    with open(os.path.join(WEB, name), "r", encoding="utf-8") as f:
        return f.read()


def problems():
    out = []
    html = read("index.html")
    ids = set(re.findall(r'\bid="([^"]+)"', html))
    scripts = {n: read(n) for n in os.listdir(WEB) if n.endswith(".js")}
    dynamic = set()
    for text in scripts.values():
        dynamic |= set(re.findall(r"\bid:\s*'([^']+)'", text))
    # Element lookups: $('x'), getElementById('x'), querySelector('#x').
    for name, text in sorted(scripts.items()):
        used = set(re.findall(r"\$\('([A-Za-z0-9_-]+)'\)", text))
        used |= set(re.findall(r"getElementById\('([A-Za-z0-9_-]+)'\)", text))
        used |= set(re.findall(r"querySelector(?:All)?\('#([A-Za-z0-9_-]+)", text))
        for i in sorted(used - ids - dynamic):
            out.append(f"{name}: looks up #{i}, which index.html does not have")
        # Template lookups like $(`area-${a.id}`) are checked through the area ids below.
    # Server routes.
    routes = set(server.ROUTES["GET"]) | set(server.ROUTES["POST"])
    for name, text in sorted(scripts.items()):
        for url in re.findall(r"['`](/api/[A-Za-z0-9_/-]*)", text):
            if url not in routes and not any(r.endswith("/") and url.startswith(r) for r in routes):
                out.append(f"{name}: calls {url}, which server.py does not route")
    # The windows (panes): each has a unique name, a title, an icon of the sprite and an area ('all' = every area).
    symbols = set(re.findall(r'<symbol id="([^"]+)"', html))
    panes = []
    for attrs in re.findall(r"<section\b([^>]*\bdata-pane=[^>]*)>", html):
        a = dict(re.findall(r'\b(data-[a-z]+)="([^"]*)"', attrs))
        panes.append(a)
        name = a.get("data-pane", "")
        for need in ("data-title", "data-icon", "data-area"):
            if not a.get(need):
                out.append(f"index.html: pane {name!r} has no {need}")
        if a.get("data-icon") and a["data-icon"] not in symbols:
            out.append(f"index.html: pane {name!r} shows icon {a['data-icon']!r}, which the sprite does not have")
        if a.get("data-home", "left") not in ("left", "right", "bottom"):
            out.append(f"index.html: pane {name!r} has home {a['data-home']!r} (left, right or bottom)")
    names = [p.get("data-pane") for p in panes]
    for n in sorted({x for x in names if names.count(x) > 1}):
        out.append(f"index.html has pane {n!r} more than once")
    # Every icon the page or a script names is in the sprite.
    used_icons = set(re.findall(r'href="#(i-[a-z0-9-]+)"', html))
    for text in scripts.values():
        used_icons |= set(re.findall(r"icon\('(i-[a-z0-9-]+)'", text))
    for i in sorted(used_icons - symbols):
        out.append(f"icon {i!r} is used, the sprite in index.html does not have it")
    # Areas: each module imported by app.js has id/title/owns/summary/mount/render, a dock and its panes, one of
    # them the fixed main view; the start layout in app.js places exactly the area's own panes.
    app = scripts.get("app.js", "")
    area_ids = []
    for mod in re.findall(r"import \* as \w+ from '\./([a-z]+)\.js'", app):
        text = scripts.get(f"{mod}.js")
        if text is None:
            out.append(f"app.js imports {mod}.js, which is missing")
            continue
        m = re.search(r"export const id = '([a-z]+)'", text)
        if not m:
            out.append(f"{mod}.js has no `export const id`")
            continue
        aid = m.group(1)
        area_ids.append(aid)
        if f"dock-{aid}" not in ids:
            out.append(f"{mod}.js is area {aid!r}, index.html has no dock #dock-{aid}")
        own = [p for p in panes if p.get("data-area") == aid]
        fixed = [p.get("data-pane") for p in own if p.get("data-fixed") == "1"]
        if len(fixed) != 1:
            out.append(f"area {aid!r} has {len(fixed)} fixed panes (its main view), not one")
        start = re.search(rf"\b{aid}: \(g\) => (.+)", app)
        if not start:
            out.append(f"app.js has no start layout for area {aid!r}")
        else:
            placed = re.findall(r"'([a-z]+-[a-z]+)'", start.group(1))
            want = sorted(p.get("data-pane") for p in own)
            if sorted(placed) != want:
                out.append(f"app.js: the start layout of {aid!r} places {sorted(placed)}, the area has {want}")
        for fn in ("title", "owns", "summary", "mount", "render"):
            if not re.search(rf"export (const|function|async function) {fn}\b", text):
                out.append(f"{mod}.js does not export {fn}")
    for p in panes:
        if p.get("data-area") and p["data-area"] != "all" and p["data-area"] not in area_ids:
            out.append(f"index.html: pane {p.get('data-pane')!r} belongs to {p['data-area']!r}, which is no area")
    # Files the page and the modules load.
    for ref in re.findall(r'(?:src|href)="/web/([^"]+)"', html):
        if not os.path.isfile(os.path.join(WEB, ref)):
            out.append(f"index.html loads /web/{ref}, which is missing")
    for name, text in scripts.items():
        for ref in re.findall(r"from '\./([^']+)'", text):
            if not os.path.isfile(os.path.join(WEB, ref)):
                out.append(f"{name} imports ./{ref}, which is missing")
    # Ids must be unique.
    seen = re.findall(r'\bid="([^"]+)"', html)
    for i in sorted({x for x in seen if seen.count(x) > 1}):
        out.append(f"index.html has id {i!r} more than once")
    return out


class WebCheck(unittest.TestCase):
    def test_the_page_fits_its_scripts_and_the_server(self):
        self.assertEqual(problems(), [])


if __name__ == "__main__":
    found = problems()
    for p in found:
        print(p)
    print(f"web_check: {len(found)} problem(s)")
    sys.exit(1 if found else 0)
