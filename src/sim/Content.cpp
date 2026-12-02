#include "Content.h"

#include "Json.h"
#include "Rules.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
const char* const kMoveNames[] = {
    "Frozen", "Idle", "DOWN", "UP", "LEFT", "RIGHT", "JustMove", "JustMoveUP", "JustMoveDOWN", "BigJump", "NoHover",
    "Stop", "UPRIGHT", "UPLEFT", "DOWNRIGHT", "DOWNLEFT", "SmallBox", "MediumBox", "LargeBox", "Rain"};
static_assert(sizeof(kMoveNames) / sizeof(kMoveNames[0]) == size_t(MoveKind::Count), "one name per move");

struct Ctx
{
    std::vector<Finding>& out;
    std::string file;
    bool ok = true;

    void Add(Finding::Severity sev, const std::string& text, int screen = -1, int x = -1, int y = -1)
    {
        Finding f;
        f.severity = sev;
        f.file = file;
        f.screen = screen;
        f.x = x;
        f.y = y;
        f.text = text;
        out.push_back(f);
        if (sev == Finding::Error) ok = false;
    }
    void Err(const std::string& t, int s = -1, int x = -1, int y = -1) { Add(Finding::Error, t, s, x, y); }
    void Warn(const std::string& t, int s = -1, int x = -1, int y = -1) { Add(Finding::Warning, t, s, x, y); }
};

bool ReadText(const fs::path& p, std::string& text)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    text = ss.str();
    return true;
}

bool ParseFile(Ctx& c, const fs::path& p, JsonValue& v, const char* format)
{
    std::string text, err;
    if (!ReadText(p, text)) { c.Err("file is missing or cannot be read"); return false; }
    if (!ParseJson(text, v, err)) { c.Err("not valid JSON: " + err); return false; }
    if (v.kind != JsonValue::Object) { c.Err("the file must hold one JSON object"); return false; }
    const JsonValue* f = v.Find("format");
    if (!f || f->kind != JsonValue::String || f->s != format)
    {
        c.Err(std::string("\"format\" must be \"") + format + "\"");
        return false;
    }
    return true;
}

const JsonValue* Need(Ctx& c, const JsonValue& o, const char* key, JsonValue::Kind kind, const std::string& where)
{
    const JsonValue* v = o.Find(key);
    if (!v) { c.Err(where + ": \"" + key + "\" is missing"); return nullptr; }
    if (v->kind != kind)
    {
        c.Err(where + ": \"" + key + "\" must be " + JsonKindName(kind) + ", is " + JsonKindName(v->kind));
        return nullptr;
    }
    return v;
}

bool NeedInt(Ctx& c, const JsonValue& o, const char* key, int& out, const std::string& where)
{
    const JsonValue* v = Need(c, o, key, JsonValue::Number, where);
    if (!v) return false;
    out = int(v->n);
    return true;
}

bool NeedBool(Ctx& c, const JsonValue& o, const char* key, bool& out, const std::string& where)
{
    const JsonValue* v = Need(c, o, key, JsonValue::Bool, where);
    if (!v) return false;
    out = v->b;
    return true;
}

bool NeedString(Ctx& c, const JsonValue& o, const char* key, std::string& out, const std::string& where)
{
    const JsonValue* v = Need(c, o, key, JsonValue::String, where);
    if (!v) return false;
    out = v->s;
    return true;
}

bool OptInt(Ctx& c, const JsonValue& o, const char* key, int& out, const std::string& where)
{
    if (!o.Find(key)) return true;
    return NeedInt(c, o, key, out, where);
}

// A grid of whole numbers with `rows` rows of `cols` cells (-1: any count, but every row as long as the first).
bool ReadGrid(Ctx& c, const JsonValue& v, int rows, int cols, Grid& out, const std::string& where)
{
    if (v.kind != JsonValue::Array) { c.Err(where + " must be a list of rows"); return false; }
    if (rows >= 0 && int(v.arr.size()) != rows)
    {
        c.Err(where + " must have " + std::to_string(rows) + " rows, has " + std::to_string(v.arr.size()));
        return false;
    }
    if (v.arr.empty()) { c.Err(where + " has no rows"); return false; }
    out.clear();
    int width = cols;
    for (size_t y = 0; y < v.arr.size(); ++y)
    {
        const JsonValue& row = v.arr[y];
        if (row.kind != JsonValue::Array) { c.Err(where + ": row " + std::to_string(y) + " is not a list"); return false; }
        if (width < 0) width = int(row.arr.size());
        if (int(row.arr.size()) != width || width == 0)
        {
            c.Err(where + ": row " + std::to_string(y) + " has " + std::to_string(row.arr.size()) + " cells, expected " +
                  std::to_string(width));
            return false;
        }
        std::vector<int> cells;
        cells.reserve(row.arr.size());
        for (const JsonValue& cell : row.arr)
        {
            if (cell.kind != JsonValue::Number)
            {
                c.Err(where + ": row " + std::to_string(y) + " holds something other than a number");
                return false;
            }
            cells.push_back(int(cell.n));
        }
        out.push_back(std::move(cells));
    }
    return true;
}

