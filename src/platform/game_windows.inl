// game_windows.inl -- included by main.cpp only, after menu_ui.inl. Do not compile on its own.
//
// The game windows of the original (GameFrame): one main window, or for a multi-screen level one
// window per screen placed by its offset around the screen centre. Each window draws the look of its
// 24x24 grid (src/view: cells, what moves, effects), and only when the picture changed.

namespace
{
struct GameWin
{
    HWND hwnd = nullptr;
    Surface surf;
    uint64_t drawn = 0;  // hash of the last picture: an unchanged one is not drawn again
    int cell = 0;
    std::wstring title;
};

GameWin* g_mainWin = nullptr;
std::vector<GameWin*> g_multiWins;
std::vector<std::pair<int, int>> g_multiUnits;

const uint32_t kPanelGrey = Surface::Pack(238, 238, 238);  // a Swing panel's background beyond the grid
const uint32_t kLine = Surface::Pack(0, 0, 0);

uint32_t Mix(uint32_t a, uint32_t b, float t)
{
    const auto ch = [&](int shift) {
        const float x = float((a >> shift) & 0xFF), y = float((b >> shift) & 0xFF);
        return uint32_t(x + (y - x) * t + 0.5f) << shift;
    };
    return ch(16) | ch(8) | ch(0);
}

void BlendRect(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, float alpha)
{
    if (alpha >= 0.999f)
    {
        s.FillRect(x0, y0, x1, y1, c);
        return;
    }
    if (alpha <= 0.001f) return;
    GdiFlush();
    x0 = std::max(x0, 0);
    y0 = std::max(y0, 0);
    x1 = std::min(x1, s.w);
    y1 = std::min(y1, s.h);
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, c, alpha);
        }
}

uint32_t Shade(uint32_t c, float k)  // k > 0 towards white, k < 0 towards black
{
    return k >= 0 ? Mix(c, 0xFFFFFF, k) : Mix(c, 0, -k);
}

int Light(uint32_t c) { return int((c >> 16) & 0xFF) + int((c >> 8) & 0xFF) + int(c & 0xFF); }

// Cells that stand out of the board (Depth): everything but the empty floor and the trails on it.
bool Raised(int code)
{
    return code != Tile::Empty && code != Tile::PlayerTrail && code != Tile::EnemyTrail &&
           !(code >= Tile::BeamWarn1 && code <= Tile::BeamWarn3);
}

// Things drawn as objects of their own instead of a coloured cell.
enum class Decor { None, Pickup, Ability, Launcher, Portal, Goal, Switch, Led, Laser };

Decor DecorOf(int code)
{
    if ((code >= Tile::LedFirst && code <= Tile::LedLast) || (code >= Tile::LedLitFirst && code <= Tile::LedLitLast)) return Decor::Led;
    if (code >= Tile::LaserFirst && code <= Tile::LaserLast) return Decor::Laser;
    if ((code >= Tile::KeyFirst && code <= Tile::KeyLast) || code == Tile::SecretKey || code == Tile::TimeStopPickup) return Decor::Pickup;
    if (code == Tile::HoverPickup || code == Tile::SwitchPickup) return Decor::Ability;
    if (IsLauncher(code)) return Decor::Launcher;
    if (IsPortal(code)) return Decor::Portal;
    if (code == Tile::Goal || code == Tile::Finale) return Decor::Goal;
    if (code >= Tile::SwitchFirst && code <= Tile::SwitchLast) return Decor::Switch;
    return Decor::None;
}

bool Lifted(int code) { return Raised(code) && DecorOf(code) == Decor::None; }

void FillPoly(Surface& s, const POINT* p, int n, uint32_t c, int outline = -1)
{
    HBRUSH br = CreateSolidBrush(RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF));
    HPEN pen = outline >= 0 ? CreatePen(PS_SOLID, 1, RGB((outline >> 16) & 0xFF, (outline >> 8) & 0xFF, outline & 0xFF)) : nullptr;
    HGDIOBJ ob = SelectObject(s.dc, br), op = SelectObject(s.dc, pen ? HGDIOBJ(pen) : GetStockObject(NULL_PEN));
    Polygon(s.dc, p, n);
    SelectObject(s.dc, ob);
    SelectObject(s.dc, op);
    DeleteObject(br);
    if (pen) DeleteObject(pen);
    GdiFlush();
}

// One block of the grid at pixels (x0, y0) .. (x1, y1): a tile in a joint of its own colour, darker, a
// twentieth of a cell wide: dark walls stay one mass, light cells read as tiles.
void Block(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, float alpha = 1)
{
    const int g = std::max(1, (x1 - x0) / 20);
    BlendRect(s, x0, y0, x1, y1, Shade(c, -0.17f), alpha);
    BlendRect(s, x0 + g, y0 + g, x1 - (g + 1) / 2, y1 - (g + 1) / 2, c, alpha);
}

// How deep a block of `cell` pixels stands out (cabinet projection: the depth runs up and to the right).
int DepthPx(int cell) { return std::max(2, int(cell / 3.0f * Look::kDepthScale + 0.5f)); }

// Which surface is nearest (cabinet projection): the faces running into the depth overlap, and so do
// they and the fronts of what stands back from the plane of the blocks' fronts (figures, items). While
// DrawLook draws those, each pixel keeps how deep (in pixels behind that plane) its nearest surface lies,
// and a surface is drawn only where it is nearer.
struct DepthBuffer
{
    std::vector<float> z;
    int w = 0;
    bool on = false;
    void Begin(int width, int height)
    {
        w = width;
        z.assign(size_t(width) * size_t(height), 1e9f);
        on = true;
    }
    // A surface `d` deep at (x, y), inside the surface: is it the nearest so far? Then it becomes so.
    bool Near(int x, int y, float d)
    {
        if (!on) return true;
        float& v = z[size_t(y) * size_t(w) + size_t(x)];
        if (d >= v) return false;
        v = d;
        return true;
    }
};
DepthBuffer g_depth;

// The top face of a block, pixel by pixel with its depth: `o` deep above the front's top edge from xa
// to xb at height y0, the front `base` deep. The board's joint along its back and, where asked, its ends.
void TopFace(Surface& s, int xa, int xb, int y0, int o, float base, uint32_t c, uint32_t seam, bool seamLeft, bool seamRight)
{
    GdiFlush();
    for (int j = 1; j <= o; ++j)
    {
        const int y = y0 - j, from = xa + j, to = xb + j;
        if (y < 0 || y >= s.h) continue;
        for (int x = std::max(0, from); x < std::min(s.w, to); ++x)
        {
            if (!g_depth.Near(x, y, base + float(j) - 0.5f)) continue;
            const bool joint = j == o || (seamLeft && x == from) || (seamRight && x == to - 1);
            s.px[size_t(y) * size_t(s.w) + size_t(x)] = joint ? seam : c;
        }
    }
}

// The side face of a block, pixel by pixel with its depth: `o` deep right of the front's right edge
// (at height y it lies at edgeX(y)) from ya to yb, the front `base` deep.
template <typename EdgeX>
void SideFace(Surface& s, EdgeX edgeX, int ya, int yb, int o, float base, uint32_t c)
{
    GdiFlush();
    for (int j = 1; j <= o; ++j)
        for (int yy = ya; yy < yb; ++yy)
        {
            const int x = int(edgeX(float(yy) + 0.5f) + 0.5f) + j - 1, y = yy - j;
            if (x < 0 || y < 0 || x >= s.w || y >= s.h || !g_depth.Near(x, y, base + float(j) - 0.5f)) continue;
            s.px[size_t(y) * size_t(s.w) + size_t(x)] = c;
        }
}

// The faces of a block standing out of the board in cabinet projection: the depth runs up and to the
// right at 45 degrees at half its length. Only the faces nothing covers are drawn (top: nothing raised
// above it; side: nothing raised to its right), so a wall reads as one solid mass. `base`: how deep its
// front lies (a figure standing back from the blocks' fronts). Drawn while the depth buffer is on.
void Extrusion(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, int skew = 0, bool top = true, bool side = true, int depth = -1,
               float base = 0)
{
    const int o = depth >= 0 ? depth : DepthPx(y1 - y0);
    const bool dark = Light(c) < 120;
    const uint32_t topC = dark ? Shade(c, 0.36f) : Shade(c, 0.28f), sideC = dark ? Shade(c, 0.2f) : Shade(c, -0.3f);
    const float h = float(std::max(1, y1 - y0));
    if (top) TopFace(s, x0 + skew, x1 + skew, y0, o, base, topC, Shade(topC, -0.22f), true, true);
    if (side) SideFace(s, [&](float y) { return float(x1) + float(skew) * (float(y1) - y) / h; }, y0, y1, o, base, sideC);
}

float Wave(double t, double period, float phase) { return float(std::sin((t / period + phase) * 6.2831853)); }

// A straight line `width` pixels wide.
void Line(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, int width = 1)
{
    HPEN pen = CreatePen(PS_SOLID, width, RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF));
    HGDIOBJ op = SelectObject(s.dc, pen);
    MoveToEx(s.dc, x0, y0, nullptr);
    LineTo(s.dc, x1, y1);
    SetPixelV(s.dc, x1, y1, RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF));
    SelectObject(s.dc, op);
    DeleteObject(pen);
    GdiFlush();
}

// ---- Rounded fronts: what moves, the items, the cells of a construct (the map stays square) ----

// How a block is rounded: its corners (radius in pixels: top left, top right, bottom right, bottom left),
// which of its sides are open (no other cell of its construct beside them: top, right, bottom, left), and
// the radius of its open edges.
struct Rounding
{
    float r[4] = {0, 0, 0, 0};
    bool open[4] = {true, true, true, true};
    float e = 0;
    bool Any() const
    {
        return r[0] > 0 || r[1] > 0 || r[2] > 0 || r[3] > 0 || (e > 0 && (open[0] || open[1] || open[2] || open[3]));
    }
};

// A block standing on its own, `size` pixels: round all over.
Rounding RoundAll(int size)
{
    Rounding k;
    const float r = std::min(Look::kCorners * size, size * 0.5f);
    for (float& v : k.r) v = r;
    k.e = std::min(Look::kEdges * size, size * 0.5f);
    return k;
}

// Signed distance from (px, py) to the box (x0, y0)-(x1, y1) with corner radii r (top left, top right,
// bottom right, bottom left); negative inside.
float SdBox(float px, float py, float x0, float y0, float x1, float y1, const float r[4])
{
    const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, hx = (x1 - x0) * 0.5f, hy = (y1 - y0) * 0.5f;
    const float dx = px - cx, dy = py - cy;
    const float rr = dy < 0 ? (dx < 0 ? r[0] : r[1]) : (dx < 0 ? r[3] : r[2]);
    const float qx = std::fabs(dx) - hx + rr, qy = std::fabs(dy) - hy + rr;
    return std::min(std::max(qx, qy), 0.0f) + std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) - rr;
}

// The colour of a surface of a block of colour `c` turned on screen towards (nx, ny): the light comes
// from above, a little from the left. Up is the top faces' colour, right the side faces' shade, down
// darker still.
uint32_t Facing(uint32_t c, float nx, float ny)
{
    const bool dark = Light(c) < 120;
    const float top = dark ? 0.36f : 0.28f, side = dark ? 0.2f : -0.3f;
    const float k = std::clamp((-0.35f * nx - 0.94f * ny + 0.35f) / 1.29f, -0.5f, 1.05f);
    return Shade(c, std::clamp(side + (top - side) * k, -0.6f, 0.6f));
}

// The faces of a rounded block running into the depth (`o` deep, cabinet projection): the straight top
// and side as in Extrusion, and the round corners swept into the depth, each pixel lit by the way its
// surface turns. `top`, `side`: those faces show; `skew` moves the top edge sideways (a lean). Drawn
// while the depth buffer is on.
void RoundExtrusion(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, const Rounding& k, int skew, bool top, bool side, int o,
                    float base = 0)
{
    const bool dark = Light(c) < 120;
    const uint32_t topC = dark ? Shade(c, 0.36f) : Shade(c, 0.28f), sideC = dark ? Shade(c, 0.2f) : Shade(c, -0.3f);
    const uint32_t seam = Shade(topC, -0.22f);
    const float h = float(std::max(1, y1 - y0));
    const auto edgeX = [&](float y) { return float(x1) + float(skew) * (float(y1) - y) / h; };  // the right edge at height y
    const int rTL = int(k.r[0] + 0.5f), rTR = int(k.r[1] + 0.5f), rBR = int(k.r[2] + 0.5f);
    // The joints of the board: along the top's back, and at an end where it meets the next block.
    if (top && x1 + skew - rTR > x0 + skew + rTL) TopFace(s, x0 + skew + rTL, x1 + skew - rTR, y0, o, base, topC, seam, rTL == 0, rTR == 0);
    if (side && y1 - rBR > y0 + rTR) SideFace(s, edgeX, y0 + rTR, y1 - rBR, o, base, sideC);
    // A round corner swept into the depth: the rim of a quarter disc at every depth, the nearest drawn
    // last (only its rim is the surface; inside it lies behind the straight faces).
    const auto sweep = [&](float cx, float cy, float r, int qx, int qy) {
        if (r < 0.75f) return;
        GdiFlush();
        for (int d = o; d >= 1; --d)
        {
            const float ccx = cx + float(d), ccy = cy - float(d);
            const int bx0 = std::max(0, int(std::floor(ccx - r - 1))), bx1 = std::min(s.w, int(std::ceil(ccx + r + 1)));
            const int by0 = std::max(0, int(std::floor(ccy - r - 1))), by1 = std::min(s.h, int(std::ceil(ccy + r + 1)));
            for (int y = by0; y < by1; ++y)
                for (int x = bx0; x < bx1; ++x)
                {
                    const float dx = float(x) + 0.5f - ccx, dy = float(y) + 0.5f - ccy;
                    // Only its own quarter, a pixel over its ends so it meets the straight faces without a gap.
                    if (dx * float(qx) < -1.5f || dy * float(qy) < -1.5f) continue;
                    const float dist = std::sqrt(dx * dx + dy * dy);
                    if (dist > r + 0.35f || dist < r - 1.6f) continue;  // the rims lie over each other: no smoothing, or it stripes
                    const float len = std::max(dist, 0.001f);
                    if (!g_depth.Near(x, y, base + float(d) - 0.5f)) continue;
                    s.px[size_t(y) * size_t(s.w) + size_t(x)] =
                        Facing(c, dist > 0.5f ? dx / len : float(qx) * 0.7f, dist > 0.5f ? dy / len : float(qy) * 0.7f);
                }
        }
    };
    const float topShift = float(skew) * (float(y1 - y0) - k.r[0]) / h;
    if (k.r[0] > 0) sweep(float(x0) + k.r[0] + topShift, float(y0) + k.r[0], k.r[0], -1, -1);
    if (k.r[1] > 0) sweep(edgeX(float(y0) + k.r[1]) - k.r[1], float(y0) + k.r[1], k.r[1], 1, -1);
    if (k.r[2] > 0) sweep(float(x1) - k.r[2], float(y1) - k.r[2], k.r[2], 1, 1);
}

// The front of a rounded block: its corners cut round, its open edges turning towards the faces into the
// depth (lighter at the top, in shade to the right and below), a hairline where it meets another cell of
// its construct. `mask` (one byte per pixel of the surface), if given, marks where the front lies: the
// skins of a sprite stay on it. `zDepth` >= 0: only where nothing nearer lies (the depth buffer). `only`:
// just the part of it inside that rectangle.
void RoundFront(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, const Rounding& k, int skew, float alpha,
                std::vector<uint8_t>* mask, float zDepth = -1, const RECT* only = nullptr)
{
    const int size = x1 - x0;
    const uint32_t seamC = Shade(c, -0.09f);
    // Where the edges round: the box reaches on past its closed sides, a corner stays square there.
    const float big = float(std::max(size, y1 - y0));
    const float bx0 = k.open[3] ? float(x0) : float(x0) - big, by0 = k.open[0] ? float(y0) : float(y0) - big;
    const float bx1 = k.open[1] ? float(x1) : float(x1) + big, by1 = k.open[2] ? float(y1) : float(y1) + big;
    const float rb[4] = {k.open[0] && k.open[3] ? k.r[0] : 0, k.open[0] && k.open[1] ? k.r[1] : 0,
                         k.open[1] && k.open[2] ? k.r[2] : 0, k.open[2] && k.open[3] ? k.r[3] : 0};
    const float h = float(std::max(1, y1 - y0));
    GdiFlush();
    int xa = std::max(0, x0 + std::min(0, skew)), xb = std::min(s.w, x1 + std::max(0, skew));
    int ya = std::max(0, y0), yb = std::min(s.h, y1);
    if (only)
    {
        xa = std::max(xa, int(only->left)), xb = std::min(xb, int(only->right));
        ya = std::max(ya, int(only->top)), yb = std::min(yb, int(only->bottom));
    }
    for (int y = ya; y < yb; ++y)
    {
        const float fy = float(y) + 0.5f, shift = float(skew) * (float(y1) - fy) / h;
        for (int x = xa; x < xb; ++x)
        {
            const float fx = float(x) + 0.5f - shift;
            const float sd = SdBox(fx, fy, float(x0), float(y0), float(x1), float(y1), k.r);
            if (sd >= 0.5f) continue;
            if (zDepth >= 0 && !g_depth.Near(x, y, zDepth)) continue;  // something nearer lies over it
            uint32_t col = c;
            // The seam: a hairline on its left and top where another cell of its construct meets it.
            if ((!k.open[3] && fx - float(x0) < 1) || (!k.open[0] && fy - float(y0) < 1)) col = seamC;
            if (k.e > 0)
            {
                const float sb = SdBox(fx, fy, bx0, by0, bx1, by1, rb);
                if (-sb < k.e)
                {
                    const float nx = SdBox(fx + 0.5f, fy, bx0, by0, bx1, by1, rb) - SdBox(fx - 0.5f, fy, bx0, by0, bx1, by1, rb);
                    const float ny = SdBox(fx, fy + 0.5f, bx0, by0, bx1, by1, rb) - SdBox(fx, fy - 0.5f, bx0, by0, bx1, by1, rb);
                    const float len = std::sqrt(nx * nx + ny * ny);
                    if (len > 1e-4f) col = Mix(col, Facing(c, nx / len, ny / len), std::clamp(1 - std::max(-sb, 0.0f) / k.e, 0.0f, 1.0f));
                }
            }
            const float aa = std::min(1.0f, 0.5f - sd) * alpha;
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, col, aa);
            if (mask) (*mask)[size_t(y) * size_t(s.w) + size_t(x)] = 1;
        }
    }
}

