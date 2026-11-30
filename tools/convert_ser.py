"""One-time conversion of the original GeoRush data (Java .ser files and the
tables that were hard-coded in the Java sources) into the text files under data/.

Run:  python -I tools/convert_ser.py            (writes data/ and tests/fixtures/ser_checksums.txt)
      python -I tools/convert_ser.py --check    (verifies data/ against the .ser files, writes nothing)

Sources: legacy/java/data/**/*.ser, legacy/java/src/MoveAbleObject/MultiEnemy.java (enemy table),
and the tables below, transcribed from Load.java, ColorS.java and AttackBlock.java.
"""
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.join(ROOT, "editor"))
from serread import read_ser  # noqa: E402
import georush_data as gd  # noqa: E402

LEGACY = os.path.join(ROOT, "legacy", "java")
DATA = os.path.join(ROOT, "data")

# Load.java: level order per mode (index 0 of every mode is the loading screen "Empty").
NORMAL = ["Start", "JumpMechanic", "JumpHigh", "Key", "FallDeath", "DodgeKey", "FirstSight", "TheKeyHeist",
          "PingPong", "TelePforter", "GlidingPforter", "OurPforter", "ThereIsAnother", "DownWeGo",
          "FlyingWithFriends", "EndOfTheBeginning", "RushRush", "TheFall", "TheHearts", "Run"]
CHALLENGE = ["ButtonsAndDoors", "FriendInNeed", "Saviour", "BeamingAway", "OhNoRats", "NowItJumps", "MoreThanOne",
             "WhatAKey", "OhNoHesHot", "ANewHope", "ButWhatIfNo", "ThePriestsAreComing", "CanYouSurvive",
             "NowWithThree", "AndThatsItFolks"]
SECRET = ["Extra1", "Extra2", "Extra3"]

# Load.java: screen offsets (window units around the screen centre) of the multi-screen levels.
OFFSETS = {
    "Extra1": [(-1, -1), (0, -1), (1, -1), (-1, 0), (0, 0), (1, 0), (-1, 1), (0, 1), (1, 1)],
    "Extra2": [(-2, -2), (-1, -1), (0, 0), (1, 1), (2, 2), (-2, 1), (-2, 2), (-1, 2), (1, -2), (2, -2), (2, -1)],
    "MoreThanOne": [(0, 0), (0, 1)],
    "WhatAKey": [(0, 0), (1, 0)],
    "OhNoHesHot": [(-1, 0), (0, 0), (1, 0)],
    "ThePriestsAreComing": [(-1, 1), (0, 0), (1, 1)],
    "NowWithThree": [(0, 0), (1, 0)],
    "AndThatsItFolks": [(0, 0), (0, 1)],
}

ENEMY_CODES = {"Test": -2, "Vulcan": -3, "ShooterLeft": -4, "ShooterRight": -5, "Ratata": -6, "JumpBot": -7,
               "DarkPriest": -8, "GiantSkull": -9, "HappySun": -10, "AntiAir": -11, "TheMachine": -12,
               "Eye": -13, "EyeR": -14, "Nail": -15, "TheOuter": -16}


def shot(move, frm="block", col=None, dx=0, jitter=0):
    s = {"move": move, "from": frm}
    if col:
        s["col"] = col
    if dx:
        s["dx"] = dx
    if jitter:
        s["jitter"] = jitter
    return s


def attack(code, name, life, shots, column=None):
    a = {"code": code, "name": name, "life": life, "shots": shots}
    if column:
        a["column"] = {"min": column[0], "max": column[1]}
    return a


