// The game flow around the rules (transitions, death, win, secret mode, controls) and the fixes made
// in the port, each with the situation that broke the original.
#include "Test.h"
#include "sim/Game.h"
#include "sim/Rules.h"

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

// Advances in frame-sized steps until the game plays (or the time runs out).
bool RunUntilPlaying(Game& g, double maxMs = 10000)
{
    for (double t = 0; t < maxMs; t += 16)
    {
        if (g.Playing()) return true;
        g.Update(16);
    }
    return g.Playing();
}

PlayerUnit* ActivePlayer(World& w)
{
    for (PlayerUnit& p : w.players)
        if (p.active) return &p;
    return nullptr;
}

// Portals, switches and switch doors are drawn anew every tick, so a code put there vanishes.
bool IsMarkerCell(const World& w, int z, int y, int x)
{
    for (const auto* list : {&w.portals, &w.buttons})
        for (const Marker& m : *list)
            if (m.z == z && m.y == y && m.x == x) return true;
    return false;
}

// Puts `code` right below the active player and lets gravity pull it there; on a marker it goes
// beside the player instead and the player steps into it (as GeoRush.exe --autopilot does).
void DropOnto(Game& g, int code)
{
    World& w = g.MutableWorld();
    PlayerUnit* p = ActivePlayer(w);
    CHECK(p != nullptr);
    if (!p) return;
    p->jumpCount = 0;
    w.hover = false;
    if (!IsMarkerCell(w, p->z, p->y + 1, p->x))
    {
        w.Cell(p->z, p->y + 1, p->x) = code;
        g.Update(Game::kGravityMs);
        return;
    }
    const int dx = InMap(p->x - 1, p->y) && !IsMarkerCell(w, p->z, p->y, p->x - 1) ? -1 : 1;
    w.Cell(p->z, p->y, p->x + dx) = code;
    g.Key(dx < 0 ? GameKey::Left : GameKey::Right);
}

int CountEvents(const std::vector<GameEvent>& ev, GameEvent::Kind k)
{
    int n = 0;
    for (const GameEvent& e : ev) n += e.kind == k;
    return n;
}
}  // namespace

TEST(game_start_shows_the_number_then_plays_level_one)
{
    Game g;
    g.Init(Shipped(), 7);
    g.Start(GameMode::Normal);
    CHECK(g.Running());
    CHECK(!g.Playing());
    CHECK_EQ(int(g.View().layout), int(GameView::Main));
    CHECK(RunUntilPlaying(g));
    CHECK_EQ(g.Item(), 1);
    CHECK_EQ(g.GetWorld().level->name, std::string("Start"));
    const auto ev = g.TakeEvents();
    CHECK_EQ(CountEvents(ev, GameEvent::MusicPlay), 1);
}

TEST(game_goal_clears_the_level_and_moves_on)
{
    Game g;
    g.Init(Shipped(), 3);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    g.TakeEvents();
    DropOnto(g, Tile::Goal);
    CHECK(!g.Playing());
    const auto ev = g.TakeEvents();
    CHECK_EQ(CountEvents(ev, GameEvent::Cleared), 1);
    for (const GameEvent& e : ev)
        if (e.kind == GameEvent::Cleared)
        {
            CHECK_EQ(e.cleared.item, 1);
            CHECK_EQ(e.cleared.level, std::string("Start"));  // the save keeps records by name
            CHECK_EQ(e.cleared.nextName, std::string("JumpMechanic"));
            CHECK(!e.cleared.finish);
        }
    CHECK(RunUntilPlaying(g));
    CHECK_EQ(g.Item(), 2);
}