// A flat rectangle with round corners of radius r, blended in with `alpha` (a piece of a tail).
void RoundFill(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, float r, float alpha, float zDepth = -1)
{
    const float radii[4] = {r, r, r, r};
    GdiFlush();
    for (int y = std::max(0, y0); y < std::min(s.h, y1); ++y)
        for (int x = std::max(0, x0); x < std::min(s.w, x1); ++x)
        {
            const float sd = SdBox(float(x) + 0.5f, float(y) + 0.5f, float(x0), float(y0), float(x1), float(y1), radii);
            if (sd >= 0.5f) continue;
            // Behind what is nearer; a tail lets the figure in front of it take the place (no depth kept).
            if (zDepth >= 0 && g_depth.on && g_depth.z[size_t(y) * size_t(g_depth.w) + size_t(x)] <= zDepth) continue;
            uint32_t& px = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            px = Mix(px, c, std::min(1.0f, 0.5f - sd) * alpha);
        }
}

// A rounded cube standing on its own (an object: a pickup), `depth` deep: its faces into the depth,
// then its front.
void RoundCube(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, int depth, float base)
{
    const Rounding k = RoundAll(std::min(x1 - x0, y1 - y0));
    RoundExtrusion(s, x0, y0, x1, y1, c, k, 0, true, true, depth, base);
    RoundFront(s, x0, y0, x1, y1, c, k, 0, 1, nullptr, base);
}

// How deep a figure, an item or a construct of `size` pixels stands (Look::kFigureDepth of a block's
// depth), in the middle of it: its front moved back (up and to the right) by `inset`.
void FigureDepth(int size, int& inset, int& depth)
{
    const int o = DepthPx(size);
    depth = std::max(1, int(o * Look::kFigureDepth + 0.5f));
    inset = (o - depth) / 2;
}

// A colour of the rainbow, h in turns.
uint32_t Hue(double h, float sat = 0.85f)
{
    h -= std::floor(h);
    const float x = float(h * 6), f = x - std::floor(x);
    float r = 1, g = 0, b = 0;
    switch (int(x) % 6)
    {
    case 0: r = 1; g = f; b = 0; break;
    case 1: r = 1 - f; g = 1; b = 0; break;
    case 2: r = 0; g = 1; b = f; break;
    case 3: r = 0; g = 1 - f; b = 1; break;
    case 4: r = f; g = 0; b = 1; break;
    default: r = 1; g = 0; b = 1 - f; break;
    }
    const auto ch = [&](float v) { return uint32_t((1 - sat + sat * v) * 255 + 0.5f); };
    return ch(r) << 16 | ch(g) << 8 | ch(b);
}

// The twelve edges of a block in cabinet projection; the three behind it (`hidden`) in their own colour.
void CubeEdges(Surface& s, int x0, int y0, int x1, int y1, int o, uint32_t c, uint32_t hidden)
{
    Line(s, x0 + o, y1 - o, x0 + o, y0 - o, hidden);
    Line(s, x0 + o, y1 - o, x1 + o, y1 - o, hidden);
    Line(s, x0, y1, x0 + o, y1 - o, hidden);
    Line(s, x0, y0, x1, y0, c);
    Line(s, x1, y0, x1, y1, c);
    Line(s, x1, y1, x0, y1, c);
    Line(s, x0, y1, x0, y0, c);
    Line(s, x0 + o, y0 - o, x1 + o, y0 - o, c);
    Line(s, x1 + o, y0 - o, x1 + o, y1 - o, c);
    Line(s, x0, y0, x0 + o, y0 - o, c);
    Line(s, x1, y0, x1 + o, y0 - o, c);
    Line(s, x1, y1, x1 + o, y1 - o, c);
}

// A portal as a wire tesseract (its colour steady): the sixteen corners of a hypercube turning in the
// plane of the wall's depth (z) and its fourth axis (w), seen in perspective along w: the near cube is
// the big one. Turning, it goes into the wall (up and to the right, as the cabinet projection draws
// depth) while the far one comes out.
void Tesseract(Surface& s, int x0, int y0, int cs, uint32_t c, double t, float phase)
{
    const int cx = x0 + cs / 2, cy = y0 + cs / 2;
    BlendRect(s, x0 + cs / 8, y0 + cs / 8, x0 + cs - cs / 8, y0 + cs - cs / 8, c, 0.22f);
    const float a = float((t / 3200.0 + phase) * 6.2831853), ca = std::cos(a), sa = std::sin(a);
    const float into = Look::kDepthScale / 3.0f * 1.3f;
    float px[16], py[16], depth[16];
    const float scale = cs * 0.5f;
    for (int i = 0; i < 16; ++i)
    {
        const float x = (i & 1) ? 1.f : -1.f, y = (i & 2) ? 1.f : -1.f, z = (i & 4) ? 1.f : -1.f, w = (i & 8) ? 1.f : -1.f;
        const float zr = z * ca + w * sa, wr = -z * sa + w * ca;
        const float k = 1.0f / (2.4f - wr);
        px[i] = cx + (x + zr * into) * k * scale;
        py[i] = cy + (y - zr * into) * k * scale;
        depth[i] = wr;
    }
    for (int i = 0; i < 16; ++i)
        for (int bit = 0; bit < 4; ++bit)
        {
            const int j = i ^ (1 << bit);
            if (j < i) continue;
            const float closeness = (depth[i] + depth[j] + 2) / 4;  // 0 far in w .. 1 near
            Line(s, int(px[i] + 0.5f), int(py[i] + 0.5f), int(px[j] + 0.5f), int(py[j] + 0.5f), Mix(Shade(c, -0.45f), Shade(c, 0.25f), closeness),
                 std::max(1, cs / 20));
        }
}

// A goal as a colourful wormhole made of specks of light only, turning into the wall (depth runs up
// and to the right): specks sucked in from around it and shot into the wall.
void Wormhole(Surface& s, int x0, int y0, int cs, int back, double t, float phase)
{
    const float cx = x0 + cs * 0.5f, cy = y0 + cs * 0.5f;
    const double h0 = t / 2600.0 + phase;
    struct Speck
    {
        float x, y, size, alpha, depth;
        uint32_t c;
        bool inside;  // behind the back wall: seen only through the hole the funnel makes in it
    };
    float holeX = 0, holeY = 0, holeR = 0;
    std::vector<Speck> specks;
    const auto add = [&](float x, float y, float size, float alpha, uint32_t c, float depth, bool inside = false) {
        specks.push_back({x, y, size, alpha, depth, c, inside});
    };
    {
        // The mouth at the front (where the fronts of the blocks are), the funnel running back through
        // the empty cell to the back wall (a block's depth behind: up and to the right) and on into it.
        // Behind the back wall it shows only through the hole it makes there. Deeper is smaller and
        // darker. Bright specks come in from around the mouth and spiral down.
        const float unit = back > 0 ? float(back) : cs / 3.0f;  // a block's depth in pixels
        const float deepest = unit * 2.4f, mouth = cs * 0.46f, throat = cs * 0.05f;
        const auto radiusAt = [&](float d) { return throat + (mouth - throat) * std::pow(1 - d / deepest, 1.25f); };
        const auto at = [&](float d, float angle, float radius, float& x, float& y) {
            x = cx + d + std::cos(angle) * radius;
            y = cy - d + std::sin(angle) * radius;
        };
        const auto shade = [&](uint32_t c, float d) { return Mix(c, 0x0A0612, 0.7f * d / deepest); };
        holeX = cx + unit;
        holeY = cy - unit;
        holeR = radiusAt(unit);
        for (int r = 0; r <= 8; ++r)
        {
            const float d = deepest * r / 9.0f, radius = radiusAt(d);
            const bool rim = std::fabs(d - unit) < deepest / 18.0f;  // the edge of the hole in the back wall
            const int dots = std::max(6, int(radius * 6.2831853f / std::max(3.0f, cs * 0.12f)));
            for (int k = 0; k < dots; ++k)
            {
                float x, y;
                at(d, float(k * 6.2831853 / dots + t / 2400.0 * (1 + 2 * d / deepest)), radius, x, y);
                add(x, y, cs * (rim ? 0.09f : 0.075f) * (1 - 0.5f * d / deepest), rim ? 0.85f : 0.6f, shade(Hue(h0 + d / deepest * 0.5), d),
                    d / deepest, d > unit);
            }
        }
        const int count = 34;
        for (int k = 0; k < count; ++k)
        {
            const double u = std::fmod(k / double(count) + t / 2300.0 + phase, 1.0);
            const uint32_t c = Hue(h0 + k / double(count));
            float x, y;
            if (u < 0.3)
            {
                // From around towards the mouth, at the front.
                const double v = u / 0.3;
                at(0, float(k * 2.39996 + v * 2.2 + t / 1300.0), float(cs * 1.0 - (cs * 1.0 - mouth) * v * v), x, y);
                add(x, y, cs * 0.12f, float(std::min(1.0, v * 3)), c, 0, false);
            }
            else
            {
                // Down the funnel, faster as it narrows.
                const float d = float((u - 0.3) / 0.7) * deepest;
                at(d, float(k * 2.39996 + 2.2 + d / deepest * 7.0 + t / 1300.0), radiusAt(d), x, y);
                add(x, y, cs * 0.12f * (1 - 0.6f * d / deepest), 1 - 0.4f * d / deepest, shade(c, d), d / deepest, d > unit);
            }
        }
    }
    std::sort(specks.begin(), specks.end(), [](const Speck& a, const Speck& b) { return a.depth > b.depth; });
    for (const Speck& p : specks)
    {
        const int sz = std::max(2, int(p.size + 0.5f));
        if (p.inside && (p.x - holeX) * (p.x - holeX) + (p.y - holeY) * (p.y - holeY) > holeR * holeR) continue;
        const int x = int(p.x) - sz / 2, y = int(p.y) - sz / 2;
        BlendRect(s, x, y, x + sz, y + sz, p.c, p.alpha);
    }
}

// A switch as a hologram block in its door's colour, of flickering scanlines, a scan running up its
// mantle (faster while a player holds it). Drawn over a player standing in it: see-through enough to show
// the player inside.
void Hologram(Surface& s, int x0, int y0, int cs, uint32_t c, bool held, double t, float phase)
{
    const int x1 = x0 + cs - 1, y1 = y0 + cs - 1, o = DepthPx(cs);
    const uint32_t edge = Shade(c, -0.25f), bright = Shade(c, 0.35f), hidden = Mix(c, 0xFFFFFF, 0.4f);
    const float u = float(std::fmod(t / (held ? 650.0 : 1500.0) + phase, 1.0)) * 1.3f;  // front 0..1, then over the top
    // Every other pixel row lit; now and then a row slips sideways and the whole thing dims.
    const double beat = std::fmod(t / 1000.0 * 7.3 + phase * 13, 1.0);
    const float flick = beat < 0.12 ? 0.45f : 1.0f;
    for (int y = y0; y <= y1; y += 2)
    {
        const int slip = (std::fmod(t / 140.0 + y * 0.37 + phase * 7, 9.0) < 0.5) ? std::max(1, cs / 12) : 0;
        BlendRect(s, x0 + slip, y, x1 + 1 + slip, y + 1, c, (held ? 0.5f : 0.6f) * flick);
    }
    for (int r = 1; r <= o; r += 2) BlendRect(s, x0 + r, y0 - r, x1 + r, y0 - r + 1, c, 0.6f * flick);
    for (int k = 1; k <= o; k += 2) BlendRect(s, x1 + k, y0 - k, x1 + k + 1, y1 - k, c, 0.45f * flick);
    CubeEdges(s, x0, y0, x1, y1, o, flick > 0.5f ? edge : hidden, hidden);
    // The scan: up the front, then back over the top.
    const uint32_t scan = held ? bright : c;
    const int width = std::max(1, cs / 20);
    if (u < 1)
    {
        const int y = y1 - int(u * (cs - 1));
        BlendRect(s, x0, y - 2, x1, y + 2, scan, 0.25f);
        Line(s, x0, y, x1, y, scan, width);
        Line(s, x1, y, x1 + o, y - o, scan, width);
    }
    else
    {
        const int r = int((u - 1) / 0.3f * o);
        Line(s, x0 + r, y0 - r, x1 + r, y0 - r, scan, width);
    }
}

// A key or the time stop as a small block floating above its cell, its shadow on the floor, two
// glints circling it. Its colour stays (no blinking); the time stop turns through the rainbow until
// it is had.
void Pickup(Surface& s, int x0, int y0, int cs, uint32_t c, double t, float phase, bool timeStop)
{
    if (timeStop && c != 0xFFFFFF) c = Hue(t / 2600.0 + phase, 0.75f);
    const float bob = 0.07f * Wave(t, 1300, phase);
    const int size = int(cs * 0.56f), cx = x0 + cs / 2, top = y0 + int(cs * (0.17f + bob));
    const int sw = int(cs * (0.42f - bob)), sy = y0 + int(cs * 0.84f);
    BlendRect(s, cx - sw / 2, sy, cx + sw / 2, sy + std::max(1, cs / 12), 0, 0.2f);
    int in = 0, deep = 0;
    FigureDepth(size, in, deep);
    RoundCube(s, cx - size / 2 + in, top - in, cx + size / 2 + in, top + size - in, c, deep, float(in));
    for (int i = 0; i < 2; ++i)
    {
        const float a = float(t / 650.0) + phase * 6.28f + i * 3.14f;
        const int gx = cx + int(std::cos(a) * cs * 0.42f), gy = top + size / 2 + int(std::sin(a) * cs * 0.36f);
        const int g = std::max(1, cs / 10);
        BlendRect(s, gx - g / 2, gy - g / 2, gx + g / 2 + 1, gy + g / 2 + 1, 0xFFFFFF, 0.55f + 0.45f * Wave(t, 400, phase + i * 0.3f));
    }
}

// An LED field in its group's colour (`dark` while off, `lit` once lit): a glass panel lying in the floor
// (on the top of the block below); lit, light rises from it.
void Led(Surface& s, int x0, int y0, int cs, uint32_t dark, uint32_t lit, bool on)
{
    const int x1 = x0 + cs, y1 = y0 + cs, o = DepthPx(cs), m = cs / 8;
    const uint32_t c = on ? lit : Shade(dark, 0.08f);
    for (int r = 0; r < o; ++r) BlendRect(s, x0 + m + r, y1 - 1 - r, x1 - m + r, y1 - r, c, 1);
    BlendRect(s, x0 + m, y1 - 1, x1 - m, y1, Shade(c, 0.4f), 1);
    if (!on) return;
    // Its light rises from the whole plate (survey round 23): the plate's parallelogram lifted up to a cell
    // high, fading as it goes, and closed at the top by the same parallelogram; the plate stays as it is.
    const int height = cs;
    GdiFlush();
    for (int y = std::max(0, y1 - o - height); y < std::min(s.h, y1 - 1); ++y)
        for (int x = std::max(0, x0 + m); x < std::min(s.w, x1 - m + o); ++x)
        {
            const int onPlate = y1 - 1 - y;  // the plate's row at this height, if it is one
            if (onPlate < o && x >= x0 + m + onPlate && x < x1 - m + onPlate) continue;
            // The rows r of the plate this pixel lies above, lifted by y1 - 1 - r - y (1 .. height).
            const int rLo = std::max({0, y1 - 1 - y - height, x - (x1 - m) + 1});
            const int rHi = std::min({o - 1, y1 - 2 - y, x - (x0 + m)});
            if (rLo > rHi) continue;
            const int lift = y1 - 1 - rHi - y;  // the least it lies above the plate
            float alpha = 0.4f * (1 - float(lift) / float(height + 1));
            const int onTop = y1 - 1 - height - y;  // the row of the parallelogram at the top, if it is one
            if (onTop >= 0 && onTop < o && x >= x0 + m + onTop && x < x1 - m + onTop)
            {
                const bool rim = onTop == 0 || onTop == o - 1 || x == x0 + m + onTop || x == x1 - m + onTop - 1;
                alpha = std::max(alpha, rim ? 0.45f : 0.2f);
            }
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, lit, alpha);
        }
}

