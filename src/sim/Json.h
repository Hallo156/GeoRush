// A small JSON reader for the content files under data/. Numbers are integers only: no content file
// holds a fraction, and one that does is a mistake to report, not to round.
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct JsonValue
{
    enum Kind { Null, Bool, Number, String, Array, Object };
    Kind kind = Null;
    bool b = false;
    int64_t n = 0;
    std::string s;
    std::vector<JsonValue> arr;
    std::vector<std::pair<std::string, JsonValue>> obj;
    int line = 0;  // where the value starts, for messages

    const JsonValue* Find(const char* key) const;
    bool IsInt() const { return kind == Number; }
};

// Parses `text`. On failure returns false and sets `error` to "line L, column C: what".
bool ParseJson(const std::string& text, JsonValue& out, std::string& error);

const char* JsonKindName(JsonValue::Kind k);
