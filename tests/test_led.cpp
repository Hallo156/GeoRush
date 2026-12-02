// LED fields and laser barriers (DEV's idea from the look survey, round 2): a player who passes
// through an LED field lights it; once every LED of a group shines, that group's laser barrier goes.
#include "Test.h"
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

// A floor in row 20; the player at (2, 19); LEDs of group 1 at x 4 and 6, one of group 2 at x 14;
// the laser barrier of group 1 at x 10 (rows 18 and 19), of group 2 at x 16.
Level LedLevel()
{
    Level lv;
    lv.name = lv.file = "LedTest";
    Screen s;
    s.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int x = 0; x < kGrid; ++x) s.grid[20][size_t(x)] = Tile::Wall;
    s.grid[19][2] = Tile::PlayerActive;
    s.grid[19][4] = s.grid[19][6] = Tile::LedFirst;
    s.grid[19][14] = Tile::LedFirst + 1;
    s.grid[18][10] = s.grid[19][10] = Tile::LaserFirst;
    s.grid[19][16] = Tile::LaserFirst + 1;
    s.grid[19][22] = Tile::Goal;
    lv.screens.push_back(s);
    return lv;
}

void Walk(World& w, int steps)
{
    for (int i = 0; i < steps; ++i) w.Apply(Input::Right);
}
}  // namespace

TEST(led_lights_up_when_a_player_passes_and_stays_lit)
{
    const Level lv = LedLevel();
    World w;
    w.Load(Shipped(), lv);
    CHECK_EQ(w.maps[0][19][4], Tile::LedFirst);
    Walk(w, 2);  // onto the first LED
    CHECK_EQ(w.players[0].x, 4);
    Walk(w, 1);  // and off it: the trail does not cover it
    CHECK_EQ(w.maps[0][19][4], Tile::LedLitFirst);
    CHECK_EQ(w.maps[0][19][6], Tile::LedFirst);
}

TEST(led_opens_its_barrier_once_every_led_of_its_group_shines)
{
    const Level lv = LedLevel();
    World w;
    w.Load(Shipped(), lv);
    Walk(w, 2);
    CHECK_EQ(w.maps[0][19][10], Tile::LaserFirst);  // one of two: still closed
    Walk(w, 2);
    CHECK_EQ(w.maps[0][19][10], Tile::Empty);
    CHECK_EQ(w.maps[0][18][10], Tile::Empty);
    CHECK_EQ(w.maps[0][19][16], Tile::LaserFirst + 1);  // the other group is not touched
    Walk(w, 4);  // from x 6 onto where the barrier was
    CHECK_EQ(w.players[0].x, 10);
}

TEST(led_a_closed_barrier_blocks_like_a_door)
{
    Level lv = LedLevel();
    lv.screens[0].grid[19][6] = Tile::Empty;  // the second LED of group 1 is gone: one LED, which is never passed
    lv.screens[0].grid[19][4] = Tile::Empty;
    lv.screens[0].grid[19][12] = Tile::LedFirst;  // behind the barrier
    World w;
    w.Load(Shipped(), lv);
    Walk(w, 12);
    CHECK_EQ(w.players[0].x, 9);
    CHECK_EQ(w.maps[0][19][10], Tile::LaserFirst);
}

TEST(led_a_death_puts_leds_and_barriers_back)
{
    const Level lv = LedLevel();
    World w;
    w.Load(Shipped(), lv);
    Walk(w, 4);
    CHECK_EQ(w.maps[0][19][10], Tile::Empty);
    w.ResetLevel();
    CHECK_EQ(w.maps[0][19][4], Tile::LedFirst);
    CHECK_EQ(w.maps[0][19][10], Tile::LaserFirst);
}

TEST(led_the_check_names_a_group_without_its_other_half)
{
    Level lv = LedLevel();
    lv.screens[0].grid[19][16] = Tile::Empty;  // group 2 now has an LED and no barrier
    lv.screens[0].grid[5][5] = Tile::LaserFirst + 2;  // group 3 a barrier and no LED
    std::vector<Finding> f;
    CheckLevel(Shipped(), lv, false, f);
    bool noBarrier = false, noLed = false, unknown = false;
    for (const Finding& x : f)
    {
        if (x.text.find("LED 22 has no laser barrier 71") != std::string::npos && x.x == 14 && x.y == 19) noBarrier = true;
        if (x.text.find("laser barrier 72 has no LED 23") != std::string::npos && x.x == 5 && x.y == 5) noLed = true;
        if (x.text.find("unknown tile code") != std::string::npos) unknown = true;
    }
    CHECK(noBarrier);
    CHECK(noLed);
    CHECK(!unknown);  // tiles.json knows the new codes
}
