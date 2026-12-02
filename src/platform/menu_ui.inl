// menu_ui.inl -- included by main.cpp only, after its shared state. Do not compile on its own.
//
// The title window: on the left the game's name and PLAY / LEVELS / OPTIONS / ABOUT / EXIT, on the
// right the open panel, over the game's back wall: its boxes are blocks of the game, few colours
// (MenuStyle). Drawn by hand into the window's back buffer in design units of a 760 x 480 client area,
// scaled to the real one (DPI and resizing alike); it moves on a clock of its own (MenuTick).
//
// PLAY: both modes with their progress and "continue", and the log of the run. LEVELS: the level
// selector of the normal and the challenge mode (the secret levels are never listed); a level opens
// once the one before it is cleared (sim/Save.h). OPTIONS: controls, volume, deleting the progress.
// ABOUT: the text and the totals of the save.

namespace
{
// ---------------------------------------------------------------- style

struct MenuStyle
{
    const wchar_t* font;   // one face for everything
    COLORREF bg, ink, mute, faint, accent, accentInk;
    int line;              // stroke width in design units
};

// Chosen by DEV in the menu surveys: Bahnschrift, cyan as the one accent (the colour of the player
// cubes; round 1); boxes as blocks of the game, its back wall behind, the story's figure before the name,
// hologram stripes under the mouse, pages that pop in, a log that types, LED fields as bars (round 23).
const MenuStyle g_style = {L"Bahnschrift", RGB(0, 0, 0), RGB(255, 255, 255), RGB(140, 140, 140), RGB(44, 44, 44),
                           RGB(50, 200, 255), RGB(0, 0, 0), 2};

// Drawing of the game windows the menu borrows (game_windows.inl comes after this file).
uint32_t Mix(uint32_t a, uint32_t b, float t);
void RoundFill(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, float r, float alpha, float zDepth);
void Led(Surface& s, int x0, int y0, int cs, uint32_t dark, uint32_t lit, bool on);
void DrawJelly(Surface& s, const Pose& p, int x, int y, int size, uint32_t c, double t);
void MenuSlab(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, int depth, float radius);
const std::vector<uint32_t>& MenuLevelPicture(const Level& lv, int px, int fine);
void DrawSplash(Surface& s, int w, int h, float scale, double el, RECT* mark = nullptr, RECT* lockup = nullptr);

const uint32_t kSplashGround = Surface::Pack(8, 10, 15);  // the Einspiel's ground, ProjektZ's

// ---------------------------------------------------------------- state

enum MenuPanel { PanelPlay, PanelLevels, PanelOptions, PanelAbout, PanelCount };
constexpr int kFromSplash = PanelCount;  // turnFrom: the menu comes up after the Einspiel
enum HitId { HitNone, HitNav, HitExit, HitContinue, HitRestart, HitTab, HitLevel, HitControls, HitSlider, HitDeleteSave, HitLink };

struct Hit
{
    RECT r;
    HitId id;
    int arg;
};

struct WordBox
{
    RECT r;
    std::wstring word;
};

struct MenuState
{
    HWND hwnd = nullptr;
    Surface surf;
    int panel = PanelPlay;
    GameMode levelsMode = GameMode::Normal;
    std::string log = Texts::kLogIntro;
    float volume = 50;
    bool dragging = false;
    int scroll = 0;
    bool toBottom = false;  // the intro is read from its top; once a run writes, the log follows its end
    bool dirty = true;
    double shuffleAcc = 0;
    // What the text areas show; in the secret mode a shuffled copy, never the text itself.
    std::string shownLog, shownLegacy, shownRecommend, shownAbout;
    bool shuffled = false;
    // Layout of the last paint.
    std::vector<Hit> hits;
    std::vector<WordBox> words;
    RECT slider = {};
    int textHeight = 0, lineH = 16;
    HitId hoverId = HitNone, pressId = HitNone;
    int hoverArg = -1, pressArg = -1;
    bool tracking = false;
    // Motion: the menu's own clock (ms, MenuTick), when it was last drawn, and when things began.
    double clock = 0, paintedAt = -1e9;
    int hoverFrom = -1;                  // the nav button (4: EXIT) the mouse left, and when it came to the next
    double hoverAt = -1e9;
    int turnFrom = -1;                   // the page before, and when the page changed
    double turnAt = -1e9;
    size_t logFrom = std::string::npos;  // where the log's typing went on from (bytes), and when
    double logAt = -1e9;
    bool blinkOn = false;                // the log's cursor as last drawn
    // While nothing else moves only the figure before the name is drawn again: where it stands (pixels),
    // and the wall under it.
    RECT figure = {};
    int figureX = 0, figureY = 0, figureSize = 0;
    std::vector<uint32_t> figureUnder;
    // The Einspiel before the menu (view/Splash): whether it runs, and when it began.
    bool splash = false;
    double splashAt = -1e9;
};

MenuState g_menu;
HFONT g_secretFont = nullptr;
int g_secretFontPx = 0;

void LoadMenuFont()
{
    const fs::path font = fs::path(g_dataDir) / L"font" / L"his-toung.ttf";
    AddFontResourceExW(font.c_str(), FR_PRIVATE, nullptr);
}

const std::vector<std::string>& ModeList(GameMode m)
{
    return m == GameMode::Challenge ? g_content.campaign.challenge : g_content.campaign.normal;
}

const std::string& ShownText(const std::string& real, const std::string& shuffled)
{
    return g_menu.shuffled ? shuffled : real;
}

// ---------------------------------------------------------------- drawing helpers

struct Ctx
{
    Surface& s;
    HDC dc;
    double k;
    int ox, oy;
    int X(double v) const { return ox + int(v * k + 0.5); }
    int Y(double v) const { return oy + int(v * k + 0.5); }
    int S(double v) const { return std::max(1, int(v * k + 0.5)); }
    RECT R(double x0, double y0, double x1, double y1) const { return RECT{X(x0), Y(y0), X(x1), Y(y1)}; }
};

uint32_t Px(COLORREF c) { return Surface::Pack(GetRValue(c), GetGValue(c), GetBValue(c)); }

constexpr COLORREF kNone = CLR_INVALID;

constexpr double kTypeMs = 9;    // the log types a character
constexpr double kTurnMs = 420;  // a page pops in
constexpr double kComeMs = 140;  // the stripes come onto a button under the mouse, or go

float MenuEase(float k)
{
    k = std::clamp(k, 0.0f, 1.0f);
    return 1 - (1 - k) * (1 - k);
}

// How much of the log has typed itself by now (bytes).
size_t LogTyped()
{
    const size_t n = g_menu.log.size();
    if (g_menu.logFrom > n) return n;
    return std::min(n, g_menu.logFrom + size_t(std::max(0.0, (g_menu.clock - g_menu.logAt) / kTypeMs)));
}

// A box: a block of the game, a dark front with round corners, its faces up and to the right. The
// accent's block when on (`fill` the accent), a rim of the accent under the mouse (`stroke` the accent),
// quieter for text areas and totals (`stroke` faint), grey when locked (`fill` faint).
void Box(Ctx& c, RECT r, COLORREF fill, COLORREF stroke, int lw)
{
    const int x0 = r.left, y0 = r.top, x1 = r.right, y1 = r.bottom;
    const bool on = fill == g_style.accent, hot = !on && stroke == g_style.accent;
    const bool quiet = stroke == g_style.faint, locked = fill == g_style.faint;
    const uint32_t accent = Px(g_style.accent);
    const uint32_t front = on ? accent : locked ? 0x2A2A2A : quiet ? 0x151515 : hot ? 0x262626 : 0x1E1E1E;
    const float rad = float(c.S(4));
    MenuSlab(c.s, x0, y0, x1, y1, front, c.S((y1 - y0) / c.k > 60 ? 7 : 5), rad);
    if (hot)
    {
        RoundFill(c.s, x0, y0, x1, y1, accent, rad, 1, -1);
        RoundFill(c.s, x0 + lw, y0 + lw, x1 - lw, y1 - lw, front, std::max(0.0f, rad - float(lw)), 1, -1);
    }
}

// Under the mouse: hologram stripes flow through the button like the warning of a beam; `lift` 0..1 how
// far they have come in (or gone).
void HoverStripes(Ctx& c, RECT r, bool on, float lift)
{
    if (lift <= 0) return;
    GdiFlush();
    const int in = c.S(4), period = c.S(13), shift = int(std::fmod(g_menu.clock, 700.0) / 700.0 * period);
    const uint32_t col = on ? 0xFFFFFF : Px(g_style.accent);
    for (int y = std::max(0, int(r.top) + in); y < std::min(c.s.h, int(r.bottom) - in); ++y)
        for (int x = std::max(0, int(r.left) + in); x < std::min(c.s.w, int(r.right) - in); ++x)
        {
            const int u = ((x - y - shift) % period + period) % period;
            if (u * 2 >= period) continue;
            uint32_t& p = c.s.px[size_t(y) * size_t(c.s.w) + size_t(x)];
            p = Mix(p, col, (on ? 0.22f : 0.3f) * lift);
        }
}

// One segment of a progress or volume bar: an LED field of the game, its plate lying in the depth, its
// light rising from it when on.
void LedSegment(Ctx& c, RECT r, bool on)
{
    const int w = r.right - r.left, h = r.bottom - r.top, cs = std::min(w, h);
    Led(c.s, r.left + (w - cs) / 2, r.bottom - cs, cs, 0x3A3A3A, Px(g_style.accent), on);
}

struct Fonts
{
    HFONT big, title, num, label, body, small;
    Fonts(Ctx& c)
    {
        const auto make = [&](double px, int weight) {
            return CreateFontW(-c.S(px), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                               CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_style.font);
        };
        big = make(30, FW_BOLD);
        title = make(21, FW_SEMIBOLD);
        num = make(26, FW_BOLD);
        label = make(14, FW_SEMIBOLD);
        body = make(13, FW_NORMAL);
        small = make(11, FW_NORMAL);
    }
    ~Fonts()
    {
        for (HFONT f : {big, title, num, label, body, small}) DeleteObject(f);
    }
};

void Text(Ctx& c, HFONT f, COLORREF color, RECT r, const std::wstring& s, UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE)
{
    SelectObject(c.dc, f);
    SetTextColor(c.dc, color);
    DrawTextW(c.dc, s.c_str(), -1, &r, fmt | DT_NOPREFIX);
}

void AddHit(RECT r, HitId id, int arg = 0) { g_menu.hits.push_back({r, id, arg}); }
bool Hovered(HitId id, int arg = 0) { return g_menu.hoverId == id && g_menu.hoverArg == arg; }

// A button: a block, the accent's when on; under the mouse a rim of the accent and its stripes (`lift`
// how far they have come; -1: all there while `hover`).
void Button(Ctx& c, RECT r, const std::wstring& label, HFONT f, bool on, bool hover, bool enabled = true,
            UINT fmt = DT_CENTER | DT_VCENTER | DT_SINGLELINE, float lift = -1)
{
    if (lift < 0) lift = hover ? 1.0f : 0.0f;
    const COLORREF stroke = on || hover ? g_style.accent : enabled ? g_style.ink : g_style.faint;
    Box(c, r, on ? g_style.accent : g_style.bg, stroke, c.S(g_style.line));
    HoverStripes(c, r, on, lift);
    RECT t = r;
    if (!(fmt & (DT_CENTER | DT_RIGHT))) t.left += c.S(14);
    Text(c, f, on ? g_style.accentInk : enabled ? g_style.ink : g_style.mute, t, label, fmt);
}

// A padlock of straight lines, `h` pixels high, centred in r.
void Padlock(Ctx& c, RECT r, int h, COLORREF color)
{
    const int w = h * 3 / 4, cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2, lw = std::max(1, h / 8);
    const int bx = cx - w / 2, by = cy - h / 2 + h * 2 / 5;
    c.s.FillRect(bx, by, bx + w, cy + h / 2, Px(color));
    const int sx0 = bx + w / 5, sx1 = bx + w - w / 5, sy = cy - h / 2;
    c.s.FillRect(sx0, sy, sx0 + lw, by, Px(color));
    c.s.FillRect(sx1 - lw, sy, sx1, by, Px(color));
    c.s.FillRect(sx0, sy, sx1, sy + lw, Px(color));
}

// A picture `pw` x `ph` scaled into r, each pixel the mean of what it covers, dimmed by `dim` (0: not).
void Scaled(Ctx& c, RECT r, const std::vector<uint32_t>& pic, int pw, int ph, float dim)
{
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0 || pic.size() < size_t(pw) * size_t(ph)) return;
    GdiFlush();
    for (int y = 0; y < h; ++y)
    {
        const int dy = r.top + y;
        if (dy < 0 || dy >= c.s.h) continue;
        const int sy0 = y * ph / h, sy1 = std::max(sy0 + 1, (y + 1) * ph / h);
        for (int x = 0; x < w; ++x)
        {
            const int dx = r.left + x;
            if (dx < 0 || dx >= c.s.w) continue;
            const int sx0 = x * pw / w, sx1 = std::max(sx0 + 1, (x + 1) * pw / w);
            uint32_t rr = 0, gg = 0, bb = 0, n = 0;
            for (int sy = sy0; sy < sy1; ++sy)
                for (int sx = sx0; sx < sx1; ++sx)
                {
                    const uint32_t v = pic[size_t(sy) * size_t(pw) + size_t(sx)];
                    rr += (v >> 16) & 0xFF, gg += (v >> 8) & 0xFF, bb += v & 0xFF, ++n;
                }
            uint32_t v = (rr / n) << 16 | (gg / n) << 8 | (bb / n);
            if (dim > 0) v = Mix(v, 0, dim);
            c.s.px[size_t(dy) * size_t(c.s.w) + size_t(dx)] = v;
        }
    }
}

