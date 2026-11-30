#include "Json.h"

#include <cstring>

namespace
{
struct Parser
{
    const std::string& t;
    size_t p = 0;
    int line = 1;
    size_t lineStart = 0;
    std::string err;

    explicit Parser(const std::string& text) : t(text) {}

    bool Fail(const char* what)
    {
        if (err.empty())
            err = "line " + std::to_string(line) + ", column " + std::to_string(p - lineStart + 1) + ": " + what;
        return false;
    }

    void Skip()
    {
        while (p < t.size())
        {
            const char c = t[p];
            if (c == '\n') { ++line; lineStart = p + 1; }
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
            ++p;
        }
    }

    bool Literal(const char* word)
    {
        const size_t n = std::strlen(word);
        if (t.compare(p, n, word) != 0) return Fail("unknown word");
        p += n;
        return true;
    }

    bool ParseString(std::string& out)
    {
        ++p;  // opening quote
        while (p < t.size())
        {
            const char c = t[p++];
            if (c == '"') return true;
            if (c == '\n' || c == '\r') return Fail("line break inside a string");
            if (c != '\\') { out += c; continue; }
            if (p >= t.size()) break;
            const char e = t[p++];
            switch (e)
            {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'u':
            {
                if (p + 4 > t.size()) return Fail("short \\u escape");
                unsigned cp = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const char h = t[p++];
                    cp <<= 4;
                    if (h >= '0' && h <= '9') cp |= unsigned(h - '0');
                    else if (h >= 'a' && h <= 'f') cp |= unsigned(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') cp |= unsigned(h - 'A' + 10);
                    else return Fail("bad \\u escape");
                }
                // UTF-8 encode; content files are written with ensure_ascii off, so this is rare.
                if (cp < 0x80) out += char(cp);
                else if (cp < 0x800) { out += char(0xC0 | (cp >> 6)); out += char(0x80 | (cp & 0x3F)); }
                else { out += char(0xE0 | (cp >> 12)); out += char(0x80 | ((cp >> 6) & 0x3F)); out += char(0x80 | (cp & 0x3F)); }
                break;
            }
            default: return Fail("unknown escape");
            }
        }
        return Fail("string never ends");
    }

    bool ParseNumber(JsonValue& v)
    {
        const size_t start = p;
        if (t[p] == '-') ++p;
        if (p >= t.size() || t[p] < '0' || t[p] > '9') return Fail("expected a digit");
        int64_t n = 0;
        while (p < t.size() && t[p] >= '0' && t[p] <= '9')
        {
            n = n * 10 + (t[p] - '0');
            if (n > (int64_t(1) << 40)) return Fail("number too large");
            ++p;
        }
        if (p < t.size() && (t[p] == '.' || t[p] == 'e' || t[p] == 'E')) return Fail("only whole numbers are allowed");
        v.kind = JsonValue::Number;
        v.n = t[start] == '-' ? -n : n;
        return true;
    }

    bool ParseValue(JsonValue& v, int depth)
    {
        if (depth > 64) return Fail("nested too deep");
        Skip();
        if (p >= t.size()) return Fail("unexpected end of file");
        v.line = line;
        const char c = t[p];
        if (c == '{')
        {
            v.kind = JsonValue::Object;
            ++p;
            Skip();
            if (p < t.size() && t[p] == '}') { ++p; return true; }
            for (;;)
            {
                Skip();
                if (p >= t.size() || t[p] != '"') return Fail("expected a key in quotes");
                std::string key;
                if (!ParseString(key)) return false;
                for (const auto& kv : v.obj)
                    if (kv.first == key) return Fail("key appears twice");
                Skip();
                if (p >= t.size() || t[p] != ':') return Fail("expected ':'");
                ++p;
                v.obj.emplace_back(key, JsonValue());
                if (!ParseValue(v.obj.back().second, depth + 1)) return false;
                Skip();
                if (p < t.size() && t[p] == ',') { ++p; continue; }
                if (p < t.size() && t[p] == '}') { ++p; return true; }
                return Fail("expected ',' or '}'");
            }
        }
        if (c == '[')
        {
            v.kind = JsonValue::Array;
            ++p;
            Skip();
            if (p < t.size() && t[p] == ']') { ++p; return true; }
            for (;;)
            {
                v.arr.emplace_back();
                if (!ParseValue(v.arr.back(), depth + 1)) return false;
                Skip();
                if (p < t.size() && t[p] == ',') { ++p; continue; }
                if (p < t.size() && t[p] == ']') { ++p; return true; }
                return Fail("expected ',' or ']'");
            }
        }
        if (c == '"') { v.kind = JsonValue::String; return ParseString(v.s); }
        if (c == 't') { v.kind = JsonValue::Bool; v.b = true; return Literal("true"); }
        if (c == 'f') { v.kind = JsonValue::Bool; v.b = false; return Literal("false"); }
        if (c == 'n') { v.kind = JsonValue::Null; return Literal("null"); }
        if (c == '-' || (c >= '0' && c <= '9')) return ParseNumber(v);
        return Fail("unexpected character");
    }
};
}  // namespace

const JsonValue* JsonValue::Find(const char* key) const
{
    for (const auto& kv : obj)
        if (kv.first == key) return &kv.second;
    return nullptr;
}

bool ParseJson(const std::string& text, JsonValue& out, std::string& error)
{
    Parser ps(text);
    size_t bom = (text.size() >= 3 && (unsigned char)text[0] == 0xEF) ? 3 : 0;
    ps.p = bom;
    out = JsonValue();
    if (!ps.ParseValue(out, 0)) { error = ps.err; return false; }
    ps.Skip();
    if (ps.p != text.size()) { ps.Fail("text after the end of the document"); error = ps.err; return false; }
    return true;
}

const char* JsonKindName(JsonValue::Kind k)
{
    switch (k)
    {
    case JsonValue::Null: return "null";
    case JsonValue::Bool: return "true/false";
    case JsonValue::Number: return "a number";
    case JsonValue::String: return "text";
    case JsonValue::Array: return "a list";
    case JsonValue::Object: return "an object";
    }
    return "?";
}