bool ParseHex(const std::string& s, Rgb& out)
{
    if (s.size() != 7 || s[0] != '#') return false;
    unsigned v = 0;
    for (size_t i = 1; i < 7; ++i)
    {
        const char h = s[i];
        v <<= 4;
        if (h >= '0' && h <= '9') v |= unsigned(h - '0');
        else if (h >= 'a' && h <= 'f') v |= unsigned(h - 'a' + 10);
        else if (h >= 'A' && h <= 'F') v |= unsigned(h - 'A' + 10);
        else return false;
    }
    out = {uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)};
    return true;
}

bool ReadColor(Ctx& c, const JsonValue& v, ColorSpec& out, const std::string& where)
{
    out = ColorSpec();
    if (v.kind == JsonValue::String)
    {
        if (!ParseHex(v.s, out.base)) { c.Err(where + ": colour must look like #RRGGBB"); return false; }
        return true;
    }
    if (v.kind != JsonValue::Object) { c.Err(where + ": colour must be #RRGGBB or an effect object"); return false; }
    std::string effect;
    if (!NeedString(c, v, "effect", effect, where)) return false;
    static const std::pair<const char*, ColorEffect> kEffects[] = {
        {"rainbow", ColorEffect::Rainbow}, {"rainbow2", ColorEffect::Rainbow2}, {"key", ColorEffect::Key},
        {"portal", ColorEffect::Portal},   {"button", ColorEffect::Button},     {"door", ColorEffect::Door},
        {"fade", ColorEffect::Fade},       {"enemy_trail", ColorEffect::EnemyTrail}};
    bool known = false;
    for (const auto& e : kEffects)
        if (effect == e.first) { out.effect = e.second; known = true; }
    if (!known) { c.Err(where + ": unknown colour effect \"" + effect + "\""); return false; }
    const bool needsBase = out.effect == ColorEffect::Key || out.effect == ColorEffect::Portal ||
                           out.effect == ColorEffect::Door || out.effect == ColorEffect::EnemyTrail;
    if (needsBase)
    {
        std::string hex;
        if (!NeedString(c, v, "base", hex, where)) return false;
        if (!ParseHex(hex, out.base)) { c.Err(where + ": base must look like #RRGGBB"); return false; }
    }
    if (out.effect == ColorEffect::Door)
    {
        if (!NeedInt(c, v, "lock", out.lock, where)) return false;
        if (out.lock < 1 || out.lock > 5) { c.Err(where + ": lock must be 1..5"); return false; }
    }
    if (out.effect == ColorEffect::Button && !NeedInt(c, v, "door", out.door, where)) return false;
    return true;
}

std::string Stem(const fs::path& p) { return p.stem().u8string(); }

void LoadTiles(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    Ctx c{f, "tiles.json"};
    JsonValue v;
    if (!ParseFile(c, dir / "tiles.json", v, "georush-tiles/1")) return;
    Tiles& t = content.tiles;
    for (const auto& kv : {std::make_pair("attack_color", &t.attack), std::make_pair("enemy_marker_color", &t.enemyMarker),
                           std::make_pair("unknown_color", &t.unknown)})
    {
        std::string hex;
        if (NeedString(c, v, kv.first, hex, "tiles") && !ParseHex(hex, *kv.second))
            c.Err(std::string(kv.first) + " must look like #RRGGBB");
    }
    const JsonValue* list = Need(c, v, "tiles", JsonValue::Array, "tiles");
    if (!list) return;
    for (const JsonValue& e : list->arr)
    {
        TileDef d;
        const std::string where = "tile " + std::to_string(e.line);
        if (e.kind != JsonValue::Object) { c.Err("every tile must be an object"); continue; }
        if (!NeedInt(c, e, "code", d.code, where)) continue;
        const std::string at = "tile " + std::to_string(d.code);
        NeedString(c, e, "name", d.name, at);
        NeedString(c, e, "kind", d.kind, at);
        const JsonValue* col = e.Find("color");
        if (!col) { c.Err(at + ": \"color\" is missing"); continue; }
        ReadColor(c, *col, d.color, at + " color");
        if (const JsonValue* ts = e.Find("timestop"))
        {
            d.hasTimestop = true;
            ReadColor(c, *ts, d.timestop, at + " timestop");
        }
        if (t.byCode.count(d.code)) { c.Err(at + " is listed twice"); continue; }
        t.byCode[d.code] = t.list.size();
        t.list.push_back(d);
    }
    for (const TileDef& d : t.list)
        for (const ColorSpec* s : {&d.color, &d.timestop})
            if (s->effect == ColorEffect::Button)
            {
                const TileDef* door = t.Find(s->door);
                if (!door || door->color.effect != ColorEffect::Door)
                    c.Err("tile " + std::to_string(d.code) + ": button colour names door " + std::to_string(s->door) +
                          ", which is no tile with a door colour");
            }
}

