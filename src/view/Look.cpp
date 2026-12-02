#include "Look.h"

#include "sim/Rules.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
constexpr float kPi = 3.14159265f;

float Clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
float EaseOut(float t)
{
    t = Clamp01(t);
    const float u = 1 - t;
    return 1 - u * u * u;
}

Rgb Lerp(Rgb a, Rgb b, float t)
{
    t = Clamp01(t);
    const auto mix = [t](uint8_t x, uint8_t y) { return uint8_t(std::lround(x + (y - x) * t)); };
    return Rgb{mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b)};
}

bool SameColor(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// Something a falling player stands on (trails, beam warnings and empty cells are not).
bool Solid(int code)
{
    return code != Tile::Empty && code != Tile::PlayerTrail && code != Tile::EnemyTrail && code != Tile::Beam &&
           !(code >= Tile::BeamWarn1 && code <= Tile::BeamWarn3);
}

// What a cell shows under a player who came: never another player or an enemy, nor what the player
// picked up by coming (a key, the secret key, the time stop, an item that unlocks hovering or switching).
bool Ground(int code)
{
    return !(code > 0 && code < 4) && !IsEnemyTile(code) && !IsEnemyCode(code) &&
           !(code >= Tile::KeyFirst && code <= Tile::KeyLast) && code != Tile::SecretKey && code != Tile::TimeStopPickup &&
           code != Tile::HoverPickup && code != Tile::SwitchPickup;
}

bool Running(double now, double start, double ms) { return now >= start && now < start + ms; }

// A shooter (ShooterLeft, ShooterRight): it stands still and fires from its tip; the shot starts in the
// tip's cell, so the grid there shows the warning, not the shooter.
bool IsShooter(const MultiEnemy& m) { return m.def && m.def->name.rfind("Shooter", 0) == 0; }

double CellMs(CellShow::How how)
{
    if (how == CellShow::Dissolve) return Animator::kDoorMs;
    return how == CellShow::Fade ? Animator::kFadeMs : Animator::kPopMs;
}
}  // namespace

float Animator::Rand()
{
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 7;
    seed_ ^= seed_ << 17;
    return float((seed_ >> 40) & 0xFFFFFF) / float(0x1000000);
}

// The colour a cell shows: what the rules say, but steady for what the look draws as an object of its
// own (a key does not blink, a switch shows its door's colour, a goal is drawn as a wormhole).
Rgb Animator::Shown(const Game& g, int code) const
{
    const bool key = (code >= Tile::KeyFirst && code <= Tile::KeyLast) || code == Tile::SecretKey;
    if (key) return g.BaseColor(code);
    // The time stop: white once it is had (as the rules say), otherwise the platform turns its hue.
    if (code == Tile::TimeStopPickup) return g.GetWorld().timeStopAble ? Rgb{255, 255, 255} : Rgb{255, 40, 40};
    // The hover and the switch item: white once the run has the ability (like the time stop), else the
    // player's colour; the platform draws them.
    if (code == Tile::HoverPickup) return g.GetWorld().hoverAble ? Rgb{255, 255, 255} : g.BaseColor(Tile::PlayerActive);
    if (code == Tile::SwitchPickup) return g.GetWorld().switchAble ? Rgb{255, 255, 255} : g.BaseColor(Tile::PlayerActive);
    if (code >= Tile::SwitchFirst && code <= Tile::SwitchLast) return g.BaseColor(code);
    if (IsPortal(code)) return g.BaseColor(code);
    if (code == Tile::Goal || code == Tile::Finale) return Rgb{255, 255, 255};
    return g.Color(code);
}

// How long a launcher flight takes over `cells` cells: quick, a little longer for a long way.
double Animator::FlightMs(size_t cells)
{
    return std::min(280.0, kMoveMs + 10.0 * double(cells));
}

void Animator::Along(const Tween& t, float k, float& x, float& y)
{
    if (t.via.empty())
    {
        x = t.fromX + (t.toX - t.fromX) * k;
        y = t.fromY + (t.toY - t.fromY) * k;
        return;
    }
    // Along its corners: the same speed all the way.
    std::vector<std::pair<float, float>> pts;
    pts.reserve(t.via.size() + 2);
    pts.push_back({t.fromX, t.fromY});
    pts.insert(pts.end(), t.via.begin(), t.via.end());
    pts.push_back({t.toX, t.toY});
    float total = 0;
    for (size_t i = 1; i < pts.size(); ++i) total += std::hypot(pts[i].first - pts[i - 1].first, pts[i].second - pts[i - 1].second);
    float left = std::clamp(k, 0.0f, 1.0f) * total;
    for (size_t i = 1; i < pts.size(); ++i)
    {
        const float len = std::hypot(pts[i].first - pts[i - 1].first, pts[i].second - pts[i - 1].second);
        if (left <= len && len > 0)
        {
            const float u = left / len;
            x = pts[i - 1].first + (pts[i].first - pts[i - 1].first) * u;
            y = pts[i - 1].second + (pts[i].second - pts[i - 1].second) * u;
            return;
        }
        left -= len;
    }
    x = t.toX;
    y = t.toY;
}

void Animator::Reset()
{
    *this = Animator();
}

void Animator::Burst(size_t window, float x, float y, Rgb color, int count, float speed, float size, double life, float gravity)
{
    for (int i = 0; i < count; ++i)
    {
        const float a = Rand() * 2 * kPi, v = speed * (0.45f + 0.55f * Rand());
        Particle p;
        p.window = window;
        p.x = x;
        p.y = y;
        p.vx = std::cos(a) * v;
        p.vy = std::sin(a) * v - speed * 0.35f;
        p.size = size * (0.7f + 0.6f * Rand());
        p.gravity = gravity;
        p.color = color;
        p.start = 0;  // set by the caller's clock below
        p.life = life * (0.75f + 0.5f * Rand());
        particles_.push_back(p);
    }
}