# AttackBlock.java: every attack code, its projectiles, their lifetime and where they start.
ATTACKS = [
    attack(2001, "Right", 4, [shot("RIGHT")]),
    attack(2002, "Left", 4, [shot("LEFT")]),
    attack(2003, "Up", 4, [shot("UP")]),
    attack(2004, "Down", 4, [shot("DOWN")]),
    attack(2005, "UpRight", 4, [shot("UPRIGHT")]),
    attack(2006, "UpLeft", 4, [shot("UPLEFT")]),
    attack(2007, "DownRight", 4, [shot("DOWNRIGHT")]),
    attack(2008, "DownLeft", 4, [shot("DOWNLEFT")]),
    attack(2009, "DownAUp", 4, [shot("DOWN"), shot("UP")]),
    attack(2010, "LeftARight", 4, [shot("LEFT"), shot("RIGHT")]),
    attack(2011, "UpLeftADownLeft", 4, [shot("UPLEFT"), shot("DOWNLEFT")]),
    attack(2012, "UpRightADownRight", 4, [shot("UPRIGHT"), shot("DOWNRIGHT")]),
    attack(2013, "UpLeftALeftADownLeft", 4, [shot("UPLEFT"), shot("LEFT"), shot("DOWNLEFT")]),
    attack(2014, "UpRightARightADownRight", 4, [shot("UPRIGHT"), shot("RIGHT"), shot("DOWNRIGHT")]),
    attack(2015, "DownLeftADownADownRight", 4, [shot("DOWNLEFT"), shot("DOWN"), shot("DOWNRIGHT")]),
    attack(2018, "AllAround", 5, [shot(m) for m in
                                  ["DOWNLEFT", "DOWN", "DOWNRIGHT", "UPLEFT", "UP", "UPRIGHT", "LEFT", "RIGHT"]]),
    attack(2048, "SmallBeam", 6, [shot("DOWN", "top", "random")]),
    attack(2049, "ThreeBeam", 6, [shot("DOWN", "top", "random") for _ in range(3)]),
    attack(2050, "WideBeam", 6, [shot("DOWN", "top", "column", 0), shot("DOWN", "top", "column", -1),
                                 shot("DOWN", "top", "column", 1)], column=(1, 22)),
    attack(2051, "SmallBox", 6, [shot("SmallBox", "player")]),
    attack(2052, "MediumBox", 8, [shot("MediumBox", "player", jitter=1)]),
    attack(2053, "LargeBox", 10, [shot("LargeBox", "player", jitter=2)]),
    attack(2054, "RainDown", 10, [shot("Rain")]),
]


def tile(code, name, kind, color, timestop=None):
    t = {"code": code, "name": name, "kind": kind, "color": color}
    if timestop:
        t["timestop"] = timestop
    return t


GREYS = ["#323232", "#4B4B4B", "#646464", "#7D7D7D", "#969696"]
PORTALS = ["#960096", "#AF3200", "#32007D", "#007D32", "#7D4B00"]
DOORS = ["#00FA32", "#00C864", "#009696", "#0064C8", "#0032FA"]

# ColorS.java: the colour of every tile code, normal and while time stands still.
TILES = (
    [tile(0, "Leer", "leer", "#FFFFFF", "#FFFFFF"),
     tile(1, "Spieler aktiv", "spieler", "#32C8FF", "#32C8FF"),
     tile(2, "Spieler wartend", "spieler", "#0000FF", "#0000FF"),
     tile(4, "Ziel", "ziel", {"effect": "rainbow"})]
    + [tile(5 + i, f"Schlüssel {i + 1}", "schluessel", {"effect": "key", "base": GREYS[i]}) for i in range(5)]
    + [tile(10, "Läufer rechts", "gegner", "#FF0000"),
       tile(11, "Läufer links", "gegner", "#FF0000"),
       tile(15, "Flieger runter", "gegner", "#7D0000"),
       tile(16, "Flieger hoch", "gegner", "#7D0000"),
       tile(19, "Strahl", "gefahr", "#4B0000"),
       tile(20, "Todesblock", "gefahr", "#4B0000")]
    + [tile(30 + i, f"Portal {i + 1}", "portal", {"effect": "portal", "base": PORTALS[i]}) for i in range(5)]
    + [tile(35 + i, f"Tür {i + 1}", "tuer", GREYS[i]) for i in range(5)]
    + [tile(40, "Wand", "wand", "#000000"),
       tile(41, "Wand hell", "wand", "#969696"),
       tile(42, "Wand dunkel", "wand", "#323232"),
       tile(43, "Wand sehr dunkel", "wand", "#1E1E1E"),
       tile(44, "Wand orange", "wand", "#FFC800"),
       tile(45, "Wand gelb", "wand", "#FFFF00")]
    + [tile(80 + i, f"Schalter {i + 1}", "schalter", {"effect": "button", "door": 85 + i}) for i in range(5)]
    + [tile(85 + i, f"Schalttür {i + 1}", "schalttuer", {"effect": "door", "base": DOORS[i], "lock": i + 1},
            {"effect": "door", "base": DOORS[i], "lock": i + 1}) for i in range(5)]
    + [tile(98, "Ziel Finale", "ziel", {"effect": "fade"}),
       tile(99, "Rand", "wand", "#000000"),
       tile(660, "Geheimtor", "geheim", "#FFFFFF"),
       tile(661, "Geheimtor verschlossen", "geheim", "#FFFFFF"),
       tile(662, "Geheimschlüssel", "geheim", "#FFFFFF"),
       tile(999, "Spielerspur", "spur", "#DCFFFF", "#FFFFFF"),
       tile(1000, "Gegnerspur", "spur", {"effect": "enemy_trail", "base": "#FFC8C8"}, "#FFFFFF"),
       tile(1001, "Strahlspur 1", "spur", "#FF9696", "#FFFFFF"),
       tile(1002, "Strahlspur 2", "spur", "#FF6464", "#FFFFFF"),
       tile(1003, "Strahlspur 3", "spur", "#FF3232", "#FFFFFF"),
       tile(2201, "Deko hell", "deko", "#969696", "#969696"),
       tile(2202, "Deko dunkel", "deko", "#323232", "#323232"),
       tile(9999, "Zeitstopp", "faehigkeit", {"effect": "rainbow2"})]
)