// A laser barrier cell: three beams one behind the other (cabinet depth), each with a flickering glow,
// along the barrier's direction, with an emitter bar where the barrier ends.
void Laser(Surface& s, int x0, int y0, int cs, uint32_t c, bool vertical, bool startEnd, bool endEnd, double t, float phase)
{
    const int o = DepthPx(cs);
    const int core = std::max(2, cs / 9), glow = cs / 3;
    const int cx = x0 + cs / 2, cy = y0 + cs / 2;
    const float depths[3] = {0.85f, 0.5f, 0.15f};  // back to front
    for (int b = 0; b < 3; ++b)
    {
        const int d = int(o * depths[b] + 0.5f), dx = d, dy = -d;
        const float flicker = 0.75f + 0.25f * Wave(t, 90, phase + b * 0.31f);
        const uint32_t col = b == 2 ? c : Mix(c, 0xFFFFFF, 0.15f * float(2 - b));
        if (vertical)
        {
            const int bx = cx + dx, by = y0 + dy;
            BlendRect(s, bx - glow / 2, by, bx + glow / 2, by + cs, c, 0.2f * flicker);
            BlendRect(s, bx - core / 2, by, bx + core / 2 + 1, by + cs, col, 1);
            BlendRect(s, bx, by, bx + 1, by + cs, Shade(c, 0.75f), flicker);
        }
        else
        {
            const int bx = x0 + dx, by = cy + dy;
            BlendRect(s, bx, by - glow / 2, bx + cs, by + glow / 2, c, 0.2f * flicker);
            BlendRect(s, bx, by - core / 2, bx + cs, by + core / 2 + 1, col, 1);
            BlendRect(s, bx, by, bx + cs, by + 1, Shade(c, 0.75f), flicker);
        }
    }
    // Emitters: a dark bar across the three beams, lying in the depth.
    const int thin = std::max(2, cs / 6), wide = std::max(3, cs / 4);
    const auto bar = [&](int ax, int ay, int w, int h) {
        for (int k = o; k >= 0; --k) s.FillRect(ax + k, ay - k, ax + k + w, ay - k + h, k == 0 ? 0x4A4A4A : 0x2E2E2E);
    };
    if (vertical)
    {
        if (startEnd) bar(cx - wide / 2, y0, wide, thin);
        if (endEnd) bar(cx - wide / 2, y0 + cs - thin, wide, thin);
    }
    else
    {
        if (startEnd) bar(x0, cy - wide / 2, thin, wide);
        if (endEnd) bar(x0 + cs - thin, cy - wide / 2, thin, wide);
    }
}

// The visor on the player in control: a dark band with a light that looks where it goes.
void DrawFace(Surface& s, const Face& f, int cs)
{
    const auto px = [cs](float v) { return int(v * cs + 0.5f); };
    const float bx0 = f.x + f.skew * 0.65f + 0.12f * f.w, bx1 = bx0 + 0.76f * f.w;
    const float by0 = f.y + 0.26f * f.h, by1 = by0 + 0.24f * f.h;
    s.FillRect(px(bx0), px(by0), px(bx1), std::max(px(by0) + 1, px(by1)), 0x10202A);
    const float lw = 0.26f * (bx1 - bx0), lc = (bx0 + bx1) / 2 + f.lookX * ((bx1 - bx0) - lw) / 2;
    const uint32_t light = f.open < 0.5f ? 0x6A8A90 : 0xE8FFFF;
    s.FillRect(px(lc - lw / 2), px(by0 + 0.04f * f.h), px(lc + lw / 2), std::max(px(by0) + 1, px(by1 - 0.04f * f.h)), light);
}

// ---- Hovering, enemies, attacks, the ability items; the story's figure and bubble (survey rounds 16 to 21) ----

// A soft spot of light (or shade): an ellipse about (cx, cy), full in its middle, gone at its rim.
void SoftEllipse(Surface& s, float cx, float cy, float rx, float ry, uint32_t c, float alpha, float hard = 0)
{
    if (rx < 0.5f || ry < 0.5f || alpha <= 0.001f) return;
    GdiFlush();
    const int x0 = std::max(0, int(cx - rx - 1)), x1 = std::min(s.w, int(cx + rx + 2));
    const int y0 = std::max(0, int(cy - ry - 1)), y1 = std::min(s.h, int(cy + ry + 2));
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            const float dx = (float(x) + 0.5f - cx) / rx, dy = (float(y) + 0.5f - cy) / ry;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d >= 1) continue;
            const float k = d < hard ? 1.0f : 1 - (d - hard) / (1 - hard);
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, c, alpha * k * k);
        }
}

// A glow around the rounded box (x0, y0)-(x1, y1), `pad` pixels wide; `shell` > 0 also draws a thin
// bright line that far out (a field around it).
void GlowAround(Surface& s, int x0, int y0, int x1, int y1, float r, float pad, uint32_t c, float alpha, float shell = 0)
{
    if (alpha <= 0.001f) return;
    GdiFlush();
    const float radii[4] = {r, r, r, r};
    const int bx0 = std::max(0, int(float(x0) - pad - 1)), bx1 = std::min(s.w, int(float(x1) + pad + 2));
    const int by0 = std::max(0, int(float(y0) - pad - 1)), by1 = std::min(s.h, int(float(y1) + pad + 2));
    for (int y = by0; y < by1; ++y)
        for (int x = bx0; x < bx1; ++x)
        {
            const float d = SdBox(float(x) + 0.5f, float(y) + 0.5f, float(x0), float(y0), float(x1), float(y1), radii);
            if (d < 0 || d > pad) continue;
            float a = (1 - d / pad) * (1 - d / pad) * alpha;
            if (shell > 0) a = std::max(a, std::max(0.0f, 1 - std::fabs(d - shell) / 1.2f) * std::min(1.0f, alpha * 1.6f));
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, c, std::min(1.0f, a));
        }
}

// The rim of an ellipse, `thick` pixels.
void EllipseRing(Surface& s, float cx, float cy, float rx, float ry, float thick, uint32_t c, float alpha)
{
    if (rx < 1 || ry < 1 || alpha <= 0.001f) return;
    GdiFlush();
    const int x0 = std::max(0, int(cx - rx - thick - 1)), x1 = std::min(s.w, int(cx + rx + thick + 2));
    const int y0 = std::max(0, int(cy - ry - thick - 1)), y1 = std::min(s.h, int(cy + ry + thick + 2));
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            const float dx = (float(x) + 0.5f - cx) / rx, dy = (float(y) + 0.5f - cy) / ry;
            const float d = (std::sqrt(dx * dx + dy * dy) - 1) * std::min(rx, ry);  // about pixels from the rim
            const float k = std::clamp(thick / 2 + 0.5f - std::fabs(d), 0.0f, 1.0f);
            if (k <= 0) continue;
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, c, alpha * k);
        }
}

// An item that unlocks an ability, floating above its cell like a key: the hover item a light cyan cube
// on a cushion of light with a ring sinking from it, the switch item two small figures (the active one and a
// waiting one) circling each other. Once the run has the ability it shows white, like the time stop.
void AbilityItem(Surface& s, int x0, int y0, int cs, int code, uint32_t shown, double t, float phase)
{
    const float fcs = float(cs);
    const bool hover = code == Tile::HoverPickup, had = shown == 0xFFFFFF;
    const uint32_t active = had ? 0xF2F2F2 : Pack(g_game.Color(Tile::PlayerActive));
    const uint32_t waiting = had ? 0xC8C8C8 : Pack(g_game.Color(Tile::PlayerWaiting));
    const uint32_t light = Shade(active, 0.4f);
    const float bob = 0.07f * Wave(t, 1300, phase);
    const float lift = hover ? 0.08f : 0.0f;
    const int size = int(fcs * 0.56f), cx = x0 + cs / 2, top = y0 + int(fcs * (0.17f - lift + bob));
    const int sw = int(fcs * (0.42f - bob)), sy = y0 + int(fcs * 0.84f);
    BlendRect(s, cx - sw / 2, sy, cx + sw / 2, sy + std::max(1, cs / 12), 0, 0.2f);
    int in = 0, deep = 0;
    FigureDepth(size, in, deep);
    const auto cube = [&](int a0, int b0, int a1, int b1, uint32_t c) {
        int i2 = 0, d2 = 0;
        FigureDepth(std::min(a1 - a0, b1 - b0), i2, d2);
        RoundCube(s, a0, b0, a1, b1, c, d2, float(i2));
    };
    if (hover)
    {
        const float u = float(std::fmod(t / 1300.0 + phase + 10, 1.0));
        const float dy = float(y0) + fcs * 0.74f;
        SoftEllipse(s, float(cx + in), dy, fcs * 0.3f, fcs * 0.07f, active, 0.9f, 0.5f);
        EllipseRing(s, float(cx + in), dy + u * fcs * 0.16f, fcs * (0.3f + 0.1f * u), fcs * (0.07f + 0.02f * u),
                    std::max(1.5f, fcs / 18), active, 0.85f * (1 - u));
        cube(cx - size / 2 + in, top - in, cx + size / 2 + in, top + size - in, light);
        return;
    }
    const float a = float((t / 2600.0 + phase) * 6.2831853), small = fcs * 0.38f;
    for (int pass = 0; pass < 2; ++pass)
        for (int i = 0; i < 2; ++i)
        {
            const float ang = a + float(i) * 3.14159265f, z = std::sin(ang);
            if ((z < 0) != (pass == 0)) continue;  // the one behind first
            const float ox = std::cos(ang) * fcs * 0.21f, oy = -z * fcs * 0.06f;
            const int bx = cx + in + int(ox - small / 2), by = top - in + int(float(size) * 0.25f + oy);
            cube(bx, by, bx + int(small), by + int(small), i == 0 ? active : waiting);
        }
}

// A launcher (26..29): it sends a player who steps in flying its way. A hologram of a block, arrowheads
// running through it its way (survey round 22, A).
void Launcher(Surface& s, int x0, int y0, int cs, uint32_t c, int code, double t, float phase)
{
    const float fcs = float(cs);
    const float dx = code == Tile::LauncherRight ? 1.0f : code == Tile::LauncherLeft ? -1.0f : 0.0f;
    const float dy = code == Tile::LauncherDown ? 1.0f : code == Tile::LauncherUp ? -1.0f : 0.0f;
    const float ax = -dy, ay = dx;  // across its way
    const float mx = float(x0) + fcs * 0.5f, my = float(y0) + fcs * 0.5f;
    const auto pt = [&](float along, float across) {
        return POINT{int(mx + (dx * along + ax * across) * fcs + 0.5f), int(my + (dy * along + ay * across) * fcs + 0.5f)};
    };
    const auto chevron = [&](float tip, float w, float len, uint32_t col) {  // an arrowhead pointing its way
        const POINT p[6] = {pt(tip, 0), pt(tip - len, w), pt(tip - len - 0.13f, w), pt(tip - 0.13f, 0), pt(tip - len - 0.13f, -w), pt(tip - len, -w)};
        FillPoly(s, p, 6, col);
    };
    const int o = DepthPx(cs);
    const float u = float(std::fmod(t / 650.0 + phase + 10, 1.0));
    const int a = x0 + cs / 10, b = y0 + cs / 10, e = x0 + cs - cs / 10, d = y0 + cs - cs / 10;
    BlendRect(s, a, b, e, d, c, 0.25f);
    for (int k = 1; k <= o / 2; k += 2) BlendRect(s, a + k, b - k, e + k, b - k + 1, c, 0.35f);
    for (int k = 1; k <= o / 2; k += 2) BlendRect(s, e + k - 1, b - k, e + k, d - k, c, 0.3f);
    CubeEdges(s, a, b, e - 1, d - 1, o / 2, Shade(c, -0.25f), Shade(c, 0.35f));
    for (int k = 0; k < 3; ++k)
    {
        const float tip = -0.2f + (float(k) + u) * 0.3f;
        if (tip > 0.45f) continue;
        chevron(tip, 0.24f, 0.18f, Shade(c, -0.15f));
    }
}

// Below a hovering player: its shadow on the ground under it, and a cushion of light.
void HoverUnder(Surface& s, const FrameLook& f, int cs, int inset, int back)
{
    if (!f.hover) return;
    const uint32_t own = Pack(g_game.Color(Tile::PlayerActive));
    const float cx = (f.hoverX + f.hoverW / 2) * float(cs) + float(inset), bottom = (f.hoverY + f.hoverH) * float(cs) - float(inset);
    const float t = float(f.hoverMs);
    const int col = std::clamp(int(f.hoverX + f.hoverW / 2), 0, kGrid - 1);
    int ground = kGrid;
    for (int row = std::max(0, int(f.hoverY + f.hoverH - 0.05f) + 1); row < kGrid; ++row)
        if (Lifted(f.At(row, col).code)) { ground = row; break; }
    if (ground < kGrid)
    {
        const float dist = float(ground) - (f.hoverY + f.hoverH);
        const float shrink = std::clamp(1 - dist * 0.18f, 0.35f, 1.0f);
        SoftEllipse(s, cx - float(inset) + float(back) * 0.5f, float(ground * cs) - float(back) * 0.5f, float(cs) * 0.42f * shrink,
                    float(back) * 0.32f, 0, 0.32f * shrink, 0.3f);
    }
    // A disc of light under it, rings of it sinking away.
    const float pulse = 0.8f + 0.2f * std::sin(t / 1100.0f * 6.2831853f);
    for (int k = 0; k < 2; ++k)
    {
        const float u = float(std::fmod(t / 900.0 + k * 0.5, 1.0));
        EllipseRing(s, cx, bottom + float(cs) * (0.14f + 0.45f * u), float(cs) * (0.42f + 0.3f * u), float(cs) * (0.1f + 0.05f * u),
                    std::max(1.0f, float(cs) * 0.07f), Shade(own, -0.1f), 0.8f * (1 - u));
    }
    SoftEllipse(s, cx, bottom + float(cs) * 0.12f, float(cs) * 0.62f, float(cs) * 0.17f, own, 0.9f * pulse, 0.45f);
    SoftEllipse(s, cx, bottom + float(cs) * 0.12f, float(cs) * 0.34f, float(cs) * 0.08f, 0xFFFFFF, 0.95f, 0.4f);
}

// The eyes of a walker or flyer on its front (x0, y0)-(x1, y1): looking the way it goes, an angry brow over
// each, a blink now and then.
void EnemyEyes(Surface& s, const Shape& sh, int x0, int y0, int x1, int y1, int cs, double t)
{
    const int w = x1 - x0, h = y1 - y0;
    if (sh.kind != Shape::kWalker || w < 4 || h < 4) return;
    const auto at = [&](float u, float v) { return POINT{x0 + int(u * float(w) + 0.5f), y0 + int(v * float(h) + 0.5f)}; };
    const float phase = float((sh.code * 37 + int(sh.x * 7) * 13) % 97) / 97.0f;
    const uint32_t own = Pack(g_game.Color(sh.code));
    const float lx = std::clamp(sh.lookX, -1.0f, 1.0f) * 0.07f, ly = std::clamp(sh.lookY, -1.0f, 1.0f) * 0.06f;
    const bool blink = std::fmod(t / 2900.0 + phase, 1.0) < 0.04;
    for (int e = 0; e < 2; ++e)
    {
        const float ex = e ? 0.62f : 0.18f;
        const POINT a = at(ex, 0.36f), b = at(ex + 0.22f, blink ? 0.42f : 0.62f);
        s.FillRect(a.x, a.y, b.x, b.y, 0xFFFFFF);
        if (!blink)
        {
            const POINT pa = at(ex + 0.06f + lx, 0.44f + ly), pb = at(ex + 0.16f + lx, 0.58f + ly);
            s.FillRect(pa.x, pa.y, pb.x, pb.y, 0x140808);
        }
        const POINT l = at(ex - 0.03f, e ? 0.3f : 0.2f), r = at(ex + 0.25f, e ? 0.2f : 0.3f);
        Line(s, l.x, l.y, r.x, r.y, Shade(own, -0.7f), std::max(1, cs / 10));
    }
}

