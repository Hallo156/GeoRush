// The look (src/view): what the windows show between two game states. The rules are untouched;
// these tests only ask whether the picture follows them smoothly and comes to rest on the grid.
#include "Test.h"
#include "sim/Rules.h"
#include "view/Look.h"

#include <algorithm>
#include <cmath>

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

bool RunUntil(Game& g, const char* phase, double maxMs = 10000)
{
    for (double t = 0; t < maxMs; t += 16)
    {
        if (std::string(g.PhaseName()) == phase) return true;
        g.Update(16);
    }
    return std::string(g.PhaseName()) == phase;
}

const PlayerUnit* Active(const World& w)
{
    for (const PlayerUnit& p : w.players)
        if (p.active) return &p;
    return nullptr;
}

bool Same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// A game in "Start", playing, observed once at time 0.
struct Scene
{
    Game g;
    Animator look;
    explicit Scene(const char* level = "Start")
    {
        g.Init(Shipped(), 5);
        g.StartAt(GameMode::Test, level);
        RunUntil(g, "playing");
    }
};
}  // namespace

TEST(look_a_still_game_shows_its_grid_with_the_players_lifted_off)
{
    Scene s;
    s.look.Observe(s.g, 0);
    const FrameLook f = s.look.Frame(s.g, 0, 0);
    CHECK_EQ(int(f.cells.size()), kGrid * kGrid);
    const World& w = s.g.GetWorld();
    const Grid& grid = w.maps[0];
    bool all = true;
    for (int y = 0; y < kGrid; ++y)
        for (int x = 0; x < kGrid; ++x)
        {
            bool player = false;
            for (const PlayerUnit& p : w.players) player = player || (p.x == x && p.y == y);
            const int code = player ? int(Tile::Empty) : grid[size_t(y)][size_t(x)];
            all = all && f.At(y, x).code == code && f.At(y, x).t >= 1;
        }
    CHECK(all);
    CHECK_EQ(int(f.sprites.size()), int(w.players.size()));  // the players stand on the board as figures
    CHECK(f.fx.empty());
}

TEST(look_a_move_carries_the_player_from_its_old_cell_to_the_new)
{
    Scene s;
    s.look.Observe(s.g, 0);
    const PlayerUnit before = *Active(s.g.GetWorld());
    const Rgb empty = s.g.Color(s.g.GetWorld().maps[0][size_t(before.y)][size_t(before.x + 1)]);
    s.g.Key(GameKey::Right);
    const PlayerUnit after = *Active(s.g.GetWorld());
    CHECK_EQ(after.x, before.x + 1);
    s.look.Observe(s.g, 100);
    const FrameLook start = s.look.Frame(s.g, 0, 100);
    CHECK_EQ(int(start.sprites.size()), int(s.g.GetWorld().players.size()));
    // The player is drawn where it was; its new cell shows what was there before it came.
    bool atOld = false;
    for (const Shape& sh : start.sprites) atOld = atOld || (std::fabs(sh.x - before.x) < 0.01f && std::fabs(sh.y - before.y) < 0.01f);
    CHECK(atOld);
    CHECK(Same(start.At(after.y, after.x).to, empty));
    // Halfway it is between the two cells, and once the move is over it stands on the new one.
    const FrameLook mid = s.look.Frame(s.g, 0, 100 + Animator::kMoveMs / 2);
    bool between = false;
    for (const Shape& sh : mid.sprites) between = between || (sh.x > before.x + 0.05f && sh.x < after.x - 0.05f);
    CHECK(between);
    const FrameLook end = s.look.Frame(s.g, 0, 100 + Animator::kMoveMs + 1);
    bool atNew = false;
    for (const Shape& sh : end.sprites) atNew = atNew || (std::fabs(sh.x - after.x) < 0.001f && std::fabs(sh.y - after.y) < 0.001f);
    CHECK(atNew);
    CHECK(!s.look.Busy(100 + Animator::kMoveMs + Animator::kWobbleMs + 1));  // once it has stopped wobbling
}

TEST(look_cells_fade_into_their_new_colour)
{
    Scene s;
    s.look.Observe(s.g, 0);
    World& w = s.g.MutableWorld();
    const int y = 0, x = 0;
    const Rgb was = s.g.Color(w.maps[0][y][x]);
    w.maps[0][y][x] = w.maps[0][y][x] == Tile::Wall ? Tile::Empty : Tile::Wall;
    const Rgb now = s.g.Color(w.maps[0][y][x]);
    s.look.Observe(s.g, 50);
    const CellShow a = s.look.Frame(s.g, 0, 50).At(y, x);
    CHECK(Same(a.from, was));
    CHECK(Same(a.to, now));
    CHECK(a.t < 0.01f);
    const CellShow b = s.look.Frame(s.g, 0, 50 + Animator::kFadeMs / 2).At(y, x);
    CHECK(b.t > 0.2f && b.t < 0.8f);
    CHECK(s.look.Frame(s.g, 0, 50 + Animator::kFadeMs + 1).At(y, x).t >= 1);
}

TEST(look_a_death_bursts_into_squares_that_fall_and_vanish)
{
    Scene s;
    s.look.Observe(s.g, 0);
    World& w = s.g.MutableWorld();
    const PlayerUnit* p = Active(w);
    CHECK(p != nullptr);
    w.hover = false;
    w.Cell(p->z, p->y + 1, p->x) = Tile::DeathBlock;
    s.g.Update(Game::kGravityMs + 1);
    CHECK(RunUntil(s.g, "dying", 1000));
    s.look.Observe(s.g, 400);
    const FrameLook f = s.look.Frame(s.g, 0, 400);
    CHECK(f.fx.size() >= 8);
    const FrameLook later = s.look.Frame(s.g, 0, 600);
    CHECK(later.fx.size() == f.fx.size());
    CHECK(later.fx[0].y != f.fx[0].y);  // they move
    CHECK(s.look.Frame(s.g, 0, 5000).fx.empty());
}

