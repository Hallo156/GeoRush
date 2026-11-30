// autopilot.inl -- included by main.cpp only, after game_windows.inl. Do not compile on its own.
//
// GeoRush.exe --autopilot plays every mode by itself in the real windows, with the real music:
// it puts a goal under the active player level after level (and dies now and then on the way),
// enters the secret mode through its gate, and writes georush_autopilot.txt plus a picture of the
// first frame of every level. The report holds the process's private memory at every level start,
// which is what showed the original's leak (every level kept its music in memory).

#include "png_write.h"

namespace
{
size_t PrivateBytes()
{
    PROCESS_MEMORY_COUNTERS_EX pmc = {};
    pmc.cb = sizeof(pmc);
    K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc));
    return pmc.PrivateUsage;
}

bool SavePng(const Surface& s, const fs::path& path)
{
    if (!s.px) return false;
    GdiFlush();
    std::vector<unsigned char> rgb(size_t(s.w) * size_t(s.h) * 3);
    for (size_t i = 0; i < size_t(s.w) * size_t(s.h); ++i)
    {
        const uint32_t p = s.px[i];
        rgb[i * 3] = (unsigned char)(p >> 16);
        rgb[i * 3 + 1] = (unsigned char)(p >> 8);
        rgb[i * 3 + 2] = (unsigned char)p;
    }
    return writePng(path.u8string().c_str(), s.w, s.h, rgb);
}

void SaveWindows(const fs::path& dir, const std::string& stem)
{
    if (g_mainWin && IsWindowVisible(g_mainWin->hwnd)) SavePng(g_mainWin->surf, dir / (stem + ".png"));
    for (size_t i = 0; i < g_multiWins.size(); ++i)
        SavePng(g_multiWins[i]->surf, dir / (stem + "_screen" + std::to_string(i) + ".png"));
}

// One frame of the real loop: messages, game time, music, windows.
bool AutopilotFrame(double ms)
{
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    g_game.Update(ms);
    HandleEvents();
    SyncGameWindows();
    Sleep(1);
    return true;
}

// Portals, switches and switch doors are drawn anew every tick, so a code put there vanishes.
bool IsMarkerCell(const World& w, int z, int y, int x)
{
    for (const auto* list : {&w.portals, &w.buttons})
        for (const Marker& m : *list)
            if (m.z == z && m.y == y && m.x == x) return true;
    return false;
}

// Puts `code` where the active player goes next: below it for gravity to pull it there, or, when
// it stands on a marker, beside it with a step into it.
void AutopilotDrop(int code)
{
    World& w = g_game.MutableWorld();
    for (PlayerUnit& p : w.players)
        if (p.active)
        {
            p.jumpCount = 0;
            w.hover = false;
            if (InMap(p.x, p.y + 1) && !IsMarkerCell(w, p.z, p.y + 1, p.x))
            {
                w.Cell(p.z, p.y + 1, p.x) = code;
                return;
            }
            for (int dx : {-1, 1})
                if (InMap(p.x + dx, p.y) && !IsMarkerCell(w, p.z, p.y, p.x + dx))
                {
                    w.Cell(p.z, p.y, p.x + dx) = code;
                    g_game.Key(dx < 0 ? GameKey::Left : GameKey::Right);
                    return;
                }
            return;
        }
}

int RunAutopilot(const std::wstring& outDir)
{
    const fs::path out = fs::path(outDir);
    const fs::path pics = out / L"autopilot";
    fs::create_directories(pics);
    std::string report = "GeoRush autopilot\n";
    const size_t startMem = PrivateBytes();
    size_t maxMem = startMem;
    int levels = 0, deaths = 0, failures = 0;
    char line[256];

    struct Run { GameMode mode; bool secret; const char* name; };
    const Run runs[] = {{GameMode::Normal, false, "normal"}, {GameMode::Challenge, false, "challenge"},
                        {GameMode::Normal, true, "secret"}};
    for (const Run& r : runs)
    {
        g_game.Start(r.mode);
        GameMode lastMode = r.mode;
        int lastItem = -1;
        bool finished = false, secretTaken = false, diedHere = false;
        double since = 0, winFor = 0, inLevel = 0;
        for (;;)
        {
            if (!AutopilotFrame(16)) return 2;
            since += 16;
            inLevel += 16;
            if (!g_game.Running()) break;
            if (inLevel > 60000)  // game time: a level takes a few seconds, so this one is stuck
            {
                std::snprintf(line, sizeof line, "FAILED: %s is stuck in level %d\n", r.name, g_game.Item());
                report += line;
                break;
            }
            if (g_game.Won())
            {
                winFor += 16;
                if (winFor > 2500)
                {
                    finished = true;
                    SaveWindows(pics, std::string(r.name) + "_win");
                    break;
                }
                continue;
            }
            if (!g_game.Playing()) continue;
            if (g_game.Item() != lastItem || g_game.Mode() != lastMode)
            {
                lastItem = g_game.Item();
                lastMode = g_game.Mode();
                since = 0;
                inLevel = 0;
                diedHere = false;
                ++levels;
                const size_t mem = PrivateBytes();
                maxMem = std::max(maxMem, mem);
                const std::string level = g_game.GetWorld().level->name;
                const char* mode = lastMode == GameMode::Secret ? "secret" : lastMode == GameMode::Challenge ? "challenge" : "normal";
                std::snprintf(line, sizeof line, "%-10s %2d %-22s private %6.1f MB\n", mode, lastItem, level.c_str(),
                              mem / 1048576.0);
                report += line;
                char stem[96];
                std::snprintf(stem, sizeof stem, "%s_%02d_%s", mode, lastItem, level.c_str());
                SaveWindows(pics, stem);
                continue;
            }
            if (since < 400) continue;  // let the level show for a moment
            since = 0;
            if (r.secret && !secretTaken)
            {
                AutopilotDrop(Tile::SecretGate);
                secretTaken = true;
                continue;
            }
            // Every third level dies once on the way, so the death animation and the reset run too
            // (not in the secret mode, where a death ends the run).
            if (lastItem % 3 == 0 && !diedHere && !g_game.Special())
            {
                AutopilotDrop(Tile::DeathBlock);
                diedHere = true;
                ++deaths;
                continue;
            }
            AutopilotDrop(Tile::Goal);
        }
        if (!finished)
        {
            std::snprintf(line, sizeof line, "FAILED: %s did not reach its win screen\n", r.name);
            report += line;
            ++failures;
        }
        g_game.Stop();
        DestroyGameWindows();
        for (int i = 0; i < 10; ++i) AutopilotFrame(16);
    }
    const size_t endMem = PrivateBytes();
    std::snprintf(line, sizeof line, "\nlevels %d, deaths %d, private memory start %.1f MB, max %.1f MB, end %.1f MB\n",
                  levels, deaths, startMem / 1048576.0, maxMem / 1048576.0, endMem / 1048576.0);
    report += line;
    report += failures ? "RESULT: FAILED\n" : "RESULT: OK\n";
    if (FILE* f = _wfopen((out / L"georush_autopilot.txt").c_str(), L"wb"))
    {
        std::fwrite(report.data(), 1, report.size(), f);
        std::fclose(f);
    }
    return failures ? 1 : 0;
}
}  // namespace