void LoadLevels(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir / "levels", ec))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    if (ec) { Ctx{f, "levels/"}.Err("the levels folder is missing"); return; }
    for (const fs::path& p : files)
    {
        Ctx c{f, "levels/" + p.filename().u8string()};
        JsonValue v;
        if (!ParseFile(c, p, v, "georush-level/1")) continue;
        Level lv;
        lv.file = c.file;
        if (!NeedString(c, v, "name", lv.name, "level")) continue;
        if (lv.name != Stem(p)) { c.Err("\"name\" must equal the file name (" + Stem(p) + ")"); continue; }
        if (const JsonValue* m = v.Find("music"))
        {
            if (m->kind != JsonValue::String) c.Err("\"music\" must be text");
            else lv.music = m->s;
        }
        const JsonValue* screens = Need(c, v, "screens", JsonValue::Array, "level");
        if (!screens) continue;
        if (screens->arr.empty()) { c.Err("a level needs at least one screen"); continue; }
        std::set<std::pair<int, int>> offsets;
        for (size_t i = 0; i < screens->arr.size(); ++i)
        {
            const JsonValue& s = screens->arr[i];
            const std::string where = "screen " + std::to_string(i);
            if (s.kind != JsonValue::Object) { c.Err(where + " must be an object"); continue; }
            Screen sc;
            NeedInt(c, s, "x", sc.x, where);
            NeedInt(c, s, "y", sc.y, where);
            const JsonValue* g = s.Find("grid");
            if (!g) { c.Err(where + ": \"grid\" is missing"); continue; }
            if (!ReadGrid(c, *g, kGrid, kGrid, sc.grid, where)) continue;
            if (!offsets.insert({sc.x, sc.y}).second)
                c.Warn(where + " sits at the same place as another screen (" + std::to_string(sc.x) + ", " +
                       std::to_string(sc.y) + ")", int(i));
            lv.screens.push_back(std::move(sc));
        }
        if (c.ok) content.levels[lv.name] = std::move(lv);
    }
}

void LoadCampaign(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    Ctx c{f, "campaign.json"};
    JsonValue v;
    if (!ParseFile(c, dir / "campaign.json", v, "georush-campaign/1")) return;
    Campaign& k = content.campaign;
    NeedString(c, v, "loading", k.loading, "campaign");
    if (const JsonValue* modes = Need(c, v, "modes", JsonValue::Object, "campaign"))
    {
        for (const auto& m : {std::make_pair("normal", &k.normal), std::make_pair("challenge", &k.challenge),
                              std::make_pair("secret", &k.secret)})
        {
            const JsonValue* list = Need(c, *modes, m.first, JsonValue::Array, "modes");
            if (!list) continue;
            for (const JsonValue& e : list->arr)
            {
                if (e.kind != JsonValue::String) { c.Err(std::string("mode ") + m.first + ": every entry must be a level name"); continue; }
                m.second->push_back(e.s);
            }
        }
    }
    if (const JsonValue* music = Need(c, v, "music", JsonValue::Object, "campaign"))
    {
        NeedString(c, *music, "menu", k.menuMusic, "music");
        if (const JsonValue* pool = Need(c, *music, "levels", JsonValue::Array, "music"))
            for (const JsonValue& e : pool->arr)
            {
                if (e.kind != JsonValue::String) c.Err("music.levels: every entry must be a file name");
                else k.levelMusic.push_back(e.s);
            }
    }
}

