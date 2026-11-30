// The picture harness: draws, with the game's own drawing code and without a window, the menu
// panels, the first frame of every level, the window layout of every multi-screen level, the
// transitions, a death and the win screen. Each picture goes to <out>/frame_<name>.png and its
// FNV-1a hash to <out>/frame_hashes.txt; problems go to <out>/harness_report.txt.
//
//   build\tools\render_frames.exe [--data DIR] [--out DIR]     (tools\run_harness.ps1 builds and runs it)
//
// Everything runs on fixed seeds, so an unchanged tree draws the same pictures; check_baseline.ps1
// compares the hashes with tests\baseline. GDI text is the same on this machine only.
#define GEORUSH_HEADLESS
#include "../src/platform/main.cpp"

#include <cstdarg>
#include <cstring>

namespace
{
void HandleEvents()
{
    for (const GameEvent& e : g_game.TakeEvents())
        if (e.kind == GameEvent::Cleared) MenuLevelCleared(e.cleared);
}

void StopGame() { g_game.Stop(); }

constexpr uint64_t kSeed = 2021;
constexpr int kCell = 20;                       // level pictures: 24 x 20 = 480 pixels square
constexpr int kDeskW = 1920, kDeskH = 1080;     // the screen the layout pictures assume
const SIZE kFrame = {16, 39};                   // a Windows 10 frame around a client area

fs::path g_out;
std::vector<std::string> g_hashes, g_problems;
int g_pictures = 0;

void Problem(const char* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_problems.push_back(buf);
    std::fprintf(stderr, "problem: %s\n", buf);
}

uint64_t HashSurface(const Surface& s)
{
    uint64_t h = 1469598103934665603ULL;
    auto mix = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i)
        {
            h ^= (v >> (i * 8)) & 0xFF;
            h *= 1099511628211ULL;
        }
    };
    mix(uint32_t(s.w));
    mix(uint32_t(s.h));
    for (size_t i = 0; i < size_t(s.w) * size_t(s.h); ++i) mix(s.px[i] & 0xFFFFFF);
    return h;
}

void Keep(const Surface& s, const std::string& name)
{
    GdiFlush();
    const std::string file = "frame_" + name + ".png";
    if (!SavePng(s, g_out / file)) Problem("%s could not be written", file.c_str());
    char line[160];
    std::snprintf(line, sizeof line, "%016llx  %s", (unsigned long long)HashSurface(s), file.c_str());
    g_hashes.push_back(line);
    ++g_pictures;
}

void KeepGrid(const Grid& grid, const std::string& name)
{
    GameWin win;
    DrawGrid(win, grid, kGrid * kCell, kGrid * kCell);
    Keep(win.surf, name);
}

// Every window the game shows right now, one picture each.
void KeepView(const std::string& name)
{
    const GameView v = g_game.View();
    if (v.layout == GameView::None)
    {
        Problem("%s: the game shows nothing", name.c_str());
        return;
    }
    if (v.grids.size() == 1)
    {
        KeepGrid(*v.grids[0], name);
        return;
    }
    for (size_t i = 0; i < v.grids.size(); ++i) KeepGrid(*v.grids[i], name + "_s" + std::to_string(i));
}

bool RunUntil(const char* phase, double maxMs = 20000)
{
    for (double t = 0; t < maxMs; t += 16)
    {
        if (std::strcmp(g_game.PhaseName(), phase) == 0) return true;
        g_game.Update(16);
        HandleEvents();
    }
    return std::strcmp(g_game.PhaseName(), phase) == 0;
}

void Advance(double ms)
{
    for (double t = 0; t < ms; t += 16)
    {
        g_game.Update(std::min(16.0, ms - t));
        HandleEvents();
    }
}

// ---------------------------------------------------------------- the menu

void ResetMenu()
{
    g_game.Stop();
    g_game.legacy = false;
    MenuState& m = g_menu;
    m.panel = PanelNone;
    m.log = Texts::kLogIntro;
    m.volume = 50;
    m.pressed = -1;
    m.scroll = 0;
    m.toBottom = false;
    m.shuffled = false;
    m.shuffleAcc = 0;
    g_menuRng.SetSeed(int64_t(kSeed));
}

void KeepMenu(const std::string& name, float scale = 1.0f)
{
    Surface s;
    DrawMenu(s, int(584 * scale), int(361 * scale), scale);  // the 600 x 400 window's client area
    Keep(s, "menu_" + name);
}