TEST(game_beating_every_level_ends_on_the_win_screen)
{
    for (GameMode mode : {GameMode::Normal, GameMode::Challenge})
    {
        Game g;
        g.Init(Shipped(), 11);
        g.Start(mode);
        const int levels = int(g.ModeLevels().size());
        CHECK(levels > 0);
        bool finished = false;
        for (int i = 0; i < levels; ++i)
        {
            CHECK(RunUntilPlaying(g));
            // Every player of the level in a goal: the original's allGoal switches to the next one each time.
            for (int guard = 0; guard < 8 && g.Playing(); ++guard) DropOnto(g, Tile::Goal);
            CHECK(!g.Playing());
            for (const GameEvent& e : g.TakeEvents())
                if (e.kind == GameEvent::Cleared && e.cleared.finish) finished = true;
        }
        CHECK(finished);
        for (int t = 0; t < 400; ++t) g.Update(16);
        CHECK(!g.Playing());
        CHECK(g.Running());
        const GameView v = g.View();
        CHECK(v.layout != GameView::None);
        CHECK_EQ(g.TotalCleared() >= levels, true);
    }
}

TEST(game_death_plays_the_square_and_restarts_the_level)
{
    Game g;
    g.Init(Shipped(), 5);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    World& w = g.MutableWorld();
    const PlayerUnit start = *ActivePlayer(w);
    const int deaths = w.deaths;
    DropOnto(g, Tile::DeathBlock);
    CHECK(!g.Playing());
    CHECK_EQ(w.deaths, deaths + 1);
    g.Update(25 * Game::kDeathStepMs + 1);
    CHECK(g.Playing());
    const PlayerUnit* p = ActivePlayer(w);
    CHECK(p && p->x == start.x && p->y == start.y);
}

// A death on one screen of a multi-screen level restarts the whole level, which can then be won
// (the second player of OhNoHesHot stands on a switch door, which the autopilot first missed).
TEST(game_death_in_a_multi_screen_level_restarts_it)
{
    Game g;
    g.Init(Shipped(), 9);
    CHECK(g.StartAt(GameMode::Challenge, "OhNoHesHot"));
    CHECK(RunUntilPlaying(g));
    CHECK(g.GetWorld().multi);
    World& w = g.MutableWorld();
    const int deaths = w.deaths;
    DropOnto(g, Tile::DeathBlock);
    CHECK_EQ(w.deaths, deaths + 1);
    CHECK(g.Running());
    g.Update(25 * Game::kDeathStepMs + 1);
    CHECK(g.Running());
    CHECK(g.Playing());
    CHECK_EQ(g.GetWorld().level->name, std::string("OhNoHesHot"));
    g.TakeEvents();
    int drops = 0;
    for (; drops < 8 && g.Playing(); ++drops) DropOnto(g, Tile::Goal);
    CHECK(!g.Playing());
    CHECK_EQ(CountEvents(g.TakeEvents(), GameEvent::Cleared), 1);
}

TEST(game_open_switch_doors_close_again_on_death_and_on_the_next_level)
{
    Game g;
    g.Init(Shipped(), 9);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    World& w = g.MutableWorld();
    w.lock[2] = false;
    w.lockHandled[2] = false;
    DropOnto(g, Tile::DeathBlock);
    g.Update(25 * Game::kDeathStepMs + 1);
    CHECK(w.lock[2]);
    w.lock[4] = false;
    DropOnto(g, Tile::Goal);
    CHECK(RunUntilPlaying(g));
    CHECK(w.lock[4]);
}

TEST(game_a_new_run_forgets_the_time_stop_ability)
{
    Game g;
    g.Init(Shipped(), 2);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    g.MutableWorld().timeStopAble = true;
    g.Stop();
    g.Start(GameMode::Challenge);
    CHECK(!g.GetWorld().timeStopAble);
}

