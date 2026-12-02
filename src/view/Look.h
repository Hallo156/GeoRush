// What the game windows show between two game states: the grid of the rules, made smooth. Pure like
// src/sim (no <windows.h>, no clock): the platform hands in the time, draws what Frame returns, and
// the picture harness does the same with a time of its own. The rules never read anything from here,
// so the reference runs cannot change with the look.
//
// Observe once per frame after the game advanced: it compares with the last frame and starts what
// moved (players, walkers, multi-cell enemies glide from their old cell), what happened (a death, a
// goal, a portal jump, a landing, the time stop) and what changed colour (cells fade or pop).
#pragma once
#include "sim/Game.h"

#include <functional>
#include <string>
#include <vector>

// The look DEV chose in the survey rounds, fixed: the numbers the animator and the drawing share.
namespace Look
{
constexpr float kDepthScale = 1.6f;   // how deep the blocks stand out (cabinet projection), in thirds of a cell
constexpr float kCorners = 0.22f;     // the corners of a front rounded (what moves, items, objects), radius in blocks
constexpr float kEdges = 0.08f;       // the edges where such a front meets its faces into the depth, a little rounded
constexpr float kFigureDepth = 0.5f;  // figures, items and constructs keep half a block's depth, in its middle
constexpr float kSquash = 2;          // how far the player stretches and squashes as it moves and lands
constexpr float kConstructBreath = 0.01f;  // enemies of many cells breathe this much of their height
// A shooter's tip: black while it waits, yellow while it loads, red as it fires.
constexpr Rgb kShooterWait{20, 20, 20}, kShooterLoad{255, 214, 0}, kShooterFire{255, 40, 24};
}  // namespace Look

// One cell: shows `to`; while t < 1 it is still on its way from `from`, as `how` says.
struct CellShow
{
    enum How : uint8_t { Snap, Fade, Pop, Dissolve };  // Pop in transitions, Fade in play; Dissolve: a switch door
    Rgb from, to;
    float t = 1;
    int code = 0;      // the tile code shown (after moving things are lifted off the grid)
    int fromCode = 0;  // the code it showed before the change (while t < 1)
    How how = Snap;
    bool held = false;  // a player stands in it (a switch is pressed)
};

// What one cell of the back wall shows on its tile: a pattern of its own, a share of a panel (a window
// into the hall behind the wall), of a pipe, a skirting board along the ground, a small light.
struct BackTile
{
    enum Pattern : uint8_t { Plain, Split, Bolts, Vent, Crack };
    static constexpr uint8_t kIn = 1, kLeft = 2, kRight = 4, kTop = 8, kBottom = 16;  // panel: in one; its edges here
    // Pipes through the cell; kWall...: where a pipe meets the wall it comes from or goes into.
    static constexpr uint8_t kAcross = 1, kDown = 2, kWallLeft = 4, kWallRight = 8, kWallUp = 16, kWallDown = 32;
    Pattern pattern = Plain;
    uint8_t tone = 0;   // 0..3: a little darker than the wall
    uint8_t panel = 0;
    uint8_t pipe = 0;
    bool base = false;  // right above the ground: a skirting board along its bottom
    bool lamp = false;  // a small light
    Rgb accent;         // its panel's, pipe's or light's colour: one of the level's own colours
};

// The decoration of a grid's back wall, kGrid * kGrid row by row, the same for the same grid and seed:
// panels in open space, pipes from wall to wall, a skirting board along the ground, small lights, tiles
// of a few kinds. Its accents are the colours of the level (`color`: a code's colour as the game shows
// it), the player's if it has none.
std::vector<BackTile> MakeBackdrop(const Grid& grid, uint64_t seed, const std::function<Rgb(int)>& color);

// A coloured rectangle in cell units, (0, 0) the grid's top left corner; `skew` shifts its top edge
// sideways by that many cells (a lean).
struct Shape
{
    float x = 0, y = 0, w = 1, h = 1;
    Rgb color;
    float alpha = 1;
    float skew = 0;
    float angle = 0;  // turned about its centre, in radians (drawn flat)
    // A cell of a larger construct (an enemy of many cells): rounded as one with its other cells, only
    // along the outer edges; `joins` are the sides where another of its cells meets this one.
    static constexpr uint8_t kJoinTop = 1, kJoinRight = 2, kJoinBottom = 4, kJoinLeft = 8;
    bool part = false;
    uint8_t joins = 0;
    // What it is (the drawing gives enemies their features) and the tile code it shows; where its eyes
    // look (-1..1, the way it last moved).
    static constexpr uint8_t kThing = 0, kPlayer = 1, kWalker = 2, kConstruct = 3;
    uint8_t kind = kThing;
    int code = 0;
    float lookX = 0, lookY = 0;
};