// A level's preview: the level as the game shows it a second after it starts (its first window), drawn
// once at a size of its own and scaled to the tile.
void LookThumb(Ctx& c, const Level& lv, RECT r)
{
    constexpr int kPx = 128;
    Scaled(c, r, MenuLevelPicture(lv, kPx, 2), kPx, kPx, 0);
}

// Behind everything the game's back wall, dimmed far down: an empty room with a ceiling and a floor, the
// player's cube bottom right, its panels, pipes and lights as a level shows them. Scaled to the window
// once per size.
std::vector<uint32_t> g_wall;  // the back wall at the window's size
int g_wallW = 0, g_wallH = 0;

void BackWall(Ctx& c, int w, int h)
{
    std::vector<uint32_t>& kept = g_wall;
    int& keptW = g_wallW;
    int& keptH = g_wallH;
    if (keptW != w || keptH != h)
    {
        constexpr int kPx = 960;
        Level lv;
        lv.name = lv.file = "MenuWall";
        Screen sc;
        sc.grid = Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), Tile::Empty));
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
                if (y < 4 || y >= 19) sc.grid[size_t(y)][size_t(x)] = Tile::Wall;
        sc.grid[18][22] = Tile::PlayerActive;
        lv.screens.push_back(sc);
        const int side = std::max(w, h);  // as wide as the window, its middle rows
        Scaled(c, RECT{(w - side) / 2, (h - side) / 2, (w - side) / 2 + side, (h - side) / 2 + side}, MenuLevelPicture(lv, kPx, 2), kPx, kPx, 0.8f);
        kept.assign(c.s.px, c.s.px + size_t(w) * size_t(h));
        keptW = w;
        keptH = h;
        return;
    }
    GdiFlush();
    std::copy(kept.begin(), kept.end(), c.s.px);
}

