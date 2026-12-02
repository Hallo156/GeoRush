#include "Save.h"

#include "Json.h"

#include <algorithm>
#include <cstdio>

namespace
{
const char* const kFormat = "georush-save/1";

std::string Quote(const std::string& s)
{
    std::string o = "\"";
    for (char c : s)
    {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            char b[8];
            std::snprintf(b, sizeof b, "\\u%04x", c);
            o += b;
        }
        else o += c;
    }
    return o + "\"";
}

// Reads an integer member if it is there; false only when it is there and not an integer.
bool Int(const JsonValue& obj, const char* key, int64_t& out, std::string& error)
{
    const JsonValue* v = obj.Find(key);
    if (!v) return true;
    if (v->kind == JsonValue::Bool) { out = v->b ? 1 : 0; return true; }
    if (v->kind != JsonValue::Number) { error = std::string("\"") + key + "\" must be a number"; return false; }
    out = v->n;
    return true;
}

bool Int(const JsonValue& obj, const char* key, int& out, std::string& error, int lo, int hi)
{
    int64_t v = out;
    if (!Int(obj, key, v, error)) return false;
    out = int(std::clamp<int64_t>(v, lo, hi));
    return true;
}

const std::vector<std::string>& Order(const Campaign& c, GameMode mode)
{
    static const std::vector<std::string> none;
    if (mode == GameMode::Normal) return c.normal;
    if (mode == GameMode::Challenge) return c.challenge;
    return none;  // the secret mode is never in the selector
}

bool Cleared(const SaveState& s, const std::string& level)
{
    const auto it = s.levels.find(level);
    return it != s.levels.end() && it->second.cleared > 0;
}

constexpr int kBig = 1 << 30;
constexpr int64_t kMaxMoves = int64_t(1) << 40;  // the JSON reader's own limit for a number
}  // namespace

std::string EncodeSave(const SaveState& s)
{
    std::string o = "{\n  \"format\": \"" + std::string(kFormat) + "\",\n";
    o += "  \"levels\": {";
    bool first = true;
    for (const auto& [name, r] : s.levels)
    {
        o += first ? "\n" : ",\n";
        first = false;
        o += "    " + Quote(name) + ": {\"best_deaths\": " + std::to_string(r.bestDeaths) +
             ", \"best_moves\": " + std::to_string(r.bestMoves) + ", \"cleared\": " + std::to_string(r.cleared) + "}";
    }
    o += first ? "},\n" : "\n  },\n";
    o += "  \"modes\": {\"challenge_beaten\": " + std::to_string(s.challengeBeaten) +
         ", \"normal_beaten\": " + std::to_string(s.normalBeaten) +
         ", \"secret_beaten\": " + std::to_string(s.secretBeaten) +
         ", \"secret_found\": " + std::string(s.secretFound ? "true" : "false") + "},\n";
    o += "  \"settings\": {\"legacy\": " + std::string(s.legacy ? "true" : "false") +
         ", \"volume\": " + std::to_string(s.volume) + "},\n";
    o += "  \"story\": [";
    first = true;
    for (const std::string& id : s.story)
    {
        o += first ? "" : ", ";
        first = false;
        o += Quote(id);
    }
    o += "],\n";
    o += "  \"totals\": {\"cleared\": " + std::to_string(s.totalCleared) + ", \"deaths\": " + std::to_string(s.totalDeaths) +
         ", \"moves\": " + std::to_string(std::min(s.totalMoves, kMaxMoves)) + "}\n}\n";
    return o;
}