def checksum(value):
    """FNV-1a 64 over the flattened ints with a shape prefix; the C++ data test computes the same."""
    h = 0xcbf29ce484222325

    def feed(v):
        nonlocal h
        for b in (v & 0xFFFFFFFF).to_bytes(4, "little"):
            h ^= b
            h = (h * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF

    def walk(a):
        if isinstance(a, int):
            feed(a)
        else:
            feed(len(a))
            for x in a:
                walk(x)

    walk(value)
    return f"{h:016x}"


def rows(flat, width):
    return [flat[i:i + width] for i in range(0, len(flat), width)]


def parse_enemy_table():
    src = open(os.path.join(LEGACY, "src", "MoveAbleObject", "MultiEnemy.java"), encoding="utf-8").read()
    body = src[src.index("private void setUpSprite()"):src.index("private void generateSprite")]
    blocks = re.split(r"Multi\.(\w+)\.value", body)[1:]
    table = {}
    for name, block in zip(blocks[0::2], blocks[1::2]):
        e = {}
        m = re.search(r"this\.sprite\s*=\s*(mirror4DArray\()?(\w+)", block)
        e["sprite"] = m.group(2)
        e["mirrored"] = bool(m.group(1))
        m = re.search(r"shutDownNum\s*=\s*(\d+)", block)
        e["shutdown_lock"] = int(m.group(1)) if m else 0
        e["can_fly"] = re.search(r"canFly\s*=\s*(true|false)", block).group(1) == "true"
        e["immune"] = bool(re.search(r"immune\s*=\s*true", block))
        moves = re.search(r"Movements\s*=\s*new Move\[\]\[\]\{(.*?)\};", block, re.S).group(1)
        e["moves"] = [re.findall(r"Move\.(\w+)", grp) for grp in re.findall(r"\{([^{}]*)\}", moves)]
        destroy = re.search(r"destroy\s*=\s*new boolean\[\]\{(.*?)\}", block).group(1)
        e["destroy"] = [d.strip() == "true" for d in destroy.split(",")]
        table[name] = e
    return table


def frames_used(moves):
    """How many sprite frames a move list steps through (Frozen holds a frame, Stop ends the list)."""
    n = 0
    for m in moves:
        if m == "Stop":
            return n + 1, True
        if m != "Frozen":
            n += 1
    return n, False


def ser(path):
    return read_ser(os.path.join(LEGACY, "data", path))


def build():
    """Returns {relative path under data/: value} and {checksum key: checksum of the original array}."""
    files, sums = {}, {}

    def level(name):
        raw = ser(f"Level/{name}.ser")
        sums[f"level/{name}"] = checksum(raw)
        grids = [raw] if isinstance(raw[0], int) else raw
        offs = OFFSETS.get(name, [(0, 0)])
        if len(offs) != len(grids):
            raise SystemExit(f"{name}: {len(grids)} screens but {len(offs)} offsets")
        screens = [{"x": x, "y": y, "grid": rows(g, gd.GRID)} for (x, y), g in zip(offs, grids)]
        files[f"levels/{name}.json"] = {"format": gd.FORMATS["level"], "name": name, "screens": screens}

    for name in ["Empty"] + NORMAL + CHALLENGE + SECRET:
        level(name)

    files["campaign.json"] = {
        "format": gd.FORMATS["campaign"],
        "loading": "Empty",
        "modes": {"normal": NORMAL, "challenge": CHALLENGE, "secret": SECRET},
        "music": {"menu": "Music1.wav", "levels": [f"Music{i}.wav" for i in range(1, 6)]},
    }

    table = parse_enemy_table()
    for name, e in table.items():
        out = {"format": gd.FORMATS["enemy"], "name": name, "code": ENEMY_CODES[name],
               "can_fly": e["can_fly"], "immune": e["immune"], "shutdown_lock": e["shutdown_lock"]}
        if e["mirrored"]:
            out["mirror_of"] = e["sprite"]
            sprite = None
        else:
            path = "Other/MultiTest.ser" if e["sprite"] == "MultiTest" else f"Multi/{e['sprite']}.ser"
            sprite = ser(path)
            sums[f"enemy/{name}"] = checksum(sprite)
        n_anim = len(e["moves"])
        if len(e["destroy"]) != n_anim:
            raise SystemExit(f"{name}: {n_anim} move lists but {len(e['destroy'])} destroy flags")
        if sprite is not None and len(sprite) != n_anim:
            raise SystemExit(f"{name}: {len(sprite)} animations but {n_anim} move lists")
        anims = []
        for a in range(n_anim):
            anim = {"destroy": e["destroy"][a], "moves": e["moves"][a]}
            if sprite is not None:
                anim["frames"] = sprite[a]
                used, stops = frames_used(e["moves"][a])
                ok = used <= len(sprite[a]) if stops else used == len(sprite[a])
                if not ok:
                    raise SystemExit(f"{name} animation {a}: moves step {used} frames, sprite has {len(sprite[a])}")
            anims.append(anim)
        out["animations"] = anims
        files[f"enemies/{name}.json"] = out

    files["attacks.json"] = {"format": gd.FORMATS["attacks"], "attacks": ATTACKS}
    files["tiles.json"] = {"format": gd.FORMATS["tiles"], "tiles": TILES,
                           "attack_color": "#FFFF00", "enemy_marker_color": "#FFFFFF", "unknown_color": "#000000"}

    screens = {}
    for key, name, width in [("win", "Win", 24), ("death", "Death", 24), ("levels_cleared", "LvL", 24),
                             ("gg", "GG", 24)]:
        raw = ser(f"Other/{name}.ser")
        sums[f"screen/{name}"] = checksum(raw)
        screens[key] = rows(raw, width)
    digits = ["Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"]
    large, small = [], []
    for d in digits:
        solo, smoll = ser(f"Other/{d}Solo.ser"), ser(f"Other/{d}Smoll.ser")
        sums[f"screen/{d}Solo"], sums[f"screen/{d}Smoll"] = checksum(solo), checksum(smoll)
        large.append(rows(solo, 11))
        small.append(rows(smoll, 5))
    screens["digits_large"] = large
    screens["digits_small"] = small
    files["screens.json"] = {"format": gd.FORMATS["screens"], **screens}
    return files, sums


def back_to_ser_shape(rel, value):
    """Rebuild the original arrays from a written file, for the round-trip proof."""
    out = {}
    if rel.startswith("levels/"):
        grids = [sum(s["grid"], []) for s in value["screens"]]
        out[f"level/{value['name']}"] = grids[0] if len(grids) == 1 and value["name"] not in OFFSETS else grids
    elif rel.startswith("enemies/") and "mirror_of" not in value:
        out[f"enemy/{value['name']}"] = [a["frames"] for a in value["animations"]]
    elif rel == "screens.json":
        for key, name in [("win", "Win"), ("death", "Death"), ("levels_cleared", "LvL"), ("gg", "GG")]:
            out[f"screen/{name}"] = sum(value[key], [])
        digits = ["Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"]
        for i, d in enumerate(digits):
            out[f"screen/{d}Solo"] = sum(value["digits_large"][i], [])
            out[f"screen/{d}Smoll"] = sum(value["digits_small"][i], [])
    return out


def main():
    check = "--check" in sys.argv
    files, sums = build()
    problems = 0
    seen = {}
    for rel, value in sorted(files.items()):
        path = os.path.join(DATA, rel)
        text = gd.dumps(value)
        if check:
            on_disk = open(path, encoding="utf-8").read() if os.path.exists(path) else None
            if on_disk != text:
                print(f"DIFFERS {rel}")
                problems += 1
        else:
            gd.write_atomic(path, text)
        reread = gd.load(path) if not check else value
        if gd.dumps(reread) != text:
            print(f"NOT CANONICAL {rel}")
            problems += 1
        for key, arr in back_to_ser_shape(rel, reread).items():
            seen[key] = checksum(arr)
    for key, want in sums.items():
        if seen.get(key) != want:
            print(f"ROUND TRIP FAILS {key}")
            problems += 1
    if not check:
        fixture = os.path.join(ROOT, "tests", "fixtures", "ser_checksums.txt")
        gd.write_atomic(fixture, "".join(f"{k} {v}\n" for k, v in sorted(sums.items())))
    print(f"{len(files)} files, {len(sums)} original arrays, {problems} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
