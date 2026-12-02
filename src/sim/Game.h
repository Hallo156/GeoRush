// One run through a mode: the loading screen, the wipe between levels, the level number, the reveal,
// play, the death animation, the win screen and the secret mode. Driven by time (Update) and by keys
// (Key); everything happens on the caller's thread. The original did this on its own thread with
// Thread.sleep pauses (AnimationS, GoalAnimation, NumberStuff, OtherFunctions.loop).
#pragma once
#include "Content.h"
#include "JavaRandom.h"
#include "Palette.h"
#include "World.h"

#include <set>
#include <string>
#include <vector>

// Test: one level on its own, started from the editor (GeoRush.exe --play <level>).
enum class GameMode { Normal, Challenge, Secret, Test };

enum class GameKey { Left, Right, Jump, JumpW, Hover, TimeStop, NextForward, NextBack, Digit, WheelLeft, WheelRight };

struct LevelCleared
{
    GameMode mode = GameMode::Normal;
    std::string level;          // the cleared level's name (the save keeps records by name)
    int item = 0;               // the cleared level's number in its mode
    int deathsDuring = 0;
    double movesDuring = 0;
    int totalCleared = 0, totalDeaths = 0;
    double totalMoves = 0;
    std::string nextName;       // empty when it was the last level
    bool finish = false;        // the mode is beaten
    bool secret = false;        // ...and it was the secret mode
};

struct GameEvent
{
    enum Kind { Cleared, MusicPlay, MusicStop, MusicSkip, GameOver, Story };
    Kind kind = Cleared;
    LevelCleared cleared;
    std::string file;   // MusicPlay
    std::string story;  // Story: the entry that speaks for the first time (the save keeps it; never in a test run)
};

// What the story shows now: the line, how much of it has typed itself, the cube's mood, the window.
struct StoryNow
{
    bool on = false;
    std::string id;
    Mood mood = Mood::Normal;
    std::string text;
    int typed = 0;     // characters (not bytes) that show
    bool done = false; // the line is typed: a key goes on
    double ms = 0;     // since the line began
    int window = 0;    // the window of the player in control
};

// What the game windows show. Main: one window. Multi: one window per screen, placed by unit offsets.
struct GameView
{
    enum Layout { None, Main, Multi };
    Layout layout = None;
    std::vector<const Grid*> grids;
    std::vector<std::pair<int, int>> units;
    int stackHeights = 1, stackWidths = 1;  // FrameList.checkHeight/checkWidth: distinct rows/columns, 0 counted
    std::string title;
};

class Game
{
public:
    // Timing of the original loop, in milliseconds.
    static constexpr double kGravityMs = 303;      // three passes of the 101 ms play loop
    static constexpr double kLegacyResetMs = 202;  // the double-jump window of the legacy controls
    static constexpr double kWipeStepMs = 2.5;     // one cell of the wipe
    static constexpr double kDeathStepMs = 10;
    static constexpr double kRevealStepMs = 50;
    static constexpr double kNumberWaitMs = 500, kNumberShowMs = 1000;
    static constexpr double kWinPhaseMs = 500;
    static constexpr double kColorTickMs = 50;     // colour ticks while no game tick runs (wipes, death)

    bool legacy = false;  // legacy controls: space and wheel only
    // The story may speak (the game turns it on; tests, the picture harness and the autopilot leave it off).
    bool storyOn = false;
    static constexpr double kStoryCharMs = 28;    // one character types itself
    static constexpr double kStoryGuardMs = 250;  // keys in a line's first moments do nothing: a key held from play skips nothing

    void Init(const Content& content, uint64_t seed);
    void Start(GameMode mode);
    // Starts straight in `level`: inside its mode when the mode's list holds it, else on its own.
    bool StartAt(GameMode mode, const std::string& level);
    void Stop();
    bool Running() const { return phase_ != Phase::Idle; }
    bool Playing() const { return phase_ == Phase::Playing; }
    bool Won() const { return phase_ == Phase::Win; }
    // The current stage by name ("wipe", "number-wait", "reveal", "playing", ...): harness and debugging.
    const char* PhaseName() const;