// The deadly cells of a construct glow and pulse, after all of it is drawn.
void HazardGlow(Surface& s, const Shape& sh, int x0, int y0, int x1, int y1, int cs, double t)
{
    const float pulse = 0.55f + 0.45f * std::sin(float(t) / 420.0f * 6.2831853f + sh.x * 0.9f + sh.y * 0.6f);
    const uint32_t hot = 0xFF2A14;
    GlowAround(s, x0, y0, x1, y1, float(cs) * 0.15f, float(cs) * 0.6f, hot, 0.6f * pulse);
    BlendRect(s, x0 + 1, y0 + 1, x1 - 1, y1 - 1, Mix(hot, 0xFFD080, 0.45f * pulse), 0.55f + 0.45f * pulse);
}

// A beam striking, over its block's front, in embers: a glow around it, a hot core along the beam
// (through the cells beside it of the same beam).
void BeamStrike(Surface& s, int x0, int y0, int cs, double t, float phase, bool across, bool down)
{
    const int x1 = x0 + cs, y1 = y0 + cs;
    if (!across && !down) across = down = true;
    const auto core = [&](int inset, uint32_t c, float alpha) {
        if (across) BlendRect(s, x0, y0 + inset, x1, y1 - inset, c, alpha);
        if (down) BlendRect(s, x0 + inset, y0, x1 - inset, y1, c, alpha);
    };
    const float pulse = 0.75f + 0.25f * Wave(t, 180, phase);
    GlowAround(s, x0, y0, x1, y1, float(cs) * 0.1f, float(cs) * 0.38f, 0xFF3A10, 0.45f * pulse);
    core(cs / 4, 0xFF8030, 0.9f);
    core(cs * 2 / 5, 0xFFF0A0, pulse);
}

// The warning of a beam as one hologram over the whole beam, a block's depth like the blocks, stripes
// flowing from the shooter along it, faster and redder each stage; drawn before the fronts of the blocks,
// which hide what lies behind them.
void BeamHolograms(Surface& s, const FrameLook& f, int cs)
{
    const auto warn = [&](int i, int j) {
        if (!InMap(j, i)) return false;
        const int c = f.At(i, j).code;
        return c >= Tile::BeamWarn1 && c <= Tile::BeamWarn3;
    };
    const auto enemyAt = [&](int i, int j) {
        for (const Shape& sh : f.sprites)
            if (sh.kind == Shape::kConstruct && int(std::floor(sh.x + 0.5f)) == j && int(std::floor(sh.y + 0.5f)) == i) return true;
        return false;
    };
    struct Run
    {
        int i, j, len;
        bool across;
    };
    std::vector<Run> runs;
    std::vector<uint8_t> taken(size_t(kGrid * kGrid), 0);
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
            if (warn(i, j) && !warn(i, j - 1))
            {
                int len = 0;
                while (warn(i, j + len)) ++len;
                if (len < 2) continue;
                runs.push_back({i, j, len, true});
                for (int k = 0; k < len; ++k) taken[size_t(i * kGrid + j + k)] = 1;
            }
    for (int j = 0; j < kGrid; ++j)
        for (int i = 0; i < kGrid; ++i)
            if (warn(i, j) && !warn(i - 1, j))
            {
                int len = 0;
                while (warn(i + len, j)) ++len;
                if (len < 2) continue;
                runs.push_back({i, j, len, false});
                for (int k = 0; k < len; ++k) taken[size_t((i + k) * kGrid + j)] = 1;
            }
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
            if (warn(i, j) && !taken[size_t(i * kGrid + j)]) runs.push_back({i, j, 1, true});
    const int o = DepthPx(cs);
    for (const Run& r : runs)
    {
        int stage = 0;
        for (int k = 0; k < r.len; ++k) stage = std::max(stage, f.At(r.i + (r.across ? 0 : k), r.j + (r.across ? k : 0)).code - Tile::BeamWarn1);
        // Which way it runs: away from the shooter at one of its ends.
        const bool back = r.across ? enemyAt(r.i, r.j + r.len) && !enemyAt(r.i, r.j - 1) : enemyAt(r.i + r.len, r.j) && !enemyAt(r.i - 1, r.j);
        const int x0 = r.j * cs, y0 = r.i * cs;
        const int x1 = x0 + (r.across ? r.len : 1) * cs - 1, y1 = y0 + (r.across ? 1 : r.len) * cs - 1;
        const int length = (r.across ? x1 - x0 : y1 - y0) + 1;
        const uint32_t red = stage == 0 ? 0xFF6A5A : stage == 1 ? 0xFF4030 : 0xFF2010;
        const float phase = float((r.i * 37 + r.j * 61) % 97) / 97.0f;
        const double beat = std::fmod(f.time / 1000.0 * 7.3 + phase * 13, 1.0);
        const float flick = beat < 0.12 ? 0.45f : 1.0f;
        // Lines along the beam on its front, its top and its end.
        if (r.across)
        {
            for (int y = y0; y <= y1; y += 2) BlendRect(s, x0, y, x1 + 1, y + 1, red, 0.55f * flick);
            for (int k = 1; k <= o; k += 2) BlendRect(s, x0 + k, y0 - k, x1 + k + 1, y0 - k + 1, red, 0.5f * flick);
            for (int k = 1; k <= o; k += 2) BlendRect(s, x1 + k, y0 - k, x1 + k + 1, y1 - k, red, 0.4f * flick);
        }
        else
        {
            for (int x = x0; x <= x1; x += 2) BlendRect(s, x, y0, x + 1, y1 + 1, red, 0.55f * flick);
            for (int k = 1; k <= o; k += 2) BlendRect(s, x0 + k, y0 - k, x1 + k, y0 - k + 1, red, 0.5f * flick);
            for (int k = 1; k <= o; k += 2) BlendRect(s, x1 + k, y0 - k, x1 + k + 1, y1 - k + 1, red, 0.4f * flick);
        }
        CubeEdges(s, x0, y0, x1, y1, o, flick > 0.5f ? Shade(red, -0.25f) : Mix(red, 0xFFFFFF, 0.4f), Mix(red, 0xFFFFFF, 0.4f));
        const uint32_t bright = Shade(red, 0.45f);
        const int width = std::max(1, cs / 20);
        const auto across = [&](float u, float alpha) {  // a bright line across the beam, u of the way along it
            const int a = int(u * float(length - 1) + 0.5f), at = back ? length - 1 - a : a;
            if (r.across)
            {
                BlendRect(s, x0 + at - 2, y0, x0 + at + 3, y1 + 1, bright, 0.25f * alpha);
                Line(s, x0 + at, y0, x0 + at, y1, bright, width);
                Line(s, x0 + at, y0, x0 + at + o, y0 - o, bright, width);
            }
            else
            {
                BlendRect(s, x0, y0 + at - 2, x1 + 1, y0 + at + 3, bright, 0.25f * alpha);
                Line(s, x0, y0 + at, x1, y0 + at, bright, width);
                Line(s, x1, y0 + at, x1 + o, y0 + at - o, bright, width);
            }
        };
        // Stripes across it, flowing along the beam.
        const float gap = float(cs) * 0.75f / float(length);
        const float off = float(std::fmod(f.time / (stage == 2 ? 260.0 : 420.0), 1.0)) * gap;
        for (float u = off; u < 1; u += gap) across(u, 0.7f);
    }
}

// The story's bubble: white, a black rim, a lightning bolt about the box (x0, y0)-(x1, y1). Both sides run
// down to the left, step back right at the middle and run on, so where one goes in the other goes out;
// the tail leaves from the step on the right and points at (tipX, tipY).
void BoltBubble(Surface& s, int x0, int y0, int x1, int y1, int tipX, int tipY, int cs)
{
    const float cx = (float(x0) + float(x1)) / 2, cy = (float(y0) + float(y1)) / 2;
    const float fcs = float(cs);
    const float line = std::max(2.0f, fcs / 9);
    const float lean = 0.12f, W = (float(x1) - float(x0)) / (1 + lean), H = float(y1) - float(y0);
    const float jog = 2.0f;  // cells the step goes back
    const auto edge = [&](float v) {  // a side's offset (cells) at height v
        if (v <= 0.47f) return -0.5f * jog * v / 0.47f;
        if (v <= 0.53f) return jog * ((v - 0.47f) / 0.06f - 0.5f);
        return 0.5f * jog * (1 - (v - 0.53f) / 0.47f);
    };
    std::vector<std::pair<float, float>> raw;
    const auto at = [&](float u, float v) { raw.push_back({float(x0) + (u + lean * (1 - v)) * W + edge(v) * fcs, float(y0) + v * H}); };
    at(0, 0);
    at(1, 0);
    at(1, 0.47f);
    at(1, 0.53f);
    raw.push_back({float(tipX), float(tipY)});
    at(1, 0.75f);
    at(1, 1);
    at(0, 1);
    at(0, 0.53f);
    at(0, 0.47f);
    std::vector<POINT> pts;
    const auto poly = [&](float grow, uint32_t c) {
        pts.clear();
        for (const auto& p : raw)
        {
            const float vx = p.first - cx, vy = p.second - cy, len = std::max(0.001f, std::sqrt(vx * vx + vy * vy));
            pts.push_back(POINT{int(p.first + vx / len * grow + 0.5f), int(p.second + vy / len * grow + 0.5f)});
        }
        FillPoly(s, pts.data(), int(pts.size()), c);
    };
    poly(line, 0x101010);
    poly(0, 0xFFFFFF);
}

// Where (u, v) in the quad p0 p1 p2 p3 (top left, top right, bottom right, bottom left) the point (x, y)
// lies: x = p0 + (p1 - p0) u + (p3 - p0) v + (p0 - p1 + p2 - p3) u v.
bool InvBilinear(float x, float y, const float px[4], const float py[4], float& u, float& v)
{
    const auto cross = [](float ax, float ay, float bx, float by) { return ax * by - ay * bx; };
    const float ex = px[1] - px[0], ey = py[1] - py[0], fx = px[3] - px[0], fy = py[3] - py[0];
    const float gx = px[0] - px[1] + px[2] - px[3], gy = py[0] - py[1] + py[2] - py[3];
    const float hx = x - px[0], hy = y - py[0];
    const float k2 = cross(gx, gy, fx, fy), k1 = cross(ex, ey, fx, fy) + cross(hx, hy, gx, gy), k0 = cross(hx, hy, ex, ey);
    const auto uOf = [&](float vv) {
        const float dx = ex + gx * vv, dy = ey + gy * vv;
        return std::fabs(dx) > std::fabs(dy) ? (hx - fx * vv) / dx : (hy - fy * vv) / (std::fabs(dy) > 1e-6f ? dy : 1e-6f);
    };
    // k2 v^2 + k1 v + k0 = 0, solved without losing the small root when k2 is near 0 (a parallelogram).
    const float disc = k1 * k1 - 4 * k0 * k2;
    if (disc < 0) return false;
    const float q = -0.5f * (k1 + (k1 >= 0 ? 1.0f : -1.0f) * std::sqrt(disc));
    if (std::fabs(q) < 1e-9f) return false;
    const float v2 = k0 / q, v1 = std::fabs(k2) > 1e-9f ? q / k2 : 1e9f;
    const float u1 = uOf(v1), u2 = uOf(v2);
    const auto off = [](float a, float b) { return std::max({0.0f, -a, a - 1, -b, b - 1}); };
    if (off(u1, v1) <= off(u2, v2)) { u = u1; v = v1; }
    else { u = u2; v = v2; }
    return true;
}

// The story's figure: the player's cube as a square jelly in a pose, its place (x, y) the top left of a
// cube of `size` pixels standing still, with half a block's depth like every figure.
void DrawJelly(Surface& s, const Pose& p, int x, int y, int size, uint32_t c, double t)
{
    float qx[4], qy[4];
    for (int i = 0; i < 4; ++i)
    {
        qx[i] = float(x) + p.cx[i] * float(size);
        qy[i] = float(y) + p.cy[i] * float(size);
    }
    if (p.tint > 0) c = Shade(c, p.tint);
    if (p.tint < 0) c = Shade(c, p.tint);
    const float fsize = float(size);
    const int depth = std::max(2, int(float(DepthPx(size)) * Look::kFigureDepth + 0.5f));
    float minX = qx[0], maxX = qx[0], minY = qy[0], maxY = qy[0];
    for (int i = 1; i < 4; ++i)
    {
        minX = std::min(minX, qx[i]), maxX = std::max(maxX, qx[i]);
        minY = std::min(minY, qy[i]), maxY = std::max(maxY, qy[i]);
    }
    const float midX = (minX + maxX) / 2, midY = (minY + maxY) / 2;
    // Around it a light; under it its shadow.
    if (p.glow > 0) SoftEllipse(s, midX + float(depth) / 2, midY - float(depth) / 2, fsize * 1.05f, fsize * 1.0f, Shade(c, 0.45f), 0.95f * p.glow, 0.5f);
    SoftEllipse(s, float(x) + fsize * 0.5f + float(depth) * 0.4f, float(y) + fsize + 2, fsize * 0.55f * p.shadow, fsize * 0.1f, 0, 0.45f * p.shadow, 0.4f);
    // The rounded front in its own coordinates: inside, and how far from its rim (in pixels, roughly).
    const float r = Look::kCorners, radii[4] = {r, r, r, r};
    // Its front and its back (a block's depth up and to the right, the top edge lowered by backDrop); every
    // face between them is swept from one to the other.
    float fx[4], fy[4], gx[4], gy[4];
    for (int i = 0; i < 4; ++i)
    {
        fx[i] = qx[i], fy[i] = qy[i];
        gx[i] = qx[i] + float(depth), gy[i] = qy[i] - float(depth) + (i < 2 ? p.backDrop * fsize : 0.0f);
    }
    const auto inside = [&](float px0, float py0, float ox, float oy, float& u, float& v, float& cover) {
        float sx[4], sy[4];
        const float k = ox / float(depth);  // 0 the front .. 1 the back
        (void)oy;
        for (int i = 0; i < 4; ++i) sx[i] = fx[i] + (gx[i] - fx[i]) * k, sy[i] = fy[i] + (gy[i] - fy[i]) * k;
        // Its front bends back at the bottom (frontBack) and at the top (frontTop), along frontCurve, less so
        // towards the back: find the height the point lies at, take the bend there off, and look again.
        const float bendB = p.frontBack * float(depth) * (1 - k), bendT = p.frontTop * float(depth) * (1 - k);
        if (!InvBilinear(px0, py0, sx, sy, u, v)) return false;
        for (int it = 0; it < 6 && (bendB > 0 || bendT > 0); ++it)
        {
            const float c = p.frontCurve;
            const float low = v <= 0 ? 0.0f : v >= 1 ? 1 + c * (v - 1) : std::pow(v, c);
            const float high = v >= 1 ? 0.0f : v <= 0 ? 1 - c * v : std::pow(1 - v, c);
            const float at = bendB * low + bendT * high;
            if (!InvBilinear(px0 - at, py0 + at, sx, sy, u, v)) return false;
        }
        const float sd = SdBox(u, v, 0, 0, 1, 1, radii) * fsize;
        cover = std::clamp(0.5f - sd, 0.0f, 1.0f);
        return cover > 0;
    };
    const int bx0 = std::max(0, int(minX) - 2), bx1 = std::min(s.w, int(maxX) + depth + 3);
    const int by0 = std::max(0, int(minY) - depth - 3), by1 = std::min(s.h, int(maxY) + 2);
    GdiFlush();
    // Its faces into the depth: the front swept up and to the right, each pixel lit by the edge it lies at.
    const float ex[4] = {qx[1] - qx[0], qx[2] - qx[1], qx[3] - qx[2], qx[0] - qx[3]};
    const float ey[4] = {qy[1] - qy[0], qy[2] - qy[1], qy[3] - qy[2], qy[0] - qy[3]};
    for (int d = depth; d >= 1; --d)
        for (int yy = by0; yy < by1; ++yy)
            for (int xx = bx0; xx < bx1; ++xx)
            {
                float u, v, cover;
                if (!inside(float(xx) + 0.5f, float(yy) + 0.5f, float(d), -float(d), u, v, cover)) continue;
                const float dist[4] = {v, 1 - u, 1 - v, u};
                int e = 0;
                for (int k = 1; k < 4; ++k)
                    if (dist[k] < dist[e]) e = k;
                const float len = std::max(0.001f, std::sqrt(ex[e] * ex[e] + ey[e] * ey[e]));
                uint32_t& px = s.px[size_t(yy) * size_t(s.w) + size_t(xx)];
                px = Mix(px, Facing(c, ey[e] / len, -ex[e] / len), cover);
            }
    // The front, its visor.
    const uint32_t lit = Shade(c, 0.45f);
    const float vc0 = 0.38f + p.lookY * 0.06f, half = 0.12f * (1 - 0.6f * p.slit);
    for (int yy = by0; yy < by1; ++yy)
        for (int xx = bx0; xx < bx1; ++xx)
        {
            float u, v, cover;
            if (!inside(float(xx) + 0.5f, float(yy) + 0.5f, 0, 0, u, v, cover)) continue;
            uint32_t col = c;
            if (v < 0.07f) col = Mix(col, Shade(c, 0.3f), 1 - v / 0.07f);   // the top edge catches the light
            if (u > 0.94f) col = Mix(col, Shade(c, -0.25f), (u - 0.94f) / 0.06f);
            const float vc = vc0;
            if (u > 0.12f && u < 0.88f && std::fabs(v - vc) < half)
            {
                col = 0x10202A;
                const float lc = 0.5f + p.lookX * 0.26f;
                if (std::fabs(u - lc) < 0.1f && std::fabs(v - vc) < half - 0.03f) col = p.open < 0.5f ? 0x6A8A90 : 0xE8FFFF;
            }
            uint32_t& px = s.px[size_t(yy) * size_t(s.w) + size_t(xx)];
            px = Mix(px, col, cover);
        }
    // Extras: sparks, dots.
    for (int k = 0; k < p.sparks; ++k)
    {
        const float a = -2.4f + 1.5f * float(k) / float(std::max(1, p.sparks - 1)), u = p.sparkT;
        if (u < 0 || u > 1) continue;
        const float dist = fsize * (0.45f + 0.55f * u);
        const float sx = midX + std::cos(a) * dist, sy = minY + fsize * 0.3f + std::sin(a) * dist;
        const int sz = std::max(2, int(fsize * 0.08f * (1 - 0.5f * u)));
        BlendRect(s, int(sx) - sz / 2, int(sy) - sz / 2, int(sx) + sz / 2 + 1, int(sy) + sz / 2 + 1, Mix(0xFFFFFF, lit, u),
                  std::min(1.0f, 2.2f * std::pow(std::sin(u * 3.14159265f), 2.0f)));  // in and out without a jump
    }
    for (int k = 0; k < p.dots; ++k)
    {
        const int sz = std::max(3, size / 8), gx = x + int(fsize * (0.55f + 0.22f * float(k))), gy = y - int(fsize * 0.45f);
        s.FillRect(gx, gy, gx + sz, gy + sz, c);
    }
    (void)t;
}