// The last player into the goal ends the level in the same step: the ring still shows over the wipe.
TEST(look_a_goal_rings_even_when_it_ends_the_level)
{
    Scene s;
    s.look.Observe(s.g, 0);
    World& w = s.g.MutableWorld();
    const PlayerUnit* p = Active(w);
    CHECK(p != nullptr);
    w.Cell(p->z, p->y, p->x + 1) = Tile::Goal;
    s.g.Key(GameKey::Right);
    CHECK(std::string(s.g.PhaseName()) != "playing");
    s.look.Observe(s.g, 16);
    CHECK(!s.look.Frame(s.g, 0, 20).fx.empty());
    CHECK(s.look.Frame(s.g, 0, 3000).fx.empty());
}

// Round 2: the cells grow in the transitions and fade in play.
TEST(look_cells_pop_in_transitions_and_fade_in_play)
{
    Game g;
    g.Init(Shipped(), 5);
    g.Start(GameMode::Normal);
    Animator look;
    look.Observe(g, 0);
    g.Update(200);
    look.Observe(g, 200);
    const FrameLook wipe = look.Frame(g, 0, 200);
    int popping = 0, other = 0;
    for (const CellShow& c : wipe.cells)
        if (c.t < 1) (c.how == CellShow::Pop ? popping : other)++;
    CHECK(popping > 0);
    CHECK_EQ(other, 0);
    CHECK(RunUntil(g, "playing"));
    look.Observe(g, 5000);
    World& w = g.MutableWorld();
    w.maps[0][0][0] = w.maps[0][0][0] == Tile::Wall ? Tile::Empty : Tile::Wall;
    look.Observe(g, 5016);
    CHECK_EQ(int(look.Frame(g, 0, 5016).At(0, 0).how), int(CellShow::Fade));
}

TEST(look_the_visor_looks_where_the_player_goes)
{
    Scene s;
    s.look.Observe(s.g, 0);
    CHECK_EQ(int(s.look.Frame(s.g, 0, 0).faces.size()), int(s.g.GetWorld().players.size()));
    s.g.Key(GameKey::Right);
    s.look.Observe(s.g, 100);
    CHECK(s.look.Frame(s.g, 0, 300).faces[0].lookX > 0.5f);
    s.g.Key(GameKey::Left);
    s.look.Observe(s.g, 400);
    CHECK(s.look.Frame(s.g, 0, 600).faces[0].lookX < -0.5f);
}

TEST(look_wobble_keeps_the_player_bouncing_after_a_landing)
{
    Scene s;
    s.look.Observe(s.g, 0);
    const int y0 = Active(s.g.GetWorld())->y;
    s.g.Key(GameKey::Jump);  // the rise happens on the next gravity ticks, then the fall
    double t = 0;
    bool rose = false;
    while (t < 4000 && !(rose && Active(s.g.GetWorld())->y == y0))
    {
        t += 16;
        s.g.Update(16);
        s.look.Observe(s.g, t);
        rose = rose || Active(s.g.GetWorld())->y < y0;
    }
    CHECK(rose);
    CHECK_EQ(Active(s.g.GetWorld())->y, y0);
    const double landed = t + Animator::kMoveMs + 1;
    s.look.Observe(s.g, landed);
    const double late = landed + Animator::kLandMs + 100;  // a plain squash would be over by then
    CHECK(std::fabs(s.look.Frame(s.g, 0, late).sprites[0].h - 1) > 0.01f);
    CHECK(std::fabs(s.look.Frame(s.g, 0, landed + Animator::kWobbleMs + 1).sprites[0].h - 1) < 0.001f);
}

TEST(look_the_player_leans_into_a_sideways_move)
{
    Scene s;
    s.look.Observe(s.g, 0);
    s.g.Key(GameKey::Right);
    s.look.Observe(s.g, 100);
    CHECK(s.look.Frame(s.g, 0, 100 + Animator::kMoveMs / 2).sprites[0].skew > 0.05f);
    CHECK(std::fabs(s.look.Frame(s.g, 0, 100 + Animator::kMoveMs + 300).sprites[0].skew) < 0.001f);
}

// The numbers DEV picked in the survey rounds; a change here is a change of the game's look.
TEST(look_the_chosen_look_is_what_dev_picked)
{
    CHECK(Look::kDepthScale > 1.5f);                                       // round 3: deep blocks
    CHECK(Look::kCorners > 0.15f && Look::kEdges > 0 && Look::kEdges < Look::kCorners);  // round 11
    CHECK(std::fabs(Look::kFigureDepth - 0.5f) < 0.01f);                    // rounds 12 and 15: half a block deep
    CHECK(std::fabs(Look::kSquash - 2) < 0.01f);                            // round 2
}

// Round 4: only the player in control wears the visor; the others wait as stone.
TEST(look_only_the_active_player_wears_the_visor)
{
    Scene s("ThereIsAnother");
    s.look.Observe(s.g, 0);
    CHECK_EQ(int(s.g.GetWorld().players.size()), 2);
    const FrameLook f = s.look.Frame(s.g, 0, 0);
    CHECK_EQ(int(f.faces.size()), 1);
    const PlayerUnit* a = Active(s.g.GetWorld());
    CHECK(a != nullptr);
    CHECK(std::fabs(f.faces[0].x - a->x) < 0.2f && std::fabs(f.faces[0].y - a->y) < 0.2f);
}