bool DecodeSave(const std::string& text, SaveState& out, std::string& error)
{
    JsonValue v;
    if (!ParseJson(text, v, error)) return false;
    if (v.kind != JsonValue::Object) { error = "the save must be one JSON object"; return false; }
    const JsonValue* fmt = v.Find("format");
    if (!fmt || fmt->kind != JsonValue::String || fmt->s != kFormat)
    {
        error = std::string("\"format\" must be \"") + kFormat + "\"";
        return false;
    }
    SaveState s;
    if (const JsonValue* st = v.Find("settings"))
    {
        int legacy = 0;
        if (st->kind != JsonValue::Object) { error = "\"settings\" must be an object"; return false; }
        if (!Int(*st, "volume", s.volume, error, 0, 100) || !Int(*st, "legacy", legacy, error, 0, 1)) return false;
        s.legacy = legacy != 0;
    }
    if (const JsonValue* lv = v.Find("levels"))
    {
        if (lv->kind != JsonValue::Object) { error = "\"levels\" must be an object"; return false; }
        for (const auto& [name, rec] : lv->obj)
        {
            if (rec.kind != JsonValue::Object) { error = "level \"" + name + "\" must be an object"; return false; }
            LevelRecord r;
            if (!Int(rec, "cleared", r.cleared, error, 0, kBig) || !Int(rec, "best_deaths", r.bestDeaths, error, -1, kBig) ||
                !Int(rec, "best_moves", r.bestMoves, error, -1, kBig))
                return false;
            s.levels[name] = r;
        }
    }
    if (const JsonValue* m = v.Find("modes"))
    {
        int found = 0;
        if (m->kind != JsonValue::Object) { error = "\"modes\" must be an object"; return false; }
        if (!Int(*m, "normal_beaten", s.normalBeaten, error, 0, kBig) || !Int(*m, "challenge_beaten", s.challengeBeaten, error, 0, kBig) ||
            !Int(*m, "secret_beaten", s.secretBeaten, error, 0, kBig) || !Int(*m, "secret_found", found, error, 0, 1))
            return false;
        s.secretFound = found != 0;
    }
    if (const JsonValue* st = v.Find("story"))
    {
        if (st->kind != JsonValue::Array) { error = "\"story\" must be a list"; return false; }
        for (const JsonValue& id : st->arr)
        {
            if (id.kind != JsonValue::String) { error = "\"story\" must list texts"; return false; }
            s.story.insert(id.s);
        }
    }
    if (const JsonValue* t = v.Find("totals"))
    {
        if (t->kind != JsonValue::Object) { error = "\"totals\" must be an object"; return false; }
        int64_t moves = 0;
        if (!Int(*t, "cleared", s.totalCleared, error, 0, kBig) || !Int(*t, "deaths", s.totalDeaths, error, 0, kBig) ||
            !Int(*t, "moves", moves, error))
            return false;
        s.totalMoves = std::max<int64_t>(0, moves);
    }
    out = s;
    error.clear();
    return true;
}

void RecordCleared(SaveState& s, const LevelCleared& c)
{
    if (c.mode == GameMode::Test || c.level.empty()) return;
    LevelRecord& r = s.levels[c.level];
    const int moves = int(std::clamp(c.movesDuring, 0.0, double(kBig)));
    ++r.cleared;
    r.bestDeaths = r.bestDeaths < 0 ? c.deathsDuring : std::min(r.bestDeaths, c.deathsDuring);
    r.bestMoves = r.bestMoves < 0 ? moves : std::min(r.bestMoves, moves);
    ++s.totalCleared;
    s.totalDeaths += c.deathsDuring;
    s.totalMoves += moves;
    if (c.mode == GameMode::Secret || c.secret) s.secretFound = true;
    if (c.finish)
    {
        if (c.mode == GameMode::Secret || c.secret) ++s.secretBeaten;
        else if (c.mode == GameMode::Challenge) ++s.challengeBeaten;
        else ++s.normalBeaten;
    }
}

bool LevelOpen(const SaveState& s, const Campaign& c, GameMode mode, int index)
{
    const auto& order = Order(c, mode);
    if (index < 0 || index >= int(order.size())) return false;
    return index == 0 || Cleared(s, order[size_t(index - 1)]);
}

int ContinueIndex(const SaveState& s, const Campaign& c, GameMode mode)
{
    const auto& order = Order(c, mode);
    for (int i = 0; i < int(order.size()); ++i)
        if (LevelOpen(s, c, mode, i) && !Cleared(s, order[size_t(i)])) return i;
    return 0;
}

int ClearedCount(const SaveState& s, const Campaign& c, GameMode mode)
{
    int n = 0;
    for (const std::string& name : Order(c, mode)) n += Cleared(s, name);
    return n;
}