// The story along the bottom of a window: the lightning bubble, the figure right of it in its mood; the
// words type themselves, a small triangle blinks once a key may go on.
void DrawStory(Surface& s, const StoryShow& st, int cs, double t)
{
    if (!st.on) return;
    const int W = kGrid * cs, H = kGrid * cs;
    const int size = int(float(cs) * 3.1f);
    const int figX = W - int(float(cs) * 0.9f) - size, figY = H - int(float(cs) * 0.7f) - size;
    DrawJelly(s, PoseAt(st.mood, st.poseMs), figX, figY, size, Pack(g_game.Color(Tile::PlayerActive)), t);
    const int bx0 = int(float(cs) * 1.5f), bx1 = figX - int(float(cs) * 1.4f);
    const int by0 = H - int(float(cs) * 5.0f), by1 = H - int(float(cs) * 0.5f);
    const int tipX = figX - int(float(cs) * 0.25f), tipY = figY + size / 2;
    BoltBubble(s, bx0, by0, bx1, by1, tipX, tipY, cs);
    const std::wstring text = Widen(st.text);
    const uint32_t ink = 0x101010;
    const int fontPx = std::max(8, int(float(cs) * 0.78f)), lineH = int(float(fontPx) * 1.3f);
    HFONT font = CreateFontW(-fontPx, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Bahnschrift");
    HGDIOBJ old = SelectObject(s.dc, font);
    SetBkMode(s.dc, TRANSPARENT);
    SetTextColor(s.dc, RGB((ink >> 16) & 0xFF, (ink >> 8) & 0xFF, ink & 0xFF));
    const int pad = cs, side = int(float(cs) * 1.5f);  // the bolt's sides step in at its middle
    std::vector<WordBox> boxes;
    LayoutText(s.dc, text, std::max(1, bx1 - bx0 - 2 * pad - 2 * side), lineH, &boxes);
    size_t at = 0;
    const int typed = st.typed;
    for (const WordBox& b : boxes)
    {
        const size_t where = text.find(b.word, at);
        if (where == std::wstring::npos) break;
        const int before = int(where);
        at = where + b.word.size();
        if (before >= typed) break;
        const int n = std::min(int(b.word.size()), typed - before);
        TextOutW(s.dc, bx0 + pad + side + b.r.left, by0 + pad + b.r.top, b.word.c_str(), n);
    }
    SelectObject(s.dc, old);
    DeleteObject(font);
    GdiFlush();
    if (st.done && std::fmod(t, 700.0) < 420.0)
    {
        const int ax = bx1 - pad - side, ay = by1 - pad / 2 - cs / 3;
        const POINT tri[3] = {{ax - cs / 3, ay}, {ax + cs / 3, ay}, {ax, ay + cs / 3}};
        FillPoly(s, tri, 3, ink);
    }
}

uint64_t HashLook(const FrameLook& f, int w, int h)
{
    uint64_t x = 1469598103934665603ULL;
    const auto mix = [&](uint64_t v) {
        x ^= v;
        x *= 1099511628211ULL;
    };
    mix(uint64_t(w) << 32 | uint32_t(h));
    bool animated = false;  // pickups, portals, goals, switches, LED fields and lasers move with the clock
    for (const CellShow& c : f.cells)
    {
        mix(Pack(c.to));
        mix(Pack(c.from));
        mix(uint64_t(c.t * 4096));
        mix(uint64_t(c.code) << 9 | uint64_t(c.held) << 8 | c.how);
        animated = animated || DecorOf(c.code) != Decor::None;
    }
    animated = animated || !f.back.empty();  // the backdrop's lights blink, the hall behind it twinkles
    if (animated) mix(uint64_t(f.time * 16));
    for (const auto* list : {&f.sprites, &f.skins, &f.fx})
        for (const Shape& sh : *list)
        {
            mix(uint64_t(uint32_t(int(sh.x * 1024))) << 32 | uint32_t(int(sh.y * 1024)));
            mix(uint64_t(uint32_t(int(sh.w * 1024))) << 32 | uint32_t(int(sh.h * 1024)));
            mix(Pack(sh.color));
            mix(uint64_t(sh.alpha * 4096) << 20 | uint32_t(int(sh.skew * 1024) & 0xFFFFF));
            mix(uint64_t(uint32_t(int(sh.angle * 1024))));
        }
    for (const Face& fc : f.faces)
    {
        mix(uint64_t(uint32_t(int(fc.x * 1024))) << 32 | uint32_t(int(fc.y * 1024)));
        mix(uint64_t(uint32_t(int(fc.lookX * 64))) << 32 | uint32_t(int(fc.open * 64)));
    }
    if (f.hover) mix(uint64_t(f.hoverMs * 16) + 7);
    if (f.story.on)
    {
        mix(std::hash<std::string>()(f.story.text));
        mix(uint64_t(f.story.typed) << 8 | uint64_t(f.story.mood) << 1 | uint64_t(f.story.done));
        mix(uint64_t(f.story.poseMs * 16));
        mix(uint64_t(f.time * 16));
    }
    return x;
}

// ---- The back wall's decoration and the lens around goals ----

uint64_t Hash64(uint64_t x)
{
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}
float Hash01(uint64_t k) { return float(Hash64(k + 0x9E37) >> 40) / float(1 << 24); }

// The parallelogram between the segment (ax, ay)-(bx, by) and the same moved by (dx, dy).
void Slab(Surface& s, int ax, int ay, int bx, int by, int dx, int dy, uint32_t c)
{
    const POINT p[4] = {{ax, ay}, {bx, by}, {bx + dx, by + dy}, {ax + dx, ay + dy}};
    FillPoly(s, p, 4, c);
}

// A panel of the backdrop as one rectangle, in cells.
struct BackPanel
{
    int x, y, w, h;
    uint32_t accent;
};

std::vector<BackPanel> BackPanels(const std::vector<BackTile>& b)
{
    std::vector<BackPanel> out;
    const auto at = [&](int i, int j) -> const BackTile& { return b[size_t(i * kGrid + j)]; };
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const BackTile& t = at(i, j);
            if (!(t.panel & BackTile::kIn) || !(t.panel & BackTile::kTop) || !(t.panel & BackTile::kLeft)) continue;
            int w = 1, h = 1;
            while (j + w < kGrid && !(at(i, j + w - 1).panel & BackTile::kRight)) ++w;
            while (i + h < kGrid && !(at(i + h - 1, j).panel & BackTile::kBottom)) ++h;
            out.push_back({j, i, w, h, Pack(t.accent)});
        }
    return out;
}

// The hall behind the back wall (Parallax), seen through its panels: a far wall of big tiles, cubes
// floating at middle depth, pillars nearer. Each layer slides with the player in control, the deeper the
// more (looking through a window: the far view moves along with the one who walks).
void DeepHall(Surface& d, int cs, int back, const FrameLook& f, const uint32_t accents[3])
{
    const int W = d.w, H = d.h;
    const float unit = back > 0 ? float(back) : cs / 3.0f;
    const auto shift = [&](float depth, float& sx, float& sy) {
        sx = (f.viewX - 0.5f) * cs * 0.6f * depth;
        sy = (f.viewY - 0.5f) * cs * 0.35f * depth;
    };
    const auto wrap = [](float v, float span) { return std::fmod(std::fmod(v, span) + span, span); };
    const uint32_t top = Mix(0x0E1424, accents[0], 0.2f), bottom = Mix(0x2C3756, accents[0], 0.16f);
    GdiFlush();
    for (int y = 0; y < H; ++y)
    {
        const uint32_t c = Mix(top, bottom, float(y) / float(std::max(1, H - 1)));
        uint32_t* row = d.px + size_t(y) * size_t(W);
        for (int x = 0; x < W; ++x) row[x] = c;
    }
    float sx, sy;
    // Far: the hall's own wall, big tiles two cells wide, their joints a little lighter.
    shift(7, sx, sy);
    const int big = cs * 2;
    const uint32_t line = Mix(Mix(top, bottom, 0.5f), 0xFFFFFF, 0.1f);
    for (int x = int(wrap(sx, float(big))) - big; x < W; x += big) BlendRect(d, x, 0, x + std::max(1, cs / 16), H, line, 1);
    for (int y = int(wrap(sy, float(big))) - big; y < H; y += big) BlendRect(d, 0, y, W, y + std::max(1, cs / 16), line, 1);
    for (int k = 0; k < 40; ++k)
    {
        // Now and then one of its tiles lit from within.
        const int gx = int(Hash01(uint64_t(k) * 3 + 1) * (W / big + 2)), gy = int(Hash01(uint64_t(k) * 3 + 2) * (H / big + 2));
        const int x = gx * big + int(wrap(sx, float(big))) - big, y = gy * big + int(wrap(sy, float(big))) - big;
        BlendRect(d, x + cs / 2, y + cs / 2, x + big - cs / 2, y + big - cs / 2, accents[k % 3], 0.22f);
    }
    // Middle: cubes floating in the hall.
    shift(4, sx, sy);
    const int o1 = std::max(2, int(unit * 0.55f));
    for (int k = 0; k < 34; ++k)
    {
        const int size = int(cs * (0.55f + 0.7f * Hash01(uint64_t(k) * 5 + 11)));
        const int x = int(wrap(Hash01(uint64_t(k) * 5 + 13) * (W + cs * 2) + sx, float(W + cs * 2))) - cs;
        const int y = int(wrap(Hash01(uint64_t(k) * 5 + 14) * (H + cs * 2) + sy, float(H + cs * 2))) - cs;
        const uint32_t c = Mix(0x46536F, accents[(k + 1) % 3], 0.3f);
        Slab(d, x, y, x + size, y, o1, -o1, Shade(c, 0.25f));
        Slab(d, x + size, y, x + size, y + size, o1, -o1, Shade(c, -0.2f));
        BlendRect(d, x, y, x + size, y + size, c, 1);
    }
    // Nearer: pillars from floor to ceiling, a few cells apart.
    shift(2, sx, sy);
    const int o2 = std::max(2, int(unit * 0.7f)), span = cs * 5, pw = cs;
    for (int x = int(wrap(sx, float(span))) - span; x < W + span; x += span)
    {
        const int k = int(std::floor((x - sx) / float(span) + 0.5f));
        const uint32_t c = Mix(0x55627F, accents[uint64_t(k + 300) % 3], 0.22f);
        Slab(d, x + pw, 0, x + pw, H, o2, -o2, Shade(c, -0.22f));
        BlendRect(d, x, 0, x + pw, H, c, 1);
        for (int y = int(wrap(sy, float(cs))) - cs; y < H; y += cs) BlendRect(d, x, y, x + pw, y + 1, Shade(c, -0.15f), 1);
        BlendRect(d, x + 1, 0, x + 2, H, Shade(c, 0.2f), 1);
    }
    GdiFlush();
}