TEST(look_a_waiting_player_turns_to_stone_and_wakes_when_chosen)
{
    Scene s("ThereIsAnother");
    s.look.Observe(s.g, 0);
    const World& w = s.g.GetWorld();
    const Rgb active = s.g.Color(Tile::PlayerActive);
    const PlayerUnit first = *Active(w);
    PlayerUnit other;
    for (const PlayerUnit& p : w.players)
        if (!p.active) other = p;
    const auto at = [](const FrameLook& f, const PlayerUnit& p) {
        for (const Shape& sh : f.sprites)
            if (std::fabs(sh.x + sh.w / 2 - (p.x + 0.5f)) < 0.3f && std::fabs(sh.y + sh.h / 2 - (p.y + 0.5f)) < 0.3f) return sh;
        return Shape{-99, -99};
    };
    FrameLook f = s.look.Frame(s.g, 0, 0);
    CHECK(Same(at(f, first).color, active));
    const Rgb stone = at(f, other).color;
    CHECK(at(f, other).x > -50);
    CHECK(!Same(stone, active) && !Same(stone, s.g.Color(Tile::PlayerWaiting)));

    s.g.Key(GameKey::NextForward);
    s.look.Observe(s.g, 100);
    CHECK(Active(w)->x == other.x && Active(w)->y == other.y);
    f = s.look.Frame(s.g, 0, 100 + Animator::kPetrifyMs / 2);
    CHECK(!f.skins.empty());   // halfway: part stone, part colour
    CHECK(f.faces.empty());    // the old one's visor went out, the new one's is not on yet
    CHECK(s.look.Busy(100 + Animator::kPetrifyMs / 2));
    f = s.look.Frame(s.g, 0, 100 + Animator::kPetrifyMs + 1);
    CHECK(Same(at(f, first).color, stone));
    CHECK(Same(at(f, other).color, active));
    CHECK_EQ(int(f.faces.size()), 1);
}

TEST(look_a_switch_under_a_player_is_held)
{
    Scene s;
    World& w = s.g.MutableWorld();
    const PlayerUnit* p = Active(w);
    CHECK(p != nullptr);
    const int x = p->x + 1, y = p->y;
    w.Cell(p->z, y, x) = Tile::SwitchFirst;
    s.look.Observe(s.g, 0);
    CHECK(!s.look.Frame(s.g, 0, 0).At(y, x).held);
    s.g.Key(GameKey::Right);
    s.look.Observe(s.g, 100);
    const CellShow c = s.look.Frame(s.g, 0, 400).At(y, x);
    CHECK_EQ(c.code, int(Tile::SwitchFirst));
    CHECK(c.held);
}

// A key drawn as an object keeps its own colour: the blinking of the plain look is gone.
TEST(look_keys_drawn_as_objects_do_not_blink)
{
    Scene s;
    World& w = s.g.MutableWorld();
    w.Cell(0, 5, 5) = Tile::KeyFirst;
    double t = 0;
    s.look.Observe(s.g, t);
    bool steady = true;
    for (int i = 0; i < 30; ++i)
    {
        t += 50;
        s.g.Update(50);
        s.look.Observe(s.g, t);
        const CellShow c = s.look.Frame(s.g, 0, t).At(5, 5);
        steady = steady && c.t >= 1 && Same(c.to, s.g.BaseColor(Tile::KeyFirst));
    }
    CHECK(steady);
}

// A cell that changes remembers what it showed before (the platform draws gates and lasers as objects:
// one that goes must not leave its colour fading out as a block).
TEST(look_a_changing_cell_knows_what_it_was)
{
    Scene s;
    s.look.Observe(s.g, 0);
    World& w = s.g.MutableWorld();
    w.maps[0][0][0] = Tile::LaserFirst;
    s.look.Observe(s.g, 50);
    w.maps[0][0][0] = Tile::Empty;
    s.look.Observe(s.g, 400);
    const CellShow c = s.look.Frame(s.g, 0, 410).At(0, 0);
    CHECK(c.t < 1);
    CHECK_EQ(c.fromCode, Tile::LaserFirst);
    CHECK_EQ(c.code, int(Tile::Empty));
}

// A key picked up is gone: the cell under the player shows the floor, not the key.
TEST(look_a_key_picked_up_is_not_under_the_player)
{
    Scene s;
    World& w = s.g.MutableWorld();
    const PlayerUnit* p = Active(w);
    CHECK(p != nullptr);
    const int x = p->x + 1, y = p->y;
    w.Cell(p->z, y, x) = Tile::KeyFirst;
    s.look.Observe(s.g, 0);
    s.g.Key(GameKey::Right);
    s.look.Observe(s.g, 100);
    CHECK_EQ(s.look.Frame(s.g, 0, 400).At(y, x).code, int(Tile::Empty));
}

// Round 5: a player of stone still shows it is one (here: veins glowing in the player's colour).
TEST(look_a_stone_player_stands_out)
{
    Scene s("ThereIsAnother");
    s.look.Observe(s.g, 0);
    const Rgb own = s.g.Color(Tile::PlayerActive);
    const auto glows = [&](const FrameLook& f) {
        for (const Shape& sk : f.skins)
            if (Same(sk.color, own) || (sk.color.b > 200 && sk.color.r < 150)) return true;
        return false;
    };
    CHECK(glows(s.look.Frame(s.g, 0, 0)));
}

