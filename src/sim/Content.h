// Everything the game reads from data/: tiles and their colours, levels, the campaign, enemies,
// attacks and the fixed screens (win, numbers). LoadContent reads and checks it all in one go and
// reports every problem it finds with file, screen and cell, so the editor can point at it.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

constexpr int kGrid = 24;
constexpr int kMaxNumber = 99;  // the level number screen shows two digits

using Grid = std::vector<std::vector<int>>;  // [row][column]

struct Rgb
{
    uint8_t r = 0, g = 0, b = 0;
    bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const Rgb& o) const { return !(*this == o); }
};

// How a tile's colour moves over the ticks; the rules live in Palette.cpp.
enum class ColorEffect { Fixed, Rainbow, Rainbow2, Key, Portal, Button, Door, Fade, EnemyTrail };

struct ColorSpec
{
    ColorEffect effect = ColorEffect::Fixed;
    Rgb base;
    int lock = 0;  // Door: which of the five locks (1..5)
    int door = 0;  // Button: the code of the door it opens
};

struct TileDef
{
    int code = 0;
    std::string name, kind;
    ColorSpec color;
    bool hasTimestop = false;
    ColorSpec timestop;  // colour while time stands still; black when absent
};

struct Tiles
{
    std::vector<TileDef> list;
    Rgb attack, enemyMarker, unknown;
    std::map<int, size_t> byCode;
    const TileDef* Find(int code) const;
};

// The moves of the original Move enum that content can name.
enum class MoveKind
{
    Frozen, Idle, Down, Up, Left, Right, JustMove, JustMoveUp, JustMoveDown, BigJump, NoHover, Stop,
    UpRight, UpLeft, DownRight, DownLeft, SmallBox, MediumBox, LargeBox, Rain, Count
};
const char* MoveName(MoveKind m);
bool MoveFromName(const std::string& s, MoveKind& out);
// A move a figure (an enemy of many cells) can take: every one but the projectiles' own.
bool IsEnemyMove(MoveKind m);

struct Screen
{
    int x = 0, y = 0;  // offset in window units around the screen centre
    Grid grid;
};

struct Level
{
    std::string name, file;
    std::vector<Screen> screens;
    std::string music;  // empty: a random track from the campaign pool
    bool Multi() const { return screens.size() > 1; }
};

struct EnemyAnim
{
    bool destroy = false;  // may switch to this animation without room for it
    std::vector<MoveKind> moves;
    std::vector<Grid> frames;  // all frames of one animation have one size
};

struct EnemyDef
{
    std::string name, file, mirrorOf;
    int code = 0;
    bool canFly = false, immune = false;
    int shutdownLock = 0;  // 1..5: the enemy stands still while that switch is held; 0: never
    std::vector<EnemyAnim> anims;
    std::vector<std::vector<Grid>> mirrored;  // every frame with its rows reversed, built at load
};

enum class ShotFrom { Block, Top, Player };
enum class ShotColumn { None, Random, Column };

struct ShotDef
{
    MoveKind move = MoveKind::Right;
    ShotFrom from = ShotFrom::Block;
    ShotColumn col = ShotColumn::None;
    int dx = 0, jitter = 0;
};

struct AttackDef
{
    int code = 0, life = 0;
    std::string name;
    bool hasColumn = false;
    int colMin = 0, colMax = 0;
    std::vector<ShotDef> shots;
};

struct Campaign
{
    std::string loading;
    std::vector<std::string> normal, challenge, secret;
    std::string menuMusic;
    std::vector<std::string> levelMusic;
};

struct Screens
{
    Grid win, death, levelsCleared, gg;  // win 24x24; the others 7 rows x 24
    Grid digitsLarge[10];                 // 24 rows x 11: the two digits of the level number screen
    Grid digitsSmall[10];                 // 5 x 5: counts on the win screen
};

// The story (data/story.json, DEV): what the player's cube says in a bubble. An entry speaks when its
// level starts, when its item is picked up or at a death, line by line, each in a mood that shows in
// how the cube looks; every entry once per save.
enum class Mood : uint8_t { Normal, Elan, Plot, Ask };
enum class StoryWhen { Level, Pickup, Death };

struct StoryLine
{
    Mood mood = Mood::Normal;
    std::string text;
};

struct StoryEntry
{
    std::string id;
    StoryWhen when = StoryWhen::Level;
    std::string level;  // Level: where it speaks; Pickup and Death: only there (empty: anywhere)
    int object = 0;     // Pickup: the item's code
    std::vector<StoryLine> lines;
};

constexpr size_t kStoryLineMax = 160;  // characters of one line: the bubble holds about three rows

// What a pickup entry may name: the keys, the secret key, the time stop, the hover and the switch item.
bool IsStoryItem(int code);

struct Finding
{
    enum Severity { Error, Warning };
    Severity severity = Error;
    std::string file;
    int screen = -1, x = -1, y = -1;
    std::string text;
};

struct Content
{
    std::string dir;
    Tiles tiles;
    std::map<std::string, Level> levels;
    std::vector<EnemyDef> enemies;
    std::vector<AttackDef> attacks;
    std::vector<StoryEntry> story;
    Campaign campaign;
    Screens screens;

    const Level* FindLevel(const std::string& name) const;
    const EnemyDef* FindEnemy(int code) const;
    const AttackDef* FindAttack(int code) const;
};

// Reads every content file under `dir` (the data folder). Returns false when an error was found;
// warnings alone do not fail. Every finding goes to `findings`.
bool LoadContent(const std::string& dir, Content& content, std::vector<Finding>& findings);

// The checks of one level (LoadContent runs them for every level). `isLoading`: the loading screen,
// which needs no player and no goal.
void CheckLevel(const Content& content, const Level& level, bool isLoading, std::vector<Finding>& findings);

// Reads the text of story.json into content.story and checks it (levels must be loaded already).
void LoadStoryText(const std::string& text, Content& content, std::vector<Finding>& findings);

// The findings as one JSON document (for GeoRush.exe --check-data and the editor).
std::string FindingsJson(const std::vector<Finding>& findings);
