// GeoRush for Windows: the menu window, the game windows, input, music and the main loop.
//
// One translation unit: main.cpp includes, in this order, menu_ui.inl, game_windows.inl and
// autopilot.inl (never compile an .inl alone, never reorder them). The picture harness
// (tools/render_frames.cpp) defines GEORUSH_HEADLESS and includes this file for its drawing code.
//
// Command line:
//   GeoRush.exe [--data DIR]                      play
//   GeoRush.exe --check-data [--data DIR]         print the content findings as JSON, exit 1 on an error
//   GeoRush.exe --play LEVEL [--mode M]           start straight in a level (M: normal, challenge, secret, test)
//   GeoRush.exe --legacy                          start with the legacy controls
//   GeoRush.exe --autopilot [--out DIR]           play every mode by itself and write a report and pictures
#include "Audio.h"
#include "Surface.h"
#include "resource.h"
#include "version.h"

#include "sim/Content.h"
#include "sim/Game.h"
#include "sim/Rules.h"
#include "sim/Texts.h"

#include <mmsystem.h>
#include <psapi.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
// ---------------------------------------------------------------- shared state

Content g_content;
Game g_game;
std::wstring g_dataDir;
HINSTANCE g_inst = nullptr;
bool g_quit = false;
JavaRandom g_menuRng(1);

