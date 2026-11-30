// game_windows.inl -- included by main.cpp only, after menu_ui.inl. Do not compile on its own.
//
// The game windows of the original (GameFrame): one main window, or for a multi-screen level one
// window per screen placed by its offset around the screen centre. Each window draws a 24x24 grid
// of coloured cells with black lines and only repaints the cells whose colour changed.

namespace
{
struct GameWin
{
    HWND hwnd = nullptr;
    Surface surf;
    std::vector<uint32_t> colors;  // what each cell shows now
    int cell = 0;
    std::wstring title;
};

GameWin* g_mainWin = nullptr;
std::vector<GameWin*> g_multiWins;
std::vector<std::pair<int, int>> g_multiUnits;

const uint32_t kPanelGrey = Surface::Pack(238, 238, 238);  // a Swing panel's background beyond the grid
const uint32_t kLine = Surface::Pack(0, 0, 0);

// GameFrame.drawArray: cell = client height / 24, a filled square with a black outline per cell.
// Returns the changed area (empty when nothing changed).
RECT DrawGrid(GameWin& win, const Grid& grid, int w, int h)
{
    const int cs = std::max(1, h / kGrid);
    const bool resized = !win.surf.dc || win.surf.w != std::max(1, w) || win.surf.h != std::max(1, h);
    win.surf.Ensure(w, h);
    const bool full = resized || win.cell != cs || win.colors.size() != size_t(kGrid * kGrid);
    RECT dirty{w, h, 0, 0};
    if (full)
    {
        win.surf.FillRect(0, 0, win.surf.w, win.surf.h, kPanelGrey);
        win.colors.assign(size_t(kGrid * kGrid), 0xFFFFFFFFu);
        win.cell = cs;
        dirty = {0, 0, w, h};
    }
    Surface& s = win.surf;
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const uint32_t c = Pack(g_game.Color(grid[size_t(i)][size_t(j)]));
            uint32_t& was = win.colors[size_t(i * kGrid + j)];
            if (c == was) continue;
            was = c;
            const int x0 = j * cs, y0 = i * cs;
            s.FillRect(x0, y0, x0 + cs + 1, y0 + cs + 1, c);
            s.FillRect(x0, y0, x0 + cs + 1, y0 + 1, kLine);
            s.FillRect(x0, y0 + cs, x0 + cs + 1, y0 + cs + 1, kLine);
            s.FillRect(x0, y0, x0 + 1, y0 + cs + 1, kLine);
            s.FillRect(x0 + cs, y0, x0 + cs + 1, y0 + cs + 1, kLine);
            dirty.left = std::min<LONG>(dirty.left, x0);
            dirty.top = std::min<LONG>(dirty.top, y0);
            dirty.right = std::max<LONG>(dirty.right, x0 + cs + 1);
            dirty.bottom = std::max<LONG>(dirty.bottom, y0 + cs + 1);
        }
    return dirty;
}

GameWin* FindWin(HWND hwnd)
{
    if (g_mainWin && g_mainWin->hwnd == hwnd) return g_mainWin;
    for (GameWin* w : g_multiWins)
        if (w->hwnd == hwnd) return w;
    return nullptr;
}

LRESULT CALLBACK GameProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (GameWin* w = FindWin(hwnd))
        {
            if (w->surf.dc)
            {
                const RECT& r = ps.rcPaint;
                BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, w->surf.dc, r.left, r.top, SRCCOPY);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:
        if (GameWin* w = FindWin(hwnd)) w->cell = 0;  // the next sync draws everything anew
        return 0;
    case WM_DPICHANGED:
    {
        const RECT* r = reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_KEYDOWN:
        switch (wp)
        {
        case 'A': g_game.Key(GameKey::Left); break;
        case 'D': g_game.Key(GameKey::Right); break;
        case 'W': g_game.Key(GameKey::JumpW); break;
        case VK_SPACE: g_game.Key(GameKey::Jump); break;
        case VK_SHIFT: g_game.Key(GameKey::Hover); break;
        case 'F': g_game.Key(GameKey::TimeStop); break;
        case 'C': g_game.Key(GameKey::NextForward); break;
        case 'X': g_game.Key(GameKey::NextBack); break;
        default:
            if (wp >= '1' && wp <= '9') g_game.Key(GameKey::Digit, int(wp - '0'));
            break;
        }
        return 0;
    case WM_MOUSEWHEEL:
        // The original's wheel: towards the player (rotation > 0 in Java) moves left.
        g_game.Key(GET_WHEEL_DELTA_WPARAM(wp) < 0 ? GameKey::WheelLeft : GameKey::WheelRight);
        return 0;
    case WM_CLOSE:
        StopGame();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void RegisterGameClass()
{
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = GameProc;
    wc.hInstance = g_inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_GEORUSH));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"GeoRushGame";
    RegisterClassExW(&wc);
}

SIZE FrameExtra()
{
    RECT r{0, 0, 100, 100};
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForSystem());
    return {r.right - r.left - 100, r.bottom - r.top - 100};
}