// Turning to stone grows up from the ground, not down from the top like a loading bar.
TEST(look_stone_creeps_up_from_the_ground)
{
    Scene s("ThereIsAnother");
    s.look.Observe(s.g, 0);
    const World& w = s.g.GetWorld();
    const PlayerUnit first = *Active(w);
    s.g.Key(GameKey::NextForward);
    s.look.Observe(s.g, 100);
    const FrameLook f = s.look.Frame(s.g, 0, 100 + Animator::kPetrifyMs / 2);
    const Rgb own = s.g.Color(Tile::PlayerActive);
    float bottom = -1;
    int parts = 0;
    for (const Shape& sk : f.skins)
        if (Same(sk.color, own) && std::fabs(sk.x + 0.5f - (first.x + 0.5f)) < 1 && std::fabs(sk.y - first.y) < 1.2f)
        {
            ++parts;
            bottom = std::max(bottom, sk.y + sk.h);
        }
    CHECK(parts > 0);
    CHECK(bottom < first.y + 0.9f);  // the lower part is stone already
}

// Into a portal: pulled into the wall behind it (up and to the right).
TEST(look_a_player_is_sucked_into_the_portal)
{
    Scene s;
    World& w = s.g.MutableWorld();
    PlayerUnit* p = nullptr;
    for (PlayerUnit& u : w.players)
        if (u.active) p = &u;
    CHECK(p != nullptr);
    const int px = p->x + 1, py = p->y;
    w.Cell(0, py, px) = Tile::PortalFirst;
    s.look.Observe(s.g, 0);
    p->x = px + 6;  // as the portal does: out of the other one
    s.look.Observe(s.g, 16);
    // Whichever way it goes in (stretched, spinning, as pixels): late in it, what is left of it lies in
    // the wall behind the portal.
    const FrameLook b = s.look.Frame(s.g, 0, 16 + Animator::kWarpMs * 0.9);
    CHECK(!b.sprites.empty());
    float cx = 0, cy = 0;
    for (const Shape& sh : b.sprites)
    {
        cx += sh.x + sh.w / 2;
        cy += sh.y + sh.h / 2;
    }
    CHECK(cx / float(b.sprites.size()) > px + 0.55f);
    CHECK(cy / float(b.sprites.size()) < py + 0.45f);
}

// A switch door that opens fades away (here: over kDoorMs) instead of being gone at once.
TEST(look_a_switch_door_fades_away_when_opened)
{
    Scene s;
    World& w = s.g.MutableWorld();
    w.maps[0][5][5] = Tile::SwitchDoorFirst;
    w.lock[0] = true;
    s.look.Observe(s.g, 0);
    w.lock[0] = false;  // its switch is held: the door shows the floor
    s.look.Observe(s.g, 100);
    const CellShow c = s.look.Frame(s.g, 0, 100 + Animator::kDoorMs / 2).At(5, 5);
    CHECK_EQ(int(c.how), int(CellShow::Dissolve));
    CHECK(c.t > 0.3f && c.t < 0.7f);
    CHECK(s.look.Busy(100 + Animator::kDoorMs / 2));
    CHECK(s.look.Frame(s.g, 0, 100 + Animator::kDoorMs + 1).At(5, 5).t >= 1);
}

// Round 5: each portal jump takes one of the three ways in, at random (the look's own dice: the rules
// and their reference runs know nothing of it).
TEST(look_portal_jumps_pick_their_way_at_random)
{
    Scene s;
    World& w = s.g.MutableWorld();
    PlayerUnit* p = nullptr;
    for (PlayerUnit& u : w.players)
        if (u.active) p = &u;
    CHECK(p != nullptr);
    const int x0 = p->x;
    double t = 0;
    s.look.Observe(s.g, t);
    bool stretched = false, spun = false, split = false;
    for (int jump = 0; jump < 30; ++jump)
    {
        p->x = jump % 2 == 0 ? x0 + 8 : x0;  // there and back, as portals do
        t += 16;
        s.look.Observe(s.g, t);
        const FrameLook f = s.look.Frame(s.g, 0, t + Animator::kWarpMs * 0.3);
        if (f.sprites.size() > 1) split = true;
        else if (f.sprites.size() == 1 && std::fabs(f.sprites[0].angle) > 0.01f) spun = true;
        else if (f.sprites.size() == 1 && f.sprites[0].w > f.sprites[0].h * 1.15f) stretched = true;
        t += Animator::kWarpMs * 3;
        s.look.Observe(s.g, t);
    }
    CHECK(stretched);
    CHECK(spun);
    CHECK(split);
}

