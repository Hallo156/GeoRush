// The port against the original: every reference run in tests/golden (recorded from the Java game by
// tools/java_traces.ps1) is replayed input by input, and after every input the state hash must match.
#include "Test.h"
#include "sim/Content.h"
#include "sim/World.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
bool ToInput(const std::string& t, Input& in, int& arg)
{
    arg = 0;
    if (t == "R") in = Input::Right;
    else if (t == "L") in = Input::Left;
    else if (t == "U") in = Input::Up;
    else if (t == "D") in = Input::Down;
    else if (t == "H") in = Input::Hover;
    else if (t == "N") in = Input::NextForward;
    else if (t == "P") in = Input::NextBack;
    else if (t == "F") in = Input::TimeStop;
    else if (t.size() == 2 && t[0] == 'S') { in = Input::Switch; arg = t[1] - '0'; }
    else return false;
    return true;
}

std::string Hex(uint64_t h)
{
    char b[20];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}

struct Totals { int files = 0, runs = 0, steps = 0, failedRuns = 0; };

void ReplayFile(const Content& content, const fs::path& path, Totals& t)
{
    std::ifstream in(path);
    std::string line, levelName, mode;
    int index = 0;
    ++t.files;
    World w;
    bool runOk = false, inRun = false;
    int step = 0;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string head;
        ss >> head;
        if (head == "level")
        {
            std::string k;
            ss >> levelName >> k >> mode >> k >> index;
            continue;
        }
        if (head == "run")
        {
            long long seed = 0;
            int timeStopAble = 0;
            std::string k;
            ss >> k >> seed >> k >> timeStopAble;
            const Level* lv = content.FindLevel(levelName);
            CHECK(lv != nullptr);
            if (!lv) return;
            w = World();
            w.special = mode == "secret";
            w.timeStopAble = timeStopAble != 0;
            w.modeItem = index;
            w.rngAttack.SetSeed(seed * 2 + 1);
            w.rngEnemy.SetSeed(seed * 2 + 2);
            w.Load(content, *lv);
            inRun = true;
            runOk = true;
            step = 0;
            ++t.runs;
            continue;
        }
        if (!inRun) continue;
        if (head == "end") { inRun = false; if (!runOk) ++t.failedRuns; continue; }
        std::string want;
        ss >> want;
        if (!runOk) continue;
        bool anim = false;
        if (head != "init")
        {
            Input inp;
            int arg;
            if (!ToInput(head, inp, arg)) { CHECK(false); runOk = false; continue; }
            const WorldSignals s = w.Apply(inp, arg);
            if (w.deathAnimation && !s.gameOver)
            {
                w.deathAnimation = false;
                w.ResetLevel();
            }
            anim = s.levelComplete || s.secretExit || s.secretEntered;
            ++step;
            ++t.steps;
        }
        const std::string got = Hex(w.StateHash(anim));
        if (got != want)
        {
            std::printf("    %s: run ends at step %d (%s): want %s got %s\n", path.filename().u8string().c_str(), step,
                        head.c_str(), want.c_str(), got.c_str());
            runOk = false;
        }
    }
}
}  // namespace

TEST(trace_port_follows_every_reference_run)
{
    Content content;
    std::vector<Finding> findings;
    CHECK(LoadContent(RepoPath("data"), content, findings));
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(fs::u8path(RepoPath("tests/golden"))))
        if (e.path().extension() == ".trace") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    CHECK(!files.empty());
    Totals t;
    for (const fs::path& p : files) ReplayFile(content, p, t);
    std::printf("    reference runs: %d files, %d runs, %d inputs, %d run(s) differ\n", t.files, t.runs, t.steps, t.failedRuns);
    CHECK_EQ(t.failedRuns, 0);
}