void LoadEnemies(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir / "enemies", ec))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    if (ec) { Ctx{f, "enemies/"}.Err("the enemies folder is missing"); return; }
    for (const fs::path& p : files)
    {
        Ctx c{f, "enemies/" + p.filename().u8string()};
        JsonValue v;
        if (!ParseFile(c, p, v, "georush-enemy/1")) continue;
        EnemyDef e;
        e.file = c.file;
        NeedString(c, v, "name", e.name, "enemy");
        if (e.name != Stem(p)) c.Err("\"name\" must equal the file name (" + Stem(p) + ")");
        NeedInt(c, v, "code", e.code, "enemy");
        if (!IsEnemyCode(e.code)) c.Err("an enemy code must be -2 or lower");
        NeedBool(c, v, "can_fly", e.canFly, "enemy");
        NeedBool(c, v, "immune", e.immune, "enemy");
        NeedInt(c, v, "shutdown_lock", e.shutdownLock, "enemy");
        if (e.shutdownLock < 0 || e.shutdownLock > 5) c.Err("shutdown_lock must be 0..5");
        if (const JsonValue* m = v.Find("mirror_of"))
        {
            if (m->kind != JsonValue::String) c.Err("\"mirror_of\" must be an enemy name");
            else e.mirrorOf = m->s;
        }
        const JsonValue* anims = Need(c, v, "animations", JsonValue::Array, "enemy");
        if (!anims) continue;
        if (anims->arr.empty()) c.Err("an enemy needs at least one animation");
        for (size_t a = 0; a < anims->arr.size(); ++a)
        {
            const JsonValue& av = anims->arr[a];
            const std::string where = "animation " + std::to_string(a);
            if (av.kind != JsonValue::Object) { c.Err(where + " must be an object"); continue; }
            EnemyAnim an;
            NeedBool(c, av, "destroy", an.destroy, where);
            if (const JsonValue* moves = Need(c, av, "moves", JsonValue::Array, where))
                for (const JsonValue& mv : moves->arr)
                {
                    MoveKind k;
                    if (mv.kind != JsonValue::String || !MoveFromName(mv.s, k))
                    {
                        c.Err(where + ": unknown move \"" + mv.s + "\"");
                        continue;
                    }
                    if (!IsEnemyMove(k)) c.Err(where + ": \"" + mv.s + "\" is no enemy move");
                    an.moves.push_back(k);
                }
            if (an.moves.empty()) c.Err(where + ": the move list is empty");
            if (e.mirrorOf.empty())
            {
                const JsonValue* frames = Need(c, av, "frames", JsonValue::Array, where);
                if (frames)
                {
                    if (frames->arr.empty()) c.Err(where + " has no frames");
                    for (size_t fi = 0; fi < frames->arr.size(); ++fi)
                    {
                        Grid g;
                        const std::string fw = where + " frame " + std::to_string(fi);
                        if (!ReadGrid(c, frames->arr[fi], -1, -1, g, fw)) continue;
                        if (!an.frames.empty() && (g.size() != an.frames[0].size() || g[0].size() != an.frames[0][0].size()))
                            c.Err(fw + " has another size than frame 0 of the animation");
                        if (g.size() > size_t(kGrid) || g[0].size() > size_t(kGrid)) c.Err(fw + " is larger than a screen");
                        an.frames.push_back(std::move(g));
                    }
                }
            }
            e.anims.push_back(std::move(an));
        }
        if (c.ok) content.enemies.push_back(std::move(e));
    }
}

void LoadAttacks(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    Ctx c{f, "attacks.json"};
    JsonValue v;
    if (!ParseFile(c, dir / "attacks.json", v, "georush-attacks/1")) return;
    const JsonValue* list = Need(c, v, "attacks", JsonValue::Array, "attacks");
    if (!list) return;
    std::set<int> codes;
    for (const JsonValue& e : list->arr)
    {
        AttackDef a;
        if (e.kind != JsonValue::Object) { c.Err("every attack must be an object"); continue; }
        if (!NeedInt(c, e, "code", a.code, "attack")) continue;
        const std::string at = "attack " + std::to_string(a.code);
        if (!IsAttackCode(a.code)) c.Err(at + ": attack codes are 2001..2199");
        if (!codes.insert(a.code).second) c.Err(at + " is listed twice");
        NeedString(c, e, "name", a.name, at);
        NeedInt(c, e, "life", a.life, at);
        if (a.life < 1) c.Err(at + ": life must be at least 1");
        if (const JsonValue* col = e.Find("column"))
        {
            a.hasColumn = true;
            if (col->kind != JsonValue::Object) c.Err(at + ": column must be an object with min and max");
            else
            {
                NeedInt(c, *col, "min", a.colMin, at + " column");
                NeedInt(c, *col, "max", a.colMax, at + " column");
                if (a.colMin < 0 || a.colMax > kGrid - 1 || a.colMin > a.colMax) c.Err(at + ": column must lie in 0..23, min <= max");
            }
        }
        const JsonValue* shots = Need(c, e, "shots", JsonValue::Array, at);
        if (!shots) continue;
        if (shots->arr.empty()) c.Err(at + " fires no shot");
        for (const JsonValue& s : shots->arr)
        {
            ShotDef sd;
            if (s.kind != JsonValue::Object) { c.Err(at + ": every shot must be an object"); continue; }
            std::string move, from = "block", col;
            NeedString(c, s, "move", move, at);
            if (!MoveFromName(move, sd.move)) { c.Err(at + ": unknown move \"" + move + "\""); continue; }
            const bool shotMove = sd.move == MoveKind::Right || sd.move == MoveKind::Left || sd.move == MoveKind::Up ||
                                  sd.move == MoveKind::Down || sd.move == MoveKind::UpRight || sd.move == MoveKind::UpLeft ||
                                  sd.move == MoveKind::DownRight || sd.move == MoveKind::DownLeft ||
                                  sd.move == MoveKind::SmallBox || sd.move == MoveKind::MediumBox ||
                                  sd.move == MoveKind::LargeBox || sd.move == MoveKind::Rain;
            if (!shotMove) c.Err(at + ": \"" + move + "\" is no projectile");
            if (s.Find("from")) NeedString(c, s, "from", from, at);
            if (from == "block") sd.from = ShotFrom::Block;
            else if (from == "top") sd.from = ShotFrom::Top;
            else if (from == "player") sd.from = ShotFrom::Player;
            else c.Err(at + ": \"from\" must be block, top or player");
            if (s.Find("col")) NeedString(c, s, "col", col, at);
            if (col.empty()) sd.col = ShotColumn::None;
            else if (col == "random") sd.col = ShotColumn::Random;
            else if (col == "column") sd.col = ShotColumn::Column;
            else c.Err(at + ": \"col\" must be random or column");
            if (sd.from == ShotFrom::Top && sd.col == ShotColumn::None) c.Err(at + ": a shot from the top needs \"col\"");
            if (sd.col == ShotColumn::Column && !a.hasColumn) c.Err(at + ": \"col\": \"column\" needs the attack's column");
            OptInt(c, s, "dx", sd.dx, at);
            OptInt(c, s, "jitter", sd.jitter, at);
            if (sd.jitter < 0 || sd.jitter > 5) c.Err(at + ": jitter must be 0..5");
            a.shots.push_back(sd);
        }
        content.attacks.push_back(std::move(a));
    }
}