// Round 8: the back wall gets a decoration of its own, made from the level. A grid with walls around
// and the ground at the bottom, open space inside.
namespace
{
Grid Box()
{
    Grid g(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int i = 0; i < kGrid; ++i)
    {
        g[0][size_t(i)] = g[size_t(kGrid - 1)][size_t(i)] = Tile::Wall;
        g[size_t(i)][0] = g[size_t(i)][size_t(kGrid - 1)] = Tile::Wall;
    }
    return g;
}

const Rgb kKeyRed{220, 40, 40}, kDoorGreen{40, 200, 60}, kPlayerCyan{20, 190, 255};

Rgb Paint(int code)
{
    if (code == Tile::KeyFirst) return kKeyRed;
    if (code == Tile::DoorFirst) return kDoorGreen;
    if (code == Tile::PlayerActive) return kPlayerCyan;
    if (code == Tile::Wall) return Rgb{30, 30, 30};
    return Rgb{255, 255, 255};
}

const BackTile& At(const std::vector<BackTile>& b, int y, int x) { return b[size_t(y * kGrid + x)]; }

bool SameTile(const BackTile& a, const BackTile& b)
{
    return a.pattern == b.pattern && a.tone == b.tone && a.panel == b.panel && a.pipe == b.pipe && a.base == b.base &&
           a.lamp == b.lamp && Same(a.accent, b.accent);
}

// The accents a backdrop uses: on its panels, pipes and lights.
std::vector<Rgb> Accents(const std::vector<BackTile>& b)
{
    std::vector<Rgb> out;
    for (const BackTile& t : b)
        if (t.panel || t.pipe || t.lamp)
        {
            bool known = false;
            for (const Rgb& c : out) known = known || Same(c, t.accent);
            if (!known) out.push_back(t.accent);
        }
    return out;
}
}  // namespace

TEST(look_the_backdrop_is_the_same_for_the_same_level)
{
    const auto a = MakeBackdrop(Box(), 7, Paint), b = MakeBackdrop(Box(), 7, Paint), c = MakeBackdrop(Box(), 8, Paint);
    CHECK_EQ(int(a.size()), kGrid * kGrid);
    bool same = true, other = false;
    for (size_t k = 0; k < a.size(); ++k)
    {
        same = same && SameTile(a[k], b[k]);
        other = other || !SameTile(a[k], c[k]);
    }
    CHECK(same);
    CHECK(other);  // another level (another seed) looks different
}

TEST(look_the_backdrop_has_a_skirting_board_along_the_ground)
{
    Grid g = Box();
    g[15][10] = Tile::Wall;  // a block standing in the room
    const auto b = MakeBackdrop(g, 3, Paint);
    bool floorRow = true;
    for (int x = 1; x < kGrid - 1; ++x) floorRow = floorRow && At(b, kGrid - 2, x).base;
    CHECK(floorRow);
    CHECK(At(b, 14, 10).base);   // on the block
    CHECK(!At(b, 13, 10).base);  // above that, nothing stands on anything
    CHECK(!At(b, 15, 10).base);  // the block itself is no back wall
}

TEST(look_the_backdrop_pipes_run_from_wall_to_wall)
{
    int across = 0, down = 0;
    for (uint64_t seed = 1; seed <= 12; ++seed)
    {
        const auto b = MakeBackdrop(Box(), seed, Paint);
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                const BackTile& t = At(b, y, x);
                if (t.pipe & BackTile::kAcross)
                {
                    // Where a pipe starts it meets a wall on its left, where it ends one on its right.
                    const bool left = x > 0 && (At(b, y, x - 1).pipe & BackTile::kAcross);
                    const bool right = x < kGrid - 1 && (At(b, y, x + 1).pipe & BackTile::kAcross);
                    CHECK_EQ(bool(t.pipe & BackTile::kWallLeft), !left);
                    CHECK_EQ(bool(t.pipe & BackTile::kWallRight), !right);
                    if (!left) CHECK_EQ(Box()[size_t(y)][size_t(x - 1)], Tile::Wall);
                    if (!right) CHECK_EQ(Box()[size_t(y)][size_t(x + 1)], Tile::Wall);
                    ++across;
                }
                if (t.pipe & BackTile::kDown)
                {
                    const bool up = y > 0 && (At(b, y - 1, x).pipe & BackTile::kDown);
                    const bool below = y < kGrid - 1 && (At(b, y + 1, x).pipe & BackTile::kDown);
                    CHECK_EQ(bool(t.pipe & BackTile::kWallUp), !up);
                    CHECK_EQ(bool(t.pipe & BackTile::kWallDown), !below);
                    ++down;
                }
            }
    }
    CHECK(across > 0);
    CHECK(down > 0);
}

TEST(look_the_backdrop_panels_float_in_open_space)
{
    int panels = 0;
    for (uint64_t seed = 1; seed <= 12; ++seed)
    {
        Grid g = Box();
        g[8][8] = Tile::Goal;  // an object: no panel over it or right next to it
        const auto b = MakeBackdrop(g, seed, Paint);
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                const BackTile& t = At(b, y, x);
                if (!(t.panel & BackTile::kIn)) continue;
                CHECK_EQ(g[size_t(y)][size_t(x)], Tile::Empty);
                CHECK(!t.base);
                CHECK(!t.pipe);
                // Its edges are where the panel ends; around it the wall is open (no wall, no object).
                const auto in = [&](int yy, int xx) { return (At(b, yy, xx).panel & BackTile::kIn) != 0; };
                CHECK_EQ(bool(t.panel & BackTile::kLeft), !in(y, x - 1));
                CHECK_EQ(bool(t.panel & BackTile::kRight), !in(y, x + 1));
                CHECK_EQ(bool(t.panel & BackTile::kTop), !in(y - 1, x));
                CHECK_EQ(bool(t.panel & BackTile::kBottom), !in(y + 1, x));
                for (int yy = y - 1; yy <= y + 1; ++yy)
                    for (int xx = x - 1; xx <= x + 1; ++xx) CHECK_EQ(g[size_t(yy)][size_t(xx)], Tile::Empty);
                if ((t.panel & BackTile::kTop) && (t.panel & BackTile::kLeft)) ++panels;
            }
    }
    CHECK(panels >= 12);  // at least one in each
}

