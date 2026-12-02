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
//   GeoRush.exe --save FILE | --no-save           another save file, or none (default: Saved Games, see below)
#include "Audio.h"
#include "Surface.h"
#include "resource.h"
#include "version.h"

#include "sim/Content.h"
#include "sim/Game.h"
#include "sim/Rules.h"
#include "sim/Save.h"
#include "sim/Texts.h"
#include "view/Look.h"
#include "view/Splash.h"

#include <mmsystem.h>
#include <psapi.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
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
Animator g_look;          // what the game windows show between two game states (src/view)
double g_lookClock = 0;   // its time in milliseconds: the game's time, never the wall clock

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

// ---------------------------------------------------------------- the save
// Saved Games\PorismDIMs Studios\GeoRush\save.json, beside ProjektZ's own folder in the studio's.
// SHGetKnownFolderPath is reached through LoadLibrary, so the exe still imports only user32, gdi32,
// kernel32 and winmm. The file is written as save.json.tmp and renamed, so on disk it is the old save
// or the new one; a save that does not read is kept as save.json.bak before a fresh one replaces it.
const wchar_t* const kStudioName = L"PorismDIMs Studios";
const wchar_t* const kGameFolder = L"GeoRush";
SaveState g_save;
#ifdef GEORUSH_HEADLESS
bool g_saveOff = true;  // the harness never reads or writes the player's save
#else
bool g_saveOff = false;
#endif
bool g_saveUnreadable = false;  // the menu says so once
std::wstring g_savePath;

std::wstring SavedGamesDir()
{
    typedef HRESULT(WINAPI * GetPath)(const GUID&, DWORD, HANDLE, PWSTR*);
    typedef void(WINAPI * FreeMem)(LPVOID);
    static const GUID kSavedGames = {0x4C5C32FF, 0xBB9D, 0x43B0, {0xB5, 0xB4, 0x2D, 0x72, 0xE5, 0x4E, 0xAA, 0xA4}};
    std::wstring out;
    HMODULE sh = LoadLibraryW(L"shell32.dll"), ole = LoadLibraryW(L"ole32.dll");
    if (sh && ole)
    {
        GetPath get = reinterpret_cast<GetPath>(reinterpret_cast<void*>(GetProcAddress(sh, "SHGetKnownFolderPath")));
        FreeMem fre = reinterpret_cast<FreeMem>(reinterpret_cast<void*>(GetProcAddress(ole, "CoTaskMemFree")));
        PWSTR p = nullptr;
        const DWORD kCreate = 0x00008000;  // KF_FLAG_CREATE: a fresh profile may not have the folder yet
        if (get && fre && get(kSavedGames, kCreate, nullptr, &p) == S_OK && p)
        {
            out = p;
            fre(p);
        }
    }
    if (ole) FreeLibrary(ole);
    if (sh) FreeLibrary(sh);
    if (out.empty())  // per user and machine, never beside the exe (not writable under Program Files)
        if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA")) out = local;
    return out;
}

std::wstring DefaultSavePath()
{
    const std::wstring dir = SavedGamesDir();
    if (dir.empty()) return std::wstring();
    return (fs::path(dir) / kStudioName / kGameFolder / L"save.json").wstring();
}

void LoadSave()
{
    if (g_saveOff || g_savePath.empty()) return;
    FILE* f = _wfopen(g_savePath.c_str(), L"rb");
    if (!f) return;  // no save yet: a fresh start
    std::string text;
    char buf[4096];
    size_t got;
    while (text.size() < (1u << 22) && (got = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, got);
    std::fclose(f);
    SaveState s;
    std::string error;
    if (DecodeSave(text, s, error))
    {
        g_save = s;
        return;
    }
    CopyFileW(g_savePath.c_str(), (g_savePath + L".bak").c_str(), FALSE);
    g_saveUnreadable = true;
}

void WriteSave();  // after the menu, which owns the settings it writes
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
        case GameEvent::Cleared:
            RecordCleared(g_save, e.cleared);
            WriteSave();
            MenuLevelCleared(e.cleared);
            break;
        case GameEvent::GameOver: StopGame(); break;
        case GameEvent::Story:  // heard once per save
            g_save.story.insert(e.story);
            WriteSave();
            break;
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
    std::wstring data, play, mode = L"normal", out, save;
    bool check = false, autopilot = false, legacy = false, noSave = false;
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
        else if (s == L"--save") a.save = next();
        else if (s == L"--no-save") a.noSave = true;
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
    // The autopilot plays on a stand of its own: nothing it does may reach the player's save.
    g_saveOff = args.noSave || args.autopilot;
    g_savePath = args.save.empty() ? DefaultSavePath() : fs::absolute(args.save).wstring();
    LoadSave();
    g_menu.volume = float(g_save.volume);
    g_game.legacy = args.legacy || g_save.legacy;
    g_game.storyOn = !args.autopilot;  // the autopilot plays on without reading
    g_game.SetStorySeen(g_save.story);
    LoadMenuFont();

    Audio::Init();
    Audio::SetVolume(args.autopilot ? 0.0f : g_menu.volume);  // the autopilot plays every track, barely audible

    RegisterGameClass();
    if (args.autopilot)
    {
        const int code = RunAutopilot(args.out.empty() ? ExeDir().wstring() : args.out);
        DestroyGameWindows();
        Audio::Shutdown();
        timeEndPeriod(1);
        return code;
    }
    // The Einspiel first, unless a level was asked for (Levelwerk's "Play" goes straight to it).
    if (args.play.empty()) MenuSplashStart();
    else PlayMenuMusic();
    CreateMenuWindow();
    if (!args.play.empty())
    {
        if (g_game.StartAt(ModeFromArg(args.mode), Narrow(args.play))) MenuGameStarted(Narrow(args.play));
    }

    if (g_saveUnreadable)
        MenuAppend("\nYour save could not be read. A copy is kept as save.json.bak; a new one starts now.\n");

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
            g_lookClock += ms;
            g_look.Observe(g_game, g_lookClock);
            SyncGameWindows();
            MenuTick(ms);
            FrameSleep(next, freq);
        }
        else
        {
            if (!GameWindowsEmpty()) DestroyGameWindows();
            MenuTick(ms);
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 15, QS_ALLINPUT);  // the menu moves: ticked often enough
        }
    }
    DestroyGameWindows();
    WriteSave();
    Audio::Shutdown();
    timeEndPeriod(1);
    return 0;
}
#endif

namespace
{
// The settings live in the menu and the game; the save takes them along every time it is written.
void WriteSave()
{
    if (g_saveOff || g_savePath.empty()) return;
    g_save.volume = int(g_menu.volume + 0.5f);
    g_save.legacy = g_game.legacy;
    std::error_code ec;
    fs::create_directories(fs::path(g_savePath).parent_path(), ec);
    const std::wstring tmp = g_savePath + L".tmp";
    FILE* f = _wfopen(tmp.c_str(), L"wb");
    if (!f) return;
    const std::string text = EncodeSave(g_save);
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    if (std::fclose(f) != 0 || !ok) return;
    MoveFileExW(tmp.c_str(), g_savePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
}  // namespace