// The back wall's decoration over the back wall just drawn, each cell where the wall shows (`open`) at
// its place on the back wall, `back` up and to the right of the fronts: tile patterns, skirting boards,
// panels as windows into the hall behind the wall, pipes and lights.
void DrawBackdrop(Surface& s, const FrameLook& f, int cs, int back, uint32_t floor, const std::function<bool(int, int)>& open)
{
    const uint32_t joint = Shade(floor, -0.17f), ink = Shade(floor, -0.3f);
    const int g = std::max(1, cs / 20);
    const auto tileAt = [&](int i, int j) -> const BackTile& { return f.back[size_t(i * kGrid + j)]; };

    // Tiles: a shade, a pattern, the skirting board along the ground.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            if (!open(i, j)) continue;
            const BackTile& t = tileAt(i, j);
            const int x0 = j * cs + back, y0 = i * cs - back, x1 = x0 + cs, y1 = y0 + cs;
            const int tx0 = x0 + g, ty0 = y0 + g, tx1 = x1 - (g + 1) / 2, ty1 = y1 - (g + 1) / 2, tw = tx1 - tx0, th = ty1 - ty0;
            if (t.tone) BlendRect(s, tx0, ty0, tx1, ty1, 0, 0.022f * t.tone);
            switch (t.pattern)
            {
            case BackTile::Split:
            {
                const int mx = tx0 + tw / 2, my = ty0 + th / 2;
                BlendRect(s, tx0, my, tx1, my + g, joint, 1);
                BlendRect(s, mx, ty0, mx + g, ty1, joint, 1);
                break;
            }
            case BackTile::Bolts:
            {
                const int b = std::max(2, cs / 12), in = std::max(2, cs / 6);
                const int xs[2] = {tx0 + in - b / 2, tx1 - in - (b + 1) / 2}, ys[2] = {ty0 + in - b / 2, ty1 - in - (b + 1) / 2};
                for (int a = 0; a < 2; ++a)
                    for (int c = 0; c < 2; ++c) BlendRect(s, xs[a], ys[c], xs[a] + b, ys[c] + b, ink, 1);
                break;
            }
            case BackTile::Vent:
            {
                const int sh = std::max(1, cs / 14), vx0 = tx0 + tw / 5, vx1 = tx1 - tw / 5;
                for (int k = 1; k <= 3; ++k)
                {
                    const int y = ty0 + th * k / 4 - sh / 2;
                    BlendRect(s, vx0, y, vx1, y + sh, Shade(floor, -0.42f), 1);
                }
                break;
            }
            case BackTile::Crack:
            {
                const uint64_t h = uint64_t(i * kGrid + j) * 7919u;
                int px = tx0 + int(float(tw) * (0.2f + 0.5f * Hash01(h + 1))), py = ty0;
                for (int k = 0; k < 4; ++k)
                {
                    const int nx = px + int((Hash01(h + 10 + uint64_t(k)) - 0.5f) * float(tw) * 0.45f);
                    const int ny = ty0 + int(float(th) * 0.72f * float(k + 1) / 4.0f);
                    Line(s, px, py, nx, ny, ink);
                    px = nx;
                    py = ny;
                }
                break;
            }
            case BackTile::Plain: break;
            }
            if (t.base)
            {
                const int bh = std::max(2, cs / 5);
                BlendRect(s, x0, y1 - bh, x1, y1, Shade(floor, -0.08f), 1);
                BlendRect(s, x0, y1 - bh, x1, y1 - bh + 1, Shade(floor, -0.22f), 1);
            }
        }

    // Panels over a few cells: windows into the hall behind the wall.
    const int pin = std::max(2, cs / 8), fw = std::max(2, cs / 12);
    const std::vector<BackPanel> panels = BackPanels(f.back);
    uint32_t accents[3] = {0x50A0FF, 0x50A0FF, 0x50A0FF};
    {
        int n = 0;
        for (const BackTile& t : f.back)
            if ((t.panel || t.pipe || t.lamp) && n < 3)
            {
                bool known = false;
                for (int k = 0; k < n; ++k) known = known || accents[k] == Pack(t.accent);
                if (!known) accents[n++] = Pack(t.accent);
            }
        for (int k = n; k < 3 && n > 0; ++k) accents[k] = accents[k % n];
    }
    static Surface deep;
    bool deepDrawn = false;
    for (const BackPanel& p : panels)
    {
        bool shows = true;
        for (int i = p.y; i < p.y + p.h; ++i)
            for (int j = p.x; j < p.x + p.w; ++j) shows = shows && open(i, j);
        if (!shows) continue;
        const int L = p.x * cs + back + pin, T = p.y * cs - back + pin, R = (p.x + p.w) * cs + back - pin, B = (p.y + p.h) * cs - back - pin;
        const uint32_t frame = Mix(floor, p.accent, 0.55f);
        if (!deepDrawn)
        {
            deep.Ensure(s.w, s.h);
            DeepHall(deep, cs, back, f, accents);
            deepDrawn = true;
        }
        GdiFlush();
        for (int y = std::max(0, T); y < std::min(s.h, B); ++y)
            for (int x = std::max(0, L); x < std::min(s.w, R); ++x)
                s.px[size_t(y) * size_t(s.w) + size_t(x)] = deep.px[size_t(y) * size_t(deep.w) + size_t(x)];
        // The opening's own faces: its left and bottom sides show, running in.
        const int r = std::max(2, int(back * 0.7f));
        HRGN clip = CreateRectRgn(L, T, R, B);
        SelectClipRgn(s.dc, clip);
        Slab(s, L, T, L, B, r, -r, Shade(floor, -0.12f));
        Slab(s, L, B, R, B, r, -r, Shade(floor, -0.24f));
        SelectClipRgn(s.dc, nullptr);
        DeleteObject(clip);
        BlendRect(s, L - fw, T - fw, R + fw, T, frame, 1);
        BlendRect(s, L - fw, B, R + fw, B + fw, frame, 1);
        BlendRect(s, L - fw, T, L, B, frame, 1);
        BlendRect(s, R, T, R + fw, B, frame, 1);
    }

    // Pipes, from wall to wall.
    const int pt = std::max(3, cs / 5);
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const BackTile& t = tileAt(i, j);
            if (!t.pipe || !open(i, j)) continue;
            const int x0 = j * cs + back, y0 = i * cs - back, x1 = x0 + cs, y1 = y0 + cs, xc = x0 + cs / 2, yc = y0 + cs / 2;
            const uint32_t a = Pack(t.accent);
            const uint32_t casing = Mix(Shade(floor, -0.5f), a, 0.35f);
            const auto run = [&](bool across) {
                const int ax0 = across ? x0 : xc - pt / 2, ay0 = across ? yc - pt / 2 : y0;
                const int ax1 = across ? x1 : ax0 + pt, ay1 = across ? ay0 + pt : y1;
                BlendRect(s, ax0, ay0, ax1, ay1, casing, 1);
                if (across)
                {
                    BlendRect(s, ax0, ay0, ax1, ay0 + 1, Shade(casing, 0.3f), 1);
                    BlendRect(s, ax0, ay1 - 1, ax1, ay1, Shade(casing, -0.25f), 1);
                    BlendRect(s, x0, ay0 - 1, x0 + std::max(2, cs / 14), ay1 + 1, Shade(casing, -0.18f), 1);  // a coupling
                }
                else
                {
                    BlendRect(s, ax0, ay0, ax0 + 1, ay1, Shade(casing, 0.3f), 1);
                    BlendRect(s, ax1 - 1, ay0, ax1, ay1, Shade(casing, -0.25f), 1);
                    BlendRect(s, ax0 - 1, y0, ax1 + 1, y0 + std::max(2, cs / 14), Shade(casing, -0.18f), 1);
                }
            };
            if (t.pipe & BackTile::kAcross) run(true);
            if (t.pipe & BackTile::kDown) run(false);
            const uint32_t flange = Shade(casing, -0.28f);
            const int fl = std::max(2, cs / 9);
            if (t.pipe & BackTile::kWallLeft) BlendRect(s, x0, yc - pt, x0 + fl, yc + pt, flange, 1);
            if (t.pipe & BackTile::kWallRight) BlendRect(s, x1 - fl, yc - pt, x1, yc + pt, flange, 1);
            if (t.pipe & BackTile::kWallUp) BlendRect(s, xc - pt, y0, xc + pt, y0 + fl, flange, 1);
            if (t.pipe & BackTile::kWallDown) BlendRect(s, xc - pt, y1 - fl, xc + pt, y1, flange, 1);
            if ((t.pipe & BackTile::kAcross) && (t.pipe & BackTile::kDown))
                BlendRect(s, xc - pt / 2 - 2, yc - pt / 2 - 2, xc - pt / 2 + pt + 2, yc - pt / 2 + pt + 2, Shade(casing, -0.12f), 1);
        }

    // Small lights: on the pipes, in the corner of a panel, among bolts; now and then one goes dark.
    const int ls = std::max(3, cs / 6);
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const BackTile& t = tileAt(i, j);
            if (!t.lamp || !open(i, j)) continue;
            const int x0 = j * cs + back, y0 = i * cs - back, x1 = x0 + cs;
            int lx = x0 + cs / 2 - ls / 2, ly = y0 + cs / 2 - ls / 2;
            if (t.panel & BackTile::kIn)
            {
                lx = x1 - pin - ls;  // on the window's frame
                ly = y0 + pin - fw - ls / 2;
            }
            const uint32_t a = Pack(t.accent);
            const bool on = std::fmod(f.time / 2600.0 + Hash01(uint64_t(i * 131 + j * 17)), 1.0) < 0.72;
            BlendRect(s, lx - 1, ly - 1, lx + ls + 1, ly + ls + 1, Shade(floor, -0.35f), 1);
            BlendRect(s, lx, ly, lx + ls, ly + ls, on ? Mix(a, 0xFFFFFF, 0.2f) : Mix(a, floor, 0.6f), 1);
            if (on) BlendRect(s, lx, ly, lx + std::max(1, ls / 3), ly + std::max(1, ls / 3), 0xFFFFFF, 0.7f);
        }
    GdiFlush();
}

// The wall around a goal bends like a lens: what is drawn so far is pulled outwards about the mouth of
// the wormhole at (cx, cy). Where it bends most its colours split a little. `front`: the pass over the
// blocks in front, after the back wall had its own: weaker, and nothing inside the mouth (the funnel stays
// as it is).
void WarpAround(Surface& s, float cx, float cy, int cs, double t, float phase, bool front = false)
{
    const float R = cs * 2.1f;
    const int x0 = std::max(0, int(cx - R)), y0 = std::max(0, int(cy - R));
    const int x1 = std::min(s.w, int(cx + R) + 1), y1 = std::min(s.h, int(cy + R) + 1);
    if (x0 >= x1 || y0 >= y1) return;
    GdiFlush();
    const int W = x1 - x0, H = y1 - y0;
    std::vector<uint32_t> src(size_t(W) * size_t(H));
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) src[size_t(y) * size_t(W) + size_t(x)] = s.px[size_t(y + y0) * size_t(s.w) + size_t(x + x0)];
    // One channel (shift 16, 8, 0) at (x, y) in surface pixels, blended between its four neighbours.
    const auto channel = [&](float x, float y, int shift) {
        x = std::clamp(x - x0 - 0.5f, 0.0f, float(W - 1));
        y = std::clamp(y - y0 - 0.5f, 0.0f, float(H - 1));
        const int ix = std::min(int(x), std::max(0, W - 2)), iy = std::min(int(y), std::max(0, H - 2));
        const float fx = x - ix, fy = y - iy;
        const auto at = [&](int xx, int yy) {
            xx = std::min(xx, W - 1);
            yy = std::min(yy, H - 1);
            return float((src[size_t(yy) * size_t(W) + size_t(xx)] >> shift) & 0xFF);
        };
        const float top = at(ix, iy) + (at(ix + 1, iy) - at(ix, iy)) * fx;
        const float bottom = at(ix, iy + 1) + (at(ix + 1, iy + 1) - at(ix, iy + 1)) * fx;
        return uint32_t(std::clamp(top + (bottom - top) * fy + 0.5f, 0.0f, 255.0f));
    };
    const float lens = cs * 0.75f * (1 + 0.06f * Wave(t, 2600, phase));
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            const float dx = x + 0.5f - cx, dy = y + 0.5f - cy, r = std::sqrt(dx * dx + dy * dy);
            if (r >= R) continue;
            const float u = r / R;
            float w = (1 - u * u) * (1 - u * u);
            if (front)
            {
                const float k = std::clamp((r - cs * 0.42f) / (cs * 0.25f), 0.0f, 1.0f);
                w *= 0.4f * k * k * (3 - 2 * k);
                if (w <= 0) continue;
            }
            const float sr = r - lens * lens / std::max(r, cs * 0.2f) * w, a = std::atan2(dy, dx);
            const float split = cs * 0.06f * w, ca = std::cos(a), sa = std::sin(a);
            const uint32_t red = channel(cx + ca * (sr + split), cy + sa * (sr + split), 16);
            const uint32_t green = channel(cx + ca * sr, cy + sa * sr, 8);
            const uint32_t blue = channel(cx + ca * (sr - split), cy + sa * (sr - split), 0);
            s.px[size_t(y) * size_t(s.w) + size_t(x)] = red << 16 | green << 8 | blue;
        }
}