// The figure of the story: the player's cube, a square jelly. How it feels (Mood, sim/Content.h) shows in
// how it is squashed, stretched, sheared and turned, in its visor and in a few extras.

struct Pose
{
    // The corners of its front, top left, top right, bottom right, bottom left, in units of its size
    // from its place: (0, 0) (1, 0) (1, 1) (0, 1) standing still.
    float cx[4] = {0, 1, 1, 0}, cy[4] = {0, 0, 1, 1};
    float lookX = 0, lookY = 0;  // where the visor's light looks, -1..1
    float open = 1;              // the visor: 1 lit, 0 dark (a blink)
    float slit = 0;              // 0 the visor's band, 1 a narrow slit
    float tint = 0;              // -1 darker .. 1 lighter
    float glow = 0;              // a light around it, 0..1
    float shadow = 1;            // its shadow on the ground, as wide as this
    int sparks = 0;              // sparks flying off it
    float sparkT = 0;            // their time, 0..1 over one cycle
    int dots = 0;                // "..." above it, how many show
    float backDrop = 0;          // its back top edge lowered (of its size): the chin forward
    float frontBack = 0;         // its front bottom edge moved back (of its depth): looking up at a slant
    float frontCurve = 1;        // how its front bends back: 1 straight, more bends the bottom back the most
    float frontTop = 0;          // its front top edge rolled back too (of its depth), along frontCurve
};

// The pose of `mood` `ms` into its cycle (the cycle repeats without a seam).
Pose PoseAt(Mood mood, double ms);
double PoseCycleMs(Mood mood);

// What the story shows in a window: a speech bubble along the bottom and the figure right of it.
struct StoryShow
{
    bool on = false;
    std::string text;
    int typed = 0;          // how many of its characters show yet
    bool done = false;      // all typed: a sign to go on
    Mood mood = Mood::Normal;
    double poseMs = 0;      // how far into its pose
};

// A visor on the player in control, in the rectangle of its sprite: its light looks towards (lookX,
// lookY) in -1..1; open 1 is lit, 0 dark (a blink, or while it wakes).
struct Face
{
    float x = 0, y = 0, w = 1, h = 1, skew = 0;
    float lookX = 0, lookY = 0, open = 1;
};

struct FrameLook
{
    std::vector<CellShow> cells;        // kGrid * kGrid, row by row
    std::vector<Shape> sprites, fx;     // above the cells: what moves, then effects
    std::vector<Shape> skins;           // flat on the fronts of the sprites: stone, a shell, cracks
    // The tails of walkers and flyers on the move, from the enemy back to the end of its tail: behind
    // them at their depth, flat, rounder and fainter towards the end.
    std::vector<Shape> trails;
    std::vector<Face> faces;            // visors, above their sprites
    double time = 0;                    // the animator's clock: scanners, floating, flicker
    std::vector<BackTile> back;         // the back wall's decoration while a level is played (empty: none)
    float backAlpha = 1;                // the decoration fading in as the level comes
    float viewX = 0.5f, viewY = 0.5f;   // where the player in control is, 0..1 over the grid (parallax)
    // The player in control hovering: its sprite's rectangle and how long it has hovered (ms).
    bool hover = false;
    float hoverX = 0, hoverY = 0, hoverW = 1, hoverH = 1;
    double hoverMs = 0;
    StoryShow story;
    const CellShow& At(int y, int x) const { return cells[size_t(y * kGrid + x)]; }
};

class Animator
{
public:
    // How long things take, in milliseconds.
    static constexpr double kMoveMs = 90, kFadeMs = 140, kPopMs = 160, kLandMs = 140, kWobbleMs = 460;
    static constexpr double kPetrifyMs = 520;  // a player turning to stone, or waking
    static constexpr double kWarpMs = 260;     // into a portal; as long again out of the other
    static constexpr double kDoorMs = 480;     // a switch door fading away or back
    static constexpr double kTailMs = 220;     // how far back in time an enemy's tail reaches