TEST(look_the_backdrop_takes_its_accents_from_the_level)
{
    Grid g = Box();
    g[5][3] = Tile::KeyFirst;
    g[22][20] = g[21][20] = Tile::DoorFirst;
    g[22][2] = Tile::PlayerActive;
    const auto accents = Accents(MakeBackdrop(g, 5, Paint));
    CHECK(accents.size() >= 2);  // more than one accent
    for (const Rgb& c : accents) CHECK(Same(c, kKeyRed) || Same(c, kDoorGreen) || Same(c, kPlayerCyan));
    // Nothing coloured in the level: the player's colour.
    for (const Rgb& c : Accents(MakeBackdrop(Box(), 5, Paint))) CHECK(Same(c, kPlayerCyan));
}

TEST(look_the_backdrop_comes_with_the_level)
{
    Scene s;
    s.look.Observe(s.g, 0);
    const FrameLook first = s.look.Frame(s.g, 0, 0);
    CHECK_EQ(int(first.back.size()), kGrid * kGrid);
    CHECK(first.backAlpha < 0.5f);  // it fades in as the level comes
    CHECK(s.look.Frame(s.g, 0, 1000).backAlpha >= 1.0f);
    // The same level, the same decoration.
    Scene again;
    again.look.Observe(again.g, 0);
    const FrameLook second = again.look.Frame(again.g, 0, 0);
    bool same = second.back.size() == first.back.size();
    for (size_t k = 0; same && k < first.back.size(); ++k) same = SameTile(first.back[k], second.back[k]);
    CHECK(same);
}

TEST(look_the_view_follows_the_player_in_control)
{
    Scene s;
    s.look.Observe(s.g, 0);
    const float before = s.look.Frame(s.g, 0, 0).viewX;
    const PlayerUnit p = *Active(s.g.GetWorld());
    CHECK(std::fabs(before - (p.x + 0.5f) / kGrid) < 0.01f);
    s.g.Key(GameKey::Right);
    CHECK_EQ(Active(s.g.GetWorld())->x, p.x + 1);
    s.look.Observe(s.g, 100);
    CHECK(s.look.Frame(s.g, 0, 100 + Animator::kMoveMs + 1).viewX > before + 0.03f);
}

// Round 12: an enemy on the move draws a tail of its own size behind it, narrowing and fading towards its
// end (no square afterimages); standing still it has none.
TEST(look_an_enemy_on_the_move_draws_a_fading_tail)
{
    Scene s("FirstSight");
    double t = 0;
    s.look.Observe(s.g, t);
    std::vector<std::pair<int, int>> before;
    for (const Walker& e : s.g.GetWorld().walkers) before.push_back({e.x, e.y});
    bool moved = false;
    for (int k = 0; k < 400 && !moved; ++k)
    {
        s.g.Update(16);
        t += 16;
        s.look.Observe(s.g, t);
        const auto& now = s.g.GetWorld().walkers;
        for (size_t i = 0; i < now.size() && i < before.size(); ++i) moved = moved || now[i].x != before[i].first || now[i].y != before[i].second;
    }
    CHECK(moved);
    const FrameLook f = s.look.Frame(s.g, 0, t + Animator::kMoveMs * 0.7);
    CHECK(f.trails.size() >= 4);
    // Several enemies may be on the move, their tails one after the other: along a tail size and
    // alpha fall together, a new tail starts both again.
    bool together = true, small = true;
    int longest = 0, run = 1;
    for (size_t k = 1; k < f.trails.size(); ++k)
    {
        const bool smaller = f.trails[k].w < f.trails[k - 1].w - 1e-4f, fainter = f.trails[k].alpha < f.trails[k - 1].alpha - 1e-4f;
        together = together && smaller == fainter;
        run = smaller ? run + 1 : 1;
        longest = std::max(longest, run);
    }
    for (const Shape& sh : f.trails) small = small && sh.w <= 1.0001f && sh.h <= 1.0001f;
    CHECK(together);
    CHECK(longest >= 4);  // a tail of a few steps, narrowing from the enemy to its end
    CHECK(small);         // never bigger than the enemy
    float narrowest = 1;
    for (const Shape& sh : f.trails) narrowest = std::min(narrowest, sh.w);
    CHECK(narrowest < 0.7f);
    for (const Shape& sh : f.fx) CHECK(sh.w < 0.9f);  // no afterimage squares among the effects
    // Long after its last step the tail is gone.
    CHECK(s.look.Frame(s.g, 0, t + Animator::kMoveMs + 400).trails.empty());
}

// Round 14: a larger construct (an enemy of many cells) rounds as one, only along its outer edges: each
// of its cells knows the sides where another of its cells meets it; what moves alone meets nothing.
TEST(look_the_cells_of_a_construct_know_where_they_meet)
{
    Scene s("ButWhatIfNo");
    double t = 0;
    for (; t < 900; t += 16)  // the construct stands on the map once the level runs
    {
        s.look.Observe(s.g, t);
        s.g.Update(16);
    }
    s.look.Observe(s.g, t);
    const FrameLook f = s.look.Frame(s.g, 0, t + 1000);
    const auto near = [](float v, float to) { return std::fabs(v - to) < 0.01f; };
    int parts = 0, inner = 0, alone = 0;
    bool right = true, loose = true;
    for (const Shape& a : f.sprites)
    {
        if (!a.part)
        {
            ++alone;
            loose = loose && a.joins == 0;
            continue;
        }
        ++parts;
        uint8_t want = 0;
        for (const Shape& b : f.sprites)
        {
            if (!b.part || &a == &b) continue;
            const float dx = b.x - a.x, dy = b.y - a.y;
            if (near(dx, 0) && near(dy, -1)) want |= Shape::kJoinTop;
            if (near(dx, 1) && near(dy, 0)) want |= Shape::kJoinRight;
            if (near(dx, 0) && near(dy, 1)) want |= Shape::kJoinBottom;
            if (near(dx, -1) && near(dy, 0)) want |= Shape::kJoinLeft;
        }
        right = right && a.joins == want;
        if (want == 15) ++inner;
    }
    CHECK(parts >= 15);  // the AntiAir, twenty cells
    CHECK(alone >= 1);   // the player
    CHECK(right);
    CHECK(loose);
    CHECK(inner >= 1);
}

