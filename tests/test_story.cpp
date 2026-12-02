// The story (DEV, survey rounds 16 to 20): a speech bubble at the bottom of the window with the player's
// cube beside it. An entry of data/story.json speaks when its level starts, when its item is picked up
// or at a death; the game stands still meanwhile, a key finishes the typing and then goes on. Each entry
// comes once per save; a test run shows it once per run and records nothing.
#include "Test.h"
#include "sim/Game.h"
#include "sim/Rules.h"
#include "sim/Save.h"

#include <algorithm>

namespace
{
const Content& Shipped()
{
    static Content c;
    static bool loaded = false;
    if (!loaded)
    {
        std::vector<Finding> f;
        LoadContent(RepoPath("data"), c, f);
        loaded = true;
    }
    return c;
}

// A floor in row 20, the player at (2, 19), key 5 at (4, 19) with its door at (20, 5), a death block at
// (0, 19), the goal at (22, 19).
Level StoryLevel()
{
    Level lv;
    lv.name = lv.file = "StoryTest";
    Screen s;
    s.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int x = 0; x < kGrid; ++x) s.grid[20][size_t(x)] = Tile::Wall;
    s.grid[19][2] = Tile::PlayerActive;
    s.grid[19][4] = Tile::KeyFirst;
    s.grid[5][20] = Tile::DoorFirst;
    s.grid[19][0] = Tile::DeathBlock;
    s.grid[19][22] = Tile::Goal;
    lv.screens.push_back(s);
    return lv;
}

std::vector<Finding> Check(const char* json, Content& c)
{
    std::vector<Finding> f;
    LoadStoryText(json, c, f);
    return f;
}

Content WithStory(const char* json)
{
    Content c = Shipped();
    c.levels["StoryTest"] = StoryLevel();
    c.campaign.normal = {"StoryTest"};
    const std::vector<Finding> f = Check(json, c);
    for (const Finding& x : f) std::printf("    %s: %s\n", x.severity == Finding::Error ? "error" : "warning", x.text.c_str());
    CHECK(f.empty());
    return c;
}

bool RunUntil(Game& g, const char* phase, double maxMs = 10000)
{
    for (double t = 0; t < maxMs; t += 16)
    {
        if (std::string(g.PhaseName()) == phase) return true;
        g.Update(16);
    }
    return std::string(g.PhaseName()) == phase;
}

bool Has(const std::vector<Finding>& f, Finding::Severity sev, const char* text)
{
    return std::any_of(f.begin(), f.end(), [&](const Finding& x) {
        return x.severity == sev && x.file == "story.json" && x.text.find(text) != std::string::npos;
    });
}

int StoryEvents(Game& g, const std::string& id)
{
    int n = 0;
    for (const GameEvent& e : g.TakeEvents())
        if (e.kind == GameEvent::Story && e.story == id) ++n;
    return n;
}

const char* kHello = R"({"format": "georush-story/1", "entries": [
    {"id": "hello", "when": "level", "level": "StoryTest",
     "lines": [{"mood": "elan", "text": "Hi!"}, {"mood": "ask", "text": "Where am I?"}]}]})";
}  // namespace

TEST(story_checks_its_entries)
{
    Content c = Shipped();
    const std::vector<Finding> f = Check(R"({"format": "georush-story/1", "entries": [
        {"id": "a", "when": "level", "level": "Start", "lines": [{"mood": "normal", "text": "fine"}]},
        {"id": "a", "when": "death", "lines": [{"mood": "normal", "text": "twice"}]},
        {"id": "b", "when": "sometime", "lines": [{"mood": "normal", "text": "x"}]},
        {"id": "c", "when": "death", "lines": [{"mood": "happy", "text": "x"}]},
        {"id": "d", "when": "death", "lines": [{"mood": "plot", "text": ""}]},
        {"id": "e", "when": "level", "lines": [{"mood": "plot", "text": "x"}]},
        {"id": "f", "when": "level", "level": "Nowhere", "lines": [{"mood": "plot", "text": "x"}]},
        {"id": "g", "when": "pickup", "object": 40, "lines": [{"mood": "plot", "text": "x"}]},
        {"id": "h", "when": "death", "lines": []},
        {"id": "i", "when": "death", "lines": [{"mood": "elan", "text": "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789X"}]}
    ]})", c);
    CHECK(Has(f, Finding::Error, "entry \"a\" is listed twice"));
    CHECK(Has(f, Finding::Error, "entry \"b\": \"when\" must be level, pickup or death"));
    CHECK(Has(f, Finding::Error, "entry \"c\": unknown mood \"happy\""));
    CHECK(Has(f, Finding::Error, "entry \"d\": line 1 has no text"));
    CHECK(Has(f, Finding::Error, "entry \"e\": a level entry names its level"));
    CHECK(Has(f, Finding::Warning, "entry \"f\": level \"Nowhere\" does not exist"));
    CHECK(Has(f, Finding::Error, "entry \"g\": object 40 is no item"));
    CHECK(Has(f, Finding::Error, "entry \"h\" says nothing"));
    CHECK(Has(f, Finding::Warning, "entry \"i\": line 1 is longer than 160 characters"));
    CHECK_EQ(int(c.story.size()), 10);
}

TEST(story_the_shipped_story_has_an_entry_for_every_item)
{
    for (int item : {Tile::KeyFirst, Tile::SecretKey, Tile::TimeStopPickup, Tile::HoverPickup, Tile::SwitchPickup})
        CHECK(std::any_of(Shipped().story.begin(), Shipped().story.end(),
                          [&](const StoryEntry& e) { return e.when == StoryWhen::Pickup && e.object == item; }));
    CHECK(std::any_of(Shipped().story.begin(), Shipped().story.end(), [](const StoryEntry& e) { return e.when == StoryWhen::Death; }));
}