void LoadScreens(const fs::path& dir, Content& content, std::vector<Finding>& f)
{
    Ctx c{f, "screens.json"};
    JsonValue v;
    if (!ParseFile(c, dir / "screens.json", v, "georush-screens/1")) return;
    Screens& s = content.screens;
    struct Part { const char* key; Grid* g; int rows, cols; };
    for (const Part& p : {Part{"win", &s.win, kGrid, kGrid}, Part{"death", &s.death, 7, kGrid},
                          Part{"levels_cleared", &s.levelsCleared, 7, kGrid}, Part{"gg", &s.gg, 7, kGrid}})
    {
        const JsonValue* g = v.Find(p.key);
        if (!g) { c.Err(std::string("\"") + p.key + "\" is missing"); continue; }
        ReadGrid(c, *g, p.rows, p.cols, *p.g, p.key);
    }
    for (const auto& d : {std::make_pair("digits_large", std::make_pair(s.digitsLarge, std::make_pair(kGrid, 11))),
                          std::make_pair("digits_small", std::make_pair(s.digitsSmall, std::make_pair(5, 5)))})
    {
        const JsonValue* list = Need(c, v, d.first, JsonValue::Array, "screens");
        if (!list) continue;
        if (list->arr.size() != 10) { c.Err(std::string(d.first) + " must hold the ten digits 0..9"); continue; }
        for (int i = 0; i < 10; ++i)
            ReadGrid(c, list->arr[size_t(i)], d.second.second.first, d.second.second.second, d.second.first[i],
                     std::string(d.first) + " " + std::to_string(i));
    }
}

void CheckOneLevel(const Content& content, const Level& lv, bool isLoading, std::vector<Finding>& f)
{
    Ctx c{f, lv.file};
    int players = 0, goals = 0, gates = 0;
    std::map<int, int> portals, keys, doors, switches, switchDoors, leds, lasers;
    std::set<int> shutdownLocks;  // switches that stop an enemy of this level
    // Where each code stands (screen, x, y), so a finding can point at the cell (the editor's "Zeigen").
    struct At { int s, x, y; };
    std::map<int, std::vector<At>> at;
    const auto warnAt = [&](const std::string& text, const At& a) { c.Warn(text, a.s, a.x, a.y); };
    for (size_t s = 0; s < lv.screens.size(); ++s)
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                const int v = lv.screens[s].grid[size_t(y)][size_t(x)];
                if (IsEnemyCode(v))
                {
                    const EnemyDef* e = content.FindEnemy(v);
                    if (!e)
                    {
                        c.Err("enemy code " + std::to_string(v) + " has no enemy file", int(s), x, y);
                        continue;
                    }
                    if (e->shutdownLock) shutdownLocks.insert(Tile::SwitchFirst + e->shutdownLock - 1);
                    // An enemy's sprite can carry the goal or a switch door with it.
                    std::set<int> carried;
                    for (const EnemyAnim& a : e->anims)
                        for (const Grid& g : a.frames)
                            for (const auto& row : g) carried.insert(row.begin(), row.end());
                    for (int k : carried)
                    {
                        if (k == Tile::Goal || k == Tile::Finale) ++goals;
                        if (k >= Tile::SwitchDoorFirst && k <= Tile::SwitchDoorLast) ++switchDoors[k];
                    }
                    continue;
                }
                if (!content.tiles.Find(v) && !IsAttackCode(v))
                    c.Warn("unknown tile code " + std::to_string(v), int(s), x, y);
                if (v == Tile::PlayerActive || IsPortal(v) || (v >= Tile::KeyFirst && v <= Tile::KeyLast) ||
                    (v >= Tile::SwitchFirst && v <= Tile::SwitchDoorLast))
                    at[v].push_back(At{int(s), x, y});
                if (v == Tile::PlayerActive) ++players;
                if (v == Tile::Goal || v == Tile::Finale) ++goals;
                if (v == Tile::SecretGate || v == Tile::SecretGateLocked) ++gates;
                if (IsPortal(v)) ++portals[v];
                if (v >= Tile::KeyFirst && v <= Tile::KeyLast) ++keys[v];
                if (v >= Tile::DoorFirst && v <= Tile::DoorLast) ++doors[v];
                if (v >= Tile::SwitchFirst && v <= Tile::SwitchLast) ++switches[v];
                if (v >= Tile::SwitchDoorFirst && v <= Tile::SwitchDoorLast) ++switchDoors[v];
                if ((v >= Tile::LedFirst && v <= Tile::LedLast) || (v >= Tile::LedLitFirst && v <= Tile::LedLitLast))
                {
                    const int dark = v <= Tile::LedLast ? v : v - (Tile::LedLitFirst - Tile::LedFirst);
                    ++leds[dark];
                    at[dark].push_back(At{int(s), x, y});
                }
                if (v >= Tile::LaserFirst && v <= Tile::LaserLast)
                {
                    ++lasers[v];
                    at[v].push_back(At{int(s), x, y});
                }
            }
    if (isLoading) return;
    if (players == 0) c.Warn("no active player (tile 1): nobody can move");
    if (players > 1) warnAt("more than one active player (tile 1)", at[Tile::PlayerActive][1]);
    if (goals == 0 && gates == 0) c.Warn("no goal (tile 4 or 98): the level cannot be finished");
    for (const auto& p : portals)
        if (p.second != 2)
            warnAt("portal " + std::to_string(p.first) + " appears " + std::to_string(p.second) + " times; portals work in pairs",
                   at[p.first].back());
    for (const auto& k : keys)
        if (!doors.count(k.first + 30))
            warnAt("key " + std::to_string(k.first) + " has no door " + std::to_string(k.first + 30), at[k.first][0]);
    const int ledToLaser = Tile::LaserFirst - Tile::LedFirst;
    for (const auto& l : leds)
        if (!lasers.count(l.first + ledToLaser))
            warnAt("LED " + std::to_string(l.first) + " has no laser barrier " + std::to_string(l.first + ledToLaser), at[l.first][0]);
    for (const auto& l : lasers)
        if (!leds.count(l.first - ledToLaser))
            warnAt("laser barrier " + std::to_string(l.first) + " has no LED " + std::to_string(l.first - ledToLaser), at[l.first][0]);
    for (const auto& s : switches)
        if (!switchDoors.count(s.first + 5) && !shutdownLocks.count(s.first))
            warnAt("switch " + std::to_string(s.first) + " has no switch door " + std::to_string(s.first + 5) + " and stops no enemy",
                   at[s.first][0]);
    for (const auto& d : switchDoors)
        if (!switches.count(d.first - 5))
        {
            const std::string text = "switch door " + std::to_string(d.first) + " has no switch " + std::to_string(d.first - 5);
            if (at.count(d.first)) warnAt(text, at[d.first][0]);
            else c.Warn(text);  // only carried by an enemy's sprite
        }
}