// Round 17: a shooter's tip is black while it waits, yellow while it loads, red as it fires (the look
// only: to the rules the tip stays the deadly cell it is).
TEST(look_a_shooter_is_black_then_yellow_then_red)
{
    Scene s("BeamingAway");  // its constructs are all shooters
    const Rgb body = s.g.Color(42);
    bool yellow = false, red = false, other = false;
    double t = 0;
    for (int k = 0; k < 420; ++k)
    {
        s.look.Observe(s.g, t);
        for (const Shape& sh : s.look.Frame(s.g, 0, t).sprites)
        {
            if (!sh.part) continue;
            if (Same(sh.color, Look::kShooterLoad)) yellow = true;
            else if (Same(sh.color, Look::kShooterFire)) red = true;
            else if (!Same(sh.color, Look::kShooterWait) && !Same(sh.color, body)) other = true;
        }
        s.g.Update(16);
        t += 16;
    }
    CHECK(yellow);
    CHECK(red);
    CHECK(!other);
}

// DEV's choice (survey round 18): a shooter's tip stays red from the shot until its beam is gone, not
// only for the moment it fires.
TEST(look_a_shooter_stays_red_until_its_beam_is_gone)
{
    Scene s("BeamingAway");
    double t = 0, redSince = -1, longest = 0;
    for (int k = 0; k < 420; ++k)
    {
        s.look.Observe(s.g, t);
        bool red = false;
        for (const Shape& sh : s.look.Frame(s.g, 0, t).sprites) red = red || (sh.part && Same(sh.color, Look::kShooterFire));
        if (red && redSince < 0) redSince = t;
        if (!red) redSince = -1;
        if (redSince >= 0) longest = std::max(longest, t - redSince);
        s.g.Update(16);
        t += 16;
    }
    CHECK(longest > 900);
}

// Hovering (survey round 16, A): the player in control rises onto a cushion of light the platform draws
// where the frame says.
TEST(look_hovering_lifts_the_player_onto_its_cushion)
{
    Scene s;
    s.look.Observe(s.g, 0);
    CHECK(!s.look.Frame(s.g, 0, 0).hover);
    s.g.Key(GameKey::Hover);
    CHECK(s.g.GetWorld().hover);
    s.look.Observe(s.g, 16);
    const FrameLook f = s.look.Frame(s.g, 0, 600);
    CHECK(f.hover);
    const PlayerUnit* p = Active(s.g.GetWorld());
    CHECK(p != nullptr);
    if (p) CHECK(f.hoverY < float(p->y) - 0.05f);
}

// The story speaks in the window of the player in control: its line, how much has typed, its mood.
TEST(look_the_story_speaks_in_the_window_of_the_player_in_control)
{
    Content c = Shipped();
    std::vector<Finding> findings;
    LoadStoryText(R"({"format": "georush-story/1", "entries": [
        {"id": "hi", "when": "level", "level": "Start", "lines": [{"mood": "plot", "text": "Hello there."}]}]})", c, findings);
    CHECK(findings.empty());
    Game g;
    g.Init(c, 5);
    g.storyOn = true;
    g.StartAt(GameMode::Test, "Start");
    CHECK(RunUntil(g, "story"));
    g.Update(100);
    Animator look;
    look.Observe(g, 0);
    const FrameLook f = look.Frame(g, 0, 0);
    CHECK(f.story.on);
    CHECK_EQ(f.story.text, std::string("Hello there."));
    CHECK(f.story.mood == Mood::Plot);
    CHECK_EQ(f.story.typed, g.CurrentStory().typed);
    CHECK(f.story.typed > 0);
    CHECK_EQ(int(f.sprites.size()), int(g.GetWorld().players.size()));  // the level stands as in play behind it
}

// The hover and the switch item show the player's colour until the run has their ability, then white
// (like the time stop).
TEST(look_an_ability_item_turns_white_once_the_run_has_it)
{
    Scene s;
    World& w = s.g.MutableWorld();
    w.Cell(0, 2, 2) = Tile::HoverPickup;
    w.Cell(0, 2, 4) = Tile::SwitchPickup;
    w.hoverAble = w.switchAble = false;
    s.look.Observe(s.g, 0);
    FrameLook f = s.look.Frame(s.g, 0, 0);
    CHECK(Same(f.At(2, 2).to, s.g.Color(Tile::PlayerActive)));
    CHECK(Same(f.At(2, 4).to, s.g.Color(Tile::PlayerActive)));
    w.hoverAble = w.switchAble = true;
    s.look.Observe(s.g, 16);
    f = s.look.Frame(s.g, 0, 16 + Animator::kFadeMs * 2);
    CHECK(Same(f.At(2, 2).to, Rgb{255, 255, 255}));
    CHECK(Same(f.At(2, 4).to, Rgb{255, 255, 255}));
}