// The whole picture of one window, back to front: the back wall (the cells that do not stand out, a
// block's depth behind the fronts) with its decoration and the lens around goals; the faces of the raised
// blocks and of what moves running into the depth (cabinet projection); the items and what moves,
// standing back from the fronts; the goals; LED fields, portals, launchers, lasers and switches; the
// fronts of the raised blocks, which hide whatever of all that lies behind them; the lens in front of
// goals; effects. cell = client height / 24, as GameFrame.drawArray
// had it. `lens` false draws the same picture without the lens (the harness compares the two).
void DrawLook(GameWin& win, const FrameLook& f, int w, int h, bool lens = true)
{
    const int cs = std::max(1, h / kGrid);
    win.surf.Ensure(w, h);
    win.cell = cs;
    Surface& s = win.surf;
    s.FillRect(0, 0, s.w, s.h, kPanelGrey);
    const uint32_t floor = Pack(g_game.Color(Tile::Empty));
    const auto cellColor = [&](const CellShow& c) {
        return c.how == CellShow::Fade && c.t < 1 ? Mix(Pack(c.from), Pack(c.to), c.t) : Pack(c.to);
    };
    // A dark block shows a face of its own: pure black would read as a hole.
    const auto front = [&](uint32_t c, int code) { return Lifted(code) && Light(c) < 120 ? Shade(c, 0.12f) : c; };
    // The back wall (the floor cells, trails, what lies on it) is a block's depth behind the fronts of the
    // raised blocks: drawn that far up and to the right, it meets the far edges of their slopes.
    const int back = DepthPx(cs);
    const auto drawCell = [&](int i, int j, const CellShow& c, int shift) {
        const int x0 = j * cs + shift, y0 = i * cs - shift, x1 = x0 + cs, y1 = y0 + cs;
        if (DecorOf(c.code) != Decor::None)
        {
            Block(s, x0, y0, x1, y1, floor);
            return;
        }
        // What was drawn as an object (a gate, a laser, a pickup) leaves the floor behind, not its colour.
        const uint32_t from = c.t < 1 && DecorOf(c.fromCode) != Decor::None ? floor : Pack(c.from);
        if (c.t >= 1 || c.how == CellShow::Snap)
            Block(s, x0, y0, x1, y1, front(Pack(c.to), c.code));
        else if (c.how == CellShow::Fade)
            Block(s, x0, y0, x1, y1, front(Mix(from, Pack(c.to), c.t), c.code));
        else
        {
            // Pop: the new colour grows from the cell's centre over the old one.
            Block(s, x0, y0, x1, y1, front(from, c.code));
            const float k = 1 - (1 - c.t) * (1 - c.t) * (1 - c.t);
            const int half = int(cs * k / 2 + 0.5f), cx = x0 + cs / 2, cy = y0 + cs / 2;
            if (half > 0) Block(s, cx - half, cy - half, cx + half, cy + half, front(Pack(c.to), c.code));
        }
    };
    const auto spriteRect = [&](const Shape& sh, int& x0, int& y0, int& x1, int& y1) {
        x0 = int(sh.x * cs + 0.5f);
        y0 = int(sh.y * cs + 0.5f);
        x1 = int((sh.x + sh.w) * cs + 0.5f);
        y1 = int((sh.y + sh.h) * cs + 0.5f);
    };
    // A figure (and a cell of a construct) stands in the middle of a block's depth: its front and faces
    // moved back.
    const auto spriteDepth = [&](int x0, int y0, int x1, int y1, int& inset, int& deep) {
        const int size = std::max(x1 - x0, y1 - y0);
        FigureDepth(size >= cs * 3 / 4 ? cs : size, inset, deep);
    };
    // A sprite rounds all over; a cell of a construct only along the construct's outer edges (a corner
    // only between two of them).
    const auto spriteRounding = [&](const Shape& sh, int size) {
        Rounding k = RoundAll(size);
        if (!sh.part) return k;
        k.open[0] = !(sh.joins & Shape::kJoinTop);
        k.open[1] = !(sh.joins & Shape::kJoinRight);
        k.open[2] = !(sh.joins & Shape::kJoinBottom);
        k.open[3] = !(sh.joins & Shape::kJoinLeft);
        for (int q = 0; q < 4; ++q)
            if (!k.open[q] || !k.open[(q + 3) % 4]) k.r[q] = 0;  // corner q lies between sides q and q - 1
        return k;
    };
    int figureInset = 0, figureDeep = 0;  // a whole figure's: its skins and visor move with its front
    FigureDepth(cs, figureInset, figureDeep);
    const auto dissolving = [](const CellShow& c) { return c.how == CellShow::Dissolve && c.t < 1; };
    // Standing out of the board: an open switch door shows the floor (white) and stays flat with it, once
    // it has faded away.
    const auto up = [&](const CellShow& c) {
        if (c.code >= Tile::SwitchDoorFirst && c.code <= Tile::SwitchDoorLast && Pack(c.to) == floor) return dissolving(c);
        return Lifted(c.code);
    };
    // A block on its way (a door fading, a block popping up) is not there yet for the blocks around
    // it: they keep the faces it would hide, and it is drawn over them.
    const auto popping = [](const CellShow& c) { return c.how == CellShow::Pop && c.t < 1; };
    const auto upAt = [&](int i, int j) { return InMap(j, i) && up(f.At(i, j)); };
    const auto lifted = [&](int i, int j) {
        if (!InMap(j, i)) return false;
        const CellShow& c = f.At(i, j);
        return up(c) && !dissolving(c) && !popping(c);
    };
    // A block popping up grows from the centre with faces of its own size.
    const auto popSize = [&](const CellShow& c) {
        const float k = 1 - (1 - c.t) * (1 - c.t) * (1 - c.t);
        return int(cs * k / 2 + 0.5f);
    };
    const auto phaseOf = [](int i, int j) { return float((i * 37 + j * 61) % 97) / 97.0f; };
    std::vector<uint8_t> spriteMask(size_t(s.w) * size_t(s.h), 0);  // where the fronts of sprites lie: their skins stay on them
    // A switch door fading away (or back): flickering scanlines that drop out.
    const auto dissolve = [&](int i, int j, const CellShow& c, bool top, bool side) {
        const bool opening = Pack(c.to) == floor;
        const uint32_t col = front(opening ? Pack(c.from) : Pack(c.to), c.code);
        const float k = opening ? 1 - c.t : c.t;  // how much of the door is there
        const int x0 = j * cs, y0 = i * cs, x1 = x0 + cs, y1 = y0 + cs, o = DepthPx(cs);
        const bool darkC = Light(col) < 120;
        const uint32_t topC = darkC ? Shade(col, 0.36f) : Shade(col, 0.28f), sideC = darkC ? Shade(col, 0.2f) : Shade(col, -0.3f);
        const bool dim = std::fmod(f.time / 1000.0 * 9.7 + i * 0.3 + j * 0.7, 1.0) < 0.25;
        const float a = dim ? 0.45f : 1.0f;
        for (int r = 1; side && r <= o; ++r)
            if (float((r * 31 + i * 5) % 17) / 17.0f < k) BlendRect(s, x1 + r - 1, y0 - r, x1 + r, y1 - r, sideC, a);
        for (int r = 1; top && r <= o; ++r)
            if (float((r * 29 + i * 7) % 19) / 19.0f < k) BlendRect(s, x0 + r, y0 - r, x1 + r, y0 - r + 1, topC, a);
        for (int y = y0; y < y1; ++y)
            if (float(((y - y0) * 37 + j * 11) % 23) / 23.0f < k) BlendRect(s, x0, y, x1, y + 1, col, a);
    };

    // What moves (players, enemies, the tails of enemies, skins, visors) and the items stand back from the
    // fronts of the blocks: they are drawn before those fronts, which hide them where they stand in front.
    const auto drawFaces = [&] {
        for (Face fc : f.faces)
        {
            fc.x += float(figureInset) / float(cs);
            fc.y -= float(figureInset) / float(cs);
            // Only on the front of its figure where that shows (a wall's top may lie over part of it).
            const int x0 = std::max(0, int(fc.x * cs) - 2), y0 = std::max(0, int(fc.y * cs) - 2);
            const int x1 = std::min(s.w, int((fc.x + fc.w + std::fabs(fc.skew)) * cs) + 3), y1 = std::min(s.h, int((fc.y + fc.h) * cs) + 3);
            GdiFlush();
            std::vector<uint32_t> keep;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x) keep.push_back(s.px[size_t(y) * size_t(s.w) + size_t(x)]);
            DrawFace(s, fc, cs);
            GdiFlush();
            size_t k = 0;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x, ++k)
                    if (!spriteMask[size_t(y) * size_t(s.w) + size_t(x)]) s.px[size_t(y) * size_t(s.w) + size_t(x)] = keep[k];
        }
    };
    const auto drawFigures = [&] {
        // Tails first, their ends first: flat at the figures' depth, rounder towards the end.
        for (auto it = f.trails.rbegin(); it != f.trails.rend(); ++it)
        {
            int x0, y0, x1, y1;
            spriteRect(*it, x0, y0, x1, y1);
            const float size = float(std::min(x1 - x0, y1 - y0));
            RoundFill(s, x0 + figureInset, y0 - figureInset, x1 + figureInset, y1 - figureInset, Pack(it->color),
                      std::min(size * 0.5f, size * (0.22f + 0.6f * (1 - it->w))), it->alpha, float(figureInset));
        }
        for (const Shape& sh : f.sprites)
        {
            int x0, y0, x1, y1;
            spriteRect(sh, x0, y0, x1, y1);
            if (std::fabs(sh.angle) > 0.01f)
            {
                // Turning about its centre (spinning into a portal), flat.
                const float mx = (sh.x + sh.w / 2) * cs, my = (sh.y + sh.h / 2) * cs, hw = sh.w * cs / 2, hh = sh.h * cs / 2;
                const float ca = std::cos(sh.angle), sa = std::sin(sh.angle);
                POINT pts[4];
                const float corners[4][2] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
                for (int k = 0; k < 4; ++k)
                    pts[k] = {int(mx + corners[k][0] * ca - corners[k][1] * sa + 0.5f), int(my + corners[k][0] * sa + corners[k][1] * ca + 0.5f)};
                FillPoly(s, pts, 4, Pack(sh.color), int(Shade(Pack(sh.color), -0.25f)));
                continue;
            }
            int in = 0, deep = 0;  // how far it stands back from the fronts
            spriteDepth(x0, y0, x1, y1, in, deep);
            RoundFront(s, x0 + in, y0 - in, x1 + in, y1 - in, Pack(sh.color), spriteRounding(sh, std::min(x1 - x0, y1 - y0)), int(sh.skew * cs),
                       sh.alpha, &spriteMask, float(in));
            EnemyEyes(s, sh, x0 + in, y0 - in, x1 + in, y1 - in, cs, f.time);
        }
        for (const Shape& sh : f.skins)
        {
            // On a front only where the front is.
            const int x0 = int(sh.x * cs + 0.5f) + figureInset, y0 = int(sh.y * cs + 0.5f) - figureInset;
            const int x1 = std::max(x0 + 1, int((sh.x + sh.w) * cs + 0.5f) + figureInset);
            const int y1 = std::max(y0 + 1, int((sh.y + sh.h) * cs + 0.5f) - figureInset);
            GdiFlush();
            for (int y = std::max(0, y0); y < std::min(s.h, y1); ++y)
                for (int x = std::max(0, x0); x < std::min(s.w, x1); ++x)
                {
                    const size_t at = size_t(y) * size_t(s.w) + size_t(x);
                    if (spriteMask[at]) s.px[at] = Mix(s.px[at], Pack(sh.color), sh.alpha);
                }
        }
        drawFaces();
    };

    // 1. The back wall: every cell that does not stand out, a block's depth back.
    s.FillRect(0, 0, kGrid * cs, kGrid * cs, floor);  // the strips the shift leaves at the edges
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const CellShow& c = f.At(i, j);
            const int x0 = j * cs + back, y0 = i * cs - back;
            if (dissolving(c)) Block(s, x0, y0, x0 + cs, y0 + cs, floor);
            else if (!up(c)) drawCell(i, j, c, back);
            else if (popping(c)) Block(s, x0, y0, x0 + cs, y0 + cs, DecorOf(c.fromCode) != Decor::None ? floor : Pack(c.from));
        }
    // 1b. The back wall's decoration, fading in as the level comes.
    if (!f.back.empty())
    {
        std::vector<uint32_t> before;
        if (f.backAlpha < 1)
        {
            GdiFlush();
            before.assign(s.px, s.px + size_t(s.w) * size_t(s.h));
        }
        const auto wallShows = [&](int i, int j) {
            const CellShow& c = f.At(i, j);
            return !up(c) && !dissolving(c) && !popping(c);
        };
        DrawBackdrop(s, f, cs, back, floor, wallShows);
        if (!before.empty())
        {
            GdiFlush();
            for (size_t k = 0; k < before.size(); ++k) s.px[k] = Mix(before[k], s.px[k], f.backAlpha);
        }
    }
    // 1c'. A coming beam is marked by its hologram (4b), not on the wall.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const int code = f.At(i, j).code;
            if (code >= Tile::BeamWarn1 && code <= Tile::BeamWarn3) Block(s, j * cs + back, i * cs - back, (j + 1) * cs + back, (i + 1) * cs - back, floor);
        }
    // 1c. Around the goals the wall bends like a lens, about the mouths of their wormholes.
    for (int i = 0; lens && i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
            if (DecorOf(f.At(i, j).code) == Decor::Goal) WarpAround(s, j * cs + cs * 0.5f, i * cs + cs * 0.5f, cs, f.time, phaseOf(i, j));

    // 2. The faces running into the depth, of the raised blocks and of what moves. From here to the
    // figures every face keeps its depth: the nearest shows.
    g_depth.Begin(s.w, s.h);
    for (int i = 0; i < kGrid; ++i)
        for (int j = kGrid - 1; j >= 0; --j)
        {
            const CellShow& c = f.At(i, j);
            if (!up(c) || dissolving(c)) continue;
            if (popping(c))
            {
                const int half = popSize(c), cx = j * cs + cs / 2, cy = i * cs + cs / 2;
                if (half > 0) Extrusion(s, cx - half, cy - half, cx + half, cy + half, front(Pack(c.to), c.code), 0, true, true, DepthPx(2 * half));
                continue;
            }
            const bool top = !lifted(i - 1, j), side = !lifted(i, j + 1);
            if (top || side) Extrusion(s, j * cs, i * cs, (j + 1) * cs, (i + 1) * cs, front(cellColor(c), c.code), 0, top, side);
        }
    for (const Shape& sh : f.sprites)
    {
        if (std::fabs(sh.angle) > 0.01f) continue;  // a turning sprite is drawn flat
        int x0, y0, x1, y1, in, deep;
        spriteRect(sh, x0, y0, x1, y1);
        spriteDepth(x0, y0, x1, y1, in, deep);
        // A cell of a construct shows no top under another of its cells, no side beside one.
        const bool top = !(sh.joins & Shape::kJoinTop), side = !(sh.joins & Shape::kJoinRight);
        RoundExtrusion(s, x0 + in, y0 - in, x1 + in, y1 - in, Pack(sh.color), spriteRounding(sh, std::min(x1 - x0, y1 - y0)), int(sh.skew * cs),
                       top, side, deep, float(in));
    }
    // 3. The items and what moves, standing back from the fronts.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const CellShow& c = f.At(i, j);
            if (DecorOf(c.code) == Decor::Pickup) Pickup(s, j * cs, i * cs, cs, Pack(c.to), f.time, phaseOf(i, j), c.code == Tile::TimeStopPickup);
            if (DecorOf(c.code) == Decor::Ability) AbilityItem(s, j * cs, i * cs, cs, c.code, Pack(c.to), f.time, phaseOf(i, j));
        }
    HoverUnder(s, f, cs, figureInset, back);
    drawFigures();
    // The deadly cells of constructs glow.
    for (const Shape& sh : f.sprites)
        if (sh.kind == Shape::kConstruct && sh.code == Tile::DeathBlock)
        {
            int x0, y0, x1, y1;
            spriteRect(sh, x0, y0, x1, y1);
            HazardGlow(s, sh, x0 + figureInset, y0 - figureInset, x1 + figureInset, y1 - figureInset, cs, f.time);
        }
    g_depth.on = false;  // the fronts of the blocks lie in front of all that
    // 4. Goals are wormholes: the mouth at the front, the funnel running back through the cell into the
    // back wall. In front of the slopes around it, behind the fronts of the blocks.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
            if (DecorOf(f.At(i, j).code) == Decor::Goal) Wormhole(s, j * cs, i * cs, cs, back, f.time, phaseOf(i, j));
    // 4b. The warning of a beam as one hologram over it.
    BeamHolograms(s, f, cs);
    // 5. Objects of their own: LED fields, portals, launchers, lasers. What of them reaches into the depth
    // (up and to the right of their cell) lies behind the fronts of the blocks beside them, so they come
    // before those fronts (6), which hide it.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const CellShow& c = f.At(i, j);
            const Decor d = DecorOf(c.code);
            const int x = j * cs, y = i * cs;
            if (d == Decor::Led)
            {
                const bool on = c.code >= Tile::LedLitFirst;
                const int group = on ? c.code - Tile::LedLitFirst : c.code - Tile::LedFirst;
                Led(s, x, y, cs, Pack(g_game.Color(Tile::LedFirst + group)), Pack(g_game.Color(Tile::LedLitFirst + group)), on);
            }
            else if (d == Decor::Portal) Tesseract(s, x, y, cs, Pack(c.to), f.time, phaseOf(i, j));
            else if (d == Decor::Launcher) Launcher(s, x, y, cs, Pack(c.to), c.code, f.time, phaseOf(i, j));
            else if (d == Decor::Laser)
            {
                const auto same = [&](int a, int b) { return InMap(b, a) && f.At(a, b).code == c.code; };
                const bool vertical = same(i - 1, j) || same(i + 1, j) || !(same(i, j - 1) || same(i, j + 1));
                const bool startEnd = vertical ? !same(i - 1, j) : !same(i, j - 1);
                const bool endEnd = vertical ? !same(i + 1, j) : !same(i, j + 1);
                Laser(s, x, y, cs, Pack(c.to), vertical, startEnd, endEnd, f.time, phaseOf(i, j));
            }
        }
    // 5b. Switches are holograms: drawn over a player standing in one, before the fronts too.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const CellShow& c = f.At(i, j);
            if (DecorOf(c.code) == Decor::Switch) Hologram(s, j * cs, i * cs, cs, Pack(c.to), c.held, f.time, phaseOf(i, j));
        }
    // 6. The fronts of the raised blocks.
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            const CellShow& c = f.At(i, j);
            if (!up(c)) continue;
            if (dissolving(c)) dissolve(i, j, c, !upAt(i - 1, j), !upAt(i, j + 1));
            else if (popping(c))
            {
                const int half = popSize(c), cx = j * cs + cs / 2, cy = i * cs + cs / 2;
                if (half > 0) Block(s, cx - half, cy - half, cx + half, cy + half, front(Pack(c.to), c.code));
            }
            else drawCell(i, j, c, 0);
            if (c.code == Tile::Beam)
            {
                const auto beam = [&](int a, int b) { return InMap(b, a) && f.At(a, b).code == Tile::Beam; };
                BeamStrike(s, j * cs, i * cs, cs, f.time, phaseOf(i, j), beam(i, j - 1) || beam(i, j + 1), beam(i - 1, j) || beam(i + 1, j));
            }
        }
    // 7. The lens bends what lies in front a little too: the blocks and whatever stands there (a player,
    // its visor), all together, so their faces stay joined. Effects fly over it straight.
    for (int i = 0; lens && i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
            if (DecorOf(f.At(i, j).code) == Decor::Goal) WarpAround(s, j * cs + cs * 0.5f, i * cs + cs * 0.5f, cs, f.time, phaseOf(i, j), true);
    // 8. Effects.
    for (const Shape& sh : f.fx)
    {
        const int x0 = int(sh.x * cs + 0.5f), y0 = int(sh.y * cs + 0.5f);
        const int x1 = std::max(x0 + 1, int((sh.x + sh.w) * cs + 0.5f));
        const int y1 = std::max(y0 + 1, int((sh.y + sh.h) * cs + 0.5f));
        BlendRect(s, x0, y0, x1, y1, Pack(sh.color), sh.alpha);
    }
    // 9. The story: a speech bubble along the bottom, the figure right of it.
    DrawStory(s, f.story, cs, f.time);
    GdiFlush();
}

// ---- What the menu borrows from the game's look (declared in menu_ui.inl) ----

// A block of the game standing on its own: a front with round corners of `radius` pixels, its faces
// `depth` deep up and to the right.
void MenuSlab(Surface& s, int x0, int y0, int x1, int y1, uint32_t c, int depth, float radius)
{
    Rounding k;
    for (float& v : k.r) v = radius;
    k.e = std::min(radius * 0.6f, 3.0f);
    if (depth > 0) RoundExtrusion(s, x0, y0, x1, y1, c, k, 0, true, true, depth, 0);
    // Only its rim is round and shaded; inside it is its colour (a large box stays quick to draw).
    const int band = int(std::ceil(std::max(radius, k.e))) + 2;
    if (x1 - x0 <= 2 * band || y1 - y0 <= 2 * band)
    {
        RoundFront(s, x0, y0, x1, y1, c, k, 0, 1, nullptr, -1);
        return;
    }
    s.FillRect(x0 + band, y0 + band, x1 - band, y1 - band, c);
    const RECT rim[4] = {{x0, y0, x1, y0 + band}, {x0, y1 - band, x1, y1}, {x0, y0 + band, x0 + band, y1 - band}, {x1 - band, y0 + band, x1, y1 - band}};
    for (const RECT& part : rim) RoundFront(s, x0, y0, x1, y1, c, k, 0, 1, nullptr, -1, &part);
}

// A level as the game shows it a second after it starts (its first window), `px` pixels square: drawn
// `fine` times larger and shrunk, so small cells stay smooth. Kept: it looks the same every time.
const std::vector<uint32_t>& MenuLevelPicture(const Level& lv, int px, int fine)
{
    static std::map<std::string, std::vector<uint32_t>> kept;
    const std::string key = lv.name + "@" + std::to_string(px);
    const auto found = kept.find(key);
    if (found != kept.end()) return found->second;
    std::vector<uint32_t>& out = kept[key];
    out.assign(size_t(px) * size_t(px), 0);
    Content content = g_content;
    content.levels[lv.name] = lv;
    Game g;
    g.Init(content, 0x5EED);
    if (!g.StartAt(GameMode::Test, lv.name)) return out;
    for (int i = 0; i < 4000 && std::strcmp(g.PhaseName(), "playing") != 0; ++i) g.Update(16);
    Animator a;
    a.Observe(g, 0);
    const FrameLook look = a.Frame(g, 0, 1000);
    const int big = px * fine;
    GameWin win;
    // DrawLook takes a few colours (the floor, LED fields, the player) from the running game: for this
    // picture that is its own game, whatever runs or how its time stands.
    std::swap(g, g_game);
    DrawLook(win, look, big, big);
    std::swap(g, g_game);
    GdiFlush();
    const int sw = win.surf.w;
    for (int y = 0; y < px; ++y)
        for (int x = 0; x < px; ++x)
        {
            uint32_t r = 0, gg = 0, b = 0;
            for (int j = 0; j < fine; ++j)
                for (int i = 0; i < fine; ++i)
                {
                    const int sx = std::min(sw - 1, x * fine + i), sy = std::min(win.surf.h - 1, y * fine + j);
                    const uint32_t v = win.surf.px[size_t(sy) * size_t(sw) + size_t(sx)];
                    r += (v >> 16) & 0xFF, gg += (v >> 8) & 0xFF, b += v & 0xFF;
                }
            const uint32_t n = uint32_t(fine * fine);
            out[size_t(y) * size_t(px) + size_t(x)] = (r / n) << 16 | (gg / n) << 8 | (b / n);
        }
    return out;
}

// ---- The Einspiel: the studio's mark before the menu (survey rounds 24 and 25) ----
// PorismDIMs Studios' mark as ProjektZ opens with it (its hub_screens.inl: DrawSplashMark, SplashLockup,
// RenderSplash), in the same place, size and outline: three panels lying on the front one's middle while
// the card fades in, the stack jumping on the bell and fanning out, the name to the right, a light coming
// up behind; the clock is view/Splash. As DEV chose: the panels are blocks of the game like the menu's
// boxes (round 25); the front one is the player's cube, cyan, its visor looking about; behind it on the
// left Levelwerk's grid, on the right hologram stripes flowing; the name in blocks of the game, white and
// cyan (round 24). The geometry is the logo's own canvas (the SVG's units), turned into pixels by
// SplashMap.