std::wstring Widen(const std::string& s)
{
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

std::string Narrow(const std::wstring& w)
{
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

fs::path ExeDir()
{
    wchar_t buf[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(nullptr, buf, DWORD(std::size(buf)));
    return fs::path(std::wstring(buf, n)).parent_path();
}

// The data folder: --data, else data/ beside the exe, else the nearest data/ above it (a build in
// build\x64\Dev finds the repository's). The original read data/ from the working directory, so a
// shortcut with another "Start in" found nothing.
std::wstring FindDataDir(const std::wstring& given)
{
    if (!given.empty()) return fs::absolute(given).wstring();
    fs::path dir = ExeDir();
    for (int up = 0; up < 6 && !dir.empty(); ++up)
    {
        if (fs::exists(dir / L"data" / L"campaign.json")) return (dir / L"data").wstring();
        const fs::path parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
    return (ExeDir() / L"data").wstring();
}

float DpiScale(HWND hwnd)
{
    const UINT dpi = hwnd ? GetDpiForWindow(hwnd) : GetDpiForSystem();
    return dpi ? dpi / 96.0f : 1.0f;
}

HFONT MakeFont(const wchar_t* face, int px)
{
    return CreateFontW(-px, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

uint32_t Pack(Rgb c) { return Surface::Pack(c.r, c.g, c.b); }

void StopGame();
void HandleEvents();
}  // namespace

#include "menu_ui.inl"
#include "game_windows.inl"
#include "autopilot.inl"

#ifndef GEORUSH_HEADLESS
namespace
{
void HandleEvents()
{
    for (const GameEvent& e : g_game.TakeEvents())
    {
        switch (e.kind)
        {
        case GameEvent::MusicPlay: Audio::Play((fs::path(g_dataDir) / L"music" / Widen(e.file)).wstring()); break;
        case GameEvent::MusicStop: Audio::Stop(); break;
        case GameEvent::MusicSkip: Audio::SkipForward(1.0); break;
        case GameEvent::Cleared: MenuLevelCleared(e.cleared); break;
        case GameEvent::GameOver: StopGame(); break;
        }
    }
}

void StopGame()
{
    g_game.Stop();
    DestroyGameWindows();
}

// A GUI program writes to the console it was started from, or to the pipe it was given.
void PrintOut(const std::string& text)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!h || h == INVALID_HANDLE_VALUE)
    {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) h = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    if (!h || h == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(h, text.data(), DWORD(text.size()), &written, nullptr);
}

struct Args
{
    std::wstring data, play, mode = L"normal", out;
    bool check = false, autopilot = false, legacy = false;
};

Args ParseArgs()
{
    Args a;
    const int argc = __argc;  // the CRT splits the command line for wWinMain too
    wchar_t** argv = __wargv;
    for (int i = 1; i < argc; ++i)
    {
        const std::wstring s = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::wstring(argv[++i]) : std::wstring(); };
        if (s == L"--data") a.data = next();
        else if (s == L"--check-data") a.check = true;
        else if (s == L"--play") a.play = next();
        else if (s == L"--mode") a.mode = next();
        else if (s == L"--autopilot") a.autopilot = true;
        else if (s == L"--out") a.out = next();
        else if (s == L"--legacy") a.legacy = true;
    }
    return a;
}

GameMode ModeFromArg(const std::wstring& m)
{
    if (m == L"challenge") return GameMode::Challenge;
    if (m == L"secret") return GameMode::Secret;
    if (m == L"test") return GameMode::Test;
    return GameMode::Normal;
}

// Paces the loop to about 60 frames a second without burning a core.
void FrameSleep(LARGE_INTEGER& next, const LARGE_INTEGER& freq)
{
    const LONGLONG period = freq.QuadPart / 60;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (next.QuadPart == 0 || now.QuadPart - next.QuadPart > freq.QuadPart / 20) next = now;
    next.QuadPart += period;
    const double ms = double(next.QuadPart - now.QuadPart) * 1000.0 / double(freq.QuadPart);
    if (ms > 1.5) Sleep(DWORD(ms - 1.0));
}
}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int)
{
    g_inst = inst;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const Args args = ParseArgs();
    g_dataDir = FindDataDir(args.data);

    std::vector<Finding> findings;
    const bool ok = LoadContent(Narrow(g_dataDir), g_content, findings);
    if (args.check)
    {
        PrintOut(FindingsJson(findings));
        return ok ? 0 : 1;
    }
    if (!ok)
    {
        std::string text = "GeoRush cannot start: the content in\n" + Narrow(g_dataDir) + "\nhas errors.\n\n";
        int shown = 0;
        for (const Finding& f : findings)
            if (f.severity == Finding::Error && shown++ < 12) text += f.file + ": " + f.text + "\n";
        MessageBoxW(nullptr, Widen(text).c_str(), L"GeoRush", MB_ICONERROR | MB_OK);
        return 1;
    }

    timeBeginPeriod(1);
    LARGE_INTEGER freq, last, next{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    g_game.Init(g_content, uint64_t(last.QuadPart));
    g_menuRng.SetSeed(last.QuadPart ^ 0x5DEECE66DLL);
    g_game.legacy = args.legacy;
    LoadMenuFont();

    Audio::Init();
    Audio::SetVolume(args.autopilot ? 0.0f : g_menu.volume);  // the autopilot plays every track, barely audible
    if (!args.autopilot) Audio::Play((fs::path(g_dataDir) / L"music" / Widen(g_content.campaign.menuMusic)).wstring());

    RegisterGameClass();
    if (args.autopilot)
    {
        const int code = RunAutopilot(args.out.empty() ? ExeDir().wstring() : args.out);
        DestroyGameWindows();
        Audio::Shutdown();
        timeEndPeriod(1);
        return code;
    }
    CreateMenuWindow();
    if (!args.play.empty())
    {
        if (g_game.StartAt(ModeFromArg(args.mode), Narrow(args.play))) MenuGameStarted(Narrow(args.play));
    }

    while (!g_quit)
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) g_quit = true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (g_quit) break;
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double ms = double(now.QuadPart - last.QuadPart) * 1000.0 / double(freq.QuadPart);
        last = now;
        if (ms > 100) ms = 100;  // a dragged window or a breakpoint does not fast-forward the game
        if (g_game.Running())
        {
            g_game.Update(ms);
            HandleEvents();
            SyncGameWindows();
            MenuTick(ms);
            FrameSleep(next, freq);
        }
        else
        {
            if (!GameWindowsEmpty()) DestroyGameWindows();
            MenuTick(ms);
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 100, QS_ALLINPUT);
        }
    }
    DestroyGameWindows();
    Audio::Shutdown();
    timeEndPeriod(1);
    return 0;
}
#endif