    void Key(GameKey key, int digit = 0);
    void Update(double ms);

    // The story entries this save has heard (they speak no more, except in a test run).
    void SetStorySeen(const std::set<std::string>& seen) { storySeen_ = seen; }
    StoryNow CurrentStory() const;

    GameView View() const;
    Rgb Color(int code) const;
    // A tile's own colour without its blinking: a key's or a portal's base, the colour of the door a
    // switch opens; Color() for every other tile (the look draws those three as objects of their own).
    Rgb BaseColor(int code) const;
    std::vector<GameEvent> TakeEvents();

    // Read-outs for the menu and for tests.
    GameMode Mode() const { return mode_; }
    int Item() const { return index_; }
    bool Special() const { return world_.special; }
    const World& GetWorld() const { return world_; }
    World& MutableWorld() { return world_; }
    const std::vector<std::string>& ModeLevels() const;
    int TotalDeaths() const { return world_.deaths; }
    int TotalCleared() const { return cleared_; }
    double TotalMoves() const { return world_.moveUnits; }

    // Builds the level number screen for `n` (0..99) from the large digit glyphs.
    static Grid NumberScreen(const Screens& s, int n);
    // A count on the win screen: five rows of the small digits.
    static Grid SmallNumber(const Screens& s, int n);

private:
    enum class Phase { Idle, Wipe, NumberWait, NumberShow, Reveal, Playing, Story, Dying, Win, Over };
    enum class WipeKind { Rows, Random, Spiral };

    const Content* content_ = nullptr;
    World world_;
    Palette palette_;
    JavaRandom fx_;
    Phase phase_ = Phase::Idle;
    GameMode mode_ = GameMode::Normal;
    int index_ = 0;        // position in the mode's list; 0 is the loading screen
    int cleared_ = 0;      // levels cleared this session
    int deathsBefore_ = 0; // deaths when the current level began
    double movesBefore_ = 0;
    bool finish_ = false;
    std::vector<GameEvent> events_;
    std::vector<std::string> testList_;

    // The story: what the save has heard, what this run has shown, what waits to speak, where it is.
    std::set<std::string> storySeen_, storyRun_;
    std::vector<const StoryEntry*> storyQueue_;
    size_t storyLine_ = 0;
    double storyMs_ = 0;

    // Play timers.
    double gravityAcc_ = 0, legacyAcc_ = 0, phaseAcc_ = 0, colorAcc_ = 0;
    int legacySwitch_ = 0;

    // What a transition shows instead of the world: one grid per window.
    std::vector<Grid> shown_;
    bool shownMulti_ = false;          // the transition still covers the multi windows
    std::vector<std::pair<int, int>> shownUnits_;
    WipeKind wipe_ = WipeKind::Rows;
    int row_ = 0, col_ = 0, steps_ = 0, xMinus_ = 0, yMinus_ = 0, startX_ = 0, startY_ = 0;
    bool spiralBack_ = false, invert_ = false;
    int winPhase_ = 0;
    Grid winLevels_, winDeaths_;

    const std::vector<std::string>& List(GameMode m) const;
    const Level* LevelAt(int index) const;
    void ResetRun(GameMode mode);
    void BeginWipe(bool fromWorld);
    void WipeStep();
    void EndWipe();
    void StartNumber();
    void RevealStep();
    void StartLevel();
    void AfterStep(const WorldSignals& s);
    void DeathStep();
    void WinStep();
    void NumberPanel(const Grid& label, const Grid& digits);
    void ApplyInput(Input in, int arg = 0);
    void Move(Input in);
    void Push(GameEvent::Kind k, const std::string& file = "");
    void QueueStory(StoryWhen when, int object = 0);
    void StoryKey();
};
