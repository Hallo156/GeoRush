// The player's save: settings, what each level has seen, which modes are beaten, the totals.
// Pure: encode and decode text, record a cleared level, answer which levels are open. Where the
// file lives and how it is written is the platform's (main.cpp: Saved Games\PorismDIMs Studios\GeoRush).
#pragma once
#include "Content.h"
#include "Game.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>

struct LevelRecord
{
    int cleared = 0;      // how often
    int bestDeaths = -1;  // fewest deaths in one clear, -1 = never cleared
    int bestMoves = -1;   // fewest movement ticks in one clear
};

struct SaveState
{
    // Settings.
    int volume = 50;      // 0..100, the menu's slider
    bool legacy = false;  // the legacy controls
    // Progress, by level NAME: a campaign reordered in the editor keeps everyone's records.
    std::map<std::string, LevelRecord> levels;
    int normalBeaten = 0, challengeBeaten = 0;  // how often each mode was finished
    bool secretFound = false;
    int secretBeaten = 0;
    // Totals over every cleared level.
    int totalCleared = 0, totalDeaths = 0;
    int64_t totalMoves = 0;
    // The story entries heard (by id): each speaks once per save.
    std::set<std::string> story;
};

// The file's text (JSON, "format": "georush-save/1").
std::string EncodeSave(const SaveState& s);
// Reads a save; false (and `error`) for anything that is not one. Unknown keys are ignored, missing
// ones keep their defaults, so an older save reads in a newer game.
bool DecodeSave(const std::string& text, SaveState& out, std::string& error);

// A level was cleared: records, bests, totals, modes. The editor's test runs (GameMode::Test) count for nothing.
void RecordCleared(SaveState& s, const LevelCleared& c);

// The level selector: the first level of a mode is always open, every other one once the level
// before it in that mode's order has been cleared. The secret mode is never in the selector.
bool LevelOpen(const SaveState& s, const Campaign& c, GameMode mode, int index);
// Where "continue" starts: the first open level not cleared yet, else the first level (0-based).
int ContinueIndex(const SaveState& s, const Campaign& c, GameMode mode);
// How many levels of the mode have been cleared at least once.
int ClearedCount(const SaveState& s, const Campaign& c, GameMode mode);