void Animator::Observe(const Game& g, double now)
{
    const GameView v = g.View();
    // While the story speaks the level stands as in play.
    const std::string phase = std::strcmp(g.PhaseName(), "story") == 0 ? "playing" : g.PhaseName();
    const World& w = g.GetWorld();
    const size_t n = v.grids.size();
    if (cells_.size() != n)
    {
        cells_.assign(n, std::vector<CellSeen>(size_t(kGrid * kGrid)));
        lastGrids_.assign(n, Grid());
    }

    // A death: the player bursts where it died.
    const bool dying = phase == "dying";
    if (dying && !dying_)
    {
        size_t z = 0;
        for (const PlayerSeen& p : players_)
            if (p.active) z = size_t(p.z);
        const size_t before = particles_.size();
        Burst(std::min(z, n ? n - 1 : 0), w.diedX + 0.5f, w.diedY + 0.5f, g.Color(Tile::PlayerActive), 18, 11.0f, 0.42f, 620, 24.0f);
        for (size_t i = before; i < particles_.size(); ++i) particles_[i].start = now;
        busyUntil_ = std::max(busyUntil_, now + 1000);
    }
    dying_ = dying;

    if (phase == "playing") ObservePlay(g, now);
    else
    {
        hover_ = false;
        // The step that ended the level: the last player reached its goal, and the ring still shows.
        if (phase_ == "playing")
            for (size_t k = 0; k < w.players.size() && k < players_.size(); ++k)
            {
                const PlayerUnit& p = w.players[k];
                const size_t pz = size_t(w.multi ? p.z : 0);
                if (p.goal && !players_[k].goal && pz < n) GoalRing(g, pz, p.x, p.y, now);
            }
        players_.clear();
        walkers_.clear();
        multis_.clear();
        level_ = nullptr;
    }
    timeStop_ = w.timeStop;
    phase_ = phase;

    // What each cell shows now, with moving things lifted off the grid; colour changes start here.
    shown_.assign(n, std::vector<int>(size_t(kGrid * kGrid), 0));
    for (size_t i = 0; i < n; ++i)
    {
        const Grid& grid = *v.grids[i];
        std::vector<int>& codes = shown_[i];
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x) codes[size_t(y * kGrid + x)] = grid[size_t(y)][size_t(x)];
    }
    if (phase == "playing")
    {
        for (const PlayerSeen& p : players_)
            if (size_t(p.z) < n) shown_[size_t(p.z)][size_t(p.y * kGrid + p.x)] = p.under;
        for (const WalkerSeen& e : walkers_)
            if (size_t(e.z) < n) shown_[size_t(e.z)][size_t(e.y * kGrid + e.x)] = Tile::Empty;
        for (size_t k = 0; k < w.multis.size() && k < multis_.size(); ++k)
        {
            const MultiEnemy& m = w.multis[k];
            const size_t mz = size_t(w.multi ? m.z : 0);
            if (!m.def || mz >= n) continue;
            const Grid& f = w.Frame(m);
            const Grid& grid = *v.grids[mz];
            const bool shooter = IsShooter(m);  // stands still: all of it shows, even where its shot starts
            for (int i = 0; i < m.h; ++i)
                for (int j = 0; j < m.w; ++j)
                {
                    const int cx = multis_[k].sx + j, cy = multis_[k].sy + i, code = f[size_t(i)][size_t(j)];
                    if (code != 0 && InMap(cx, cy) && (shooter || grid[size_t(cy)][size_t(cx)] == code))
                        shown_[mz][size_t(cy * kGrid + cx)] = Tile::Empty;
                }
        }
    }
    // A cell that changes colour grows from its centre in transitions (wipe, number, reveal, death) and
    // fades in play.
    const CellShow::How how = phase == "playing" ? CellShow::Fade : CellShow::Pop;
    const double ms = CellMs(how);
    const Rgb floorC = g.Color(Tile::Empty);
    for (size_t i = 0; i < n; ++i)
        for (size_t c = 0; c < size_t(kGrid * kGrid); ++c)
        {
            CellSeen& s = cells_[i][c];
            const Rgb col = Shown(g, shown_[i][c]);
            const int code = shown_[i][c];
            if (!s.known)
            {
                s.shown = s.from = col;
                s.code = s.fromCode = code;
                s.known = true;
                continue;
            }
            if (code != s.code && SameColor(col, s.shown))
            {
                s.fromCode = s.code = code;  // same colour, another thing: nothing to show
                continue;
            }
            if (SameColor(col, s.shown)) continue;
            s.fromCode = s.code;
            s.code = code;
            s.from = s.shown;
            s.shown = col;
            s.since = now;
            s.how = how;
            // A switch door opening or closing: its colour turns into the floor's, or back (it flickers away).
            const bool door = code >= Tile::SwitchDoorFirst && code <= Tile::SwitchDoorLast && s.fromCode == code;
            if (door && (SameColor(col, floorC) || SameColor(s.from, floorC)))
            {
                s.how = CellShow::Dissolve;
                busyUntil_ = std::max(busyUntil_, now + kDoorMs);
                continue;
            }
            busyUntil_ = std::max(busyUntil_, now + ms);
        }
    // Lasers that go throw sparks; a key or the time stop picked up sparkles away.
    if (phase == "playing" && phase_ == "playing" && lastGrids_.size() == n)
        for (size_t i = 0; i < n; ++i)
        {
            if (lastGrids_[i].empty()) continue;
            const Grid& grid = *v.grids[i];
            for (int y = 0; y < kGrid; ++y)
                for (int x = 0; x < kGrid; ++x)
                {
                    const int was = lastGrids_[i][size_t(y)][size_t(x)], is = grid[size_t(y)][size_t(x)];
                    if (was == is) continue;
                    const bool laser = was >= Tile::LaserFirst && was <= Tile::LaserLast;
                    const bool pickup = (was >= Tile::KeyFirst && was <= Tile::KeyLast) || was == Tile::SecretKey ||
                                        was == Tile::TimeStopPickup || was == Tile::HoverPickup || was == Tile::SwitchPickup;
                    const size_t before = particles_.size();
                    if (laser)
                        Burst(i, x + 0.5f, y + 0.5f, g.Color(was), 7, 6.0f, 0.24f, 480, 16.0f);
                    else if (pickup)
                        Burst(i, x + 0.5f, y + 0.4f, Rgb{255, 255, 255}, 10, 4.5f, 0.16f, 520, -3.0f);
                    for (size_t k = before; k < particles_.size(); ++k) particles_[k].start = now;
                    if (particles_.size() != before) busyUntil_ = std::max(busyUntil_, now + 600);
                }
        }
    for (size_t i = 0; i < n; ++i) lastGrids_[i] = *v.grids[i];
    shimmer_ = phase == "number-show";
}