// The level selector and CONTINUE start a mode partway: what earlier levels of that mode hand out
// (the time stop, collected in ANewHope) is there from the start, as if they had been played.
TEST(game_starting_partway_brings_the_abilities_of_earlier_levels)
{
    Game g;
    g.Init(Shipped(), 3);
    CHECK(g.StartAt(GameMode::Challenge, "OhNoHesHot"));  // before the pickup
    CHECK(!g.GetWorld().timeStopAble);
    CHECK(g.StartAt(GameMode::Challenge, "ANewHope"));  // the level that hands it out
    CHECK(!g.GetWorld().timeStopAble);
    CHECK(g.StartAt(GameMode::Challenge, "ButWhatIfNo"));  // every level after it
    CHECK(g.GetWorld().timeStopAble);
    CHECK(g.StartAt(GameMode::Challenge, "AndThatsItFolks"));
    CHECK(g.GetWorld().timeStopAble);
    CHECK(g.StartAt(GameMode::Normal, "Run"));  // the normal mode hands out nothing
    CHECK(!g.GetWorld().timeStopAble);
    // A test run from the editor plays a level as its campaign does.
    CHECK(g.StartAt(GameMode::Test, "ThePriestsAreComing"));
    CHECK(g.GetWorld().timeStopAble);
    CHECK(g.StartAt(GameMode::Test, "ANewHope"));
    CHECK(!g.GetWorld().timeStopAble);
    // From the start, nothing is handed out before its level.
    g.Start(GameMode::Challenge);
    CHECK(!g.GetWorld().timeStopAble);
}

TEST(game_secret_gate_enters_the_secret_mode)
{
    Game g;
    g.Init(Shipped(), 4);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    g.TakeEvents();
    DropOnto(g, Tile::SecretGate);
    CHECK_EQ(int(g.Mode()), int(GameMode::Secret));
    CHECK(g.Special());
    CHECK_EQ(CountEvents(g.TakeEvents(), GameEvent::MusicStop), 1);
    CHECK(RunUntilPlaying(g));
    CHECK_EQ(g.GetWorld().level->name, std::string("Extra1"));
    CHECK_EQ(int(g.View().layout), int(GameView::Multi));
    CHECK_EQ(int(g.View().grids.size()), 9);
    CHECK_EQ(g.View().stackHeights, 3);
}

TEST(game_death_in_the_secret_mode_ends_the_run)
{
    Game g;
    g.Init(Shipped(), 4);
    g.Start(GameMode::Normal);
    CHECK(RunUntilPlaying(g));
    DropOnto(g, Tile::SecretGate);
    CHECK(RunUntilPlaying(g));
    g.TakeEvents();
    DropOnto(g, Tile::DeathBlock);
    CHECK_EQ(CountEvents(g.TakeEvents(), GameEvent::GameOver), 1);
    CHECK_EQ(int(g.View().layout), int(GameView::None));
}

TEST(game_legacy_double_jump_and_wheel_switch_players)
{
    Game g;
    g.Init(Shipped(), 1);
    g.legacy = true;
    g.Start(GameMode::Challenge);
    CHECK(RunUntilPlaying(g));
    // FriendInNeed (challenge 2) has two players; find a level with two and switch there.
    World& w = g.MutableWorld();
    w.players.push_back(w.players[0]);
    w.players.back().active = false;
    w.players.back().number = Tile::PlayerWaiting;
    w.players.back().x += 1;
    g.Key(GameKey::Jump);
    g.Key(GameKey::Jump);
    const double moves = w.moveUnits;
    g.Key(GameKey::WheelRight);
    CHECK_EQ(w.moveUnits, moves);  // switched, did not move
    CHECK(!w.players[0].active);
    CHECK(w.players[1].active);
    g.Update(Game::kLegacyResetMs);
    g.Key(GameKey::WheelRight);
    CHECK(w.moveUnits > moves);
}

TEST(game_number_screen_frames_two_digits)
{
    const Screens& s = Shipped().screens;
    const Grid g = Game::NumberScreen(s, 17);
    for (int r = 0; r < kGrid; ++r)
    {
        CHECK_EQ(g[size_t(r)][0], Tile::Edge);
        CHECK_EQ(g[size_t(r)][23], Tile::Edge);
        CHECK_EQ(g[size_t(r)][1 + 5], s.digitsLarge[1][size_t(r)][5]);
        CHECK_EQ(g[size_t(r)][12 + 5], s.digitsLarge[7][size_t(r)][5]);
    }
    const Grid n = Game::SmallNumber(s, 305);
    CHECK_EQ(int(n.size()), 5);
    CHECK_EQ(int(n[0].size()), 15);
    CHECK_EQ(n[2][5 + 2], s.digitsSmall[0][2][2]);
}

