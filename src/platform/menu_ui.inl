// menu_ui.inl -- included by main.cpp only, after its shared state. Do not compile on its own.
//
// The title window of the original (FrameGet + LeftPanel + RightPanel): Game!/Options/About/Exit on
// the left, on the right a title, a scrolling text, two buttons and on Options the volume slider.
// Black with white borders, drawn by hand into the window's back buffer; sizes follow the window
// like the original's componentResized handler did.

namespace
{
enum MenuButton { BtnGame, BtnOptions, BtnAbout, BtnExit, BtnA, BtnB, BtnCount };
enum MenuPanel { PanelNone = -1, PanelStart = 0, PanelOptions = 1, PanelAbout = 2 };

struct WordBox
{
    RECT r;
    std::wstring word;
};

struct MenuState
{
    HWND hwnd = nullptr;
    Surface surf;
    int panel = PanelNone;
    std::string log = Texts::kLogIntro;
    float volume = 50;
    bool dragging = false;
    int pressed = -1;
    int scroll = 0;
    bool toBottom = false;
    bool dirty = true;
    double shuffleAcc = 0;
    // What the text area shows; in the secret mode a shuffled copy, never the text itself.
    std::string shownLog, shownLegacy, shownRecommend, shownAbout;
    bool shuffled = false;
    // Layout of the last paint.
    RECT btn[BtnCount] = {};
    bool btnVisible[BtnCount] = {};
    RECT text = {}, slider = {}, sliderLabel = {}, title = {};
    int textHeight = 0;
    std::vector<WordBox> words;
};

MenuState g_menu;
HFONT g_secretFont = nullptr;

void LoadMenuFont()
{
    const fs::path font = fs::path(g_dataDir) / L"font" / L"his-toung.ttf";
    AddFontResourceExW(font.c_str(), FR_PRIVATE, nullptr);
}

const std::string& MenuText()
{
    static const std::string legacy = Texts::kLegacyKeys, recommend = Texts::kRecommendKeys, about = Texts::kAbout, empty;
    switch (g_menu.panel)
    {
    case PanelStart: return g_menu.shuffled ? g_menu.shownLog : g_menu.log;
    case PanelOptions:
        if (g_game.legacy) return g_menu.shuffled ? g_menu.shownLegacy : legacy;
        return g_menu.shuffled ? g_menu.shownRecommend : recommend;
    case PanelAbout: return g_menu.shuffled ? g_menu.shownAbout : about;
    default: return empty;
    }
}

// Word-wraps `text` into `width` pixels; returns the height and, if asked, every word's box.
int LayoutText(HDC dc, const std::wstring& text, int width, int lineH, std::vector<WordBox>* boxes)
{
    int x = 0, y = 0;
    size_t i = 0;
    const int spaceW = [&] { SIZE s; GetTextExtentPoint32W(dc, L" ", 1, &s); return int(s.cx); }();
    while (i < text.size())
    {
        const wchar_t c = text[i];
        if (c == L'\n') { x = 0; y += lineH; ++i; continue; }
        if (c == L' ') { if (x > 0) x += spaceW; ++i; continue; }
        size_t j = i;
        while (j < text.size() && text[j] != L' ' && text[j] != L'\n') ++j;
        std::wstring word = text.substr(i, j - i);
        SIZE sz;
        GetTextExtentPoint32W(dc, word.c_str(), int(word.size()), &sz);
        if (x > 0 && x + sz.cx > width) { x = 0; y += lineH; }
        // A word wider than the whole line is broken where it has to be.
        while (sz.cx > width && word.size() > 1)
        {
            size_t fit = word.size() - 1;
            for (; fit > 1; --fit)
            {
                GetTextExtentPoint32W(dc, word.c_str(), int(fit), &sz);
                if (sz.cx <= width) break;
            }
            if (boxes) boxes->push_back({RECT{x, y, x + int(sz.cx), y + lineH}, word.substr(0, fit)});
            word = word.substr(fit);
            x = 0;
            y += lineH;
            GetTextExtentPoint32W(dc, word.c_str(), int(word.size()), &sz);
        }
        if (boxes) boxes->push_back({RECT{x, y, x + int(sz.cx), y + lineH}, word});
        x += int(sz.cx);
        i = j;
    }
    return y + lineH;
}

void DrawButton(HDC dc, const RECT& r, const wchar_t* label, HFONT font, bool inverted, bool pressed)
{
    const COLORREF bg = pressed ? RGB(80, 80, 80) : inverted ? RGB(255, 255, 255) : RGB(0, 0, 0);
    const COLORREF fg = inverted && !pressed ? RGB(0, 0, 0) : RGB(255, 255, 255);
    HBRUSH b = CreateSolidBrush(bg);
    FillRect(dc, &r, b);
    DeleteObject(b);
    HBRUSH frame = CreateSolidBrush(inverted ? RGB(0, 0, 0) : RGB(255, 255, 255));
    FrameRect(dc, &r, frame);
    DeleteObject(frame);
    SelectObject(dc, font);
    SetTextColor(dc, fg);
    RECT t = r;
    DrawTextW(dc, label, -1, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// RightPanel/LeftPanel layout for a client area of w x h pixels at `scale` (pixels per 1/96 inch).
void DrawMenu(Surface& s, int w, int h, float scale)
{
    MenuState& m = g_menu;
    s.Ensure(w, h);
    HDC dc = s.dc;
    SetBkMode(dc, TRANSPARENT);
    RECT all{0, 0, w, h};
    FillRect(dc, &all, HBRUSH(GetStockObject(BLACK_BRUSH)));
    auto S = [&](double v) { return int(v * scale + 0.5); };
    const double frameW = w / scale + 16, frameH = h / scale + 39;  // the original sized by its frame
    const int fontB = std::max(12, int(frameH / 30));
    HFONT fa = MakeFont(L"Arial", S(fontB * 2)), fb = MakeFont(L"Arial", S(fontB));

    const int leftW = S(frameW / 4);
    const int bx = S(10), bw = leftW - S(20);
    m.btn[BtnGame] = {bx, S(10), bx + bw, S(60)};
    m.btn[BtnOptions] = {bx, S(80), bx + bw, S(130)};
    m.btn[BtnAbout] = {bx, S(150), bx + bw, S(200)};
    m.btn[BtnExit] = {bx, h - S(110), bx + bw, h - S(10)};
    static const wchar_t* kLeft[] = {L"Game!", L"Options", L"About", L"Exit"};
    for (int i = 0; i < 4; ++i)
    {
        m.btnVisible[i] = true;
        DrawButton(dc, m.btn[i], kLeft[i], i == BtnExit ? fa : fb, false, m.pressed == i);
    }

    const int rx = leftW, rw = w - leftW;
    m.btnVisible[BtnA] = m.btnVisible[BtnB] = false;
    m.slider = m.sliderLabel = m.text = m.title = RECT{};
    m.words.clear();
    if (m.panel != PanelNone)
    {
        // Title label.
        const bool finale = g_game.Special() && g_game.Running() && g_game.Item() == 3;
        HFONT tf = fa;
        if (finale)
        {
            if (!g_secretFont) g_secretFont = MakeFont(Widen(Texts::kSecretFont).c_str(), S(24));
            tf = g_secretFont;
        }
        static const wchar_t* kTitles[] = {L"Please select the mode.", L"Options", L"About"};
        m.title = {rx, 0, w, S(fontB * 2 * 1.4)};
        SelectObject(dc, tf);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT tr = m.title;
        DrawTextW(dc, finale ? Widen(Texts::kSecretWords).c_str() : kTitles[m.panel], -1, &tr,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        int bottom = h;
        if (m.panel == PanelOptions)
        {
            const int sh = S(frameH / 10);
            m.slider = {rx, h - sh, w, h};
            m.sliderLabel = {rx, h - sh - S(fontB * 1.4), w, h - sh};
            SelectObject(dc, fb);
            wchar_t label[64];
            swprintf(label, 64, L"Volume: %.1f", double(m.volume));
            RECT lr = m.sliderLabel;
            lr.left += S(2);
            DrawTextW(dc, label, -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            const int thumbW = S(11), pad = S(8);
            const int trackL = rx + pad, trackR = w - pad, cy = (m.slider.top + m.slider.bottom) / 2;
            s.FillRect(trackL, cy - S(2), trackR, cy + S(2), Surface::Pack(128, 128, 128));
            const int tx = trackL + int((trackR - trackL - thumbW) * m.volume / 100.0f);
            s.FillRect(tx, cy - S(8), tx + thumbW - S(5), cy + S(8), Surface::Pack(255, 255, 255));
            HBRUSH g = CreateSolidBrush(RGB(128, 128, 128));
            RECT thumb{tx, cy - S(8), tx + thumbW - S(5), cy + S(8)};
            FrameRect(dc, &thumb, g);
            DeleteObject(g);
            bottom = m.sliderLabel.top;
        }
        if (m.panel == PanelStart || m.panel == PanelOptions)
        {
            const int bwid = int(frameW / 3 * scale), bh = bwid / 3, gap = S(5);
            const int total = bwid * 2 + gap;
            const int x0 = rx + (rw - total) / 2, y0 = bottom - bh - gap;
            m.btn[BtnA] = {x0, y0, x0 + bwid, y0 + bh};
            m.btn[BtnB] = {x0 + bwid + gap, y0, x0 + total, y0 + bh};
            m.btnVisible[BtnA] = m.btnVisible[BtnB] = true;
            const bool opts = m.panel == PanelOptions;
            DrawButton(dc, m.btn[BtnA], opts ? L"Legacy" : L"Normal", fa, opts && g_game.legacy, m.pressed == BtnA);
            DrawButton(dc, m.btn[BtnB], opts ? L"Recommended" : L"Challenge", fa, opts && !g_game.legacy,
                       m.pressed == BtnB);
            bottom = y0 - gap;
        }
        // The text area with its white border; scrolled by the wheel, the log follows its end.
        m.text = {rx, m.title.bottom, w, bottom};
        HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
        FrameRect(dc, &m.text, white);
        DeleteObject(white);
        const int pad = S(4);
        RECT inner{m.text.left + pad, m.text.top + pad, m.text.right - pad, m.text.bottom - pad};
        SelectObject(dc, fb);
        TEXTMETRICW tm;
        GetTextMetricsW(dc, &tm);
        const int lineH = int(tm.tmHeight);
        const std::wstring txt = Widen(MenuText());
        std::vector<WordBox> boxes;
        m.textHeight = LayoutText(dc, txt, std::max(1, int(inner.right - inner.left)), lineH, &boxes);
        const int viewH = std::max(1, int(inner.bottom - inner.top));
        const int maxScroll = std::max(0, m.textHeight - viewH);
        if (m.toBottom) { m.scroll = maxScroll; m.toBottom = false; }
        m.scroll = std::clamp(m.scroll, 0, maxScroll);
        HRGN clip = CreateRectRgn(inner.left, inner.top, inner.right, inner.bottom);
        SelectClipRgn(dc, clip);
        SetTextColor(dc, RGB(255, 255, 255));
        for (WordBox& b : boxes)
        {
            OffsetRect(&b.r, inner.left, inner.top - m.scroll);
            if (b.r.bottom < inner.top || b.r.top > inner.bottom) continue;
            TextOutW(dc, b.r.left, b.r.top, b.word.c_str(), int(b.word.size()));
        }
        SelectClipRgn(dc, nullptr);
        DeleteObject(clip);
        if (maxScroll > 0)
        {
            const int barH = std::max(S(20), viewH * viewH / m.textHeight);
            const int barY = inner.top + (viewH - barH) * m.scroll / maxScroll;
            s.FillRect(m.text.right - S(5), barY, m.text.right - S(2), barY + barH, Surface::Pack(128, 128, 128));
        }
        m.words = std::move(boxes);
    }
    SelectObject(dc, GetStockObject(SYSTEM_FONT));
    DeleteObject(fa);
    DeleteObject(fb);
    GdiFlush();
}

void MenuInvalidate()
{
    g_menu.dirty = true;
    if (g_menu.hwnd) InvalidateRect(g_menu.hwnd, nullptr, FALSE);
}

// RightPanel.checkIfOpen: the open panel's button closes it, another one opens that.
void MenuToggle(int panel)
{
    g_menu.panel = g_menu.panel == panel ? PanelNone : panel;
    g_menu.scroll = 0;
    g_menu.toBottom = panel == PanelStart;
    MenuInvalidate();
}

void MenuAppend(const std::string& s)
{
    g_menu.log += s;
    g_menu.toBottom = true;
    MenuInvalidate();
}

void MenuGameStarted(const std::string& firstLevel) { MenuAppend(Texts::NextLevelLine(firstLevel)); }

// Every cleared level goes into the log; the original only wrote it while the Game! panel was open.
void MenuLevelCleared(const LevelCleared& c)
{
    if (c.finish && c.secret) g_menu.log = Texts::SecretFarewell();
    else g_menu.log += Texts::Cleared(c);
    g_menu.toBottom = true;
    MenuInvalidate();
}

void MenuStartMode(GameMode mode)
{
    if (g_game.Running())
    {
        MenuAppend("Game is already running!\n");
        return;
    }
    g_game.Start(mode);
    const auto& list = mode == GameMode::Challenge ? g_content.campaign.challenge : g_content.campaign.normal;
    MenuGameStarted(list.empty() ? std::string() : list[0]);
}

void MenuSetVolume(int x)
{
    const RECT& r = g_menu.slider;
    const float scale = DpiScale(g_menu.hwnd);
    const int pad = int(8 * scale), thumbW = int(11 * scale);
    const float v = float(x - (r.left + pad) - thumbW / 2) * 100.0f / float(std::max(1, int(r.right - r.left - 2 * pad - thumbW)));
    g_menu.volume = float(int(std::clamp(v, 0.0f, 100.0f) + 0.5f));
    Audio::SetVolume(g_menu.volume);
    MenuInvalidate();
}

// The secret mode scrambles the menu's texts while it runs, a few times a second (the original did
// it on every pass of its loop, every 2 ms, and kept the scrambled texts afterwards).
void MenuTick(double ms)
{
    const bool secret = g_game.Running() && g_game.Special();
    if (secret)
    {
        g_menu.shuffleAcc += ms;
        if (!g_menu.shuffled || g_menu.shuffleAcc >= 100)
        {
            g_menu.shuffleAcc = 0;
            g_menu.shownLog = Texts::Shuffled(g_menu.log, g_menuRng);
            g_menu.shownLegacy = Texts::Shuffled(Texts::kLegacyKeys, g_menuRng);
            g_menu.shownRecommend = Texts::Shuffled(Texts::kRecommendKeys, g_menuRng);
            g_menu.shownAbout = Texts::Shuffled(Texts::kAbout, g_menuRng);
            g_menu.shuffled = true;
            MenuInvalidate();
        }
    }
    else if (g_menu.shuffled)
    {
        g_menu.shuffled = false;
        MenuInvalidate();
    }
}

int MenuHit(int x, int y)
{
    const POINT p{x, y};
    for (int i = 0; i < BtnCount; ++i)
        if (g_menu.btnVisible[i] && PtInRect(&g_menu.btn[i], p)) return i;
    return -1;
}

void MenuClick(int id)
{
    switch (id)
    {
    case BtnGame: MenuToggle(PanelStart); break;
    case BtnOptions: MenuToggle(PanelOptions); break;
    case BtnAbout: MenuToggle(PanelAbout); break;
    case BtnExit: g_quit = true; PostQuitMessage(0); break;
    case BtnA:
        if (g_menu.panel == PanelStart) MenuStartMode(GameMode::Normal);
        else { g_game.legacy = true; MenuInvalidate(); }
        break;
    case BtnB:
        if (g_menu.panel == PanelStart) MenuStartMode(GameMode::Challenge);
        else { g_game.legacy = false; MenuInvalidate(); }
        break;
    default: break;
    }
}

void MenuLinkClick(int x, int y)
{
    if (g_menu.panel != PanelAbout || g_menu.shuffled) return;
    const POINT p{x, y};
    const std::wstring link = Widen(Texts::kLink);
    for (const WordBox& b : g_menu.words)
        if (b.word == link && PtInRect(&b.r, p))
        {
            // explorer.exe hands an address to the default browser; no shell32 import for one link.
            std::wstring cmd = L"explorer.exe \"" + link + L"\"";
            STARTUPINFOW si = {sizeof(si)};
            PROCESS_INFORMATION pi = {};
            if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
            {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
            }
        }
}

LRESULT CALLBACK MenuProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        DrawMenu(g_menu.surf, rc.right, rc.bottom, DpiScale(hwnd));
        BitBlt(dc, 0, 0, rc.right, rc.bottom, g_menu.surf.dc, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        g_menu.dirty = false;
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: MenuInvalidate(); return 0;
    case WM_DPICHANGED:
    {
        const RECT* r = reinterpret_cast<const RECT*>(lp);
        SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        const int x = short(LOWORD(lp)), y = short(HIWORD(lp));
        const POINT p{x, y};
        if (g_menu.panel == PanelOptions && PtInRect(&g_menu.slider, p))
        {
            g_menu.dragging = true;
            SetCapture(hwnd);
            MenuSetVolume(x);
            return 0;
        }
        g_menu.pressed = MenuHit(x, y);
        if (g_menu.pressed >= 0) { SetCapture(hwnd); MenuInvalidate(); }
        else MenuLinkClick(x, y);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (g_menu.dragging) MenuSetVolume(short(LOWORD(lp)));
        return 0;
    case WM_LBUTTONUP:
    {
        ReleaseCapture();
        if (g_menu.dragging) { g_menu.dragging = false; return 0; }
        const int hit = MenuHit(short(LOWORD(lp)), short(HIWORD(lp)));
        const int was = g_menu.pressed;
        g_menu.pressed = -1;
        MenuInvalidate();
        if (hit >= 0 && hit == was) MenuClick(hit);
        return 0;
    }
    case WM_MOUSEWHEEL:
    {
        const float scale = DpiScale(hwnd);
        g_menu.scroll -= int(GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * 3 * 18 * scale);
        MenuInvalidate();
        return 0;
    }
    case WM_CLOSE:
        g_quit = true;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void CreateMenuWindow()
{
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = MenuProc;
    wc.hInstance = g_inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_GEORUSH));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"GeoRushMenu";
    RegisterClassExW(&wc);
    const float scale = DpiScale(nullptr);
    g_menu.hwnd = CreateWindowExW(0, wc.lpszClassName, L"GeoRush", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                  int(600 * scale), int(400 * scale), nullptr, nullptr, g_inst, nullptr);
    ShowWindow(g_menu.hwnd, SW_SHOW);
    UpdateWindow(g_menu.hwnd);
}
}  // namespace