// How many frames a move list steps through, and whether it ends in Stop.
void FramesUsed(const std::vector<MoveKind>& moves, int& used, bool& stops)
{
    used = 0;
    stops = false;
    for (MoveKind m : moves)
    {
        if (m == MoveKind::Stop) { stops = true; return; }
        if (m != MoveKind::Frozen) ++used;
    }
}

void CheckEnemies(Content& content, std::vector<Finding>& f)
{
    std::set<int> codes;
    for (EnemyDef& e : content.enemies)
    {
        Ctx c{f, e.file};
        if (!codes.insert(e.code).second) c.Err("enemy code " + std::to_string(e.code) + " is used by another enemy too");
        if (!e.mirrorOf.empty())
        {
            const EnemyDef* src = nullptr;
            for (const EnemyDef& o : content.enemies)
                if (o.name == e.mirrorOf) src = &o;
            if (!src || !src->mirrorOf.empty()) { c.Err("mirror_of names \"" + e.mirrorOf + "\", which is no enemy with frames"); continue; }
            if (src->anims.size() != e.anims.size()) { c.Err("mirror_of needs as many animations as " + e.mirrorOf); continue; }
            for (size_t a = 0; a < e.anims.size(); ++a) e.anims[a].frames = src->anims[a].frames;
        }
    }
    for (EnemyDef& e : content.enemies)
    {
        Ctx c{f, e.file};
        e.mirrored.clear();
        for (size_t a = 0; a < e.anims.size(); ++a)
        {
            EnemyAnim& an = e.anims[a];
            std::vector<Grid> flipped = an.frames;
            for (Grid& g : flipped)
                for (auto& row : g) std::reverse(row.begin(), row.end());
            e.mirrored.push_back(std::move(flipped));
            if (an.frames.empty()) continue;
            int used;
            bool stops;
            FramesUsed(an.moves, used, stops);
            const int frames = int(an.frames.size());
            const std::string where = "animation " + std::to_string(a);
            if (stops ? used > frames - 1 : used != frames)
                c.Err(where + ": the moves step through " + std::to_string(used) + " frame(s), the animation has " +
                      std::to_string(frames) + (stops ? " (Stop holds the last one)" : ""));
            if (stops && an.moves.back() != MoveKind::Stop) c.Warn(where + ": moves after Stop are never reached");
            for (size_t fi = 0; fi < an.frames.size(); ++fi)
                for (const auto& row : an.frames[fi])
                    for (int v : row)
                        if (IsAttackCode(v) && !content.FindAttack(v))
                            c.Err(where + " frame " + std::to_string(fi) + ": attack " + std::to_string(v) + " is not in attacks.json");
        }
        // The mirrored copy of a mirror_of enemy is its source's frames: flipping twice is the original.
        if (!e.mirrorOf.empty())
            for (size_t a = 0; a < e.anims.size(); ++a)
            {
                std::swap(e.anims[a].frames, e.mirrored[a]);
            }
    }
}

