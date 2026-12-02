// The launcher (DEV, after survey round 21): a block with an arrow, one for each way (26 up, 27 right,
// 28 down, 29 left). A player who steps into it (walking, jumping or falling) flies on that way in one
// go, as if walking very fast: what lies on the way acts, and it stops before a wall, another player or
// the window's edge. The launcher stays and works again.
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

// A floor in row 20, the active player at (2, 19), a launcher right at (4, 19), a wall at (15, 19).
Level LaunchLevel()
{
    Level lv;
    lv.name = lv.file = "LaunchTest";
    Screen s;
    s.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int x = 0; x < kGrid; ++x) s.grid[20][size_t(x)] = Tile::Wall;
    s.grid[19][2] = Tile::PlayerActive;
    s.grid[19][4] = Tile::LauncherRight;
    s.grid[19][15] = Tile::Wall;
    lv.screens.push_back(s);
    return lv;
}

World Loaded(const Level& lv)
{
    World w;
    w.Load(Shipped(), lv);
    return w;
}

void Walk(World& w, int steps)
{
    for (int i = 0; i < steps; ++i) w.Apply(Input::Right);
}
}  // namespace

TEST(launcher_shoots_the_player_to_the_next_wall)
{
    World w = Loaded(LaunchLevel());
    Walk(w, 2);  // into the launcher
    CHECK_EQ(w.players[0].x, 14);
    CHECK_EQ(w.players[0].y, 19);
    CHECK_EQ(w.maps[0][19][14], Tile::PlayerActive);
}

TEST(launcher_stays_and_works_again)
{
    World w = Loaded(LaunchLevel());
    Walk(w, 2);
    CHECK_EQ(w.maps[0][19][4], Tile::LauncherRight);  // the trail does not cover it
    for (int i = 0; i < 9; ++i) w.Apply(Input::Left);
    CHECK_EQ(w.players[0].x, 5);
    w.Apply(Input::Left);  // into it again: back at the wall
    CHECK_EQ(w.players[0].x, 14);
    CHECK_EQ(w.maps[0][19][4], Tile::LauncherRight);
}

TEST(launcher_stops_at_the_window_edge)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][15] = Tile::Empty;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.players[0].x, kGrid - 1);
}

TEST(launcher_up_flies_to_the_ceiling_then_gravity_takes_over)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][4] = Tile::LauncherUp;
    lv.screens[0].grid[10][4] = Tile::Wall;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.players[0].x, 4);
    CHECK_EQ(w.players[0].y, 11);
    w.Apply(Input::Down);  // a gravity tick: it falls
    CHECK_EQ(w.players[0].y, 12);
}

TEST(launcher_works_when_falling_into_it)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][2] = Tile::Empty;
    lv.screens[0].grid[17][4] = Tile::PlayerActive;
    lv.screens[0].grid[19][4] = Tile::LauncherLeft;
    World w = Loaded(lv);
    w.Apply(Input::Down);
    w.Apply(Input::Down);  // falls into it
    CHECK_EQ(w.players[0].x, 0);
    CHECK_EQ(w.players[0].y, 19);
}

TEST(launcher_collects_what_lies_on_the_way)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::TimeStopPickup;
    lv.screens[0].grid[19][10] = Tile::HoverPickup;
    World w = Loaded(lv);
    w.hoverAble = false;
    Walk(w, 2);
    CHECK(w.timeStopAble);
    CHECK(w.hoverAble);
    CHECK_EQ(w.players[0].x, 14);
}

TEST(launcher_red_on_the_way_kills)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][9] = Tile::DeathBlock;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.deaths, 1);
    CHECK(w.deathAnimation);
}

TEST(launcher_the_goal_ends_the_flight)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][10] = Tile::Goal;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.players[0].x, 10);
    CHECK(w.players[0].goal);
}

TEST(launcher_another_launcher_turns_the_flight)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::LauncherUp;
    lv.screens[0].grid[12][8] = Tile::Wall;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.players[0].x, 8);
    CHECK_EQ(w.players[0].y, 13);
    CHECK_EQ(w.maps[0][19][8], Tile::LauncherUp);
}

TEST(launcher_a_portal_sends_it_on_from_the_partner)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::PortalFirst;
    lv.screens[0].grid[5][3] = Tile::PortalFirst;
    lv.screens[0].grid[5][12] = Tile::Wall;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(w.players[0].x, 11);
    CHECK_EQ(w.players[0].y, 5);
}

TEST(launcher_two_facing_each_other_do_not_hang)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::LauncherLeft;  // right at 4, left at 8: back and forth
    World w = Loaded(lv);
    Walk(w, 2);  // returns: the flight has an end
    CHECK(w.players[0].x >= 4 && w.players[0].x <= 8);
    CHECK_EQ(w.players[0].y, 19);
}

TEST(launcher_walkers_turn_at_it)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][2] = Tile::Empty;
    lv.screens[0].grid[5][2] = Tile::PlayerActive;
    lv.screens[0].grid[6][2] = Tile::Wall;
    lv.screens[0].grid[19][6] = Tile::WalkerLeft;
    World w = Loaded(lv);
    for (int i = 0; i < 6; ++i) w.Apply(Input::Down);
    CHECK_EQ(w.maps[0][19][4], Tile::LauncherRight);  // a walker never runs over it
}

// The way a flight took is kept for the look (the rules never read it): every cell in order from the
// launcher, round the corner where another launcher turned it.
TEST(launcher_the_flight_keeps_its_way)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::LauncherUp;
    lv.screens[0].grid[12][8] = Tile::Wall;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(int(w.flights.size()), 1);
    if (w.flights.empty()) return;
    const Flight& f = w.flights.back();
    CHECK_EQ(f.player, 0);
    CHECK_EQ(f.serial, w.flightSerial);
    CHECK_EQ(int(f.cells.size()), 11);  // 4..8 along the floor, then 18..13 up
    if (f.cells.size() != 11) return;
    CHECK(f.cells[0].x == 4 && f.cells[0].y == 19);
    CHECK(f.cells[4].x == 8 && f.cells[4].y == 19);
    CHECK(f.cells[5].x == 8 && f.cells[5].y == 18);
    CHECK(f.cells[10].x == 8 && f.cells[10].y == 13);
}

// Through a portal the way names the portal's cell, then where the partner let it out.
TEST(launcher_the_flight_way_shows_the_portal)
{
    Level lv = LaunchLevel();
    lv.screens[0].grid[19][8] = Tile::PortalFirst;
    lv.screens[0].grid[5][3] = Tile::PortalFirst;
    lv.screens[0].grid[5][12] = Tile::Wall;
    World w = Loaded(lv);
    Walk(w, 2);
    CHECK_EQ(int(w.flights.size()), 1);
    if (w.flights.empty()) return;
    const std::vector<Marker>& c = w.flights.back().cells;
    size_t at = c.size();
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i].x == 8 && c[i].y == 19) at = i;
    CHECK(at + 1 < c.size());
    if (at + 1 >= c.size()) return;
    CHECK(c[at + 1].y == 5);  // the next cell is behind the partner
    CHECK(c.back().x == 11 && c.back().y == 5);
}