void MenuPictures()
{
    ResetMenu();
    KeepMenu("closed");
    g_menu.panel = PanelStart;
    g_menu.toBottom = true;
    KeepMenu("game");
    g_menu.panel = PanelOptions;
    KeepMenu("options_recommended");
    g_game.legacy = true;
    g_menu.volume = 73;
    KeepMenu("options_legacy");
    g_game.legacy = false;
    g_menu.panel = PanelAbout;
    KeepMenu("about");
    KeepMenu("about_x150", 1.5f);

    // The log after a few levels of a real run, scrolled to its end.
    ResetMenu();
    g_game.Init(g_content, kSeed);
    MenuStartMode(GameMode::Normal);
    for (int level = 0; level < 3; ++level)
    {
        if (!RunUntil("playing")) { Problem("menu log: level %d never started", level + 1); break; }
        for (int guard = 0; guard < 8 && g_game.Playing(); ++guard)
        {
            AutopilotDrop(Tile::Goal);
            Advance(Game::kGravityMs);
        }
    }
    g_menu.panel = PanelStart;
    g_menu.toBottom = true;
    KeepMenu("game_log");

    // The secret mode: scrambled texts while it runs, the title in its own font in the last level.
    ResetMenu();
    g_game.Init(g_content, kSeed);
    if (!g_game.StartAt(GameMode::Secret, "Extra3")) Problem("menu: Extra3 cannot be started");
    RunUntil("playing");
    if (g_game.Item() != 3 || !g_game.Special()) Problem("menu: Extra3 is not the secret finale (item %d)", g_game.Item());
    MenuTick(16);
    g_menu.panel = PanelAbout;
    KeepMenu("secret_finale");
    LevelCleared farewell;
    farewell.finish = farewell.secret = true;
    g_game.Stop();
    MenuTick(16);
    MenuLevelCleared(farewell);
    g_menu.panel = PanelStart;
    g_menu.scroll = 0;
    g_menu.toBottom = false;
    KeepMenu("secret_farewell");
    ResetMenu();
}

// ---------------------------------------------------------------- levels

// The desktop the windows of a multi-screen level stand on, drawn with the game's own placement.
void KeepLayout(const std::string& name)
{
    const GameView v = g_game.View();
    int client = 0;
    const std::vector<RECT> place = MultiPlacement(v, kDeskW, kDeskH, kFrame, client);
    Surface desk;
    desk.Ensure(kDeskW, kDeskH);
    desk.FillRect(0, 0, kDeskW, kDeskH, Surface::Pack(32, 44, 64));
    for (size_t i = 0; i < place.size() && i < v.grids.size(); ++i)
    {
        const RECT& r = place[i];
        desk.FillRect(r.left, r.top, r.right, r.bottom, Surface::Pack(205, 205, 205));
        desk.FillRect(r.left, r.top, r.right, r.top + kFrame.cy - kFrame.cx / 2, Surface::Pack(255, 255, 255));
        GameWin win;
        DrawGrid(win, *v.grids[i], client, client);
        const int x0 = r.left + kFrame.cx / 2, y0 = r.top + kFrame.cy - kFrame.cx / 2;
        for (int y = 0; y < client; ++y)
            for (int x = 0; x < client; ++x)
            {
                const int dx = x0 + x, dy = y0 + y;
                if (dx < 0 || dy < 0 || dx >= kDeskW || dy >= kDeskH) continue;
                desk.px[size_t(dy) * kDeskW + size_t(dx)] = win.surf.px[size_t(y) * size_t(client) + size_t(x)];
            }
        if (r.left < 0 || r.top < 0 || r.right > kDeskW || r.bottom > kDeskH)
            Problem("layout %s: window %zu leaves a %dx%d screen", name.c_str(), i, kDeskW, kDeskH);
    }
    Keep(desk, "layout_" + name);
}

void LevelPictures()
{
    for (const auto& entry : g_content.levels)
    {
        const Level& level = entry.second;
        g_game.Init(g_content, kSeed);
        if (!g_game.StartAt(GameMode::Test, level.name) || !RunUntil("playing"))
        {
            Problem("level %s never reaches play", level.name.c_str());
            continue;
        }
        KeepView("level_" + level.name);
        if (level.Multi()) KeepLayout(level.name);
    }
    // The time stop recolours the board (doors, switches, walls of light).
    for (const char* name : {"ButtonsAndDoors", "BeamingAway"})
    {
        g_game.Init(g_content, kSeed);
        if (!g_game.StartAt(GameMode::Test, name) || !RunUntil("playing")) { Problem("time stop: %s", name); continue; }
        World& w = g_game.MutableWorld();
        w.timeStopAble = true;
        g_game.Key(GameKey::TimeStop);
        if (w.timeStop <= 0) Problem("time stop: %s did not stop time", name);
        KeepView(std::string("timestop_") + name);
    }
}

// ---------------------------------------------------------------- transitions, death, win

