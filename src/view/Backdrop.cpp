// The back wall's decoration, made from the level (MakeBackdrop in Look.h): pure, the same for the same
// grid and seed, so a level keeps its look every time it is played.
#include "Look.h"

#include "sim/Rules.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>

namespace
{
// The backdrop's own dice: the rules never see them.
struct Dice
{
    uint64_t s;
    explicit Dice(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ULL + 0x632BE59BD9B4E019ULL)
    {
        if (s == 0) s = 1;
        for (int k = 0; k < 4; ++k) Bits();
    }
    uint64_t Bits()
    {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        return s;
    }
    float Next() { return float((Bits() >> 40) & 0xFFFFFF) / float(0x1000000); }
    int Below(int n) { return n <= 1 ? 0 : std::min(n - 1, int(Next() * float(n))); }
};

// A wall a pipe is fixed to, the ground a skirting board stands on.
bool Anchor(int code) { return code == Tile::Wall || code == Tile::Edge; }

// The back wall shows: nothing stands in the cell, or only something that moves (a player, an enemy, a
// beam) or a trail.
bool Open(int code)
{
    return code == Tile::Empty || code == Tile::PlayerTrail || code == Tile::EnemyTrail || code == Tile::PlayerActive ||
           code == Tile::PlayerWaiting || (code >= Tile::BeamWarn1 && code <= Tile::BeamWarn3) || IsEnemyTile(code) ||
           IsEnemyCode(code);
}

// Codes whose colour is an accent of the level: what the player meets and uses.
bool Colourful(int code)
{
    return (code >= Tile::KeyFirst && code <= Tile::KeyLast) || (code >= Tile::DoorFirst && code <= Tile::DoorLast) ||
           IsPortal(code) || (code >= Tile::SwitchFirst && code <= Tile::SwitchDoorLast) ||
           (code >= Tile::LedFirst && code <= Tile::LedLast) || (code >= Tile::LedLitFirst && code <= Tile::LedLitLast) ||
           (code >= Tile::LaserFirst && code <= Tile::LaserLast) || code == Tile::DeathBlock || IsEnemyTile(code) ||
           code == Tile::PlayerActive || code == Tile::PlayerWaiting;
}

// The level's own colours, the most frequent first (at most three); greys are none.
std::vector<Rgb> Accents(const Grid& grid, const std::function<Rgb(int)>& color)
{
    std::vector<Rgb> seen;
    std::vector<int> count;
    for (const auto& row : grid)
        for (int code : row)
        {
            if (!Colourful(code)) continue;
            const Rgb c = color(code);
            if (std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b}) < 50) continue;
            const auto at = std::find(seen.begin(), seen.end(), c);
            if (at == seen.end())
            {
                seen.push_back(c);
                count.push_back(1);
            }
            else ++count[size_t(at - seen.begin())];
        }
    std::vector<size_t> order(seen.size());
    for (size_t k = 0; k < order.size(); ++k) order[k] = k;
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return count[a] > count[b]; });
    std::vector<Rgb> out;
    for (size_t k = 0; k < order.size() && out.size() < 3; ++k) out.push_back(seen[order[k]]);
    if (out.empty()) out.push_back(color(Tile::PlayerActive));
    return out;
}
}  // namespace