// Word-wraps `text` into `width` pixels; returns the height and, if asked, every word's box.
int LayoutText(HDC dc, const std::wstring& text, int width, int lineH, std::vector<WordBox>* boxes)
{
    int x = 0, y = 0;
    size_t i = 0;
    const int spaceW = [&] { SIZE s; GetTextExtentPoint32W(dc, L" ", 1, &s); return int(s.cx); }();
    while (i < text.size())
    {
        const wchar_t ch = text[i];
        if (ch == L'\n') { x = 0; y += lineH; ++i; continue; }
        if (ch == L' ') { if (x > 0) x += spaceW; ++i; continue; }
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

// A framed text area with its own scroll position (the wheel scrolls it; the log follows its end).
void TextArea(Ctx& c, RECT box, const std::string& full, HFONT f, const wchar_t* heading, HFONT headFont)
{
    // The log (the area with a heading) is a console: what it gets types itself, a cursor blinks at its end.
    const bool console = heading != nullptr;
    const std::string text = console ? full.substr(0, std::min(full.size(), LogTyped())) : full;
    Box(c, box, kNone, g_style.faint, c.S(g_style.line));
    RECT inner{box.left + c.S(12), box.top + c.S(10), box.right - c.S(14), box.bottom - c.S(10)};
    if (heading)
    {
        Text(c, headFont, g_style.mute, RECT{inner.left, inner.top, inner.right, inner.top + c.S(16)}, heading);
        inner.top += c.S(22);
    }
    SelectObject(c.dc, f);
    TEXTMETRICW tm;
    GetTextMetricsW(c.dc, &tm);
    const int lineH = int(tm.tmHeight);
    std::vector<WordBox> boxes;
    g_menu.textHeight = LayoutText(c.dc, Widen(text), std::max(1, int(inner.right - inner.left)), lineH, &boxes);
    // Whole lines only: the view ends on a line, and the wheel moves by lines.
    const int viewH = std::max(lineH, int(inner.bottom - inner.top) / lineH * lineH);
    inner.bottom = inner.top + viewH;
    g_menu.lineH = lineH;
    const int maxScroll = std::max(0, g_menu.textHeight - viewH);
    if (g_menu.toBottom) { g_menu.scroll = maxScroll; g_menu.toBottom = false; }
    g_menu.scroll = std::clamp(g_menu.scroll, 0, maxScroll);
    const std::wstring link = Widen(Texts::kLink);
    for (WordBox& b : boxes) OffsetRect(&b.r, inner.left, inner.top - g_menu.scroll);
    HRGN clip = CreateRectRgn(inner.left, inner.top, inner.right, inner.bottom);
    SelectClipRgn(c.dc, clip);
    for (size_t i = 0; i < boxes.size(); ++i)
    {
        const WordBox& b = boxes[i];
        if (b.r.bottom < inner.top || b.r.top > inner.bottom) continue;
        SetTextColor(c.dc, b.word == link && !g_menu.shuffled ? g_style.accent : g_style.ink);
        TextOutW(c.dc, b.r.left, b.r.top, b.word.c_str(), int(b.word.size()));
    }
    SelectClipRgn(c.dc, nullptr);
    DeleteObject(clip);
    if (console) g_menu.blinkOn = std::fmod(g_menu.clock, 900.0) < 540.0;
    if (console && !boxes.empty() && g_menu.blinkOn)
    {
        const WordBox& b = boxes.back();
        GdiFlush();
        if (b.r.top >= inner.top && b.r.bottom <= inner.bottom + 1)
            c.s.FillRect(b.r.right + c.S(2), b.r.top + c.S(2), b.r.right + c.S(9), b.r.top + lineH - c.S(1), Px(g_style.accent));
    }
    if (maxScroll > 0)
    {
        const int barH = std::max(c.S(20), viewH * viewH / g_menu.textHeight);
        const int barY = inner.top + (viewH - barH) * g_menu.scroll / maxScroll;
        c.s.FillRect(box.right - c.S(7), barY, box.right - c.S(4), barY + barH, Px(g_style.mute));
    }
    for (const WordBox& b : boxes)
        if (b.word == link) AddHit(b.r, HitLink);
    g_menu.words = std::move(boxes);
}

// ---------------------------------------------------------------- panels

const double kW = 760, kH = 480;
const double kPanelX = 228, kRight = 736, kTop = 80, kBottom = 456;

void DrawPlay(Ctx& c, Fonts& f)
{
    const double cardW = (kRight - kPanelX - 16) / 2;
    for (int m = 0; m < 2; ++m)
    {
        const GameMode mode = m ? GameMode::Challenge : GameMode::Normal;
        const auto& list = ModeList(mode);
        const int n = int(list.size()), done = ClearedCount(g_save, g_content.campaign, mode);
        const int beaten = m ? g_save.challengeBeaten : g_save.normalBeaten;
        const double x0 = kPanelX + m * (cardW + 16), x1 = x0 + cardW, y0 = kTop, y1 = kTop + 150;
        Box(c, c.R(x0, y0, x1, y1), kNone, g_style.ink, c.S(g_style.line));
        Text(c, f.label, g_style.ink, c.R(x0 + 14, y0 + 10, x1 - 14, y0 + 30), m ? L"CHALLENGE" : L"NORMAL");
        Text(c, f.small, g_style.mute, c.R(x0 + 14, y0 + 10, x1 - 14, y0 + 30),
             beaten ? L"BEATEN " + std::to_wstring(beaten) + L"×" : std::to_wstring(n) + L" LEVELS",
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        wchar_t prog[32];
        swprintf(prog, 32, L"%d / %d", done, n);
        Text(c, f.num, g_style.ink, c.R(x0 + 14, y0 + 34, x1 - 14, y0 + 72), prog);
        // One LED field per level: the cleared ones shine.
        const double bx0 = x0 + 14, bx1 = x1 - 14, gap = 2, segW = n ? (bx1 - bx0 - gap * (n - 1)) / n : 0;
        for (int i = 0; i < n; ++i)
        {
            const bool cleared = g_save.levels.count(list[size_t(i)]) && g_save.levels.at(list[size_t(i)]).cleared > 0;
            const double sx = bx0 + i * (segW + gap);
            LedSegment(c, c.R(sx, y0 + 78, sx + segW, y0 + 94), cleared);
        }
        // Nothing cleared: START. Partway: CONTINUE at the next level, or FROM 01. All cleared: PLAY AGAIN.
        const bool partway = done > 0 && done < n;
        wchar_t cont[48];
        swprintf(cont, 48, partway ? L"CONTINUE · %02d" : done == n && n ? L"PLAY AGAIN" : L"START",
                 ContinueIndex(g_save, g_content.campaign, mode) + 1);
        const RECT cb = c.R(x0 + 14, y0 + 104, partway ? x1 - 104 : x1 - 14, y0 + 136);
        Button(c, cb, cont, f.label, true, Hovered(HitContinue, m), n > 0);
        AddHit(cb, HitContinue, m);
        if (partway)
        {
            const RECT rb = c.R(x1 - 94, y0 + 104, x1 - 14, y0 + 136);
            Button(c, rb, L"FROM 01", f.small, false, Hovered(HitRestart, m));
            AddHit(rb, HitRestart, m);
        }
    }
    TextArea(c, c.R(kPanelX, kTop + 166, kRight, kBottom), ShownText(g_menu.log, g_menu.shownLog), f.body, L"LOG", f.small);
}

void DrawLevels(Ctx& c, Fonts& f)
{
    const GameMode mode = g_menu.levelsMode;
    for (int m = 0; m < 2; ++m)
    {
        const GameMode tm = m ? GameMode::Challenge : GameMode::Normal;
        wchar_t label[48];
        swprintf(label, 48, L"%ls   %d / %d", m ? L"CHALLENGE" : L"NORMAL", ClearedCount(g_save, g_content.campaign, tm),
                 int(ModeList(tm).size()));
        const RECT r = c.R(kPanelX + m * 186, kTop, kPanelX + m * 186 + 176, kTop + 32);
        Button(c, r, label, f.label, tm == mode, Hovered(HitTab, m));
        AddHit(r, HitTab, m);
    }
    const auto& list = ModeList(mode);
    const int n = int(list.size());
    std::wstring info = L"PICK A LEVEL.";
    const auto describe = [&](int i) {
        const std::string& name = list[size_t(i)];
        wchar_t b[200];
        if (!LevelOpen(g_save, g_content.campaign, mode, i))
            swprintf(b, 200, L"%02d  ·  LOCKED: CLEAR LEVEL %02d FIRST", i + 1, i);
        else if (g_save.levels.count(name) && g_save.levels.at(name).cleared > 0)
        {
            const LevelRecord& rec = g_save.levels.at(name);
            swprintf(b, 200, L"%02d  ·  %ls  ·  BEST: %d DEATHS, %d MOVES", i + 1, Widen(name).c_str(), rec.bestDeaths, rec.bestMoves);
        }
        else swprintf(b, 200, L"%02d  ·  %ls  ·  NOT CLEARED YET", i + 1, Widen(name).c_str());
        return std::wstring(b);
    };
    const double gx0 = kPanelX, gx1 = kRight, gy0 = kTop + 46, gy1 = kBottom - 46;
    const int lw = c.S(g_style.line);
    for (int i = 0; i < n; ++i)
    {
        const std::string& name = list[size_t(i)];
        const bool open = LevelOpen(g_save, g_content.campaign, mode, i);
        const bool cleared = g_save.levels.count(name) && g_save.levels.at(name).cleared > 0;
        const bool hover = Hovered(HitLevel, i);
        if (hover) info = describe(i);
        const COLORREF stroke = hover && open ? g_style.accent : open ? g_style.ink : g_style.faint;
        wchar_t num[8];
        swprintf(num, 8, L"%02d", i + 1);
        // Five to a row: a picture of the level's first screen, its number, a square once cleared.
        const int cols = 5, rows = (n + cols - 1) / cols;
        const double gap = 10, w = (gx1 - gx0 - gap * (cols - 1)) / cols;
        const double h = std::min(64.0, (gy1 - gy0 - gap * (rows - 1)) / std::max(1, rows));
        const double x0 = gx0 + (i % cols) * (w + gap), y0 = gy0 + (i / cols) * (h + gap);
        const RECT r = c.R(x0, y0, x0 + w, y0 + h);
        Box(c, r, open ? g_style.bg : g_style.faint, stroke, lw);
        if (open)
        {
            if (const Level* lv = g_content.FindLevel(name)) LookThumb(c, *lv, c.R(x0 + 7, y0 + 7, x0 + h - 7, y0 + h - 7));
        }
        else Padlock(c, c.R(x0 + 7, y0 + 7, x0 + h - 7, y0 + h - 7), c.S(18), g_style.mute);
        Text(c, f.label, open ? g_style.ink : g_style.mute, c.R(x0 + h - 2, y0 + 6, x0 + w - 8, y0 + 26), num,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        if (cleared) c.s.FillRect(c.X(x0 + w - 18), c.Y(y0 + h - 18), c.X(x0 + w - 8), c.Y(y0 + h - 8), Px(g_style.accent));
        AddHit(r, HitLevel, i);
    }
    const RECT ir = c.R(kPanelX, kBottom - 32, kRight, kBottom);
    c.s.FillRect(ir.left, ir.top, ir.right, ir.top + lw, Px(g_style.faint));
    Text(c, f.body, g_style.ink, RECT{ir.left, ir.top + lw, ir.right, ir.bottom}, info);
}

void DrawOptions(Ctx& c, Fonts& f)
{
    Text(c, f.small, g_style.mute, c.R(kPanelX, kTop, kRight, kTop + 16), L"CONTROLS");
    const wchar_t* names[] = {L"RECOMMENDED", L"LEGACY"};
    for (int i = 0; i < 2; ++i)
    {
        const RECT r = c.R(kPanelX + i * 186, kTop + 20, kPanelX + i * 186 + 176, kTop + 52);
        Button(c, r, names[i], f.label, g_game.legacy == (i == 1), Hovered(HitControls, i));
        AddHit(r, HitControls, i);
    }
    const std::string keys = g_game.legacy ? ShownText(Texts::kLegacyKeys, g_menu.shownLegacy)
                                            : ShownText(Texts::kRecommendKeys, g_menu.shownRecommend);
    TextArea(c, c.R(kPanelX, kTop + 64, kRight, kTop + 214), keys, f.body, nullptr, nullptr);

    Text(c, f.small, g_style.mute, c.R(kPanelX, kTop + 230, kRight, kTop + 246), L"VOLUME");
    const int blocks = 20, on = int(g_menu.volume / 5.0f + 0.5f);
    const double sx0 = kPanelX, sx1 = kRight - 70, gap = 3, bw = (sx1 - sx0 - gap * (blocks - 1)) / blocks;
    for (int i = 0; i < blocks; ++i)
    {
        const double x = sx0 + i * (bw + gap);
        LedSegment(c, c.R(x, kTop + 252, x + bw, kTop + 276), i < on);
    }
    g_menu.slider = c.R(sx0, kTop + 248, sx1, kTop + 280);
    AddHit(g_menu.slider, HitSlider);
    Text(c, f.title, g_style.ink, c.R(sx1 + 10, kTop + 248, kRight, kTop + 280), std::to_wstring(int(g_menu.volume + 0.5f)),
         DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    Text(c, f.small, g_style.mute, c.R(kPanelX, kTop + 296, kRight, kTop + 312), L"PROGRESS");
    Text(c, f.small, g_style.mute, c.R(kPanelX, kTop + 318, kRight - 190, kTop + 376),
         L"Saved automatically in\nSaved Games › PorismDIMs Studios › GeoRush", DT_LEFT | DT_TOP | DT_WORDBREAK);
    const RECT del = c.R(kRight - 176, kBottom - 32, kRight, kBottom);
    Button(c, del, L"DELETE PROGRESS", f.label, false, Hovered(HitDeleteSave));
    AddHit(del, HitDeleteSave);
}

void DrawAbout(Ctx& c, Fonts& f)
{
    TextArea(c, c.R(kPanelX, kTop, kRight, kBottom - 134), ShownText(Texts::kAbout, g_menu.shownAbout), f.body, nullptr, nullptr);
    const double gap = 12, w = (kRight - kPanelX - 3 * gap) / 4, y0 = kBottom - 118;
    wchar_t beaten[40];
    swprintf(beaten, 40, L"%d · %d", g_save.normalBeaten, g_save.challengeBeaten);
    const std::pair<const wchar_t*, std::wstring> stats[] = {
        {L"LEVELS CLEARED", std::to_wstring(g_save.totalCleared)},
        {L"DEATHS", std::to_wstring(g_save.totalDeaths)},
        {L"MOVES", std::to_wstring(g_save.totalMoves)},
        {L"BEATEN  N · C", beaten},
    };
    for (int i = 0; i < 4; ++i)
    {
        const double x0 = kPanelX + i * (w + gap);
        Box(c, c.R(x0, y0, x0 + w, kBottom), kNone, g_style.faint, c.S(g_style.line));
        Text(c, f.small, g_style.mute, c.R(x0 + 12, y0 + 10, x0 + w - 8, y0 + 28), stats[i].first);
        Text(c, f.num, g_style.ink, c.R(x0 + 12, y0 + 34, x0 + w - 8, kBottom - 10), stats[i].second, DT_LEFT | DT_BOTTOM | DT_SINGLELINE);
    }
}

// The page area (right of the nav) changing from `before` to `s`, `p` 0..1 of the way: the old page's
// cells shrink away, the new one's pop up, from the top left on.
void TurnPop(Surface& s, const Surface& before, int w, int h, float p, bool whole = false)
{
    const double k = std::min(w / kW, h / kH);
    const int ox = int((w - kW * k) / 2), x0 = whole ? 0 : ox + int(214 * k + 0.5), rw = w - x0;
    const std::vector<uint32_t> after(s.px, s.px + size_t(w) * size_t(h));
    GdiFlush();
    const int cs = std::max(4, int(24 * k + 0.5));
    const int cols = (rw + cs - 1) / cs, rows = (h + cs - 1) / cs;
    const bool old = p < 0.35f;
    const float q = old ? p / 0.35f : (p - 0.35f) / 0.65f;
    for (int ry = 0; ry < rows; ++ry)
        for (int rx = 0; rx < cols; ++rx)
        {
            const int cx0 = x0 + rx * cs, cy0 = ry * cs, cx1 = std::min(w, cx0 + cs), cy1 = std::min(h, cy0 + cs);
            const float delay = float(rx + ry) / float(cols + rows) * 0.6f;
            const float scale = old ? 1 - MenuEase(q * 1.6f - delay) : MenuEase(q * 1.6f - delay);
            const float mx = (cx0 + cx1) * 0.5f, my = (cy0 + cy1) * 0.5f;
            for (int y = cy0; y < cy1; ++y)
                for (int x = cx0; x < cx1; ++x)
                {
                    const size_t at = size_t(y) * size_t(w) + size_t(x);
                    uint32_t v = g_wallW == w && g_wallH == h ? g_wall[at] : Px(g_style.bg);  // the wall, until a cell covers it
                    if (scale > 0.02f)
                    {
                        const int sx = int(mx + (float(x) + 0.5f - mx) / scale), sy = int(my + (float(y) + 0.5f - my) / scale);
                        if (sx >= cx0 && sx < cx1 && sy >= cy0 && sy < cy1)
                            v = old ? before.px[size_t(sy) * size_t(w) + size_t(sx)] : after[size_t(sy) * size_t(w) + size_t(sx)];
                    }
                    s.px[size_t(y) * size_t(w) + size_t(x)] = v;
                }
        }
}

// The whole window for a client area of w x h pixels.
void DrawMenu(Surface& s, int w, int h, float dpiScale)
{
    // A page changing: the page before drawn aside (its text area keeping this page's scroll), then this
    // one, then the two mixed.
    if (g_menu.splash)
    {
        DrawSplash(s, w, h, float(std::min(w / kW, h / kH)), g_menu.clock - g_menu.splashAt);
        g_menu.hits.clear();
        return;
    }
    const double turnP = (g_menu.clock - g_menu.turnAt) / kTurnMs;
    // After the Einspiel the whole window pops in out of its ground, as a page does.
    if (g_menu.turnFrom == kFromSplash && turnP >= 0 && turnP < 1)
    {
        const double at = g_menu.turnAt;
        g_menu.turnAt = -1e9;
        DrawMenu(s, w, h, dpiScale);
        g_menu.turnAt = at;
        static Surface ground;
        ground.Ensure(w, h);
        ground.FillRect(0, 0, w, h, kSplashGround);
        TurnPop(s, ground, w, h, float(turnP), true);
        return;
    }
    if (g_menu.turnFrom >= 0 && g_menu.turnFrom < PanelCount && g_menu.turnFrom != g_menu.panel && turnP >= 0 && turnP < 1)
    {
        static Surface before;
        const int now = g_menu.panel, scroll = g_menu.scroll;
        const bool toBottom = g_menu.toBottom;
        const double at = g_menu.turnAt;
        g_menu.panel = g_menu.turnFrom;
        g_menu.turnAt = -1e9;
        DrawMenu(before, w, h, dpiScale);
        g_menu.panel = now;
        g_menu.scroll = scroll;
        g_menu.toBottom = toBottom;
        DrawMenu(s, w, h, dpiScale);
        g_menu.turnAt = at;
        TurnPop(s, before, w, h, float(turnP));
        return;
    }
    MenuState& m = g_menu;
    s.Ensure(w, h);
    const double k = std::min(w / kW, h / kH);
    Ctx c{s, s.dc, k, int((w - kW * k) / 2), int((h - kH * k) / 2)};
    BackWall(c, w, h);
    SetBkMode(s.dc, TRANSPARENT);
    Fonts f(c);
    m.hits.clear();
    m.words.clear();
    m.slider = RECT{};

    // The name, the story's figure before it: the player's cube as a jelly, breathing and blinking. The wall
    // under it is kept: alone it is drawn again often (DrawMenuFigure).
    m.figureX = c.X(22), m.figureY = c.Y(29), m.figureSize = c.S(18);
    m.figure = RECT{std::max(0, c.X(14)), std::max(0, c.Y(21)), std::min(w, c.X(48)), std::min(h, c.Y(55))};
    m.figureUnder.clear();
    GdiFlush();
    for (int y = m.figure.top; y < m.figure.bottom; ++y)
        m.figureUnder.insert(m.figureUnder.end(), s.px + size_t(y) * size_t(w) + size_t(m.figure.left), s.px + size_t(y) * size_t(w) + size_t(m.figure.right));
    DrawJelly(c.s, PoseAt(Mood::Normal, std::fmod(m.clock, PoseCycleMs(Mood::Normal))), m.figureX, m.figureY, m.figureSize, Px(g_style.accent), m.clock);
    Text(c, f.big, g_style.ink, c.R(50, 18, 210, 58), L"GEORUSH");
    Text(c, f.small, g_style.mute, c.R(24, 58, 210, 74), L"v" + Widen(GEORUSH_VERSION_STR));
    static const wchar_t* kNav[] = {L"PLAY", L"LEVELS", L"OPTIONS", L"ABOUT"};
    // The stripes come in on the nav button the mouse comes to (4: EXIT) and go from the one it left.
    const float came = MenuEase(float((m.clock - m.hoverAt) / kComeMs));
    const auto lift = [&](int i, bool hover) { return hover ? came : i == m.hoverFrom ? 1 - came : 0.0f; };
    for (int i = 0; i < PanelCount; ++i)
    {
        const RECT r = c.R(24, 104 + i * 50, 196, 144 + i * 50);
        wchar_t label[32];
        swprintf(label, 32, L"%d   %ls", i + 1, kNav[i]);
        Button(c, r, label, f.label, m.panel == i, Hovered(HitNav, i), true, DT_LEFT | DT_VCENTER | DT_SINGLELINE, lift(i, Hovered(HitNav, i)));
        AddHit(r, HitNav, i);
    }
    const RECT ex = c.R(24, 416, 196, 456);
    Button(c, ex, L"EXIT", f.label, false, Hovered(HitExit), true, DT_LEFT | DT_VCENTER | DT_SINGLELINE, lift(4, Hovered(HitExit)));
    AddHit(ex, HitExit);
    c.s.FillRect(c.X(210), c.Y(24), c.X(210) + c.S(1), c.Y(456), Px(g_style.faint));

    // The panel's title; in the secret finale the secret words in their own script.
    static const wchar_t* kTitles[] = {L"PLAY", L"LEVELS", L"OPTIONS", L"ABOUT"};
    const bool finale = g_game.Special() && g_game.Running() && g_game.Item() == 3;
    const RECT tr = c.R(kPanelX, 22, kRight, 58);
    if (finale)
    {
        if (!g_secretFont || g_secretFontPx != c.S(24))
        {
            if (g_secretFont) DeleteObject(g_secretFont);
            g_secretFontPx = c.S(24);
            g_secretFont = MakeFont(Widen(Texts::kSecretFont).c_str(), g_secretFontPx);
        }
        Text(c, g_secretFont, g_style.ink, tr, Widen(Texts::kSecretWords));
    }
    else Text(c, f.title, g_style.ink, tr, kTitles[m.panel]);
    c.s.FillRect(c.X(kPanelX), c.Y(62), c.X(kRight), c.Y(62) + c.S(g_style.line), Px(g_style.ink));

    switch (m.panel)
    {
    case PanelPlay: DrawPlay(c, f); break;
    case PanelLevels: DrawLevels(c, f); break;
    case PanelOptions: DrawOptions(c, f); break;
    case PanelAbout: DrawAbout(c, f); break;
    }
    SelectObject(s.dc, GetStockObject(SYSTEM_FONT));
    GdiFlush();
}

// The figure before the name alone in its pose of now, over the wall kept under it (the rest of the last
// drawing stays). False when there is no drawing to put it into.
bool DrawMenuFigure()
{
    MenuState& m = g_menu;
    Surface& s = m.surf;
    const int fw = m.figure.right - m.figure.left, fh = m.figure.bottom - m.figure.top;
    if (fw <= 0 || fh <= 0 || m.figureUnder.size() != size_t(fw) * size_t(fh) || m.figure.right > s.w || m.figure.bottom > s.h) return false;
    GdiFlush();
    for (int y = 0; y < fh; ++y)
        std::copy(m.figureUnder.begin() + ptrdiff_t(y) * fw, m.figureUnder.begin() + ptrdiff_t(y + 1) * fw,
                  s.px + size_t(m.figure.top + y) * size_t(s.w) + size_t(m.figure.left));
    DrawJelly(s, PoseAt(Mood::Normal, std::fmod(m.clock, PoseCycleMs(Mood::Normal))), m.figureX, m.figureY, m.figureSize, Px(g_style.accent), m.clock);
    GdiFlush();
    return true;
}

// Does more than the figure move: stripes under the mouse (or coming, going), a page popping in, the log
// typing or its cursor turning on or off?
bool MenuMovesMore()
{
    const MenuState& m = g_menu;
    if (m.splash) return true;
    switch (m.hoverId)
    {
    case HitNav: case HitExit: case HitContinue: case HitRestart: case HitTab: case HitControls: case HitDeleteSave: return true;
    default: break;
    }
    if (m.clock - m.hoverAt < kComeMs || m.clock - m.turnAt < kTurnMs) return true;
    return m.panel == PanelPlay && (LogTyped() < m.log.size() || (std::fmod(m.clock, 900.0) < 540.0) != m.blinkOn);
}

// ---------------------------------------------------------------- behaviour

void MenuInvalidate()
{
    g_menu.dirty = true;
    if (g_menu.hwnd) InvalidateRect(g_menu.hwnd, nullptr, FALSE);
}

void MenuOpen(int panel)
{
    if (g_menu.panel == panel) return;
    g_menu.turnFrom = g_menu.panel;
    g_menu.turnAt = g_menu.clock;
    g_menu.panel = panel;
    g_menu.scroll = 0;
    g_menu.toBottom = panel == PanelPlay && g_menu.log != Texts::kLogIntro;
    MenuInvalidate();
}

// The log gets `s`: it types on from where it stands.
void MenuAppend(const std::string& s)
{
    const size_t typed = LogTyped();
    g_menu.log += s;
    g_menu.logFrom = typed;
    g_menu.logAt = g_menu.clock;
    g_menu.toBottom = g_menu.panel == PanelPlay;
    MenuInvalidate();
}

void MenuGameStarted(const std::string& firstLevel) { MenuAppend(Texts::NextLevelLine(firstLevel)); }

// Every cleared level goes into the log (and its progress is already in the save).
void MenuLevelCleared(const LevelCleared& c)
{
    const size_t typed = LogTyped();
    if (c.finish && c.secret) g_menu.log = Texts::SecretFarewell();
    else g_menu.log += Texts::Cleared(c);
    g_menu.logFrom = c.finish && c.secret ? 0 : typed;
    g_menu.logAt = g_menu.clock;
    g_menu.toBottom = g_menu.panel == PanelPlay;
    MenuInvalidate();
}

// Starts `mode` at its level `index` (0-based); a run already going ends first.
void MenuStartAt(GameMode mode, int index)
{
    const auto& list = ModeList(mode);
    if (index < 0 || index >= int(list.size())) return;
    if (g_game.Running()) StopGame();
    g_game.SetStorySeen(g_save.story);  // after "delete progress" the story speaks again
    if (index == 0) g_game.Start(mode);  // from the beginning: with the loading screen, as the original
    else if (!g_game.StartAt(mode, list[size_t(index)])) return;
    MenuGameStarted(list[size_t(index)]);
}

void MenuSetVolume(int x)
{
    const RECT& r = g_menu.slider;
    const float v = float(x - r.left) * 100.0f / float(std::max(1, int(r.right - r.left)));
    g_menu.volume = float(int(std::clamp(v, 0.0f, 100.0f) + 0.5f));
    Audio::SetVolume(g_menu.volume);
    MenuInvalidate();
}

void MenuOpenLink()
{
    // explorer.exe hands an address to the default browser; no shell32 import for one link.
    std::wstring cmd = L"explorer.exe \"" + Widen(Texts::kLink) + L"\"";
    STARTUPINFOW si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}

void MenuDeleteProgress()
{
    if (MessageBoxW(g_menu.hwnd, L"Delete all progress? Cleared levels, records, totals and the story heard so far are gone; the settings stay.",
                    L"GeoRush", MB_OKCANCEL | MB_ICONWARNING | MB_DEFBUTTON2) != IDOK)
        return;
    SaveState fresh;
    fresh.volume = g_save.volume;
    fresh.legacy = g_save.legacy;
    g_save = fresh;
    WriteSave();
    MenuInvalidate();
}

void MenuClick(HitId id, int arg)
{
    switch (id)
    {
    case HitNav: MenuOpen(arg); break;
    case HitExit: g_quit = true; PostQuitMessage(0); break;
    case HitContinue:
    {
        const GameMode mode = arg ? GameMode::Challenge : GameMode::Normal;
        MenuStartAt(mode, ContinueIndex(g_save, g_content.campaign, mode));
        break;
    }
    case HitRestart: MenuStartAt(arg ? GameMode::Challenge : GameMode::Normal, 0); break;
    case HitTab: g_menu.levelsMode = arg ? GameMode::Challenge : GameMode::Normal; MenuInvalidate(); break;
    case HitLevel:
        if (LevelOpen(g_save, g_content.campaign, g_menu.levelsMode, arg)) MenuStartAt(g_menu.levelsMode, arg);
        break;
    case HitControls:
        g_game.legacy = arg == 1;
        WriteSave();
        MenuInvalidate();
        break;
    case HitDeleteSave: MenuDeleteProgress(); break;
    case HitLink: if (!g_menu.shuffled) MenuOpenLink(); break;
    default: break;
    }
}

// The secret mode scrambles the menu's texts while it runs, a few times a second (the original did
// it on every pass of its loop, every 2 ms, and kept the scrambled texts afterwards).
// The menu's music (campaign.json), looping.
void PlayMenuMusic()
{
    Audio::Play((fs::path(g_dataDir) / L"music" / Widen(g_content.campaign.menuMusic)).wstring());
}

// The Einspiel: PorismDIMs Studios' mark with its sting before the menu, at every start but a level
// started from the command line. It ends by itself after Splash::kMs, or on a key or a click; then the
// menu pops in and its music begins.
void MenuSplashStart()
{
    g_menu.splash = true;
    g_menu.splashAt = g_menu.clock;
    Audio::PlayOnce(Sting::Render());
    MenuInvalidate();
}

void MenuSplashEnd()
{
    if (!g_menu.splash) return;
    g_menu.splash = false;
    g_menu.turnFrom = kFromSplash;
    g_menu.turnAt = g_menu.clock;
    PlayMenuMusic();
    MenuInvalidate();
}

void MenuTick(double ms)
{
    // The menu moves (its figure breathes, the stripes flow, a page pops in, the log types and its cursor
    // blinks): drawn again about 25 times a second.
    g_menu.clock += ms;
    if (g_menu.splash && g_menu.clock - g_menu.splashAt >= Splash::kMs) MenuSplashEnd();
    if (g_menu.clock - g_menu.paintedAt >= 40)
    {
        if (MenuMovesMore()) MenuInvalidate();
        else if (g_menu.hwnd && !g_menu.dirty && DrawMenuFigure())
        {
            InvalidateRect(g_menu.hwnd, &g_menu.figure, FALSE);
            g_menu.paintedAt = g_menu.clock;
        }
    }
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

const Hit* MenuHit(int x, int y)
{
    const POINT p{x, y};
    for (const Hit& h : g_menu.hits)
        if (PtInRect(&h.r, p)) return &h;
    return nullptr;
}

void MenuHover(int x, int y)
{
    const Hit* h = MenuHit(x, y);
    const HitId id = h ? h->id : HitNone;
    const int arg = h ? h->arg : -1;
    if (id != g_menu.hoverId || arg != g_menu.hoverArg)
    {
        g_menu.hoverFrom = g_menu.hoverId == HitNav ? g_menu.hoverArg : g_menu.hoverId == HitExit ? 4 : -1;
        g_menu.hoverAt = g_menu.clock;
        g_menu.hoverId = id;
        g_menu.hoverArg = arg;
        MenuInvalidate();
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
        // A full drawing when something changed; else what was drawn (the figure alone may be new in it).
        if (g_menu.dirty || g_menu.surf.w != rc.right || g_menu.surf.h != rc.bottom) DrawMenu(g_menu.surf, rc.right, rc.bottom, DpiScale(hwnd));
        BitBlt(dc, 0, 0, rc.right, rc.bottom, g_menu.surf.dc, 0, 0, SRCCOPY);
        EndPaint(hwnd, &ps);
        g_menu.dirty = false;
        g_menu.paintedAt = g_menu.clock;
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
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_menu.hoverId != HitNone)
        {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_MOUSEMOVE:
    {
        const int x = short(LOWORD(lp)), y = short(HIWORD(lp));
        if (!g_menu.tracking)
        {
            TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&t);
            g_menu.tracking = true;
        }
        if (g_menu.dragging) MenuSetVolume(x);
        MenuHover(x, y);
        return 0;
    }
    case WM_MOUSELEAVE:
        g_menu.tracking = false;
        MenuHover(-1, -1);
        return 0;
    case WM_LBUTTONDOWN:
    {
        if (g_menu.splash)
        {
            MenuSplashEnd();
            return 0;
        }
        const int x = short(LOWORD(lp)), y = short(HIWORD(lp));
        const Hit* h = MenuHit(x, y);
        SetCapture(hwnd);
        if (h && h->id == HitSlider)
        {
            g_menu.dragging = true;
            MenuSetVolume(x);
            return 0;
        }
        g_menu.pressId = h ? h->id : HitNone;
        g_menu.pressArg = h ? h->arg : -1;
        return 0;
    }
    case WM_LBUTTONUP:
    {
        ReleaseCapture();
        if (g_menu.dragging)
        {
            g_menu.dragging = false;
            WriteSave();
            return 0;
        }
        const Hit* h = MenuHit(short(LOWORD(lp)), short(HIWORD(lp)));
        const HitId id = g_menu.pressId;
        const int arg = g_menu.pressArg;
        g_menu.pressId = HitNone;
        if (h && h->id == id && h->arg == arg) MenuClick(id, arg);
        return 0;
    }
    case WM_MOUSEWHEEL:
    {
        g_menu.scroll -= GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * 3 * g_menu.lineH;
        MenuInvalidate();
        return 0;
    }
    case WM_KEYDOWN:
        if (g_menu.splash) MenuSplashEnd();
        else if (wp >= '1' && wp < '1' + PanelCount) MenuOpen(int(wp - '1'));
        return 0;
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
    const UINT dpi = GetDpiForSystem();
    RECT r{0, 0, MulDiv(int(kW), int(dpi), 96), MulDiv(int(kH), int(dpi), 96)};
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
    g_menu.hwnd = CreateWindowExW(0, wc.lpszClassName, L"GeoRush", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                  r.right - r.left, r.bottom - r.top, nullptr, nullptr, g_inst, nullptr);
    ShowWindow(g_menu.hwnd, SW_SHOW);
    UpdateWindow(g_menu.hwnd);
}
}  // namespace