    void Reset();
    void Observe(const Game& g, double now);
    FrameLook Frame(const Game& g, size_t window, double now) const;
    // Something is still on its way: the windows must be drawn again even if the game stands still.
    bool Busy(double now) const;

private:
    // Into a portal: stretched towards it and pulled into the wall / spinning into the wall / falling apart
    // into pixels that stream into it; one of them at random each time.
    enum class Warp { Stretch, Spin, Pixels };
    struct Tween
    {
        float fromX = 0, fromY = 0, toX = 0, toY = 0;
        double start = -1e9;
        bool down = false, landed = true;
        double landAt = -1e9;
        float dirX = 1, dirY = 0;  // the last way it moved (eyes look there)
        std::vector<std::pair<float, float>> via;  // corners on the way (a launcher flight), in order
        double ms = kMoveMs;                       // how long the move takes
    };
    struct PlayerSeen
    {
        int number = 0, x = 0, y = 0, z = 0, under = 0;  // number: its place in the list; under: what its cell showed before it came
        bool goal = false, active = false;
        Tween tw;
        double switchAt = -1e9;               // when it took or gave up control
        double warpAt = -1e9;                 // when it went through a portal
        float warpX = 0, warpY = 0;           // the portal it went into
        float warpSX = 0, warpSY = 0;         // where it stood before
        Warp warpKind = Warp::Stretch;        // the way it goes this time
        int warpZ = 0;
    };
    struct WalkerSeen
    {
        int code = 0, x = 0, y = 0, z = 0;
        Tween tw;
        std::vector<Tween> past;  // its last moves before this one: the tail follows them
    };
    struct MultiSeen
    {
        int sx = 0, sy = 0, z = 0;
        bool known = false;
        Tween tw;
        std::vector<Tween> past;
    };
    struct CellSeen
    {
        Rgb shown, from;
        double since = -1e9;
        bool known = false;
        int code = 0, fromCode = 0;
        CellShow::How how = CellShow::Snap;
    };
    struct Particle
    {
        size_t window = 0;
        float x = 0, y = 0, vx = 0, vy = 0, size = 0.3f, gravity = 0;
        Rgb color;
        double start = 0, life = 600;
        bool ghost = false;  // an afterimage: stands still and fades
    };
    struct Ring
    {
        size_t window = 0;
        float cx = 0, cy = 0, from = 1, to = 3, thick = 0.15f;
        Rgb color;
        double start = 0, life = 400;
        bool filled = false;  // a flash instead of a ring
    };

    std::vector<PlayerSeen> players_;
    std::vector<WalkerSeen> walkers_;
    std::vector<MultiSeen> multis_;
    std::vector<std::vector<CellSeen>> cells_;   // per window
    std::vector<Grid> lastGrids_;                // the grids of the last frame
    std::vector<std::vector<int>> shown_;        // per window: the codes drawn, moving things lifted off
    std::vector<std::vector<BackTile>> backdrops_;  // per window, made when the level starts
    double backSince_ = -1e9;
    std::vector<Particle> particles_;
    std::vector<Ring> rings_;
    const Level* level_ = nullptr;
    std::string phase_;
    int timeStop_ = -1000;
    bool dying_ = false, shimmer_ = false;
    bool hover_ = false;           // the player in control hovers
    double hoverSince_ = -1e9;     // since when
    uint64_t seed_ = 0x9E3779B97F4A7C15ULL;
    double busyUntil_ = -1e9;

    int flightSeen_ = 0;           // the last launcher flight of the world the look has shown

    static double FlightMs(size_t cells);
    // Where a tween is at `k` (0..1, eased): straight from its start to its end, or along its corners.
    static void Along(const Tween& t, float k, float& x, float& y);
    float Rand();
    Rgb Shown(const Game& g, int code) const;
    void Burst(size_t window, float x, float y, Rgb color, int count, float speed, float size, double life, float gravity);
    void ObservePlay(const Game& g, double now);
    void GoalRing(const Game& g, size_t window, int x, int y, double now);
};