TEST(palette_locked_switch_doors_keep_their_colour_in_time_stop)
{
    const Content& c = Shipped();
    Palette p;
    p.Reset();
    bool locks[5] = {true, false, true, true, true};
    PaletteContext ctx;
    ctx.timeStop = 500;
    ctx.locks = locks;
    const Rgb locked = p.Color(c.tiles, 85, ctx);
    CHECK(locked != Rgb({150, 150, 150}));  // the original showed grey (fallthrough to 2201)
    CHECK_EQ(int(locked.g), 250);
    const Rgb open = p.Color(c.tiles, 86, ctx);
    CHECK(open == Rgb({255, 255, 255}));
    CHECK(p.Color(c.tiles, Tile::Wall, ctx) == Rgb({0, 0, 0}));
    CHECK(p.Color(c.tiles, Tile::PlayerActive, ctx) == Rgb({50, 200, 255}));
}

TEST(palette_finale_fade_steps_once_per_tick)
{
    const Content& c = Shipped();
    Palette p;
    p.Reset();
    JavaRandom fx(1);
    PaletteContext ctx;
    p.Tick(fx);
    const Rgb a = p.Color(c.tiles, Tile::Finale, ctx);
    const Rgb b = p.Color(c.tiles, Tile::Finale, ctx);
    CHECK(a == b);  // the original advanced it on every cell it painted
    p.Tick(fx);
    CHECK(p.Color(c.tiles, Tile::Finale, ctx) != a);
}

TEST(palette_portals_do_not_drift)
{
    const Content& c = Shipped();
    Palette p;
    p.Reset();
    JavaRandom fx(1);
    PaletteContext ctx;
    const Rgb base = p.Color(c.tiles, 30, ctx);
    for (int i = 0; i < 400; ++i) p.Tick(fx);
    CHECK(p.Color(c.tiles, 30, ctx) == base);
    p.Tick(fx);
    CHECK(p.Color(c.tiles, 30, ctx) == Palette::Brighter(base));
    CHECK(Palette::Brighter({150, 0, 150}) == Rgb({214, 0, 214}));
    CHECK(Palette::Darker({214, 0, 214}) == Rgb({149, 0, 149}));
}

TEST(world_a_beam_between_two_portals_ends)
{
    // A shooter between two portals of one number fires into the right one, comes out of the left
    // one and runs into the right one again: the original never returned from that line.
    Content c;
    TileDef t;
    t.code = 0;
    c.tiles.list.push_back(t);
    c.tiles.byCode[0] = 0;
    AttackDef a;
    a.code = 2001;
    a.life = 1;
    ShotDef s;
    s.move = MoveKind::Right;
    a.shots.push_back(s);
    c.attacks.push_back(a);
    EnemyDef e;
    e.name = "Gun";
    e.code = -20;
    e.canFly = true;
    EnemyAnim an;
    an.moves = {MoveKind::Idle};
    an.frames = {Grid{{2001}}};
    e.anims.push_back(an);
    e.mirrored = {an.frames};
    c.enemies.push_back(e);
    Level lv;
    lv.name = "Loop";
    Screen sc;
    sc.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), 0));
    sc.grid[5][2] = 30;
    sc.grid[5][8] = 30;
    sc.grid[5][5] = -20;
    sc.grid[20][20] = 1;
    lv.screens.push_back(sc);
    World w;
    w.Load(c, lv);
    for (int i = 0; i < 4; ++i) w.Apply(Input::Right);
    CHECK(true);  // returning at all is the check
}

