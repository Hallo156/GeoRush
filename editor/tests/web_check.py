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
    # Areas: each module imported by app.js has id/title/owns/summary/mount/render and a section.
    app = scripts.get("app.js", "")
    for mod in re.findall(r"import \* as \w+ from '\./([a-z]+)\.js'", app):
        text = scripts.get(f"{mod}.js")
        if text is None:
            out.append(f"app.js imports {mod}.js, which is missing")
            continue
        m = re.search(r"export const id = '([a-z]+)'", text)
        if not m:
            out.append(f"{mod}.js has no `export const id`")
            continue
        if f"area-{m.group(1)}" not in ids:
            out.append(f"{mod}.js is area {m.group(1)!r}, index.html has no section#area-{m.group(1)}")
        for fn in ("title", "owns", "summary", "mount", "render"):
            if not re.search(rf"export (const|function|async function) {fn}\b", text):
                out.append(f"{mod}.js does not export {fn}")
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
