// The rules of one level in play: players, walkers, multi-cell enemies, attacks, projectiles,
// switches, portals and doors on one or more 24x24 screens. A port of the original game step
// (FieldGen.moveActive and the entity classes), single-threaded: every input and every gravity tick
// is one call, nothing else touches the state in between.
#pragma once
#include "Content.h"
#include "JavaRandom.h"

#include <string>
#include <vector>

// One input to the rules. NextForward/NextBack (keys C and X) also end hovering; the legacy controls
// switch with RollForward/RollBack, which leave hovering as it is.
enum class Input { Left, Right, Up, Down, Hover, NextForward, NextBack, RollForward, RollBack, Switch, TimeStop };

struct PlayerUnit
{
    int x = 0, y = 0, z = 0, number = 1;
    bool active = false, goal = false, inJump = false;
    int jumpCount = 0;
};

struct Walker
{
    int x = 0, y = 0, z = 0, number = 10;
    bool right = true, skip = false;
};

struct MultiEnemy
{
    int x = 0, y = 0, z = 0;
    const EnemyDef* def = nullptr;
    bool flipped = false;  // facing the other way: the sprite is drawn mirrored
    int anim = 0, whichSprite = 0, whichMovement = 0, w = 0, h = 0;
    bool right = true, inJump = false;
};

struct Marker  // a portal or a switch/switch door: a code at a fixed cell, redrawn every tick
{
    int x = 0, y = 0, z = 0, number = 0;
};

// A launcher flight, kept for the look (the rules never read it): the flyer's place in the player list
// and the cells it went through in order, from the launcher on (x, y, z; number unused); a portal on the
// way shows as the portal's cell, then the cell the partner let it out to.
struct Flight
{
    int player = 0;
    int serial = 0;  // grows with every flight: the look knows which it has seen
    std::vector<Marker> cells;
};

struct Projectile
{
    MoveKind type = MoveKind::Right;
    int startX = 0, startY = 0, startZ = 0;
    int x = 0, y = 0, z = 0;  // where a falling rain drop is
    int generation = 0;       // counts down: > 0 warns, 0 strikes, -1 clears, -2 is gone
    bool reverse = false, immune = false, removeNext = false;
};

struct AttackBlock
{
    int code = 0, x = 0, y = 0, z = 0;
    bool reverse = false, immune = false, removeNext = false;
};

// What the level reports to the game flow after a step.
struct WorldSignals
{
    bool levelComplete = false;  // every player reached a goal (or the secret exit was taken)
    bool secretEntered = false;  // a secret gate took the player into the secret mode
    bool secretExit = false;     // a secret gate in the secret mode leaves the level
    bool gameOver = false;       // death in the secret mode ends the run
    std::vector<int> picked;     // items picked up in this step (IsStoryItem): the story's cue
};

class World
{
public:
    // Random streams: attacks and enemies draw from their own, like the reference runs.
    JavaRandom rngAttack{1}, rngEnemy{2};

    // Session state the rules read.
    bool special = false;    // secret mode
    int modeItem = 0;        // index in the current mode's list (the secret finale is item 3)
    bool timeStopAble = false;
    int timeStop = -1000;    // > 0: time stands still and counts down; -1000: ready; between: cooling down
    bool hover = false;
    // Abilities an item hands out (DEV): false until the hover item (9997) / the switch item (9998) is
    // collected. The game sets them for each run; a world on its own has both.
    bool hoverAble = true, switchAble = true;
    bool lock[5] = {true, true, true, true, true};       // switch doors closed
    bool lockHandled[5] = {true, true, true, true, true};
    bool secretKey = false;
    int deaths = 0;
    double moveUnits = 0;

    // Death in progress: the game flow plays the animation, then calls ResetLevel.
    bool deathAnimation = false;
    int diedX = 0, diedY = 0;

    void Load(const Content& content, const Level& level);
    void ResetLocks();
    void ResetLevel();  // back to the level's start (after a death)
    // A new level: nothing the last one left pending (a step to take back after a death while time
    // stood still, a death, a skipped clean-up, a goal switching players).
    void ForgetPending();