TEST(story_a_level_entry_speaks_when_its_level_starts_and_the_game_waits)
{
    const Content c = WithStory(kHello);
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    g.Start(GameMode::Normal);
    CHECK(RunUntil(g, "story"));
    StoryNow s = g.CurrentStory();
    CHECK(s.on);
    CHECK_EQ(s.id, std::string("hello"));
    CHECK(s.mood == Mood::Elan);
    CHECK_EQ(s.text, std::string("Hi!"));
    g.Update(5000);  // nothing moves meanwhile, and the line has typed itself
    CHECK_EQ(std::string(g.PhaseName()), std::string("story"));
    CHECK_EQ(g.CurrentStory().typed, 3);
    CHECK(g.CurrentStory().done);
    g.Key(GameKey::Right);  // goes on, the player stays
    CHECK_EQ(g.CurrentStory().text, std::string("Where am I?"));
    CHECK(g.CurrentStory().mood == Mood::Ask);
    CHECK_EQ(g.GetWorld().players[0].x, 2);
    g.Update(5000);
    g.Key(GameKey::Jump);
    CHECK(g.Playing());
    CHECK(!g.CurrentStory().on);
    CHECK_EQ(StoryEvents(g, "hello"), 1);
}

TEST(story_a_key_first_finishes_the_typing)
{
    const Content c = WithStory(kHello);
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    g.Start(GameMode::Normal);
    CHECK(RunUntil(g, "story"));
    g.Key(GameKey::Right);  // too early: a key held from play does not skip the line
    CHECK_EQ(g.CurrentStory().text, std::string("Hi!"));
    g.Update(Game::kStoryGuardMs);
    g.Update(1);
    g.Key(GameKey::Right);
    g.Update(Game::kStoryGuardMs + 1);
    g.Key(GameKey::Right);  // the second line, still typing: the key finishes it
    CHECK_EQ(g.CurrentStory().text, std::string("Where am I?"));
    CHECK(g.CurrentStory().done);
    CHECK_EQ(g.CurrentStory().typed, 11);
}

TEST(story_comes_once_per_save)
{
    const Content c = WithStory(kHello);
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    g.SetStorySeen({"hello"});
    g.Start(GameMode::Normal);
    CHECK(RunUntil(g, "playing"));
    g.Update(1000);
    CHECK(g.Playing());
    CHECK(!g.CurrentStory().on);
    CHECK_EQ(StoryEvents(g, "hello"), 0);
}

TEST(story_a_test_run_shows_it_every_run_and_records_nothing)
{
    const Content c = WithStory(kHello);
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    g.SetStorySeen({"hello"});
    for (int run = 0; run < 2; ++run)
    {
        CHECK(g.StartAt(GameMode::Test, "StoryTest"));
        CHECK(RunUntil(g, "story"));
        CHECK_EQ(g.CurrentStory().id, std::string("hello"));
        CHECK_EQ(StoryEvents(g, "hello"), 0);
    }
}

TEST(story_a_pickup_speaks_when_its_item_is_picked)
{
    const Content c = WithStory(R"({"format": "georush-story/1", "entries": [
        {"id": "key", "when": "pickup", "object": 5, "lines": [{"mood": "plot", "text": "A key. Mine now."}]}]})");
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    CHECK(g.StartAt(GameMode::Normal, "StoryTest"));
    CHECK(RunUntil(g, "playing"));
    g.Key(GameKey::Right);
    CHECK(g.Playing());
    g.Key(GameKey::Right);  // onto the key
    CHECK_EQ(std::string(g.PhaseName()), std::string("story"));
    CHECK_EQ(g.CurrentStory().id, std::string("key"));
    CHECK(g.CurrentStory().mood == Mood::Plot);
}

TEST(story_the_first_death_speaks_once_the_level_is_back)
{
    const Content c = WithStory(R"({"format": "georush-story/1", "entries": [
        {"id": "ouch", "when": "death", "lines": [{"mood": "ask", "text": "Ouch?"}]}]})");
    Game g;
    g.Init(c, 1);
    g.storyOn = true;
    CHECK(g.StartAt(GameMode::Normal, "StoryTest"));
    CHECK(RunUntil(g, "playing"));
    g.Key(GameKey::Left);
    g.Key(GameKey::Left);  // into the death block
    CHECK(RunUntil(g, "dying"));
    CHECK(RunUntil(g, "story"));
    CHECK_EQ(g.CurrentStory().id, std::string("ouch"));
    CHECK_EQ(g.GetWorld().players[0].x, 2);  // the level is back as it began
}

TEST(story_stays_off_unless_turned_on)
{
    const Content c = WithStory(kHello);
    Game g;
    g.Init(c, 1);
    g.Start(GameMode::Normal);
    CHECK(RunUntil(g, "playing"));
    g.Update(1000);
    CHECK(g.Playing());
}

TEST(story_the_save_keeps_what_was_seen)
{
    SaveState s;
    s.story = {"hello", "key", "a \"quoted\" one"};
    SaveState back;
    std::string error;
    CHECK(DecodeSave(EncodeSave(s), back, error));
    CHECK(back.story == s.story);
    SaveState old;
    CHECK(DecodeSave("{\"format\": \"georush-save/1\"}", old, error));  // a save from before the story
    CHECK(old.story.empty());
}
