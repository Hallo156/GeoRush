"""Canonical text form of the GeoRush content files.

Every content file under data/ is JSON written by `dumps` below: sorted keys,
two-space indent, a list of plain numbers on one line with each number padded
to four columns (so grid rows line up), a list of strings on one line, every
other list one element per line. One writer means a load-then-save round trip
is byte-identical, which the tests rely on.
"""
import json
import os

FORMATS = {
    "level": "georush-level/1",
    "enemy": "georush-enemy/1",
    "attacks": "georush-attacks/1",
    "tiles": "georush-tiles/1",
    "campaign": "georush-campaign/1",
    "screens": "georush-screens/1",
    "story": "georush-story/1",
}

GRID = 24


def _is_num(v):
    return isinstance(v, int) and not isinstance(v, bool)


def _scalar(v):
    return json.dumps(v, ensure_ascii=False)


def _fmt(value, indent):
    pad = "  " * indent
    inner = "  " * (indent + 1)
    if isinstance(value, dict):
        if not value:
            return "{}"
        items = [f'{inner}{_scalar(k)}: {_fmt(value[k], indent + 1)}' for k in sorted(value)]
        return "{\n" + ",\n".join(items) + "\n" + pad + "}"
    if isinstance(value, list):
        if not value:
            return "[]"
        if all(_is_num(v) for v in value):
            return "[" + ",".join(f"{v:4d}" for v in value) + "]"
        if all(isinstance(v, (str, bool)) or v is None for v in value):
            return "[" + ", ".join(_scalar(v) for v in value) + "]"
        items = [inner + _fmt(v, indent + 1) for v in value]
        return "[\n" + ",\n".join(items) + "\n" + pad + "]"
    return _scalar(value)


def dumps(value):
    return _fmt(value, 0) + "\n"


def write_atomic(path, text):
    """Write `text` to `path` through a temporary file, so a reader never sees half a file."""
    tmp = path + ".tmp"
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    os.replace(tmp, path)


def save(path, value):
    write_atomic(path, dumps(value))


def load(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)