// The look draws keys, switches and portals as objects of their own: it asks for their colour without
// the blinking (a key's base, a switch's door colour), which the rules' colours keep for the plain look.
TEST(game_base_colour_does_not_blink)
{
    Game g;
    g.Init(Shipped(), 5);
    g.StartAt(GameMode::Test, "Start");
    CHECK(RunUntilPlaying(g));
    const auto same = [](Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; };
    const Rgb key = g.BaseColor(Tile::KeyFirst);
    CHECK(same(key, Rgb{0x32, 0x32, 0x32}));
    bool blinked = false, steady = true;
    for (int i = 0; i < 40; ++i)
    {
        g.Update(50);
        blinked = blinked || !same(g.Color(Tile::KeyFirst), key);
        steady = steady && same(g.BaseColor(Tile::KeyFirst), key);
    }
    CHECK(blinked);
    CHECK(steady);
    CHECK(same(g.BaseColor(Tile::SwitchFirst), Rgb{0x00, 0xFA, 0x32}));  // switch 80 opens door 85
    CHECK(same(g.BaseColor(Tile::PortalFirst), Rgb{0x96, 0x00, 0x96}));
    CHECK(same(g.BaseColor(Tile::Empty), g.Color(Tile::Empty)));
}

// A player killed while time stands still is not killed: the next move is taken back instead
// (resetOnce in the original). A door closing on a waiting player does that outside any move, so the
// take-back waits for the next one. It must not wait into a new level: there the first step counts.
TEST(game_a_new_level_does_not_take_back_its_first_step)
{
    Game g;
    g.Init(Shipped(), 5);
    g.StartAt(GameMode::Test, "Start");
    CHECK(RunUntilPlaying(g));
    World& w = g.MutableWorld();
    const PlayerUnit a = w.players[0];
    CHECK(a.active);
    // A waiting player in an open switch door two cells right of the switch.
    PlayerUnit b;
    b.x = a.x + 3;
    b.y = a.y;
    b.number = Tile::PlayerWaiting;
    w.players.push_back(b);
    w.Cell(0, b.y, b.x) = Tile::PlayerWaiting;
    w.Cell(0, a.y, a.x + 1) = Tile::SwitchFirst;
    w.buttons.push_back({a.x + 1, a.y, 0, Tile::SwitchFirst});
    w.buttons.push_back({b.x, b.y, 0, Tile::SwitchDoorFirst});
    w.lock[0] = false;
    w.lockHandled[0] = false;
    w.timeStopAble = true;
    g.Key(GameKey::TimeStop);
    CHECK(w.timeStop > 0);
    g.Key(GameKey::Right);  // onto the switch
    g.Key(GameKey::Left);   // off it
    g.Key(GameKey::Left);   // the switch shows again: its door closes on the waiting player, a take-back waits

    g.StartAt(GameMode::Test, "Start");
    CHECK(RunUntilPlaying(g));
    const int start = g.GetWorld().players[0].x;
    g.Key(GameKey::Right);
    CHECK_EQ(g.GetWorld().players[0].x, start + 1);
}

// A figure (an enemy of many cells) may step diagonally, as projectiles go: up-right takes it one to the
// right and one up in one step, down-left back; blocked sideways it turns as with LEFT and RIGHT.
TEST(world_a_figure_steps_diagonally)
{
    Content c;
    TileDef t;
    t.code = 0;
    c.tiles.list.push_back(t);
    c.tiles.byCode[0] = 0;
    EnemyDef e;
    e.name = "Diagonal";
    e.code = -20;
    e.canFly = true;
    EnemyAnim an;
    an.moves = {MoveKind::UpRight, MoveKind::DownLeft};
    an.frames = {Grid{{41}}, Grid{{41}}};
    e.anims.push_back(an);
    e.mirrored = {an.frames};
    c.enemies.push_back(e);
    Level lv;
    lv.name = "Slant";
    Screen sc;
    sc.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), 0));
    sc.grid[10][10] = -20;
    sc.grid[20][2] = 1;
    for (int x = 0; x < kGrid; ++x) sc.grid[21][x] = 40;
    lv.screens.push_back(sc);
    World w;
    w.Load(c, lv);
    CHECK_EQ(int(w.multis.size()), 1);
    if (w.multis.empty()) return;
    const int x0 = w.multis[0].x, y0 = w.multis[0].y;
    w.Apply(Input::Right);
    CHECK_EQ(w.multis[0].x, x0 + 1);
    CHECK_EQ(w.multis[0].y, y0 - 1);
    w.Apply(Input::Right);
    CHECK_EQ(w.multis[0].x, x0);
    CHECK_EQ(w.multis[0].y, y0);
}