std::vector<BackTile> MakeBackdrop(const Grid& grid, uint64_t seed, const std::function<Rgb(int)>& color)
{
    std::vector<BackTile> b(size_t(kGrid * kGrid));
    const auto in = [](int y, int x) { return x >= 0 && y >= 0 && x < kGrid && y < kGrid; };
    const auto code = [&](int y, int x) { return grid[size_t(y)][size_t(x)]; };
    const auto open = [&](int y, int x) { return in(y, x) && Open(code(y, x)); };
    const auto anchor = [&](int y, int x) { return in(y, x) && Anchor(code(y, x)); };
    const auto at = [&](int y, int x) -> BackTile& { return b[size_t(y * kGrid + x)]; };
    if (grid.size() != size_t(kGrid)) return b;
    Dice d(seed);
    const std::vector<Rgb> accents = Accents(grid, color);
    int used = 0;  // decorations so far: each takes the next accent
    const auto nextAccent = [&] { return accents[size_t(used++) % accents.size()]; };

    int openCells = 0;
    for (int y = 0; y < kGrid; ++y)
        for (int x = 0; x < kGrid; ++x)
            if (open(y, x))
            {
                ++openCells;
                at(y, x).base = anchor(y + 1, x);
            }

    // Pipes from wall to wall: runs of open cells with a wall at both ends, a few rows (columns) apart.
    struct Run
    {
        int line, from, to;
    };
    const auto placePipes = [&](bool across, int want) {
        std::vector<Run> runs;
        for (int line = 0; line < kGrid; ++line)
        {
            int k = 0;
            while (k < kGrid)
            {
                const auto cellOpen = [&](int p) { return across ? open(line, p) : open(p, line); };
                const auto cellAnchor = [&](int p) { return across ? anchor(line, p) : anchor(p, line); };
                if (!cellOpen(k))
                {
                    ++k;
                    continue;
                }
                const int from = k;
                bool baseIn = false;
                while (k < kGrid && cellOpen(k))
                {
                    baseIn = baseIn || (across && at(line, k).base);
                    ++k;
                }
                const int to = k - 1;
                if (to - from + 1 >= 4 && cellAnchor(from - 1) && cellAnchor(to + 1) && !baseIn) runs.push_back({line, from, to});
            }
        }
        std::vector<int> lines;
        for (int placed = 0; placed < want && !runs.empty();)
        {
            const size_t pick = size_t(d.Below(int(runs.size())));
            const Run r = runs[pick];
            runs.erase(runs.begin() + std::ptrdiff_t(pick));
            bool near = false;
            for (int l : lines) near = near || std::abs(l - r.line) < 3;
            if (near) continue;
            lines.push_back(r.line);
            const Rgb accent = nextAccent();
            for (int p = r.from; p <= r.to; ++p)
            {
                BackTile& t = across ? at(r.line, p) : at(p, r.line);
                t.pipe |= across ? BackTile::kAcross : BackTile::kDown;
                if (p == r.from) t.pipe |= across ? BackTile::kWallLeft : BackTile::kWallUp;
                if (p == r.to) t.pipe |= across ? BackTile::kWallRight : BackTile::kWallDown;
                t.accent = accent;
            }
            BackTile& mid = across ? at(r.line, (r.from + r.to) / 2) : at((r.from + r.to) / 2, r.line);
            mid.lamp = true;
            ++placed;
        }
    };
    placePipes(true, std::clamp(openCells / 200, 1, 2));
    placePipes(false, std::clamp(openCells / 260, 1, 2));

    // Panels over a few cells, in open space: nothing but open wall around them.
    const int sizes[6][2] = {{2, 2}, {3, 2}, {2, 3}, {3, 3}, {4, 2}, {2, 4}};
    const int want = std::clamp(openCells / 90, 1, 5);
    for (int tries = 0, placed = 0; tries < 400 && placed < want; ++tries)
    {
        const int* sz = sizes[d.Below(6)];
        const int w = sz[0], h = sz[1];
        const int x0 = 1 + d.Below(kGrid - w - 1), y0 = 1 + d.Below(kGrid - h - 1);
        bool ok = true;
        for (int y = y0 - 1; ok && y <= y0 + h; ++y)
            for (int x = x0 - 1; ok && x <= x0 + w; ++x)
            {
                const bool inside = y >= y0 && y < y0 + h && x >= x0 && x < x0 + w;
                ok = open(y, x) && !(at(y, x).panel & BackTile::kIn) && (!inside || (!at(y, x).base && !at(y, x).pipe));
            }
        if (!ok) continue;
        const Rgb accent = nextAccent();
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x)
            {
                BackTile& t = at(y, x);
                t.panel = BackTile::kIn;
                if (x == x0) t.panel |= BackTile::kLeft;
                if (x == x0 + w - 1) t.panel |= BackTile::kRight;
                if (y == y0) t.panel |= BackTile::kTop;
                if (y == y0 + h - 1) t.panel |= BackTile::kBottom;
                t.accent = accent;
            }
        at(y0, x0 + w - 1).lamp = true;
        ++placed;
    }

    // Every other open tile: a shade and a pattern of its own; cracks low on the wall, vents beside walls.
    for (int y = 0; y < kGrid; ++y)
        for (int x = 0; x < kGrid; ++x)
        {
            if (!open(y, x)) continue;
            BackTile& t = at(y, x);
            const float tone = d.Next(), kind = d.Next();
            t.tone = uint8_t(tone < 0.55f ? 0 : tone < 0.85f ? 1 : tone < 0.97f ? 2 : 3);
            if (t.panel || t.pipe) continue;
            if (t.base) t.pattern = kind < 0.14f ? BackTile::Crack : kind < 0.2f ? BackTile::Bolts : BackTile::Plain;
            else if (anchor(y, x - 1) || anchor(y, x + 1)) t.pattern = kind < 0.12f ? BackTile::Vent : kind < 0.18f ? BackTile::Bolts : BackTile::Plain;
            else
                t.pattern = kind < 0.07f   ? BackTile::Split
                            : kind < 0.13f ? BackTile::Bolts
                            : kind < 0.17f ? BackTile::Vent
                            : kind < 0.2f  ? BackTile::Crack
                                           : BackTile::Plain;
            if (!t.lamp && t.pattern == BackTile::Bolts && d.Next() < 0.2f)
            {
                t.lamp = true;  // now and then a light among the bolts
                t.accent = accents[size_t(d.Below(int(accents.size())))];
            }
        }
    return b;
}