std::string JsonEscape(const std::string& s)
{
    std::string o;
    for (char ch : s)
    {
        switch (ch)
        {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if ((unsigned char)ch < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", ch); o += b; }
            else o += ch;
        }
    }
    return o;
}
}  // namespace

const char* MoveName(MoveKind m) { return kMoveNames[size_t(m)]; }

bool IsEnemyMove(MoveKind m)
{
    return m != MoveKind::SmallBox && m != MoveKind::MediumBox && m != MoveKind::LargeBox && m != MoveKind::Rain &&
           m != MoveKind::Count;
}

bool MoveFromName(const std::string& s, MoveKind& out)
{
    for (size_t i = 0; i < size_t(MoveKind::Count); ++i)
        if (s == kMoveNames[i]) { out = MoveKind(i); return true; }
    return false;
}

const TileDef* Tiles::Find(int code) const
{
    const auto it = byCode.find(code);
    return it == byCode.end() ? nullptr : &list[it->second];
}

const Level* Content::FindLevel(const std::string& name) const
{
    const auto it = levels.find(name);
    return it == levels.end() ? nullptr : &it->second;
}

const EnemyDef* Content::FindEnemy(int code) const
{
    for (const EnemyDef& e : enemies)
        if (e.code == code) return &e;
    return nullptr;
}

const AttackDef* Content::FindAttack(int code) const
{
    for (const AttackDef& a : attacks)
        if (a.code == code) return &a;
    return nullptr;
}

bool IsStoryItem(int code)
{
    return (code >= Tile::KeyFirst && code <= Tile::KeyLast) || code == Tile::SecretKey || code == Tile::TimeStopPickup ||
           code == Tile::HoverPickup || code == Tile::SwitchPickup;
}

void LoadStoryText(const std::string& text, Content& content, std::vector<Finding>& findings)
{
    content.story.clear();
    Ctx c{findings, "story.json"};
    JsonValue v;
    std::string err;
    if (!ParseJson(text, v, err)) { c.Err("not valid JSON: " + err); return; }
    if (v.kind != JsonValue::Object) { c.Err("the file must hold one JSON object"); return; }
    const JsonValue* fmt = v.Find("format");
    if (!fmt || fmt->kind != JsonValue::String || fmt->s != "georush-story/1")
    {
        c.Err("\"format\" must be \"georush-story/1\"");
        return;
    }
    const JsonValue* list = Need(c, v, "entries", JsonValue::Array, "story");
    if (!list) return;
    std::set<std::string> ids;
    for (const JsonValue& e : list->arr)
    {
        if (e.kind != JsonValue::Object) { c.Err("every entry must be an object"); continue; }
        StoryEntry s;
        if (!NeedString(c, e, "id", s.id, "entry")) continue;
        if (s.id.empty()) { c.Err("every entry needs an id"); continue; }
        const std::string at = "entry \"" + s.id + "\"";
        if (!ids.insert(s.id).second) c.Err(at + " is listed twice");
        std::string when;
        NeedString(c, e, "when", when, at);
        if (when == "level") s.when = StoryWhen::Level;
        else if (when == "pickup") s.when = StoryWhen::Pickup;
        else if (when == "death") s.when = StoryWhen::Death;
        else c.Err(at + ": \"when\" must be level, pickup or death");
        if (e.Find("level")) NeedString(c, e, "level", s.level, at);
        if (when == "level" && s.level.empty()) c.Err(at + ": a level entry names its level");
        if (!s.level.empty() && !content.FindLevel(s.level)) c.Warn(at + ": level \"" + s.level + "\" does not exist");
        if (when == "pickup")
        {
            if (NeedInt(c, e, "object", s.object, at) && !IsStoryItem(s.object))
                c.Err(at + ": object " + std::to_string(s.object) + " is no item (keys 5..9, 662, 9997, 9998, 9999)");
        }
        else if (e.Find("object"))
        {
            c.Err(at + ": only a pickup entry names an object");
        }
        const JsonValue* lines = Need(c, e, "lines", JsonValue::Array, at);
        if (lines && lines->arr.empty()) c.Err(at + " says nothing");
        for (size_t i = 0; lines && i < lines->arr.size(); ++i)
        {
            const JsonValue& l = lines->arr[i];
            const std::string li = at + ": line " + std::to_string(i + 1);
            if (l.kind != JsonValue::Object) { c.Err(li + " must be an object"); continue; }
            StoryLine line;
            std::string mood;
            NeedString(c, l, "mood", mood, li);
            if (mood == "normal") line.mood = Mood::Normal;
            else if (mood == "elan") line.mood = Mood::Elan;
            else if (mood == "plot") line.mood = Mood::Plot;
            else if (mood == "ask") line.mood = Mood::Ask;
            else c.Err(at + ": unknown mood \"" + mood + "\" (normal, elan, plot or ask)");
            NeedString(c, l, "text", line.text, li);
            size_t chars = 0;
            for (unsigned char ch : line.text) chars += (ch & 0xC0) != 0x80;
            if (line.text.empty()) c.Err(li + " has no text");
            else if (chars > kStoryLineMax) c.Warn(li + " is longer than " + std::to_string(kStoryLineMax) + " characters");
            s.lines.push_back(line);
        }
        content.story.push_back(std::move(s));
    }
}