GameWin* CreateGameWin(int clientW, int clientH, int x, int y)
{
    const SIZE extra = FrameExtra();
    GameWin* w = new GameWin();
    w->hwnd = CreateWindowExW(0, L"GeoRushGame", L"GeoRush", WS_OVERLAPPEDWINDOW, x, y, clientW + extra.cx,
                              clientH + extra.cy, nullptr, nullptr, g_inst, nullptr);
    return w;
}

void DestroyWin(GameWin*& w)
{
    if (!w) return;
    if (w->hwnd) DestroyWindow(w->hwnd);
    delete w;
    w = nullptr;
}

void DestroyMultiWindows()
{
    for (GameWin*& w : g_multiWins) DestroyWin(w);
    g_multiWins.clear();
    g_multiUnits.clear();
}

void DestroyGameWindows()
{
    DestroyMultiWindows();
    DestroyWin(g_mainWin);
}

bool GameWindowsEmpty() { return !g_mainWin && g_multiWins.empty(); }

// GameFrame's constructor: a square of two thirds of the screen height, rounded down to whole cells.
void EnsureMainWindow()
{
    if (g_mainWin)
    {
        if (!IsWindowVisible(g_mainWin->hwnd))
        {
            ShowWindow(g_mainWin->hwnd, SW_SHOW);
            SetForegroundWindow(g_mainWin->hwnd);
        }
        return;
    }
    const int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    const SIZE extra = FrameExtra();
    const int n = (sh * 2 / 3 - extra.cy) / kGrid * kGrid;
    g_mainWin = CreateGameWin(n, n, sw / 2 - (n + extra.cx) / 2, sh / 2 - (n + extra.cy) / 2);
    ShowWindow(g_mainWin->hwnd, SW_SHOW);
    SetForegroundWindow(g_mainWin->hwnd);
}

// GameFrame.setPlannedHeight + setLocationS: where the windows of a multi-screen level go on a
// screen of sw x sh pixels, as frame rectangles, smaller the more rows of them there are. `client`
// receives their shared (square) client size. The picture harness draws the same layout.
std::vector<RECT> MultiPlacement(const GameView& v, int sw, int sh, SIZE extra, int& client)
{
    int n = v.stackHeights == 1 ? sh * 2 / 4 : v.stackHeights == 2 ? sh * 2 / 5 : sh / v.stackHeights;
    n = n / kGrid * kGrid;
    client = std::max(kGrid, n - 2 * kGrid);
    const int sizeX = client + extra.cx, sizeY = client + extra.cy;
    std::vector<RECT> out;
    for (const auto& u : v.units)
    {
        int y = v.stackHeights == 2 ? sh / 2 - sizeY + u.second * sizeY : sh / 2 - sizeY / 2 + u.second * sizeY;
        const int x = v.stackWidths == 2 ? sw / 2 - sizeX + u.first * sizeX : sw / 2 - sizeX / 2 + u.first * sizeX;
        y -= kGrid;
        out.push_back(RECT{x, y, x + sizeX, y + sizeY});
    }
    // The original pushed the top row's title bars off the screen (Extra1 and Extra2 on 1080 pixels):
    // the whole block moves down and right until every title bar can be grabbed.
    LONG top = 0, left = 0;
    for (const RECT& r : out)
    {
        top = std::min(top, r.top);
        left = std::min(left, r.left);
    }
    for (RECT& r : out) OffsetRect(&r, -left, -top);
    return out;
}

void CreateMultiWindows(const GameView& v)
{
    DestroyMultiWindows();
    int client = 0;
    const std::vector<RECT> place =
        MultiPlacement(v, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), FrameExtra(), client);
    for (const RECT& r : place)
    {
        GameWin* w = CreateGameWin(client, client, r.left, r.top);
        g_multiWins.push_back(w);
        ShowWindow(w->hwnd, SW_SHOWNOACTIVATE);
    }
    g_multiUnits = v.units;
    if (!g_multiWins.empty()) SetForegroundWindow(g_multiWins.back()->hwnd);
}

void RenderWin(GameWin& w, const Grid& grid, const std::string& title)
{
    RECT rc;
    GetClientRect(w.hwnd, &rc);
    const RECT dirty = DrawGrid(w, grid, rc.right, rc.bottom);
    if (dirty.right > dirty.left) InvalidateRect(w.hwnd, &dirty, FALSE);
    const std::wstring t = Widen(title);
    if (t != w.title)
    {
        w.title = t;
        SetWindowTextW(w.hwnd, t.c_str());
    }
}

void SyncGameWindows()
{
    const GameView v = g_game.View();
    if (v.layout == GameView::None)
    {
        DestroyGameWindows();
        return;
    }
    if (v.layout == GameView::Main)
    {
        DestroyMultiWindows();
        EnsureMainWindow();
        RenderWin(*g_mainWin, *v.grids[0], v.title);
        return;
    }
    if (g_mainWin && IsWindowVisible(g_mainWin->hwnd)) ShowWindow(g_mainWin->hwnd, SW_HIDE);
    if (g_multiWins.size() != v.grids.size() || g_multiUnits != v.units) CreateMultiWindows(v);
    for (size_t i = 0; i < g_multiWins.size(); ++i) RenderWin(*g_multiWins[i], *v.grids[i], v.title);
}
}  // namespace