void Animator::ObservePlay(const Game& g, double now)
{
    const World& w = g.GetWorld();
    const GameView v = g.View();
    const size_t n = v.grids.size();
    const bool fresh = w.level != level_ || phase_ != "playing";
    level_ = w.level;
    if (w.hover && !hover_) hoverSince_ = now;
    hover_ = w.hover;
    if (fresh)
    {
        // The back wall's decoration: made per window from the level as it starts, seeded by its name,
        // so the same level always looks the same.
        backdrops_.clear();
        if (w.level)
        {
            uint64_t seed = 1469598103934665603ULL;
            for (char ch : w.level->name) seed = (seed ^ uint8_t(ch)) * 1099511628211ULL;
            for (size_t z = 0; z < n; ++z)
                backdrops_.push_back(MakeBackdrop(*v.grids[z], seed + z, [&g](int code) { return g.BaseColor(code); }));
        }
        backSince_ = now;
    }
    const auto lastCode = [&](int z, int y, int x) {
        if (size_t(z) >= lastGrids_.size() || lastGrids_[size_t(z)].empty()) return int(Tile::Empty);
        return lastGrids_[size_t(z)][size_t(y)][size_t(x)];
    };
    const auto tweenPos = [&](const Tween& t, float& x, float& y) { Along(t, EaseOut(float((now - t.start) / t.ms)), x, y); };
    const auto startTween = [&](Tween& t, int nx, int ny) {
        float x, y;
        tweenPos(t, x, y);
        t.fromX = x;
        t.fromY = y;
        t.down = ny > int(std::lround(y)) || (ny > t.toY);
        const float dx = float(nx) - t.toX, dy = float(ny) - t.toY;
        if (dx != 0 || dy != 0)
        {
            const float len = std::sqrt(dx * dx + dy * dy);
            t.dirX = dx / len;
            t.dirY = dy / len;
        }
        t.toX = float(nx);
        t.toY = float(ny);
        t.via.clear();
        t.ms = kMoveMs;
        t.start = now;
        t.landed = !t.down;
        busyUntil_ = std::max(busyUntil_, now + kMoveMs + kWobbleMs);
    };
    const auto place = [&](Tween& t, int nx, int ny) {
        t.fromX = t.toX = float(nx);
        t.fromY = t.toY = float(ny);
        t.via.clear();
        t.ms = kMoveMs;
        t.start = -1e9;
        t.landed = true;
    };
    const auto ring = [&](size_t window, float cx, float cy, float from, float to, float thick, Rgb color, double life, bool filled) {
        Ring r;
        r.window = window;
        r.cx = cx;
        r.cy = cy;
        r.from = from;
        r.to = to;
        r.thick = thick;
        r.color = color;
        r.start = now;
        r.life = life;
        r.filled = filled;
        rings_.push_back(r);
        busyUntil_ = std::max(busyUntil_, now + life);
    };

    // Players: matched by their place in the list (their number is the tile they show, 1 in control,
    // 2 waiting, and changes hands when control does).
    std::vector<PlayerSeen> next;
    for (size_t index = 0; index < w.players.size(); ++index)
    {
        const PlayerUnit& p = w.players[index];
        const int pz = w.multi ? p.z : 0;  // a single-screen level keeps whatever z its data had
        PlayerSeen s;
        s.number = int(index);
        s.x = p.x;
        s.y = p.y;
        s.z = pz;
        s.active = p.active;
        s.goal = p.goal;
        const PlayerSeen* old = index < players_.size() ? &players_[index] : nullptr;
        if (fresh || !old)
        {
            s.under = Tile::Empty;
            place(s.tw, p.x, p.y);
        }
        else
        {
            s.tw = old->tw;
            s.under = old->under;
            s.switchAt = old->switchAt;
            s.warpAt = old->warpAt;
            s.warpX = old->warpX;
            s.warpY = old->warpY;
            s.warpSX = old->warpSX;
            s.warpSY = old->warpSY;
            s.warpKind = old->warpKind;
            s.warpZ = old->warpZ;
            // Control changes hands: one turns to stone, the other wakes (cracking off its stone).
            if (old->active != p.active)
            {
                s.switchAt = now;
                busyUntil_ = std::max(busyUntil_, now + kPetrifyMs);
                if (p.active && size_t(pz) < n)
                {
                    const size_t before = particles_.size();
                    Burst(size_t(pz), p.x + 0.5f, p.y + 0.5f, Rgb{132, 132, 128}, 12, 6.0f, 0.2f, 520, 22.0f);
                    for (size_t i = before; i < particles_.size(); ++i) particles_[i].start = now + kPetrifyMs * 0.45;
                    busyUntil_ = std::max(busyUntil_, now + kPetrifyMs * 0.45 + 700);
                }
            }
            const int dist = std::abs(p.x - old->x) + std::abs(p.y - old->y);
            if (dist > 0 || pz != old->z)
            {
                const int below = lastCode(pz, p.y, p.x);
                s.under = Ground(below) ? below : int(Tile::Empty);
                // Shot by a launcher: it flies the way the world kept, in one quick move round its corners,
                // afterimages left along it; a portal on the way makes it a portal's warp.
                const Flight* flown = nullptr;
                for (const Flight& fl : w.flights)
                    if (fl.serial > flightSeen_ && fl.player == int(index) && !fl.cells.empty()) flown = &fl;
                size_t jump = 0;  // where a portal broke the way (0: it did not)
                if (flown)
                {
                    const std::vector<Marker>& c = flown->cells;
                    for (size_t i = 1; i < c.size() && jump == 0; ++i)
                        if (std::abs(c[i].x - c[i - 1].x) + std::abs(c[i].y - c[i - 1].y) != 1 || c[i].z != c[i - 1].z) jump = i;
                    const double life = 320, span = FlightMs(c.size());
                    for (size_t i = 0; i < c.size(); ++i)
                    {
                        const size_t win = size_t(w.multi ? c[i].z : 0);
                        if ((jump > 0 && i + 1 == jump) || win >= n) continue;  // not in the portal itself
                        Particle ghost;
                        ghost.window = win;
                        ghost.x = float(c[i].x) + 0.5f;
                        ghost.y = float(c[i].y) + 0.5f;
                        ghost.size = 0.8f;
                        ghost.color = g.Color(p.active ? Tile::PlayerActive : Tile::PlayerWaiting);
                        ghost.ghost = true;
                        ghost.start = now + span * double(i) / double(c.size());
                        ghost.life = life;
                        particles_.push_back(ghost);
                    }
                    busyUntil_ = std::max(busyUntil_, now + span + life);
                }
                if (flown && jump == 0 && pz == old->z)
                {
                    startTween(s.tw, p.x, p.y);
                    const std::vector<Marker>& c = flown->cells;
                    for (size_t i = 0; i + 1 < c.size(); ++i) s.tw.via.push_back({float(c[i].x), float(c[i].y)});
                    s.tw.ms = FlightMs(c.size());
                    if (c.size() >= 2)  // its eyes look the way it flew last
                    {
                        const float ex = float(c.back().x - c[c.size() - 2].x), ey = float(c.back().y - c[c.size() - 2].y);
                        s.tw.dirX = ex;
                        s.tw.dirY = ey;
                    }
                    busyUntil_ = std::max(busyUntil_, now + s.tw.ms + kWobbleMs);
                }
                else if (!flown && pz == old->z && dist <= 2) startTween(s.tw, p.x, p.y);
                else
                {
                    place(s.tw, p.x, p.y);
                    // Pulled into the tesseract it stepped into (a neighbour, the side it went first), spat
                    // out of the other, one of the three ways at random.
                    s.warpAt = now;
                    const Warp ways[3] = {Warp::Stretch, Warp::Spin, Warp::Pixels};
                    s.warpKind = ways[std::min(2, int(Rand() * 3))];
                    s.warpSX = s.warpX = float(old->x);
                    s.warpSY = s.warpY = float(old->y);
                    s.warpZ = old->z;
                    const int side = old->tw.dirX < 0 ? -1 : 1;
                    const int nx[4] = {side, -side, 0, 0}, ny[4] = {0, 0, 1, -1};
                    for (int k = 0; k < 4; ++k)
                    {
                        const int ex = old->x + nx[k], ey = old->y + ny[k];
                        if (InMap(ex, ey) && IsPortal(lastCode(old->z, ey, ex)))
                        {
                            s.warpX = float(ex);
                            s.warpY = float(ey);
                            break;
                        }
                    }
                    if (flown && jump >= 2)  // a flight into a portal: from the cell before it
                    {
                        const Marker& into = flown->cells[jump - 1];
                        const Marker& before = flown->cells[jump - 2];
                        s.warpX = float(into.x);
                        s.warpY = float(into.y);
                        s.warpSX = float(before.x);
                        s.warpSY = float(before.y);
                        s.warpZ = w.multi ? before.z : 0;
                    }
                    busyUntil_ = std::max(busyUntil_, now + 2 * kWarpMs);
                }
            }
            if (p.goal && !old->goal && size_t(pz) < n) GoalRing(g, size_t(pz), p.x, p.y, now);
        }
        // The end of a fall: the player lands on something.
        if (!s.tw.landed && now >= s.tw.start + s.tw.ms)
        {
            const bool ground = p.y + 1 >= kGrid || Solid((*v.grids[std::min(size_t(pz), n - 1)])[size_t(p.y + 1)][size_t(p.x)]);
            if (ground)
            {
                s.tw.landed = true;
                s.tw.landAt = now;
                busyUntil_ = std::max(busyUntil_, now + kWobbleMs);
                if (size_t(pz) < n)
                {
                    for (int side = -1; side <= 1; side += 2)
                        for (int i = 0; i < 3; ++i)
                        {
                            Particle d;
                            d.window = size_t(pz);
                            d.x = p.x + 0.5f + side * (0.25f + 0.1f * i);
                            d.y = p.y + 0.92f;
                            d.vx = side * (1.6f + 1.4f * Rand());
                            d.vy = -(0.8f + 1.2f * Rand());
                            d.size = 0.14f + 0.08f * Rand();
                            d.gravity = 5;
                            d.color = Rgb{150, 150, 150};
                            d.start = now;
                            d.life = 260 + 120 * Rand();
                            particles_.push_back(d);
                        }
                    busyUntil_ = std::max(busyUntil_, now + 400);
                }
            }
        }
        next.push_back(s);
    }
    players_ = next;
    flightSeen_ = w.flightSerial;

    // Walkers: matched by the nearest unmatched one of the last frame (they turn, they get removed).
    std::vector<WalkerSeen> nextW;
    std::vector<bool> used(walkers_.size(), false);
    for (const Walker& e : w.walkers)
    {
        const int ez = w.multi ? e.z : 0;
        WalkerSeen s;
        s.code = e.number;
        s.x = e.x;
        s.y = e.y;
        s.z = ez;
        int best = -1, bestDist = 3;
        if (!fresh)
            for (size_t k = 0; k < walkers_.size(); ++k)
            {
                if (used[k] || walkers_[k].z != ez) continue;
                const int d = std::abs(walkers_[k].x - e.x) + std::abs(walkers_[k].y - e.y);
                if (d < bestDist) { bestDist = d; best = int(k); }
            }
        if (best < 0) place(s.tw, e.x, e.y);
        else
        {
            used[size_t(best)] = true;
            const WalkerSeen& o = walkers_[size_t(best)];
            s.tw = o.tw;
            s.past = o.past;
            if (bestDist > 0)
            {
                // The tail follows the moves before this one too.
                s.past.push_back(s.tw);
                if (s.past.size() > 3) s.past.erase(s.past.begin());
                startTween(s.tw, e.x, e.y);
            }
        }
        nextW.push_back(s);
    }
    walkers_ = nextW;

    // Multi-cell enemies: matched by their place in the list.
    if (fresh || multis_.size() != w.multis.size()) multis_.assign(w.multis.size(), MultiSeen{});
    for (size_t k = 0; k < w.multis.size(); ++k)
    {
        const MultiEnemy& m = w.multis[k];
        const int mz = w.multi ? m.z : 0;
        int sx, sy;
        w.SpriteStart(m, m.w, m.h, sx, sy);
        MultiSeen& s = multis_[k];
        if (fresh || !s.known)
        {
            s.known = true;
            s.sx = sx;
            s.sy = sy;
            s.z = mz;
            place(s.tw, sx, sy);
            continue;
        }
        if (sx != s.sx || sy != s.sy || mz != s.z)
        {
            const int dist = std::abs(sx - s.sx) + std::abs(sy - s.sy);
            if (mz == s.z && dist <= 2)
            {
                s.past.push_back(s.tw);
                if (s.past.size() > 3) s.past.erase(s.past.begin());
                startTween(s.tw, sx, sy);
            }
            else
            {
                s.past.clear();  // a jump: no tail across it
                place(s.tw, sx, sy);
            }
            s.sx = sx;
            s.sy = sy;
            s.z = mz;
        }
    }
    busyUntil_ = std::max(busyUntil_, now + 260);  // the tails of the walkers fade

    // Time stops: a square wave runs out from the active player.
    if (w.timeStop > 0 && timeStop_ <= 0)
        for (const PlayerSeen& p : players_)
            if (p.active && size_t(p.z) < n)
            {
                const Rgb c = g.Color(Tile::PlayerActive);
                ring(size_t(p.z), p.x + 0.5f, p.y + 0.5f, 1.0f, 40.0f, 0.6f, c, 750, false);
                ring(size_t(p.z), p.x + 0.5f, p.y + 0.5f, 1.0f, 26.0f, 0.3f, c, 600, false);
            }
}

