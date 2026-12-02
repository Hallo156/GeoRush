// The save: what it keeps, how it reads back, which levels the selector opens.
#include "Test.h"
#include "sim/Save.h"

namespace
{
Campaign TestCampaign()
{
    Campaign c;
    c.normal = {"A", "B", "C"};
    c.challenge = {"X", "Y"};
    c.secret = {"S1"};
    return c;
}

LevelCleared Clear(GameMode mode, const char* level, int item, int deaths, double moves, bool finish = false)
{
    LevelCleared c;
    c.mode = mode;
    c.level = level;
    c.item = item;
    c.deathsDuring = deaths;
    c.movesDuring = moves;
    c.finish = finish;
    c.secret = mode == GameMode::Secret;
    return c;
}
}  // namespace

TEST(save_round_trip_keeps_everything)
{
    SaveState s;
    s.volume = 73;
    s.legacy = true;
    s.levels["Start"] = {3, 1, 12};
    s.levels["Key"] = {1, 0, 40};
    s.normalBeaten = 2;
    s.challengeBeaten = 1;
    s.secretFound = true;
    s.secretBeaten = 1;
    s.totalCleared = 25;
    s.totalDeaths = 9;
    s.totalMoves = 123456789012LL;
    const std::string text = EncodeSave(s);
    CHECK(text.find("\"format\": \"georush-save/1\"") != std::string::npos);
    SaveState r;
    std::string error;
    CHECK(DecodeSave(text, r, error));
    CHECK_EQ(error, std::string());
    CHECK_EQ(r.volume, 73);
    CHECK(r.legacy);
    CHECK_EQ(int(r.levels.size()), 2);
    CHECK_EQ(r.levels["Start"].cleared, 3);
    CHECK_EQ(r.levels["Start"].bestDeaths, 1);
    CHECK_EQ(r.levels["Start"].bestMoves, 12);
    CHECK_EQ(r.levels["Key"].bestDeaths, 0);
    CHECK_EQ(r.normalBeaten, 2);
    CHECK_EQ(r.challengeBeaten, 1);
    CHECK(r.secretFound);
    CHECK_EQ(r.secretBeaten, 1);
    CHECK_EQ(r.totalCleared, 25);
    CHECK_EQ(r.totalDeaths, 9);
    CHECK(r.totalMoves == 123456789012LL);
    CHECK_EQ(EncodeSave(r), text);  // stable: a load and a save change nothing
}

TEST(save_refuses_what_is_not_a_save_and_reads_old_ones)
{
    SaveState r;
    std::string error;
    CHECK(!DecodeSave("", r, error));
    CHECK(!error.empty());
    CHECK(!DecodeSave("{\"format\": \"georush-level/1\"}", r, error));
    CHECK(!DecodeSave("{\"format\": \"georush-save/1\", \"settings\": {\"volume\": \"laut\"}}", r, error));
    // Missing parts keep their defaults; keys a later version adds are skipped.
    SaveState d;
    CHECK(DecodeSave("{\"format\": \"georush-save/1\", \"settings\": {\"volume\": 20}, \"future\": [1, 2]}", d, error));
    CHECK_EQ(d.volume, 20);
    CHECK(!d.legacy);
    CHECK(d.levels.empty());
    // Out of range is clamped, not trusted.
    CHECK(DecodeSave("{\"format\": \"georush-save/1\", \"settings\": {\"volume\": 400}}", d, error));
    CHECK_EQ(d.volume, 100);
}

TEST(save_records_clears_bests_totals_and_modes)
{
    SaveState s;
    RecordCleared(s, Clear(GameMode::Normal, "A", 1, 3, 20));
    RecordCleared(s, Clear(GameMode::Normal, "A", 1, 1, 30));
    CHECK_EQ(s.levels["A"].cleared, 2);
    CHECK_EQ(s.levels["A"].bestDeaths, 1);
    CHECK_EQ(s.levels["A"].bestMoves, 20);  // each best on its own
    CHECK_EQ(s.totalCleared, 2);
    CHECK_EQ(s.totalDeaths, 4);
    CHECK(s.totalMoves == 50);
    RecordCleared(s, Clear(GameMode::Normal, "C", 3, 0, 5, true));
    CHECK_EQ(s.normalBeaten, 1);
    RecordCleared(s, Clear(GameMode::Challenge, "Y", 2, 0, 5, true));
    CHECK_EQ(s.challengeBeaten, 1);
    RecordCleared(s, Clear(GameMode::Secret, "S1", 1, 0, 5, true));
    CHECK(s.secretFound);
    CHECK_EQ(s.secretBeaten, 1);
    CHECK_EQ(s.normalBeaten, 1);
    // A test run from the editor counts for nothing.
    const SaveState before = s;
    RecordCleared(s, Clear(GameMode::Test, "B", 1, 0, 5, true));
    CHECK_EQ(s.totalCleared, before.totalCleared);
    CHECK(s.levels.find("B") == s.levels.end());
}

TEST(save_selector_opens_levels_one_after_another)
{
    const Campaign c = TestCampaign();
    SaveState s;
    CHECK(LevelOpen(s, c, GameMode::Normal, 0));
    CHECK(!LevelOpen(s, c, GameMode::Normal, 1));
    CHECK(LevelOpen(s, c, GameMode::Challenge, 0));
    CHECK(!LevelOpen(s, c, GameMode::Challenge, 1));
    CHECK(!LevelOpen(s, c, GameMode::Secret, 0));  // never in the selector
    CHECK(!LevelOpen(s, c, GameMode::Normal, 3));  // past the end
    CHECK_EQ(ContinueIndex(s, c, GameMode::Normal), 0);
    RecordCleared(s, Clear(GameMode::Normal, "A", 1, 0, 1));
    CHECK(LevelOpen(s, c, GameMode::Normal, 1));
    CHECK(!LevelOpen(s, c, GameMode::Normal, 2));
    CHECK_EQ(ContinueIndex(s, c, GameMode::Normal), 1);
    CHECK_EQ(ClearedCount(s, c, GameMode::Normal), 1);
    RecordCleared(s, Clear(GameMode::Normal, "B", 2, 0, 1));
    RecordCleared(s, Clear(GameMode::Normal, "C", 3, 0, 1, true));
    CHECK_EQ(ClearedCount(s, c, GameMode::Normal), 3);
    CHECK_EQ(ContinueIndex(s, c, GameMode::Normal), 0);  // all done: from the start again
    // The records follow the names: a reordered campaign opens what was cleared.
    Campaign moved = c;
    moved.normal = {"C", "A", "B"};
    CHECK(LevelOpen(s, moved, GameMode::Normal, 2));
}