    // One input or gravity tick, as OtherFunctions.Movement did in recommended controls.
    WorldSignals Apply(Input in, int arg = 0);

    const Level* level = nullptr;
    bool multi = false;
    std::vector<Grid> maps;  // one per screen

    std::vector<PlayerUnit> players;
    std::vector<Walker> walkers;
    std::vector<MultiEnemy> multis;
    std::vector<Marker> portals, buttons;
    std::vector<Marker> leds;  // LED fields: number is the dark (21..25) or the shining (90..94) code
    std::vector<Marker> launchers;  // launchers (26..29): drawn anew every tick, like the LED fields
    std::vector<Flight> flights;    // the last few launcher flights (for the look), the newest last
    int flightSerial = 0;
    std::vector<Projectile> projectiles;
    std::vector<AttackBlock> attackBlocks;

    int& Cell(int z, int y, int x) { return maps[multi ? size_t(z) : 0][size_t(y)][size_t(x)]; }
    bool NoWall(int c) const;
    bool ActiveLocation(int& z, int& y, int& x) const;

    // Where a multi-cell enemy's sprite starts (top left) and which picture it shows (the look reads these).
    void SpriteStart(const MultiEnemy& m, int w, int h, int& sx, int& sy) const;
    const Grid& Frame(const MultiEnemy& m) const;

    // FNV-1a 64 over every screen and the carried scalars; equals TraceMain.hash in the Java harness.
    uint64_t StateHash(bool animationFlag) const;

private:
    const Content* content_ = nullptr;
    WorldSignals sig_;
    bool playerDeath_ = false, resetOnce_ = false, skipARemove_ = false, goalReached_ = false;
    unsigned projectileEpoch_ = 0;

    void Spawn(int code, int x, int y, int z);
    void MoveActive(MoveKind move);
    void CleanUp();
    void ClearShots();

    void PlayerDeath(int y, int x);
    void PlayerFallDeath(int y, int x);
    void Collectable(int check, PlayerUnit& p);
    void OpenDoors(int key);

    void MovePlayer(PlayerUnit& p, MoveKind move);
    void Launch(PlayerUnit& p, int launcher);
    void PlayerCollision(PlayerUnit& p, int check);
    void MoveActivePlayers(MoveKind move);
    void MoveAllPlayersDown();
    bool IsNotGoal(int x, int y, int z) const;
    void SwitchRoll(int way);
    void SwitchExact(int which);
    void AllGoal();

    bool OtherPortal(int number, int& x, int& y, int& z) const;

    void MoveWalkers();
    void MoveWalker(Walker& e);
    void RemoveWalkerAt(int z, int y, int x);

    void MoveMultis(bool immuneOnly);
    void DoSprite(MultiEnemy& m);
    void GenerateSprite(MultiEnemy& m);
    void RemoveSprite(MultiEnemy& m);
    void MoveSprite(MultiEnemy& m, MoveKind move);
    void SwitchAnimation(MultiEnemy& m, int next);
    bool MoveThrough(int c) const;
    bool IsOnline(const MultiEnemy& m) const;

    void DoAttackBlocks(bool immuneOnly);
    void Summon(AttackBlock& a);

    void DoProjectiles(bool immuneOnly);
    void ReMove(Projectile& p);
    void ProjectileMove(Projectile& p);
    void RainStep(Projectile& p);
    void CheckMoveLine(Projectile& p, int dx, int dy);
    void CheckMoveBox(Projectile& p, int rad);
    void SetUpLocation(Projectile& p, int z, int y, int x, int check);
    void SetUpCutOff(int z, int y, int x, int check, int cutOff);
    void RemoveLine(Projectile& p, int dx, int dy);
    void RemoveBox(Projectile& p, int rad);
    bool PortalJump(int check, int& x, int& y, int& z) const;

    void GenerateButtons();
    void CheckButtons();
    void GenerateTeleports();
    void GenerateLaunchers();
    void GenerateLeds();
};