bool LoadContent(const std::string& dirName, Content& content, std::vector<Finding>& findings)
{
    content = Content();
    content.dir = dirName;
    const fs::path dir = fs::u8path(dirName);
    const size_t before = findings.size();
    LoadTiles(dir, content, findings);
    LoadAttacks(dir, content, findings);
    LoadEnemies(dir, content, findings);
    CheckEnemies(content, findings);
    LoadLevels(dir, content, findings);
    LoadCampaign(dir, content, findings);
    LoadScreens(dir, content, findings);
    // The story (not in the original): a data folder without one has none.
    if (fs::exists(dir / "story.json"))
    {
        std::string text;
        if (ReadText(dir / "story.json", text)) LoadStoryText(text, content, findings);
        else Ctx{findings, "story.json"}.Err("file cannot be read");
    }

    Ctx c{findings, "campaign.json"};
    const Campaign& k = content.campaign;
    if (!k.loading.empty() && !content.FindLevel(k.loading)) c.Err("loading level \"" + k.loading + "\" does not exist");
    for (const auto& m : {std::make_pair("normal", &k.normal), std::make_pair("challenge", &k.challenge),
                          std::make_pair("secret", &k.secret)})
    {
        if (m.second->empty()) c.Err(std::string("mode ") + m.first + " has no level");
        if (int(m.second->size()) > kMaxNumber)
            c.Err(std::string("mode ") + m.first + " has more than " + std::to_string(kMaxNumber) + " levels");
        for (const std::string& name : *m.second)
            if (!content.FindLevel(name)) c.Err(std::string("mode ") + m.first + ": level \"" + name + "\" does not exist");
    }
    auto musicExists = [&](const std::string& file) { return fs::exists(dir / "music" / fs::u8path(file)); };
    if (!k.menuMusic.empty() && !musicExists(k.menuMusic)) c.Err("music file \"" + k.menuMusic + "\" is missing");
    if (k.levelMusic.empty()) c.Err("music.levels needs at least one file");
    for (const std::string& m : k.levelMusic)
        if (!musicExists(m)) c.Err("music file \"" + m + "\" is missing");
    for (const auto& kv : content.levels)
    {
        if (!kv.second.music.empty() && !musicExists(kv.second.music))
            Ctx{findings, kv.second.file}.Err("music file \"" + kv.second.music + "\" is missing");
        CheckOneLevel(content, kv.second, kv.first == k.loading, findings);
    }
    for (size_t i = before; i < findings.size(); ++i)
        if (findings[i].severity == Finding::Error) return false;
    return true;
}

std::string FindingsJson(const std::vector<Finding>& findings)
{
    int errors = 0, warnings = 0;
    for (const Finding& f : findings) (f.severity == Finding::Error ? errors : warnings)++;
    // The moves a figure can take, as the check knows them: Levelwerk's moveset offers these.
    std::string moves;
    for (size_t i = 0; i < size_t(MoveKind::Count); ++i)
        if (IsEnemyMove(MoveKind(i))) moves += std::string(moves.empty() ? "" : ", ") + "\"" + kMoveNames[i] + "\"";
    std::string o = "{\n  \"errors\": " + std::to_string(errors) + ",\n  \"warnings\": " + std::to_string(warnings) +
                    ",\n  \"enemy_moves\": [" + moves + "],\n  \"findings\": [";
    for (size_t i = 0; i < findings.size(); ++i)
    {
        const Finding& f = findings[i];
        o += i ? ",\n    " : "\n    ";
        o += "{\"severity\": \"" + std::string(f.severity == Finding::Error ? "error" : "warning") + "\", \"file\": \"" +
             JsonEscape(f.file) + "\", \"screen\": " + std::to_string(f.screen) + ", \"x\": " + std::to_string(f.x) +
             ", \"y\": " + std::to_string(f.y) + ", \"text\": \"" + JsonEscape(f.text) + "\"}";
    }
    o += findings.empty() ? "]\n}\n" : "\n  ]\n}\n";
    return o;
}

void CheckLevel(const Content& content, const Level& level, bool isLoading, std::vector<Finding>& findings)
{
    CheckOneLevel(content, level, isLoading, findings);
}