FrameLook Animator::Frame(const Game& g, size_t window, double now) const
{
    FrameLook f;
    f.cells.resize(size_t(kGrid * kGrid));
    f.time = now;
    const GameView v = g.View();
    if (window >= v.grids.size()) return f;
    const bool seen = window < shown_.size() && window < cells_.size();
    for (int y = 0; y < kGrid; ++y)
        for (int x = 0; x < kGrid; ++x)
        {
            const size_t c = size_t(y * kGrid + x);
            CellShow& s = f.cells[c];
            if (!seen)
            {
                s.code = (*v.grids[window])[size_t(y)][size_t(x)];
                s.from = s.to = Shown(g, s.code);
                continue;
            }
            const CellSeen& cs = cells_[window][c];
            s.code = shown_[window][c];
            s.to = cs.shown;
            s.from = cs.from;
            s.how = cs.how;
            s.fromCode = cs.fromCode;
            s.t = cs.how == CellShow::Snap ? 1.0f : Clamp01(float((now - cs.since) / CellMs(cs.how)));
            if (s.t >= 1)
            {
                s.from = s.to;
                s.fromCode = s.code;
            }
        }

    // The back wall's decoration while a level is played.
    const std::string phase = std::strcmp(g.PhaseName(), "story") == 0 ? "playing" : g.PhaseName();
    if ((phase == "playing" || phase == "dying" || phase == "win") && window < backdrops_.size())
    {
        f.back = backdrops_[window];
        f.backAlpha = Clamp01(float((now - backSince_) / 400.0));
    }
    // Where the player in control is (the parallax of the back wall follows it).
    for (const PlayerSeen& p : players_)
        if (p.active && size_t(p.z) == window)
        {
            float vx = 0, vy = 0;
            Along(p.tw, EaseOut(float((now - p.tw.start) / p.tw.ms)), vx, vy);
            f.viewX = (vx + 0.5f) / kGrid;
            f.viewY = (vy + 0.5f) / kGrid;
        }
    // The level number: a light runs over it.
    if (phase == "number-show")
    {
        const float band = float(std::fmod(now, 1300.0) / 1300.0) * 40.0f - 8.0f;
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                CellShow& s = f.cells[size_t(y * kGrid + x)];
                if (int(s.to.r) + s.to.g + s.to.b < 90) continue;  // the dark ground stays dark
                const float k = std::max(0.0f, 1 - std::fabs(x + y * 0.5f - band) / 3.5f) * 0.65f;
                s.to = Lerp(s.to, Rgb{255, 255, 255}, k);
                if (s.t >= 1) s.from = s.to;
            }
    }

    // What moves, drawn above the cells.
    if (phase == "playing")
    {
        const World& w = g.GetWorld();
        const auto pos = [&](const Tween& t, float& x, float& y, float& k) {
            k = float((now - t.start) / t.ms);
            Along(t, EaseOut(k), x, y);
        };
        for (const PlayerSeen& p : players_)
            {
                const Rgb own = g.Color(Tile::PlayerActive);
                // How deep "into the wall" is, in cells (the depth of a block in cabinet projection).
                const float deep = Look::kDepthScale / 3.0f * 1.6f;
                // Through a portal: into the one it entered, then out of the other.
                const double wq = (now - p.warpAt) / kWarpMs;
                const bool warping = wq >= 0 && wq < 2;
                if (warping && wq < 1)
                {
                    if (size_t(p.warpZ) != window) continue;
                    const float u = float(wq);
                    const float sx = p.warpSX + 0.5f, sy = p.warpSY + 0.5f, ex = p.warpX + 0.5f, ey = p.warpY + 0.5f;
                    const auto add = [&](float cx, float cy, float w, float h, float angle) {
                        Shape sh;
                        sh.x = cx - w / 2;
                        sh.y = cy - h / 2;
                        sh.w = w;
                        sh.h = h;
                        sh.angle = angle;
                        sh.color = own;
                        f.sprites.push_back(sh);
                    };
                    switch (p.warpKind)
                    {
                    case Warp::Stretch:
                    {
                        // Stretched towards the portal, then thinned and pulled into the wall behind it.
                        const bool across = std::fabs(ex - sx) >= std::fabs(ey - sy);
                        const float pull = u * u, e = EaseOut(std::min(1.0f, u * 1.4f));
                        const float stretch = std::sin(std::min(1.0f, u * 1.6f) * kPi * 0.5f) * (1 - pull);
                        const float size = 1 - pull;
                        const float lon = size * (1 + 0.9f * stretch), lat = size * (1 - 0.45f * stretch);
                        const float cx = sx + (ex - sx) * e + deep * pull, cy = sy + (ey - sy) * e - deep * pull;
                        add(cx, cy, across ? lon : lat, across ? lat : lon, 0);
                        break;
                    }
                    case Warp::Spin:
                    {
                        const float k = 1 - std::pow(u, 1.5f), e = EaseOut(u * 1.4f), pull = u * u;
                        add(sx + (ex - sx) * e + deep * pull, sy + (ey - sy) * e - deep * pull, k, k, u * u * 4 * kPi);
                        break;
                    }
                    case Warp::Pixels:
                    {
                        // Nine pixels, the ones nearest the portal first, each flying into the wall.
                        for (int i = 0; i < 9; ++i)
                        {
                            const float px = sx - 1.0f / 3 + (i % 3) / 3.0f, py = sy - 1.0f / 3 + (i / 3) / 3.0f;
                            const float dist = std::fabs(px - ex) + std::fabs(py - ey);
                            const float delay = std::min(0.45f, dist * 0.28f);
                            const float v = Clamp01((u - delay) / 0.55f), e = v * v;
                            const float k = (1 - e) / 3.0f;
                            if (k <= 0.005f) continue;
                            add(px + (ex - px) * e + deep * e, py + (ey - py) * e - deep * e, k, k, 0);
                        }
                        break;
                    }
                    }
                    continue;
                }
                if (size_t(p.z) != window) continue;
                Shape sh;
                float k;
                pos(p.tw, sh.x, sh.y, k);
                const bool vertical = std::fabs(p.tw.toY - p.tw.fromY) > std::fabs(p.tw.toX - p.tw.fromX);
                {
                    // Stretching and squashing as it moves; a landing squashes it, and it bounces back and
                    // forth a few times, dying away.
                    const float amp = Look::kSquash;
                    if (k < 1)
                    {
                        const float s = std::sin(Clamp01(k) * kPi) * amp;
                        const float sw = std::max(0.45f, vertical ? 1 - 0.16f * s : 1 + 0.14f * s);
                        const float shh = std::max(0.45f, vertical ? 1 + 0.2f * s : 1 - 0.12f * s);
                        sh.x += (1 - sw) / 2;
                        sh.y += (1 - shh) / 2;
                        sh.w = sw;
                        sh.h = shh;
                    }
                    else
                    {
                        float s = 0;
                        if (Running(now, p.tw.landAt, kWobbleMs))
                        {
                            const float q = float((now - p.tw.landAt) / kWobbleMs);
                            s = 0.28f * amp * std::sin(q * 3 * kPi) * std::pow(1 - q, 1.4f);
                        }
                        s = std::max(-0.4f, std::min(0.55f, s));
                        sh.w = 1 + s * 0.8f;
                        sh.h = 1 - s;
                        sh.x -= (sh.w - 1) / 2;
                        sh.y += 1 - sh.h;
                    }
                }
                // The player in control hovering, on a cushion of light (drawn by the platform): it lifts off
                // over a moment, rises a little and bobs.
                const bool hovering = p.active && hover_ && !warping;
                if (hovering)
                {
                    const float since = float(now - hoverSince_);
                    const float in = Clamp01(since / 220.0f);
                    sh.y -= in * (0.1f + 0.06f * std::sin(since / 1100.0f * 2 * kPi));
                }
                if (warping)
                {
                    // Out of the other portal: from the wall behind it (or as pixels), growing past its size.
                    const float q = float(wq - 1);
                    const float back = deep * (1 - q) * (1 - q);
                    if (p.warpKind == Warp::Pixels && q < 0.7f)
                    {
                        const float cx = sh.x + sh.w / 2, cy = sh.y + sh.h / 2;
                        for (int i = 0; i < 9; ++i)
                        {
                            const float v = Clamp01((q - (8 - i) * 0.04f) / 0.38f), e = EaseOut(v);
                            if (v <= 0) continue;
                            const float px = cx - 1.0f / 3 + (i % 3) / 3.0f, py = cy - 1.0f / 3 + (i / 3) / 3.0f;
                            Shape bit;
                            bit.w = bit.h = e / 3.0f;
                            bit.x = cx + (px - cx) * e + deep * (1 - e) - bit.w / 2;
                            bit.y = cy + (py - cy) * e - deep * (1 - e) - bit.h / 2;
                            bit.color = own;
                            f.sprites.push_back(bit);
                        }
                        continue;
                    }
                    const float scale = q < 0.6f ? 1.18f * EaseOut(q / 0.6f) : 1.18f - 0.18f * EaseOut((q - 0.6f) / 0.4f);
                    sh.x += sh.w * (1 - scale) / 2 + back;
                    sh.y += sh.h * (1 - scale) / 2 - back;
                    sh.w *= scale;
                    sh.h *= scale;
                    if (p.warpKind == Warp::Spin) sh.angle = -(1 - q) * (1 - q) * 2 * kPi;
                }
                // It leans into a sideways move.
                if (k < 1 && !vertical && p.tw.toX != p.tw.fromX)
                    sh.skew = (p.tw.toX > p.tw.fromX ? 1.0f : -1.0f) * 0.3f * std::sin(Clamp01(k) * kPi);

                // In control or waiting: the waiting ones are stone, turning and waking in kPetrifyMs.
                const double sq = (now - p.switchAt) / kPetrifyMs;
                const bool switching = sq >= 0 && sq < 1;
                const float q = switching ? float(sq) : 1.0f;
                const Rgb stoneC{132, 132, 128};
                const auto skin = [&](float x, float y, float w, float h, Rgb c, float alpha) {
                    Shape s;
                    s.x = sh.x + x * sh.w;
                    s.y = sh.y + y * sh.h;
                    s.w = w * sh.w;
                    s.h = h * sh.h;
                    s.color = c;
                    s.alpha = alpha;
                    f.skins.push_back(s);
                };
                const auto cracks = [&](Rgb c, float alpha, float grown) {
                    skin(0.48f, 0.0f, 0.07f, 0.3f * std::min(1.0f, grown * 2), c, alpha);
                    if (grown > 0.3f) skin(0.3f, 0.28f, 0.22f, 0.07f, c, alpha);
                    if (grown > 0.5f) skin(0.28f, 0.33f, 0.07f, 0.35f, c, alpha);
                    if (grown > 0.7f) skin(0.52f, 0.28f, 0.07f, 0.5f, c, alpha);
                };
                bool visor = p.active && (!switching || q > 0.7f);
                const auto speckles = [&](float alpha) {
                    const Rgb dark{100, 100, 97};
                    skin(0.18f, 0.28f, 0.12f, 0.1f, dark, alpha);
                    skin(0.62f, 0.52f, 0.1f, 0.12f, dark, alpha);
                    skin(0.34f, 0.72f, 0.14f, 0.08f, dark, alpha);
                };
                if (!p.active && switching)
                {
                    // Stone grows up from the ground, each column at its own pace.
                    sh.color = stoneC;
                    for (int c = 0; c < 8; ++c)
                    {
                        const float lag = float((c * 5 + p.number * 3) % 8) / 8.0f * 0.35f;
                        const float grown = Clamp01(q * 1.4f - lag);
                        if (grown < 1) skin(c / 8.0f, 0, 1 / 8.0f, 1 - grown, own, 1);
                    }
                }
                else if (!p.active)
                {
                    // It still shows it is a player: veins glowing in its colour.
                    sh.color = stoneC;
                    speckles(1);
                    const float pulse = 0.55f + 0.45f * std::sin(float(now / 650.0) + p.number * 1.7f);
                    cracks(Lerp(own, Rgb{255, 255, 255}, 0.3f), pulse, 1);
                }
                else if (switching && q < 0.45f)
                {
                    // Waking: the stone shakes and cracks, then bursts off (the chips start at 0.45).
                    sh.color = stoneC;
                    sh.x += 0.05f * std::sin(q * 70);
                    speckles(1);
                    cracks(Rgb{60, 60, 58}, 1, q / 0.45f);
                }
                else
                {
                    sh.color = own;
                    if (switching) skin(0, 0, 1, 1, Rgb{255, 255, 255}, 0.8f * (1 - (q - 0.45f) / 0.55f));
                }
                if (warping) visor = false;
                if (visor)
                {
                    Face fc;
                    fc.x = sh.x;
                    fc.y = sh.y;
                    fc.w = sh.w;
                    fc.h = sh.h;
                    fc.skew = sh.skew;
                    fc.lookX = p.tw.dirX;
                    fc.lookY = p.tw.dirY;
                    // A blink every few seconds; waking, the light flickers on.
                    const double beat = std::fmod(now + p.number * 1370.0, 3100.0);
                    fc.open = beat < 110 ? 0.1f : 1.0f;
                    if (switching && std::fmod(now, 90.0) < 40) fc.open = 0.1f;
                    f.faces.push_back(fc);
                }
                sh.kind = Shape::kPlayer;
                sh.code = p.active ? Tile::PlayerActive : Tile::PlayerWaiting;
                f.sprites.push_back(sh);
                if (p.y >= 0 && p.y < kGrid && p.x >= 0 && p.x < kGrid) f.cells[size_t(p.y * kGrid + p.x)].held = true;
                if (hovering)
                {
                    f.hover = true;
                    f.hoverX = sh.x;
                    f.hoverY = sh.y;
                    f.hoverW = sh.w;
                    f.hoverH = sh.h;
                    f.hoverMs = now - hoverSince_;
                }
            }
        // An enemy's tail: where it was over the last kTailMs, from its head back to its end, narrower and
        // fainter towards the end; nothing where it stands (a still enemy has none).
        const auto tail = [&](const Tween& tw, const std::vector<Tween>& past, Rgb color) {
            float hx, hy, k;
            pos(tw, hx, hy, k);
            const int samples = 10;
            for (int i = 1; i <= samples; ++i)
            {
                const float u = float(i) / samples;
                const double at = now - u * kTailMs;
                const Tween* seg = nullptr;
                if (tw.start <= at) seg = &tw;
                for (auto it = past.rbegin(); !seg && it != past.rend(); ++it)
                    if (it->start <= at) seg = &*it;
                float x, y;
                if (seg)
                {
                    const float e = EaseOut(float((at - seg->start) / kMoveMs));
                    x = seg->fromX + (seg->toX - seg->fromX) * e;
                    y = seg->fromY + (seg->toY - seg->fromY) * e;
                }
                else
                {
                    const Tween& first = past.empty() ? tw : past.front();
                    x = first.fromX;
                    y = first.fromY;
                }
                if (std::fabs(x - hx) + std::fabs(y - hy) < 0.04f) continue;
                Shape sh;
                const float size = 1 - 0.62f * u;
                sh.x = x + (1 - size) / 2;
                sh.y = y + (1 - size) / 2;
                sh.w = sh.h = size;
                sh.color = color;
                sh.alpha = 0.55f * std::pow(1 - u, 1.3f);
                f.trails.push_back(sh);
            }
        };
        for (const WalkerSeen& e : walkers_)
        {
            if (size_t(e.z) != window) continue;
            Shape sh;
            float k;
            pos(e.tw, sh.x, sh.y, k);
            sh.color = g.Color(e.code);
            sh.kind = Shape::kWalker;
            sh.code = e.code;
            sh.lookX = e.tw.dirX;
            sh.lookY = e.tw.dirY;
            f.sprites.push_back(sh);
            tail(e.tw, e.past, sh.color);
        }
        {
            for (size_t i = 0; i < w.multis.size() && i < multis_.size(); ++i)
            {
                const MultiEnemy& m = w.multis[i];
                if (!m.def || size_t(w.multi ? m.z : 0) != window) continue;
                const MultiSeen& s = multis_[i];
                float ox, oy, k;
                pos(s.tw, ox, oy, k);
                const Grid& fr = w.Frame(m);
                const Grid& grid = *v.grids[window];
                const bool shooter = IsShooter(m);
                // Its cells that show (on the map, where the grid has them): one construct, joined where they meet.
                const auto shows = [&](int a, int b) {
                    if (a < 0 || b < 0 || a >= m.h || b >= m.w) return false;
                    const int cx = s.sx + b, cy = s.sy + a, code = fr[size_t(a)][size_t(b)];
                    return code != 0 && InMap(cx, cy) && (shooter || grid[size_t(cy)][size_t(cx)] == code);
                };
                // It breathes, very lightly, its feet on the ground.
                const float breath = Look::kConstructBreath * std::sin(float(now) / 1400.0f * 2 * kPi + float(i));
                const float sy = 1 + breath, sx = 1 - breath * 0.6f, cx = ox + m.w * 0.5f, by = oy + m.h;
                (void)k;
                const auto X = [&](float b) { return cx + (ox + b - cx) * sx; };
                const auto Y = [&](float a) { return by + (oy + a - by) * sy; };
                for (int a = 0; a < m.h; ++a)
                    for (int b = 0; b < m.w; ++b)
                    {
                        if (!shows(a, b)) continue;
                        Shape sh;
                        sh.x = X(float(b));
                        sh.y = Y(float(a));
                        sh.w = X(float(b + 1)) - sh.x;
                        sh.h = Y(float(a + 1)) - sh.y;
                        sh.kind = Shape::kConstruct;
                        sh.code = fr[size_t(a)][size_t(b)];
                        sh.color = g.Color(fr[size_t(a)][size_t(b)]);
                        if (shooter)
                        {
                            // Its tip: black while it waits (no deadly glow), yellow while it loads, red from the
                            // shot until its beam is gone.
                            if (sh.code == Tile::DeathBlock) sh.color = Look::kShooterWait, sh.code = Tile::Wall;
                            else if (sh.code == 44) sh.color = Look::kShooterLoad;
                            else if (IsAttackCode(sh.code)) sh.color = Look::kShooterFire;
                            for (const Projectile& p : w.projectiles)
                                if (p.generation >= -1 && p.startZ == m.z && p.startY == s.sy + a && p.startX == s.sx + b)
                                    sh.color = Look::kShooterFire;
                        }
                        sh.part = true;
                        sh.joins = uint8_t((shows(a - 1, b) ? Shape::kJoinTop : 0) | (shows(a, b + 1) ? Shape::kJoinRight : 0) |
                                           (shows(a + 1, b) ? Shape::kJoinBottom : 0) | (shows(a, b - 1) ? Shape::kJoinLeft : 0));
                        f.sprites.push_back(sh);
                    }
            }
        }
    }

    // The story in the window of the player in control.
    const StoryNow story = g.CurrentStory();
    if (story.on && size_t(story.window) == window)
    {
        f.story.on = true;
        f.story.text = story.text;
        f.story.typed = story.typed;
        f.story.done = story.done;
        f.story.mood = story.mood;
        f.story.poseMs = story.ms;
    }

    // Effects.
    for (const Particle& p : particles_)
    {
        if (p.window != window || now < p.start || now >= p.start + p.life) continue;
        const float t = float((now - p.start) / 1000.0), age = float((now - p.start) / p.life);
        Shape sh;
        const float cx = p.x + p.vx * t, cy = p.y + p.vy * t + 0.5f * p.gravity * t * t;
        const float size = p.ghost ? p.size : p.size * (1 - 0.4f * age);
        sh.x = cx - size / 2;
        sh.y = cy - size / 2;
        sh.w = sh.h = size;
        sh.color = p.color;
        sh.alpha = p.ghost ? 0.45f * (1 - age) : 1 - age * age;
        f.fx.push_back(sh);
    }
    for (const Ring& r : rings_)
    {
        if (r.window != window || now < r.start || now >= r.start + r.life) continue;
        const float t = float((now - r.start) / r.life), e = EaseOut(t);
        const float size = r.from + (r.to - r.from) * e, half = size / 2;
        const float alpha = r.filled ? 0.85f * (1 - t) : 1 - t;
        if (r.filled)
        {
            Shape sh;
            sh.x = r.cx - half;
            sh.y = r.cy - half;
            sh.w = sh.h = size;
            sh.color = r.color;
            sh.alpha = alpha;
            f.fx.push_back(sh);
            continue;
        }
        const float th = r.thick;
        const Shape bars[4] = {
            {r.cx - half, r.cy - half, size, th, r.color, alpha},
            {r.cx - half, r.cy + half - th, size, th, r.color, alpha},
            {r.cx - half, r.cy - half + th, th, size - 2 * th, r.color, alpha},
            {r.cx + half - th, r.cy - half + th, th, size - 2 * th, r.color, alpha},
        };
        for (const Shape& b : bars) f.fx.push_back(b);
    }
    return f;
}

void Animator::GoalRing(const Game& g, size_t window, int x, int y, double now)
{
    const Rgb c = g.Color(Tile::PlayerActive);
    const float sizes[2][2] = {{1.0f, 4.2f}, {1.0f, 2.4f}};
    const double lives[2] = {520, 380};
    for (int i = 0; i < 2; ++i)
    {
        Ring r;
        r.window = window;
        r.cx = x + 0.5f;
        r.cy = y + 0.5f;
        r.from = sizes[i][0];
        r.to = sizes[i][1];
        r.thick = i ? 0.12f : 0.18f;
        r.color = c;
        r.start = now;
        r.life = lives[i];
        rings_.push_back(r);
    }
    busyUntil_ = std::max(busyUntil_, now + 520);
}

bool Animator::Busy(double now) const { return shimmer_ || now < busyUntil_; }

