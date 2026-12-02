// The shipped content loads without an error, and every array in it is the array the original
// .ser file held (checksums written by tools/convert_ser.py from the .ser files themselves).
#include "Test.h"
#include "sim/Content.h"

#include <fstream>
#include <map>
#include <sstream>

namespace
{
struct Fnv
{
    uint64_t h = 0xcbf29ce484222325ULL;
    void Feed(int v)
    {
        const uint32_t u = uint32_t(v);
        for (int i = 0; i < 4; ++i) { h ^= (u >> (8 * i)) & 0xFF; h *= 0x100000001b3ULL; }
    }
    void Flat(const Grid& g)  // a grid that was one flat int[] in the original
    {
        size_t n = 0;
        for (const auto& r : g) n += r.size();
        Feed(int(n));
        for (const auto& r : g)
            for (int v : r) Feed(v);
    }
    std::string Hex() const { char b[20]; std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h); return b; }
};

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
}  // namespace

TEST(content_shipped_data_loads_without_errors)
{
    Content c;
    std::vector<Finding> findings;
    const bool ok = LoadContent(RepoPath("data"), c, findings);
    CHECK(ok);
    for (const Finding& f : findings)
        if (f.severity == Finding::Error) std::printf("    error %s: %s\n", f.file.c_str(), f.text.c_str());
    CHECK_EQ(int(c.levels.size()), 40);  // the 38 of the campaigns, the loading screen and LedLights (LED fields, outside the campaigns)
    CHECK_EQ(int(c.enemies.size()), 15);
    CHECK_EQ(int(c.attacks.size()), 23);
    CHECK_EQ(int(c.campaign.normal.size()), 20);
    CHECK_EQ(int(c.campaign.challenge.size()), 15);
    CHECK_EQ(int(c.campaign.secret.size()), 3);
}

TEST(content_matches_the_original_ser_arrays)
{
    const Content& c = Shipped();
    std::ifstream in(RepoPath("tests/fixtures/ser_checksums.txt"));
    CHECK(bool(in));
    std::string key, want;
    int checked = 0;
    while (in >> key >> want)
    {
        Fnv f;
        const std::string kind = key.substr(0, key.find('/')), name = key.substr(key.find('/') + 1);
        if (kind == "level")
        {
            const Level* lv = c.FindLevel(name);
            CHECK(lv != nullptr);
            if (!lv) continue;
            if (lv->Multi()) f.Feed(int(lv->screens.size()));
            for (const Screen& s : lv->screens) f.Flat(s.grid);
        }
        else if (kind == "enemy")
        {
            const EnemyDef* e = nullptr;
            for (const EnemyDef& d : c.enemies)
                if (d.name == name) e = &d;
            CHECK(e != nullptr);
            if (!e) continue;
            f.Feed(int(e->anims.size()));
            for (const EnemyAnim& a : e->anims)
            {
                f.Feed(int(a.frames.size()));
                for (const Grid& g : a.frames)
                {
                    f.Feed(int(g.size()));
                    for (const auto& row : g)
                    {
                        f.Feed(int(row.size()));
                        for (int v : row) f.Feed(v);
                    }
                }
            }
        }
        else
        {
            const Screens& s = c.screens;
            static const char* digits[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"};
            const Grid* g = nullptr;
            if (name == "Win") g = &s.win;
            if (name == "Death") g = &s.death;
            if (name == "LvL") g = &s.levelsCleared;
            if (name == "GG") g = &s.gg;
            for (int d = 0; d < 10; ++d)
            {
                if (name == std::string(digits[d]) + "Solo") g = &s.digitsLarge[d];
                if (name == std::string(digits[d]) + "Smoll") g = &s.digitsSmall[d];
            }
            CHECK(g != nullptr);
            if (!g) continue;
            f.Flat(*g);
        }
        if (f.Hex() != want) std::printf("    checksum differs: %s\n", key.c_str());
        CHECK_EQ(f.Hex(), want);
        ++checked;
    }
    CHECK_EQ(checked, 77);
}

TEST(content_mirror_of_is_the_mirrored_source)
{
    const Content& c = Shipped();
    const EnemyDef* eye = c.FindEnemy(-13);
    const EnemyDef* eyeR = c.FindEnemy(-14);
    CHECK(eye && eyeR);
    if (!eye || !eyeR) return;
    const Grid& a = eye->anims[0].frames[0];
    const Grid& b = eyeR->anims[0].frames[0];
    for (size_t y = 0; y < a.size(); ++y)
        for (size_t x = 0; x < a[y].size(); ++x) CHECK_EQ(b[y][x], a[y][a[y].size() - 1 - x]);
    CHECK_EQ(eyeR->mirrored[0][0][0][0], a[0][0]);
}

TEST(content_reports_broken_files_with_their_place)
{
    Content c;
    std::vector<Finding> f;
    CHECK(!LoadContent(RepoPath("tests/fixtures/broken_data"), c, f));
    bool grid = false, enemy = false, portal = false;
    for (const Finding& x : f)
    {
        if (x.file == "levels/Bad.json" && x.text.find("has 23 cells") != std::string::npos) grid = true;
        if (x.file == "levels/Ghost.json" && x.text.find("enemy code -42") != std::string::npos && x.x == 3 && x.y == 2) enemy = true;
        // A warning about one cell names it, so the editor's "Zeigen" can point there.
        if (x.file == "levels/Ghost.json" && x.text.find("portal 30 appears 1 times") != std::string::npos && x.screen == 0 &&
            x.x == 5 && x.y == 7)
            portal = true;
    }
    CHECK(grid);
    CHECK(enemy);
    CHECK(portal);
}

// What a figure can do is the game's to say: every move but the projectiles' own (boxes, rain), the
// diagonals too; the check names them, so Levelwerk's moveset follows the game.
TEST(content_the_check_names_the_moves_of_a_figure)
{
    for (const char* m : {"Frozen", "Idle", "LEFT", "RIGHT", "UP", "DOWN", "UPLEFT", "UPRIGHT", "DOWNLEFT", "DOWNRIGHT", "JustMove",
                          "JustMoveUP", "JustMoveDOWN", "BigJump", "NoHover", "Stop"})
    {
        MoveKind k;
        CHECK(MoveFromName(m, k));
        CHECK(IsEnemyMove(k));
    }
    for (const char* m : {"SmallBox", "MediumBox", "LargeBox", "Rain"})
    {
        MoveKind k;
        CHECK(MoveFromName(m, k));
        CHECK(!IsEnemyMove(k));
    }
    const std::string json = FindingsJson({});
    CHECK(json.find("\"enemy_moves\": [\"Frozen\", \"Idle\"") != std::string::npos);
    CHECK(json.find("\"UPRIGHT\"") != std::string::npos);
    CHECK(json.find("\"Rain\"") == std::string::npos);
}