void FlowPictures()
{
    // The start of a run: wipe from the loading screen, the number, the reveal, the first frame.
    g_game.Init(g_content, kSeed);
    g_game.Start(GameMode::Normal);
    KeepView("start_00_wipe");
    Advance(400);
    KeepView("start_01_wipe_mid");
    if (RunUntil("number-show")) KeepView("start_02_number");
    else Problem("start: no number screen");
    if (RunUntil("reveal")) { Advance(500); KeepView("start_03_reveal"); }
    else Problem("start: no reveal");
    if (RunUntil("playing")) KeepView("start_04_play");
    else Problem("start: never plays");

    // From one level to the next: the wipe over the board and the number 2.
    for (int guard = 0; guard < 8 && g_game.Playing(); ++guard)
    {
        AutopilotDrop(Tile::Goal);
        Advance(Game::kGravityMs / 3);
    }
    if (RunUntil("wipe")) { Advance(300); KeepView("next_00_wipe"); }
    else Problem("next: no wipe");
    if (RunUntil("number-show")) KeepView("next_01_number");
    else Problem("next: no number screen");

    // A death: the square grows from where the player fell, then the level starts over.
    if (!RunUntil("playing")) Problem("death: never plays");
    AutopilotDrop(Tile::DeathBlock);
    if (RunUntil("dying", Game::kGravityMs * 2))
    {
        Advance(Game::kDeathStepMs * 6);
        KeepView("death_06");
        Advance(Game::kDeathStepMs * 14);
        KeepView("death_20");
        if (RunUntil("playing", 1000)) KeepView("death_after");
        else Problem("death: the level does not start over");
    }
    else Problem("death: the player did not die");

    // The win screen: the word, the cleared levels, the deaths.
    g_game.Init(g_content, kSeed);
    g_game.Start(GameMode::Normal);
    const int levels = int(g_game.ModeLevels().size());
    for (int i = 0; i < levels; ++i)
    {
        if (!RunUntil("playing")) { Problem("win: level %d never plays", i + 1); return; }
        for (int guard = 0; guard < 8 && g_game.Playing(); ++guard)
        {
            AutopilotDrop(Tile::Goal);
            Advance(Game::kGravityMs);
        }
    }
    if (!RunUntil("win")) { Problem("win: no win screen"); return; }
    Advance(Game::kWinPhaseMs / 2);
    KeepView("win_0_word");
    Advance(Game::kWinPhaseMs);
    KeepView("win_1_word_inverted");
    Advance(Game::kWinPhaseMs * 9);
    KeepView("win_2_levels");
    Advance(Game::kWinPhaseMs * 5);
    KeepView("win_3_deaths");
    g_game.Stop();
}

void WriteText(const fs::path& path, const std::string& text)
{
    if (FILE* f = _wfopen(path.c_str(), L"wb"))
    {
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
    }
}
}  // namespace

int wmain(int argc, wchar_t** argv)
{
    std::wstring data, out = L"build\\harness";
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring a = argv[i];
        if (a == L"--data" && i + 1 < argc) data = argv[++i];
        else if (a == L"--out" && i + 1 < argc) out = argv[++i];
    }
    g_inst = GetModuleHandleW(nullptr);
    g_dataDir = FindDataDir(data);
    std::vector<Finding> findings;
    if (!LoadContent(Narrow(g_dataDir), g_content, findings))
    {
        std::fprintf(stderr, "the content in %s has errors (GeoRush.exe --check-data lists them)\n", Narrow(g_dataDir).c_str());
        return 2;
    }
    g_out = fs::absolute(out);
    fs::create_directories(g_out);
    for (const auto& e : fs::directory_iterator(g_out))
        if (e.path().extension() == L".png") fs::remove(e.path());
    LoadMenuFont();

    MenuPictures();
    LevelPictures();
    FlowPictures();

    std::sort(g_hashes.begin(), g_hashes.end(),
              [](const std::string& a, const std::string& b) { return a.substr(18) < b.substr(18); });
    std::string list;
    for (const std::string& h : g_hashes) list += h + "\n";
    WriteText(g_out / L"frame_hashes.txt", list);
    std::string report = "GeoRush picture harness\n";
    report += std::to_string(g_pictures) + " picture(s), " + std::to_string(g_content.levels.size()) + " level(s)\n";
    for (const std::string& p : g_problems) report += "PROBLEM: " + p + "\n";
    report += g_problems.empty() ? "RESULT: OK\n" : "RESULT: FAILED\n";
    WriteText(g_out / L"harness_report.txt", report);
    std::printf("%s", report.c_str());
    return g_problems.empty() ? 0 : 1;
}
