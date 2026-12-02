// Items that unlock an ability (DEV, survey round 21): the hover item (9997) and the switch item (9998).
// Collected, the ability stays for the run like the time stop; a mode none of whose levels holds the item
// has the ability from the start, so every level without one plays as before.
#include "Test.h"
#include "sim/Game.h"
#include "sim/Rules.h"
#include "sim/World.h"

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

// A floor in row 20; the active player at (2, 19), `item` at (4, 19), the goal at (22, 19) and a waiting
// player behind it at (23, 19).
Level ItemLevel(const std::string& name, int item)
{
    Level lv;
    lv.name = lv.file = name;
    Screen s;
    s.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int x = 0; x < kGrid; ++x) s.grid[20][size_t(x)] = Tile::Wall;
    s.grid[19][2] = Tile::PlayerActive;
    if (item) s.grid[19][4] = item;
    s.grid[19][22] = Tile::Goal;
    s.grid[19][23] = Tile::PlayerWaiting;
    lv.screens.push_back(s);
    return lv;
}

void Walk(World& w, int steps)
{
    for (int i = 0; i < steps; ++i) w.Apply(Input::Right);
}

// The shipped content with `levels` added and the normal mode set to `normal`.
Content With(const std::vector<Level>& levels, const std::vector<std::string>& normal)
{
    Content c = Shipped();
    for (const Level& lv : levels) c.levels[lv.name] = lv;
    c.campaign.normal = normal;
    return c;
}
}  // namespace

TEST(items_hover_waits_for_its_item)
{
    const Level lv = ItemLevel("ItemTest", Tile::HoverPickup);
    World w;
    w.Load(Shipped(), lv);
    w.hoverAble = false;
    w.Apply(Input::Hover);
    CHECK(!w.hover);
    Walk(w, 2);  // onto the item
    CHECK(w.hoverAble);
    w.Apply(Input::Hover);
    CHECK(w.hover);
}

TEST(items_switching_waits_for_its_item)
{
    const Level lv = ItemLevel("ItemTest", Tile::SwitchPickup);
    World w;
    w.Load(Shipped(), lv);
    w.switchAble = false;
    for (Input in : {Input::NextForward, Input::NextBack, Input::RollForward, Input::RollBack})
    {
        w.Apply(in);
        CHECK(w.players[0].active);
    }
    w.Apply(Input::Switch, 2);
    CHECK(w.players[0].active);
    CHECK(!w.players[1].active);
    Walk(w, 2);  // onto the item
    CHECK(w.switchAble);
    w.Apply(Input::NextForward);
    CHECK(!w.players[0].active);
    CHECK(w.players[1].active);
}

TEST(items_without_switching_the_goal_still_hands_over)
{
    const Level lv = ItemLevel("ItemTest", 0);
    World w;
    w.Load(Shipped(), lv);
    w.switchAble = false;
    Walk(w, 20);  // into the goal
    CHECK(w.players[0].goal);
    CHECK(w.players[1].active);
}

TEST(items_a_mode_without_the_item_has_the_ability_from_the_start)
{
    Game g;
    g.Init(Shipped(), 1);
    g.Start(GameMode::Normal);
    CHECK(g.GetWorld().hoverAble);
    CHECK(g.GetWorld().switchAble);
    g.Start(GameMode::Secret);
    CHECK(g.GetWorld().hoverAble);
    CHECK(g.GetWorld().switchAble);
}

TEST(items_a_mode_that_holds_the_item_starts_without_it)
{
    const Content c = With({ItemLevel("PlainOne", 0), ItemLevel("HoverHere", Tile::HoverPickup), ItemLevel("PlainTwo", 0)},
                           {"PlainOne", "HoverHere", "PlainTwo"});
    Game g;
    g.Init(c, 1);
    g.Start(GameMode::Normal);
    CHECK(!g.GetWorld().hoverAble);
    CHECK(g.GetWorld().switchAble);  // no switch item anywhere
    CHECK(g.StartAt(GameMode::Normal, "HoverHere"));
    CHECK(!g.GetWorld().hoverAble);
    CHECK(g.StartAt(GameMode::Normal, "PlainTwo"));  // an earlier level hands it out
    CHECK(g.GetWorld().hoverAble);
}

TEST(items_a_test_run_plays_a_level_as_its_campaign_does)
{
    const Content c = With({ItemLevel("SwitchHere", Tile::SwitchPickup), ItemLevel("After", 0), ItemLevel("Loose", Tile::HoverPickup)},
                           {"SwitchHere", "After"});
    Game g;
    g.Init(c, 1);
    CHECK(g.StartAt(GameMode::Test, "SwitchHere"));
    CHECK(!g.GetWorld().switchAble);
    CHECK(g.StartAt(GameMode::Test, "After"));
    CHECK(g.GetWorld().switchAble);
    CHECK(g.StartAt(GameMode::Test, "Loose"));  // in no mode: its own item locks it
    CHECK(!g.GetWorld().hoverAble);
    CHECK(g.GetWorld().switchAble);
}

TEST(items_a_held_ability_shows_in_the_state_hash_only_while_locked)
{
    const Level lv = ItemLevel("ItemTest", 0);
    World a, b;
    a.Load(Shipped(), lv);
    b.Load(Shipped(), lv);
    CHECK_EQ(a.StateHash(false), b.StateHash(false));
    b.hoverAble = false;
    CHECK(a.StateHash(false) != b.StateHash(false));
}
