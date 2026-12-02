// The picture harness: draws, with the game's own drawing code and look and without a window, the menu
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
#include <functional>

namespace
{
void HandleEvents()
{
    for (const GameEvent& e : g_game.TakeEvents())
        if (e.kind == GameEvent::Cleared)
        {
            RecordCleared(g_save, e.cleared);  // as the game does; the harness never writes the save
            MenuLevelCleared(e.cleared);
        }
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

// What window `index` of the game shows now, once what started with the last change has settled: a
// look that sees the game as it is, a second later (scanners, the wall's decoration and the goals at
// that time, the same in every run).
FrameLook Settled(size_t index)
{
    Animator look;
    look.Observe(g_game, 0);
    return look.Frame(g_game, index, 1000);
}

// Every window the game shows right now, one picture each, in the game's look.
void KeepView(const std::string& name)
{
    const GameView v = g_game.View();
    if (v.layout == GameView::None)
    {
        Problem("%s: the game shows nothing", name.c_str());
        return;
    }
    for (size_t i = 0; i < v.grids.size(); ++i)
    {
        GameWin win;
        DrawLook(win, Settled(i), kGrid * kCell, kGrid * kCell);
        Keep(win.surf, v.grids.size() == 1 ? name : name + "_s" + std::to_string(i));
    }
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
    m.panel = PanelPlay;
    m.levelsMode = GameMode::Normal;
    m.log = Texts::kLogIntro;
    m.volume = 50;
    m.dragging = false;
    m.scroll = 0;
    m.toBottom = false;
    m.shuffled = false;
    m.shuffleAcc = 0;
    m.hoverId = m.pressId = HitNone;
    m.hoverArg = m.pressArg = -1;
    m.clock = 0;
    m.hoverFrom = m.turnFrom = -1;
    m.hoverAt = m.turnAt = m.logAt = -1e9;
    m.logFrom = std::string::npos;
    m.splash = false;
    m.splashAt = -1e9;
    g_save = SaveState{};
    g_menuRng.SetSeed(int64_t(kSeed));
}

// A save in the middle of a run: the first levels of both modes cleared, the totals to match.
void DemoSave()
{
    g_save = SaveState{};
    const auto clear = [](GameMode mode, int count) {
        const auto& list = ModeList(mode);
        for (int i = 0; i < count && i < int(list.size()); ++i)
        {
            LevelCleared c;
            c.mode = mode;
            c.level = list[size_t(i)];
            c.item = i + 1;
            c.deathsDuring = (i * 7) % 4;
            c.movesDuring = 9 + (i * 13) % 31;
            RecordCleared(g_save, c);
        }
    };
    clear(GameMode::Normal, 7);
    clear(GameMode::Challenge, 2);
}

// The menu as it stands once what began has settled (a page change, a log entry typing itself).
void Settle()
{
    g_menu.hoverAt = g_menu.turnAt = g_menu.logAt = -1e9;
}

std::vector<uint32_t> MenuPixels()
{
    Surface s;
    DrawMenu(s, int(kW), int(kH), 1.0f);
    GdiFlush();
    return std::vector<uint32_t>(s.px, s.px + size_t(s.w) * size_t(s.h));
}

void KeepMenu(const std::string& name, float scale = 1.0f, bool settle = true)
{
    if (settle) Settle();
    Surface s;
    DrawMenu(s, int(kW * scale), int(kH * scale), scale);  // the window's client area at 96 dpi
    Keep(s, "menu_" + name);
}

// The menu's motion (DEV's menu survey, round 23): a page change pops in, a new log entry types itself,
// the figure before the name breathes, the stripes flow through the button under the mouse.
void MenuChecks()
{
    ResetMenu();
    DemoSave();
    g_menu.clock = 1000;
    const std::vector<uint32_t> play = MenuPixels();
    MenuOpen(PanelLevels);
    g_menu.clock = 1200;
    const std::vector<uint32_t> turning = MenuPixels();
    KeepMenu("turn_pop", 1.0f, false);
    g_menu.clock = 1600;
    const std::vector<uint32_t> turned = MenuPixels();
    Settle();
    const std::vector<uint32_t> levels = MenuPixels();
    if (turning == play || turning == levels) Problem("menu: a page change does not pop in");
    if (turned != levels) Problem("menu: a page change has not settled after 0.6 s");

    MenuOpen(PanelPlay);
    g_menu.clock = 5000;
    const std::string line = std::string(1, char(10)) + "A new line for the log." + std::string(1, char(10));
    MenuAppend(line);
    g_menu.clock = 5100;
    const std::vector<uint32_t> typing = MenuPixels();
    KeepMenu("log_typing", 1.0f, false);
    g_menu.clock = 9000;
    const std::vector<uint32_t> typed = MenuPixels();
    Settle();
    if (typing == typed) Problem("menu: a new log entry does not type itself");
    if (typed != MenuPixels()) Problem("menu: a new log entry is not all there after 4 s");

    g_menu.clock = 0;
    const std::vector<uint32_t> still = MenuPixels();
    g_menu.clock = 700;
    if (still == MenuPixels()) Problem("menu: the figure before the name stands still");

    // The stripes through LEVELS (24, 154 .. 196, 194) under the mouse move on.
    g_menu.hoverId = HitNav;
    g_menu.hoverArg = 1;
    g_menu.clock = 0;
    const std::vector<uint32_t> s0 = MenuPixels();
    KeepMenu("hover_nav", 1.0f, false);
    g_menu.clock = 233;
    const std::vector<uint32_t> s1 = MenuPixels();
    bool moved = false;
    for (int y = 156; y < 192 && !moved; ++y)
        for (int x = 60; x < 190 && !moved; ++x) moved = s0[size_t(y) * 760 + size_t(x)] != s1[size_t(y) * 760 + size_t(x)];
    if (!moved) Problem("menu: the stripes under the mouse do not flow");
    ResetMenu();
}

// The Einspiel before the menu (DEV's surveys, rounds 24 and 25): the card while it comes up, on the bell
// and fanned out, the menu popping in after it. It shows at start, ends by itself after Splash::kMs and
// on a key or a click, and the menu that follows is the menu; the front panel is the player's cube.
void SplashChecks()
{
    Surface s;
    const std::pair<double, const char*> beats[3] = {{900, "rise"}, {Sting::kBellMs, "bell"}, {2200, "fanned"}};
    for (const auto& b : beats)
    {
        DrawSplash(s, int(kW), int(kH), 1.0f, b.first);
        Keep(s, std::string("splash_") + b.second);
    }
    RECT mark{};
    DrawSplash(s, int(kW * 1.5f), int(kH * 1.5f), 1.5f, 2200, &mark);
    Keep(s, "splash_fanned_x150");
    // The front panel (canvas 146..366, 128..348 of the mark) below its visor is the player's cyan.
    {
        const float k = 132.0f * 1.5f / 199.0f;
        const int x = mark.left + int(99.9f * k), y = mark.top + int((45.44f + 0.8f * 105.6f) * k);
        const uint32_t p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
        if (Light(p) < 300 || (p & 0xFF) < 200 || ((p >> 16) & 0xFF) > 120) Problem("splash: the front panel is not the player's cyan");
        // The panels are blocks of the game (round 25): the front one's top face runs up and to the right,
        // lit cyan, half its depth (a ninth of its size) above its top edge, left of the panel behind it.
        const float size = 105.6f * k;
        const int fx = x - int(0.25f * size), fy = mark.top + int(45.44f * k) - int(0.05f * size + 0.5f);
        const uint32_t q = s.px[size_t(fy) * size_t(s.w) + size_t(fx)];
        if ((q & 0xFF) < 220 || ((q >> 16) & 0xFF) > 140) Problem("splash: the panels are not blocks with their faces up and to the right");
    }
    // The stripes of the panel behind on the right run up and to the right, as the depth does (DEV after
    // round 25): along "/" the pixels stay, along "\" they change. Its part right of the front block
    // (canvas 258..478 x 34..254, fanned out: mark x 101..206, y 0..106 at this size).
    {
        const float k = 132.0f * 1.5f / 199.0f;
        int slash = 0, backslash = 0;
        for (int y = mark.top + int(16 * k); y < mark.top + int(90 * k); ++y)
            for (int x = mark.left + int(169 * k); x < mark.left + int(197 * k); ++x)
            {
                const int c = Light(s.px[size_t(y) * size_t(s.w) + size_t(x)]);
                slash += std::abs(c - Light(s.px[size_t(y - 1) * size_t(s.w) + size_t(x + 1)])) > 30;
                backslash += std::abs(c - Light(s.px[size_t(y + 1) * size_t(s.w) + size_t(x + 1)])) > 30;
            }
        if (backslash < 40 || slash * 4 > backslash)
            Problem("splash: the stripes behind on the right do not run up to the right (/): %d changes along /, %d along \\",
                    slash, backslash);
    }

    ResetMenu();
    DemoSave();
    g_menu.clock = 1000;
    const std::vector<uint32_t> menu = MenuPixels();
    MenuSplashStart();
    if (!g_menu.splash) Problem("splash: it does not start");
    const std::vector<uint32_t> card = MenuPixels();
    if (card == menu) Problem("splash: the menu shows instead of the Einspiel");
    MenuTick(Splash::kMs - 50);
    if (!g_menu.splash) Problem("splash: it ends before its time");
    MenuTick(60);
    if (g_menu.splash) Problem("splash: it does not end by itself after %.1f s", Splash::kMs / 1000.0);
    // The menu pops in (against the same menu at the same time, standing), and stands after kTurnMs.
    const auto standing = [&]() {
        const double at = g_menu.turnAt;
        g_menu.turnAt = -1e9;
        const std::vector<uint32_t> v = MenuPixels();
        g_menu.turnAt = at;
        return v;
    };
    MenuTick(250);
    KeepMenu("after_splash", 1.0f, false);
    if (MenuPixels() == standing()) Problem("splash: the menu does not pop in after it");
    MenuTick(300);
    if (MenuPixels() != standing()) Problem("splash: the menu has not settled 0.5 s after it");
    MenuSplashStart();
    MenuProc(nullptr, WM_KEYDOWN, 'A', 0);
    if (g_menu.splash) Problem("splash: a key does not skip it");
    MenuSplashStart();
    MenuProc(nullptr, WM_LBUTTONDOWN, 0, 0);
    if (g_menu.splash) Problem("splash: a click does not skip it");
    ResetMenu();
}

void MenuPictures()
{
    ResetMenu();
    KeepMenu("play_new");
    DemoSave();
    KeepMenu("play_progress");
    g_menu.panel = PanelLevels;
    KeepMenu("levels_normal");
    g_menu.hoverId = HitLevel;
    g_menu.hoverArg = 4;
    KeepMenu("levels_hover_cleared");
    g_menu.hoverArg = 9;
    KeepMenu("levels_hover_locked");
    g_menu.hoverId = HitNone;
    g_menu.levelsMode = GameMode::Challenge;
    KeepMenu("levels_challenge");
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
    MenuStartAt(GameMode::Normal, 0);
    for (int level = 0; level < 3; ++level)
    {
        if (!RunUntil("playing")) { Problem("menu log: level %d never started", level + 1); break; }
        for (int guard = 0; guard < 8 && g_game.Playing(); ++guard)
        {
            AutopilotDrop(Tile::Goal);
            Advance(Game::kGravityMs);
        }
    }
    g_menu.panel = PanelPlay;
    g_menu.toBottom = true;
    KeepMenu("play_log");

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
    g_menu.panel = PanelPlay;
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
        DrawLook(win, Settled(i), client, client);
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

// The launchers (survey round 22, A: holograms) in a level of their own: standing there, and a flight
// along the floor, turned up by the second launcher, its afterimages left along the way.
void LauncherPictures()
{
    Level lv;
    lv.name = lv.file = "LauncherShow";
    Screen sc;
    sc.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
    for (int x = 0; x < kGrid; ++x) sc.grid[20][size_t(x)] = sc.grid[11][size_t(x)] = Tile::Wall;
    for (int y = 11; y <= 20; ++y) sc.grid[size_t(y)][0] = sc.grid[size_t(y)][23] = Tile::Wall;
    for (int y = 12; y <= 19; ++y) sc.grid[size_t(y)][20] = Tile::Wall;
    sc.grid[19][2] = Tile::PlayerActive;
    sc.grid[19][5] = Tile::LauncherRight;
    sc.grid[19][19] = Tile::LauncherUp;
    sc.grid[14][9] = Tile::LauncherLeft;
    sc.grid[14][13] = Tile::LauncherDown;
    sc.grid[15][9] = sc.grid[15][13] = Tile::Wall;
    sc.grid[19][22] = Tile::Goal;
    lv.screens.push_back(sc);
    g_content.levels[lv.name] = lv;
    g_game.Init(g_content, kSeed);
    if (g_game.StartAt(GameMode::Test, lv.name) && RunUntil("playing"))
    {
        KeepView("launcher_still");
        g_look.Reset();
        g_lookClock = 0;
        const auto step = [](double ms) {
            Advance(ms);
            g_lookClock += ms;
            g_look.Observe(g_game, g_lookClock);
        };
        step(450);  // input counts once the level stands
        for (int i = 0; i < 3; ++i)
        {
            g_game.Key(GameKey::Right);
            step(i < 2 ? 200 : 16);
        }
        const PlayerUnit* p = nullptr;
        for (const PlayerUnit& u : g_game.GetWorld().players)
            if (u.active) p = &u;
        if (!p || p->x != 19 || p->y != 12) Problem("launcher: the flight did not end under the ceiling at (19, 12)");
        GameWin win;
        DrawLook(win, g_look.Frame(g_game, 0, g_lookClock + 110), kGrid * kCell, kGrid * kCell);
        Keep(win.surf, "launcher_flight");
    }
    else Problem("launcher: LauncherShow does not play");
    g_content.levels.erase(lv.name);
    g_look.Reset();
    g_game.Stop();
}

// Hovering, the ability items, the story and the launcher (survey rounds 16 to 22).
void FeaturePictures()
{
    // Hovering: the player up on its cushion of light.
    g_game.Init(g_content, kSeed);
    if (g_game.StartAt(GameMode::Test, "Start") && RunUntil("playing"))
    {
        g_game.Key(GameKey::Jump);
        Advance(Game::kGravityMs * 2.5);  // up in the air
        g_game.Key(GameKey::Hover);
        if (!g_game.GetWorld().hover) Problem("hover: Start does not hover");
        KeepView("hover_Start");
    }
    else Problem("hover: Start does not play");
    // The hover and the switch item beside the time stop, not yet had.
    g_game.Init(g_content, kSeed);
    if (g_game.StartAt(GameMode::Test, "ANewHope") && RunUntil("playing"))
    {
        World& w = g_game.MutableWorld();
        w.hoverAble = w.switchAble = false;
        w.Cell(0, 10, 7) = Tile::HoverPickup;
        w.Cell(0, 10, 17) = Tile::SwitchPickup;
        KeepView("items_ANewHope");
    }
    else Problem("items: ANewHope does not play");
    // The story: the lightning bubble, the figure beside it, the line half typed.
    g_game.Init(g_content, kSeed);
    g_game.storyOn = true;
    if (g_game.StartAt(GameMode::Test, "Start") && RunUntil("story"))
    {
        g_game.Update(1000);
        KeepView("story_Start");
    }
    else Problem("story: Start does not speak");
    g_game.storyOn = false;
    LauncherPictures();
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

// Start a level in test mode, as the game would, the look's clock at 0.
void PlayLevel(const char* level)
{
    g_game.Init(g_content, kSeed);
    g_game.legacy = false;
    if (!g_game.StartAt(GameMode::Test, level) || !RunUntil("playing")) Problem("look: %s does not play", level);
}

// Put a tile into the running level, with the marker the rules keep for portals and switches.
void Put(int x, int y, int code)
{
    World& w = g_game.MutableWorld();
    w.Cell(0, y, x) = code;
    if (IsPortal(code)) w.portals.push_back({x, y, 0, code});
    else if (code >= Tile::SwitchFirst && code <= Tile::SwitchDoorLast) w.buttons.push_back({x, y, 0, code});
}

// The look, checked on the pictures the game draws: each check a situation that once went wrong, or a
// promise of the look (the round in which DEV chose it in brackets).
void LookChecks()
{
    const int cell = 24;
    GameWin win;
    const auto drawFrame = [&](const FrameLook& f, bool lens = true) {
        DrawLook(win, f, kGrid * cell, kGrid * cell, lens);
        GdiFlush();
    };
    const auto draw = [&](bool lens = true) { drawFrame(g_look.Frame(g_game, 0, g_lookClock), lens); };
    const auto frame = [&](double ms) {
        Advance(ms);
        g_lookClock += ms;
        g_look.Observe(g_game, g_lookClock);
        draw();
    };
    const auto start = [&](const char* level) {
        PlayLevel(level);
        g_look.Reset();
        g_lookClock = 0;
        frame(16);
    };
    const auto at = [&](int x, int y) { return win.surf.px[size_t(y) * size_t(win.surf.w) + size_t(x)]; };
    const auto light = [&](int x, int y) { return Light(at(x, y)); };
    const auto cyan = [&](int x, int y) {
        const uint32_t p = at(x, y);
        return int(p & 0xFF) - int((p >> 16) & 0xFF) > 60;  // the player's blue, not a wall's grey
    };
    const auto snapshot = [&] { return std::vector<uint32_t>(win.surf.px, win.surf.px + size_t(win.surf.w) * size_t(win.surf.h)); };
    const auto differ = [&](const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int x0, int y0, int x1, int y1) {
        int n = 0;
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) n += a[size_t(y) * size_t(win.surf.w) + size_t(x)] != b[size_t(y) * size_t(win.surf.w) + size_t(x)];
        return n;
    };
    const int depth = DepthPx(cell);
    int in = 0, deep = 0;  // how far figures stand back from the fronts, how deep they are
    FigureDepth(cell, in, deep);

    // A switch door fading away: the ground under it keeps its top face.
    start("Start");
    Put(4, 17, Tile::SwitchFirst);
    for (int y = 15; y <= 17; ++y) Put(6, y, Tile::SwitchDoorFirst);
    frame(450);  // input counts once the level stands
    g_game.Key(GameKey::Right);
    frame(450);
    g_game.Key(GameKey::Right);  // into the switch: the door opens
    frame(16);
    frame(Animator::kDoorMs * 0.75);
    if (light(6 * cell + cell / 2 + depth / 2, 18 * cell - depth / 2) > 600)
        Problem("look: the ground under a fading switch door shows white instead of its top face");

    // A wall popping up (cells pop in the transitions): the ground under it keeps its top face beside the
    // growing block.
    start("Start");
    {
        FrameLook f = g_look.Frame(g_game, 0, g_lookClock);
        CellShow& c = f.cells[size_t(17 * kGrid + 5)];
        c.code = Tile::Wall;
        c.to = g_game.Color(Tile::Wall);
        c.from = g_game.Color(Tile::Empty);
        c.fromCode = Tile::Empty;
        c.how = CellShow::Pop;
        c.t = 0.15f;
        drawFrame(f);
        // On the top face of the ground below, inside the wall's cell but beside the block still small.
        if (light(5 * cell + 18, 18 * cell - 3) > 600) Problem("look: the ground under a popping wall shows white instead of its top face");
    }

    // The back wall lies a block's depth behind the fronts (up and to the right): its joints meet the
    // far edges of the slopes in front of it (here: the top of the ground under an empty cell).
    start("Start");
    if (at(3 * cell + cell / 2 + depth, 18 * cell - depth - 1) != Shade(Pack(g_game.Color(Tile::Empty)), -0.17f))
        Problem("look: the back wall is not behind the slopes (no joint at the far edge of the ground's top)");

    // A goal's wormhole opens at the front (where the fronts of the blocks are) and runs back into the
    // wall (round 8): its mouth lies in front of the ground's top, so some of its specks show over that slope.
    start("Start");
    Put(5, 17, Tile::Goal);
    frame(16);
    frame(400);
    int over = 0;
    for (int y = 18 * cell - depth + 1; y < 18 * cell; ++y)
        for (int x = 5 * cell; x < 6 * cell; ++x)
        {
            const uint32_t p = at(x, y);
            const int r = int((p >> 16) & 0xFF), g = int((p >> 8) & 0xFF), b = int(p & 0xFF);
            if (std::max({r, g, b}) - std::min({r, g, b}) > 80) ++over;
        }
    if (over == 0) Problem("look: the wormhole's mouth is not in front of the ground's top (nothing of it over the slope)");

    // The wall around a goal bends like a lens (round 9): around the mouth the back wall differs from the
    // same frame drawn without the lens; far from it nothing changes.
    start("Start");
    Put(5, 14, Tile::Goal);  // in open space, the wall all around it
    frame(16);
    frame(400);
    draw(false);
    std::vector<uint32_t> straight = snapshot();
    draw();
    if (differ(straight, snapshot(), 4 * cell, 13 * cell - cell / 2, 7 * cell, 14 * cell) < cell) Problem("look: the wall around a goal does not bend");
    if (differ(straight, snapshot(), 12 * cell, 4 * cell, 20 * cell, 10 * cell) != 0) Problem("look: the lens around a goal reaches far beyond it");

    // The lens bends the front a little too (round 10): the edge of the ground beside a goal on it...
    start("Start");
    Put(5, 17, Tile::Goal);
    frame(16);
    frame(400);
    draw(false);
    straight = snapshot();
    draw();
    if (differ(straight, snapshot(), 3 * cell, 18 * cell, 8 * cell, 18 * cell + cell / 2) < cell / 2)
        Problem("look: the lens around a goal leaves the front of the blocks beside it straight");
    // ...and whatever stands there with them: a player beside the goal bends as the ground under it
    // does (its faces into the depth and its front alike, or they part).
    frame(450);
    for (int k = 0; k < 2; ++k)  // from its start to the cell left of the goal
    {
        g_game.Key(GameKey::Right);
        frame(250);
    }
    frame(900);  // it has stopped bouncing
    draw(false);
    straight = snapshot();
    draw();
    // Inside its front (its visor), away from its edges: what the wall behind does cannot show there.
    if (differ(straight, snapshot(), 4 * cell + 3, 17 * cell + 3, 5 * cell - 3, 18 * cell - 3) < cell / 4)
        Problem("look: the lens around a goal leaves the player beside it straight");

    // Rounded fronts (round 11): the player's front loses its corners and its top edge catches the light;
    // the map stays square. Figures stand half a block deep, in its middle (round 12): the player's front
    // moved back from where the blocks have theirs, its back short of the back wall.
    start("Start");
    Put(12, 8, Tile::Wall);  // a block floating over the right peak, open all around
    frame(16);               // seen: it fades in
    frame(900);
    {
        const int x0 = 2 * cell + in, y0 = 17 * cell - in, ymid = y0 + cell / 2;  // the player stands at (2, 17)
        if (!cyan(x0 + 3, ymid)) Problem("look: the player's front is not half a block back");
        if (cyan(2 * cell + 1, ymid + in)) Problem("look: the player's front stands where the blocks have theirs");
        if (cyan(x0, y0)) Problem("look: the corner of the player's front stays square");
        int top = 0;  // the lightest of the player's top edge
        for (int y = y0; y <= y0 + 3; ++y)
            if (cyan(x0 + cell / 2, y)) top = std::max(top, light(x0 + cell / 2, y));
        if (top <= Light(Pack(g_game.Color(Tile::PlayerActive)))) Problem("look: the player's rounded top edge does not catch the light");
        if (light(12 * cell, 8 * cell) > 400) Problem("look: the map's blocks round (a wall's corner shows the wall behind it: %06x)", at(12 * cell, 8 * cell) & 0xFFFFFF);
        if (!cyan(x0 + cell + deep / 2, ymid - deep / 2)) Problem("look: the player has no side running into the depth");
        if (cyan(3 * cell + depth - 2, 17 * cell + cell / 2 - depth + 2)) Problem("look: the player reaches the back wall");
    }

    // Larger constructs (enemies of many cells) round as one (round 14): where their cells meet everything
    // stays square, with a hairline between them (round 15); their outer corners round. The AntiAir.
    start("ButWhatIfNo");
    frame(900);
    {
        const FrameLook full = g_look.Frame(g_game, 0, g_lookClock);
        FrameLook bare = full;  // the same without the constructs
        bare.sprites.erase(std::remove_if(bare.sprites.begin(), bare.sprites.end(), [](const Shape& sh) { return sh.part; }), bare.sprites.end());
        drawFrame(bare);
        const std::vector<uint32_t> without = snapshot();
        drawFrame(full);
        int outer = 0, inner = 0;
        for (const Shape& sh : full.sprites)
        {
            if (!sh.part) continue;
            const int x0 = int(sh.x * cell + 0.5f) + in, y0 = int(sh.y * cell + 0.5f) - in;
            if (sh.joins == 15)
            {
                ++inner;
                if (at(x0, y0) != Shade(Pack(sh.color), -0.09f)) Problem("look: a construct rounds where its cells meet, or has no hairline there");
                if (at(x0 + cell / 2, y0 + cell / 2) != Pack(sh.color)) Problem("look: the inside of a construct is not flat");
            }
            if (!(sh.joins & Shape::kJoinTop) && !(sh.joins & Shape::kJoinLeft))
            {
                ++outer;
                if (at(x0, y0) != without[size_t(y0) * size_t(win.surf.w) + size_t(x0)]) Problem("look: an outer corner of a construct stays square");
            }
        }
        if (outer == 0 || inner == 0) Problem("look: the construct check found no construct (%d outer, %d inner cells)", outer, inner);
    }

    // A figure standing back from the fronts is hidden by the walls in front of it (round 13): the front
    // of a wall to its right covers the right of the player, the front of a wall above covers its top.
    start("Start");
    Put(3, 17, Tile::Wall);
    Put(2, 16, Tile::Wall);
    frame(16);
    frame(900);
    if (cyan(3 * cell + 1, 17 * cell + cell / 2)) Problem("look: the player shows over the front of the wall to its right");
    if (cyan(2 * cell + cell / 2, 17 * cell - 1)) Problem("look: the player shows over the front of the wall above it");
    // Beside a block at its height the block's top lies nearer than the player's side: nothing of the
    // player shows on that top (round 13: a wedge of the player stuck out over the step beside it).
    over = 0;
    for (int y = 17 * cell - depth; y < 17 * cell; ++y)
        for (int x = 3 * cell; x < 4 * cell + depth; ++x)
        {
            const int d = 17 * cell - y;  // how deep the wall's top lies here
            if (x - d >= 3 * cell && x - d < 4 * cell && cyan(x, y)) ++over;
        }
    if (over > 0) Problem("look: the player shows over the top of the block beside it (%d pixels)", over);

    // The back wall's decoration (round 9): it shows on the wall, never on the fronts of the blocks.
    start("Start");
    frame(500);  // the decoration has faded in
    {
        const FrameLook full = g_look.Frame(g_game, 0, g_lookClock);
        FrameLook bare = full;
        bare.back.clear();
        drawFrame(bare);
        const std::vector<uint32_t> plain = snapshot();
        drawFrame(full);
        const std::vector<uint32_t> decorated = snapshot();
        if (differ(plain, decorated, 0, 0, kGrid * cell, 17 * cell) < cell * cell) Problem("look: the back wall shows no decoration");
        // The front of the ground (rows 18..23) is a block: the decoration never lies on it. Left of the
        // goal in the gap: the lens around it pulls the wall into the front near it.
        if (differ(plain, decorated, 0, 18 * cell, 9 * cell, kGrid * cell) != 0) Problem("look: the back wall's decoration lies on the front of the ground");
    }
    // Its panels are windows into a hall that shifts as the player in control walks (parallax).
    {
        const auto before = snapshot();
        frame(800);
        const auto still = snapshot();
        for (int k = 0; k < 4; ++k)
        {
            g_game.Key(GameKey::Right);
            frame(200);
        }
        const auto after = snapshot();
        const int idle = differ(before, still, 6 * cell, 0, kGrid * cell, 12 * cell);  // standing still the hall only twinkles
        if (differ(still, after, 6 * cell, 0, kGrid * cell, 12 * cell) < idle * 2 + cell * cell / 2)
            Problem("look: the hall behind the back wall does not move with the player");
    }

    // Depth: what reaches into the depth (up and to the right of its cell) lies behind the fronts of the
    // blocks; a wall beside an object hides that part of it. Each object with a wall above it and one to
    // its right: those walls' fronts look the same as without the object.
    {
        const int ox = 18, oy = 9;
        const auto walled = [&](int code) {
            start("Start");
            Put(ox + 1, oy, Tile::Wall);
            Put(ox, oy - 1, Tile::Wall);
            if (code != Tile::Empty) Put(ox, oy, code);
            frame(600);
            return snapshot();
        };
        const std::vector<uint32_t> plain = walled(Tile::Empty);
        const std::pair<int, const char*> objects[] = {
            {Tile::LauncherRight, "a launcher"}, {Tile::PortalFirst, "a portal"}, {Tile::LaserFirst, "a laser"},
            {Tile::LedLitFirst, "a shining LED field"}, {Tile::SwitchFirst, "a switch"}, {Tile::KeyFirst, "a key"},
            {Tile::HoverPickup, "the hover item"}};
        // A shining LED field's light rises as the parallelogram of its plate (survey round 23): beside the
        // plate's front left corner, a little above its back edge, the light already shows.
        {
            const std::vector<uint32_t> dark = walled(Tile::LedFirst), lit = walled(Tile::LedLitFirst);
            const int o = DepthPx(cell), m = cell / 8, x = ox * cell + m + 1, y = (oy + 1) * cell - o - 3;
            if (dark[size_t(y) * size_t(win.surf.w) + size_t(x)] == lit[size_t(y) * size_t(win.surf.w) + size_t(x)])
                Problem("look: a shining LED field's light does not rise as the parallelogram of its plate");
        }
        for (const auto& o : objects)
        {
            const std::vector<uint32_t> with = walled(o.first);
            const int right = differ(plain, with, (ox + 1) * cell, oy * cell, (ox + 2) * cell, (oy + 1) * cell);
            const int above = differ(plain, with, ox * cell, (oy - 1) * cell, (ox + 1) * cell, oy * cell);
            if (right + above > 0)
                Problem("look: %s lies over the fronts of the walls beside it (%d pixel(s)): its depth belongs behind them", o.second,
                        right + above);
        }
    }
    g_look.Reset();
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
    MenuChecks();
    SplashChecks();
    LevelPictures();
    FeaturePictures();
    FlowPictures();
    LookChecks();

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