// A launcher's flight is one quick move along the way, afterimages left behind, not a portal's warp.
TEST(look_a_launcher_flight_is_one_move_with_afterimages)
{
    Scene s;
    World& w = s.g.MutableWorld();
    PlayerUnit* p = nullptr;
    for (PlayerUnit& u : w.players)
        if (u.active) p = &u;
    CHECK(p != nullptr);
    if (!p) return;
    const int x0 = p->x, y0 = p->y;
    w.Cell(0, y0, x0 + 1) = Tile::LauncherRight;
    w.launchers.push_back({x0 + 1, y0, 0, Tile::LauncherRight});
    s.look.Observe(s.g, 0);
    s.g.Key(GameKey::Right);
    CHECK(p->x > x0 + 3);
    s.look.Observe(s.g, 16);
    const FrameLook f = s.look.Frame(s.g, 0, 16 + Animator::kMoveMs * 0.5);
    CHECK(f.fx.size() >= 2);
    bool between = false;
    for (const Shape& sh : f.sprites) between = between || (sh.kind == Shape::kPlayer && sh.x > float(x0) + 0.5f && sh.x < float(p->x) - 0.5f);
    CHECK(between);
}

// The figure's moods as DEV picked them (survey rounds 16 to 20).
TEST(look_the_story_figure_is_what_dev_picked)
{
    const Pose elan = PoseAt(Mood::Elan, 0);
    CHECK(std::fabs(elan.backDrop - 0.15f) < 1e-6f);    // the chin forward
    CHECK(std::fabs(elan.frontBack - 0.8f) < 1e-6f);    // looking up at a slant, its front rolling back below
    CHECK(std::fabs(elan.frontCurve - 3.0f) < 1e-6f);
    CHECK(std::fabs(elan.frontTop - 0.6f) < 1e-6f);     // and above
    CHECK(elan.sparks > 0);
    CHECK(PoseAt(Mood::Plot, 0).slit >= 1);             // crouched, a narrow slit
    CHECK(PoseAt(Mood::Ask, PoseCycleMs(Mood::Ask) * 0.6).dots > 0);  // a corner up, dots
    for (Mood m : {Mood::Normal, Mood::Elan, Mood::Plot, Mood::Ask})
    {
        const Pose a = PoseAt(m, 0), b = PoseAt(m, PoseCycleMs(m));
        bool same = true;
        for (int i = 0; i < 4; ++i) same = same && std::fabs(a.cx[i] - b.cx[i]) < 1e-4f && std::fabs(a.cy[i] - b.cy[i]) < 1e-4f;
        CHECK(same);  // every cycle closes without a seam
    }
    CHECK(std::fabs(Look::kConstructBreath - 0.01f) < 1e-6f);  // constructs breathe very lightly
}

// Turned by a second launcher, the flight goes round the corner: the figure and its afterimages follow
// the way it flew, never the straight line across.
TEST(look_a_launcher_flight_follows_its_way_round_the_corner)
{
    Scene s;
    World& w = s.g.MutableWorld();
    for (auto& row : w.maps[0])
        for (int& c : row) c = Tile::Empty;
    for (int x = 0; x < kGrid; ++x) w.maps[0][20][size_t(x)] = Tile::Wall;
    w.walkers.clear();
    w.multis.clear();
    w.portals.clear();
    w.buttons.clear();
    w.leds.clear();
    w.projectiles.clear();
    PlayerUnit keep;
    for (const PlayerUnit& u : w.players)
        if (u.active) keep = u;
    keep.x = 2;
    keep.y = 19;
    keep.inJump = false;
    keep.jumpCount = 0;
    w.players = {keep};
    w.maps[0][19][2] = Tile::PlayerActive;
    w.maps[0][19][3] = Tile::LauncherRight;
    w.maps[0][19][10] = Tile::LauncherUp;
    w.maps[0][13][10] = Tile::Wall;
    w.launchers = {{3, 19, 0, Tile::LauncherRight}, {10, 19, 0, Tile::LauncherUp}};
    s.look.Observe(s.g, 0);
    s.g.Key(GameKey::Right);
    CHECK(w.players[0].x == 10 && w.players[0].y == 14);
    s.look.Observe(s.g, 16);
    // On the way: along the floor (y 19, x 2..10) or up the column (x 10, y 14..19).
    const auto onWay = [](float x, float y) {
        const bool floor = std::fabs(y - 19) < 0.4f && x > 1.6f && x < 10.4f;
        const bool column = std::fabs(x - 10) < 0.4f && y > 13.6f && y < 19.4f;
        return floor || column;
    };
    bool allOnWay = true, corner = false, ghosts = false;
    for (double t = 16; t < 16 + 400; t += 8)
    {
        const FrameLook f = s.look.Frame(s.g, 0, t);
        for (const Shape& sh : f.sprites)
            if (sh.kind == Shape::kPlayer) allOnWay = allOnWay && onWay(sh.x + sh.w / 2 - 0.5f, sh.y + sh.h / 2 - 0.5f);
        for (const Shape& sh : f.fx)
        {
            const float cx = sh.x + sh.w / 2 - 0.5f, cy = sh.y + sh.h / 2 - 0.5f;
            if (sh.w < 0.6f) continue;  // dust, not an afterimage
            ghosts = true;
            allOnWay = allOnWay && onWay(cx, cy);
            corner = corner || (std::fabs(cx - 10) < 0.3f && std::fabs(cy - 19) < 0.3f);
        }
    }
    CHECK(ghosts);
    CHECK(corner);
    CHECK(allOnWay);
}