const uint32_t kSplashCyan = Surface::Pack(50, 200, 255);  // the player's, the menu's accent

// The logo's canvas onto pixels: (ox, oy) is where canvas (0, 0) lands, k the scale; a panel is moved by
// (dx, dy) canvas units on its way out of the stack, and the whole mark grows by `bump` about the front
// panel's middle (canvas 256, 238).
struct SplashMap
{
    float ox = 0, oy = 0, k = 1, bump = 1, dx = 0, dy = 0;
    float X(float x) const { return ox + (28 + 0.48f * (256 + (x + dx - 256) * bump)) * k; }
    float Y(float y) const { return oy + (18 + 0.48f * (238 + (y + dy - 238) * bump)) * k; }
};

struct SplashPanel
{
    float x0, y0, x1, y1;  // its front, pixels
    int which;             // 0 back left, 1 back right, 2 front
    float Size() const { return x1 - x0; }
    float Radius() const { return 0.12f * Size(); }  // its corners, round as the menu's boxes
    int Depth() const { return std::max(2, int(0.11f * Size() + 0.5f)); }
};

// Fills the pixels where `cover(x, y)` (0..1) says so with what `colour(x, y)` gives.
void SplashFill(Surface& s, float x0, float y0, float x1, float y1, const std::function<float(float, float)>& cover,
                const std::function<uint32_t(float, float)>& colour)
{
    GdiFlush();
    for (int y = std::max(0, int(y0) - 1); y < std::min(s.h, int(y1) + 2); ++y)
        for (int x = std::max(0, int(x0) - 1); x < std::min(s.w, int(x1) + 2); ++x)
        {
            const float fx = float(x) + 0.5f, fy = float(y) + 0.5f, a = cover(fx, fy);
            if (a <= 0) continue;
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            p = Mix(p, colour(fx, fy), std::min(1.0f, a));
        }
}

// Draws `content`, then keeps of it only what lies inside the panel, `inset` pixels in from its outline.
void SplashInside(Surface& s, const SplashPanel& p, float inset, const std::function<void()>& content)
{
    const int m = int(p.Size() * 0.2f) + 4;
    const RECT box{std::max(0, int(p.x0) - m), std::max(0, int(p.y0) - m), std::min(s.w, int(p.x1) + m), std::min(s.h, int(p.y1) + m)};
    if (box.left >= box.right || box.top >= box.bottom) return;
    GdiFlush();
    const int bw = box.right - box.left;
    std::vector<uint32_t> before(size_t(bw) * size_t(box.bottom - box.top));
    for (int y = box.top; y < box.bottom; ++y)
        std::copy(s.px + size_t(y) * size_t(s.w) + size_t(box.left), s.px + size_t(y) * size_t(s.w) + size_t(box.right),
                  before.begin() + ptrdiff_t(size_t(y - box.top) * size_t(bw)));
    content();
    GdiFlush();
    for (int y = box.top; y < box.bottom; ++y)
        for (int x = box.left; x < box.right; ++x)
        {
            const float r = p.Radius(), radii[4] = {r, r, r, r};
            const float keep = std::clamp(0.5f - (SdBox(float(x) + 0.5f, float(y) + 0.5f, p.x0, p.y0, p.x1, p.y1, radii) + inset), 0.0f, 1.0f);
            if (keep >= 1) continue;
            uint32_t& px = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            px = Mix(before[size_t(y - box.top) * size_t(bw) + size_t(x - box.left)], px, keep);
        }
}

// Adds light: an ellipse that is brightest in its middle and gone at its rim (ProjektZ's GlowBed).
void SplashLight(Surface& s, float cx, float cy, float rx, float ry, uint32_t c, float alpha)
{
    if (alpha <= 0.001f || rx < 1 || ry < 1) return;
    GdiFlush();
    for (int y = std::max(0, int(cy - ry)); y < std::min(s.h, int(cy + ry) + 1); ++y)
        for (int x = std::max(0, int(cx - rx)); x < std::min(s.w, int(cx + rx) + 1); ++x)
        {
            const float fx = (float(x) + 0.5f - cx) / rx, fy = (float(y) + 0.5f - cy) / ry, d2 = fx * fx + fy * fy;
            if (d2 >= 1) continue;
            const float a = (1 - d2) * (1 - d2) * alpha;
            uint32_t& p = s.px[size_t(y) * size_t(s.w) + size_t(x)];
            const auto ch = [&](int sh) { return std::min(255u, ((p >> sh) & 0xFF) + uint32_t(float((c >> sh) & 0xFF) * a + 0.5f)) << sh; };
            p = ch(16) | ch(8) | ch(0);
        }
}

// A panel's body: a block of the game standing on its own, its faces up and to the right; the two behind
// dark grey as the menu's boxes, the front one the player's cyan.
void SplashBlock(Surface& s, const SplashPanel& p)
{
    Rounding k;
    for (float& v : k.r) v = p.Radius();
    k.e = std::min(p.Radius() * 0.6f, 3.0f);
    const int x0 = int(p.x0 + 0.5f), y0 = int(p.y0 + 0.5f), x1 = int(p.x1 + 0.5f), y1 = int(p.y1 + 0.5f);
    const uint32_t c = p.which == 2 ? kSplashCyan : 0x1E1E1E;
    RoundExtrusion(s, x0, y0, x1, y1, c, k, 0, true, true, p.Depth(), 0);
    RoundFront(s, x0, y0, x1, y1, c, k, 0, 1, nullptr, -1);
}

// Behind on the left: Levelwerk's grid, eight cells across, a few of them painted (wall, the player, the
// colours of two LED fields).
void SplashGrid(Surface& s, const SplashPanel& p)
{
    static const char* const rows[8] = {"........", ".##.....", "......Y.", "...##...", "........", "P....R..", "##.#####", "########"};
    const float cell = p.Size() / 8.0f;
    for (int j = 0; j < 8; ++j)
        for (int i = 0; i < 8; ++i)
        {
            const char t = rows[j][i];
            if (t == '.') continue;
            const uint32_t c = t == '#' ? 0x3A3F46 : t == 'P' ? kSplashCyan : t == 'R' ? 0xFF4646 : 0xFFDC3C;
            BlendRect(s, int(p.x0 + cell * float(i) + 0.5f), int(p.y0 + cell * float(j) + 0.5f), int(p.x0 + cell * float(i + 1) + 0.5f),
                      int(p.y0 + cell * float(j + 1) + 0.5f), c, 1);
        }
    for (int i = 1; i < 8; ++i)
    {
        const int x = int(p.x0 + cell * float(i) + 0.5f), y = int(p.y0 + cell * float(i) + 0.5f);
        BlendRect(s, x, int(p.y0), x + 1, int(p.y1), 0x26394F, 0.8f);
        BlendRect(s, int(p.x0), y, int(p.x1), y + 1, 0x26394F, 0.8f);
    }
}

// Behind on the right: hologram stripes flowing through it as under the mouse in the menu, brighter
// towards the stack it came out of. They run up and to the right as the depth of the blocks does (DEV
// after round 25; the menu's run the other way).
void SplashStripes(Surface& s, const SplashPanel& p, double el)
{
    const float period = std::max(6.0f, p.Size() * 0.13f), shift = float(std::fmod(el, 700.0) / 700.0) * period;
    SplashFill(
        s, p.x0, p.y0, p.x1, p.y1,
        [&](float x, float y) {
            const float u = std::fmod(x + y - shift + 10000 * period, period);
            return (u < period * 0.5f ? 1.0f : 0.0f) * (0.16f + 0.24f * (1 - (x - p.x0) / std::max(1.0f, p.Size())));
        },
        [&](float, float) { return kSplashCyan; });
}

// In front: the player's visor over the whole panel, looking about while the card comes up, at the viewer
// from the bell, blinking once.
void SplashVisor(Surface& s, const SplashPanel& p, double el)
{
    Face f;
    f.x = p.x0, f.y = p.y0, f.w = f.h = p.Size();
    f.lookX = el < Sting::kBellMs ? 0.85f * float(std::sin(el / 420.0)) : 0.0f;
    f.open = (el > 2250 && el < 2370) ? 0.0f : 1.0f;
    DrawFace(s, f, 1);
}

// The name: "Porism" "DIMs" over "STUDIOS", in letters of five by seven blocks (some narrower).
const wchar_t* const kSplashName[3] = {L"Porism", L"DIMs", L"STUDIOS"};

const char* const* SplashGlyph(wchar_t ch, int& width)
{
    static const char* P[7] = {"11110", "10001", "10001", "11110", "10000", "10000", "10000"};
    static const char* o[7] = {"00000", "00000", "01110", "10001", "10001", "10001", "01110"};
    static const char* r[7] = {"0000", "0000", "1011", "1100", "1000", "1000", "1000"};
    static const char* i[7] = {"1", "0", "1", "1", "1", "1", "1"};
    static const char* s[7] = {"0000", "0000", "0111", "1000", "0110", "0001", "1110"};
    static const char* m[7] = {"00000", "00000", "11010", "10101", "10101", "10101", "10101"};
    static const char* D[7] = {"11110", "10001", "10001", "10001", "10001", "10001", "11110"};
    static const char* I[7] = {"111", "010", "010", "010", "010", "010", "111"};
    static const char* M[7] = {"10001", "11011", "10101", "10101", "10001", "10001", "10001"};
    static const char* S[7] = {"01111", "10000", "10000", "01110", "00001", "00001", "11110"};
    static const char* T[7] = {"11111", "00100", "00100", "00100", "00100", "00100", "00100"};
    static const char* U[7] = {"10001", "10001", "10001", "10001", "10001", "10001", "01110"};
    static const char* O[7] = {"01110", "10001", "10001", "10001", "10001", "10001", "01110"};
    const char* const* g = ch == L'P' ? P : ch == L'o' ? o : ch == L'r' ? r : ch == L'i' ? i : ch == L's' ? s : ch == L'm' ? m : ch == L'D' ? D
                         : ch == L'I' ? I : ch == L'M' ? M : ch == L'S' ? S : ch == L'T' ? T : ch == L'U' ? U : O;
    width = int(std::strlen(g[0]));
    return g;
}

// One line of the name at (x, y) (its top) in blocks of b pixels, `depth` deep, letters a block and
// `extra` pixels apart: Porism white, DIMs cyan, STUDIOS grey. Returns its width; draws only when `draw`.
int SplashRun(Surface& s, int line, int x, int y, int b, int depth, int extra, bool draw)
{
    const wchar_t* text = kSplashName[line];
    const uint32_t c = line == 0 ? 0xFFFFFF : line == 1 ? kSplashCyan : 0x8C8C8C;
    int used = 0;
    // The blocks' faces into the depth first, then every front: a face never lies over a front (R19).
    for (int pass = 0; pass < (draw ? 2 : 1); ++pass)
    {
        used = 0;
        for (int i = 0; text[i]; ++i)
        {
            int gw = 0;
            const char* const* g = SplashGlyph(text[i], gw);
            for (int row = 0; draw && row < 7; ++row)
                for (int col = 0; col < gw; ++col)
                {
                    if (g[row][col] != '1') continue;
                    const int bx = x + used + col * b, by = y + row * b;
                    if (pass == 0)
                    {
                        for (int d = depth; d >= 1; --d) BlendRect(s, bx + d, by - d, bx + b + d, by + b - d, Shade(c, -0.35f), 1);
                        for (int d = depth; d >= 1; --d) BlendRect(s, bx + d, by - d, bx + b + d - 1, by - d + 1, Shade(c, 0.2f), 1);
                    }
                    else
                    {
                        // A front in a joint of its own colour, darker, as the game's blocks.
                        BlendRect(s, bx, by, bx + b, by + b, Shade(c, -0.17f), 1);
                        BlendRect(s, bx, by, bx + b - std::max(1, b / 7), by + b - std::max(1, b / 7), c, 1);
                    }
                }
            used += gw * b + (text[i + 1] ? extra + b : 0);
        }
    }
    return used;
}

// The whole card `el` ms in, into s (w x h pixels; `scale` pixels per unit of the menu's 760 x 480).
// `mark` and `lockup` (if asked) get where the mark and the whole lockup stand once fanned out.
void DrawSplash(Surface& s, int w, int h, float scale, double el, RECT* mark, RECT* lockup)
{
    s.Ensure(w, h);
    s.FillRect(0, 0, w, h, kSplashGround);
    const Splash::Motion mo = Splash::At(el);
    // ProjektZ's mark is 176 pixels of a 640 high card; here as much of the menu's 480.
    const float k = 132.0f * scale / 199.0f;
    const int cx = w / 2, cy = h / 2;
    const int b1 = std::max(2, int(0.84f * float(int(64 * k)) / 7.0f + 0.5f)), b2 = std::max(1, int(0.8f * float(int(27 * k)) / 7.0f + 0.5f));
    const int spaced1 = int(2 * k), spaced2 = std::max(b2, int(13.5f * k) - b2);
    const int w1 = SplashRun(s, 0, 0, 0, b1, 0, spaced1, false) + spaced1 + b1 + SplashRun(s, 1, 0, 0, b1, 0, spaced1, false);
    const int w2 = SplashRun(s, 2, 0, 0, b2, 0, spaced2, false);
    const int markW = int(206 * k), markH = int(199 * k), gap = int(52 * k);
    const int totalW = markW + gap + std::max(w1, w2), lx = cx - totalW / 2;
    if (mark) *mark = RECT{lx, cy - markH / 2, lx + markW, cy + markH / 2};
    if (lockup) *lockup = RECT{lx, cy - markH / 2, lx + totalW, cy + markH / 2};

    // The light behind the mark, coming up on the bell.
    SplashLight(s, float(lx + markW / 2), float(cy), float(markW) * 0.85f, float(markW) * 0.82f, 0x509BD4, mo.lit * 0.46f);

    // The panels, back to front, each in its place on the way out of the stack.
    SplashMap base;
    base.ox = float(lx) - 51 * k;
    base.oy = float(cy - markH / 2) - 34 * k;
    base.k = k;
    base.bump = mo.bump;
    const float open = 1 - std::clamp(mo.spread, 0.0f, 1.0f);
    const auto panel = [&](int which, float ddx, float ddy, float x0, float y0, float x1, float y1) {
        SplashMap m = base;
        m.dx = ddx * open;
        m.dy = ddy * open;
        return SplashPanel{m.X(x0), m.Y(y0), m.X(x1), m.Y(y1), which};
    };
    const SplashPanel left = panel(0, 100, -102, 48, 232, 264, 448), right = panel(1, -112, 94, 258, 34, 478, 254),
                      front = panel(2, 0, 0, 146, 128, 366, 348);
    for (const SplashPanel* p : {&left, &right, &front})
    {
        // Each block whole before the next: the one in front covers the faces of those behind it.
        SplashBlock(s, *p);
        SplashInside(s, *p, 2.0f, [&]() {
            if (p->which == 0) SplashGrid(s, *p);
            else if (p->which == 1) SplashStripes(s, *p, el);
            else SplashVisor(s, *p, el);
        });
    }

    // The name.
    const int tx = lx + markW + gap, between = int(14 * k) + b1, ty = cy - (7 * b1 + between + 7 * b2) / 2;
    const int used = SplashRun(s, 0, tx, ty, b1, b1 / 3, spaced1, true);
    SplashRun(s, 1, tx + used + spaced1 + b1, ty, b1, b1 / 3, spaced1, true);
    SplashRun(s, 2, tx + int(2 * k), ty + 7 * b1 + between, b2, 0, spaced2, true);

    // In and out with the card: everything mixed into the ground.
    GdiFlush();
    if (mo.alpha < 1)
        for (size_t i = 0; i < size_t(w) * size_t(h); ++i) s.px[i] = Mix(kSplashGround, s.px[i], mo.alpha);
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

void RenderWin(GameWin& w, size_t index, const std::string& title)
{
    RECT rc;
    GetClientRect(w.hwnd, &rc);
    const FrameLook f = g_look.Frame(g_game, index, g_lookClock);
    const uint64_t hash = HashLook(f, rc.right, rc.bottom);
    if (hash != w.drawn || w.cell == 0)
    {
        DrawLook(w, f, rc.right, rc.bottom);
        w.drawn = hash;
        InvalidateRect(w.hwnd, nullptr, FALSE);
    }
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
        RenderWin(*g_mainWin, 0, v.title);
        return;
    }
    if (g_mainWin && IsWindowVisible(g_mainWin->hwnd)) ShowWindow(g_mainWin->hwnd, SW_HIDE);
    if (g_multiWins.size() != v.grids.size() || g_multiUnits != v.units) CreateMultiWindows(v);
    for (size_t i = 0; i < g_multiWins.size(); ++i) RenderWin(*g_multiWins[i], i, v.title);
}
}  // namespace
