#include "World.h"

#include "Rules.h"

namespace
{
// Every straight line a projectile can follow stays inside one screen unless a portal moves it; a
// line through two facing portals would run forever. No real line comes near this many cells.
constexpr int kMaxLineCells = 4 * kGrid * kGrid;

void Feed(uint64_t& h, int v)
{
    const uint32_t u = uint32_t(v);
    for (int i = 0; i < 4; ++i)
    {
        h ^= (u >> (8 * i)) & 0xFF;
        h *= 0x100000001b3ULL;
    }
}

void LineDelta(MoveKind m, int& dx, int& dy)
{
    dx = dy = 0;
    switch (m)
    {
    case MoveKind::Down: dy = 1; break;
    case MoveKind::Left: dx = -1; break;
    case MoveKind::Right: dx = 1; break;
    case MoveKind::Up: dy = -1; break;
    case MoveKind::DownRight: dx = 1; dy = 1; break;
    case MoveKind::DownLeft: dx = -1; dy = 1; break;
    case MoveKind::UpRight: dx = 1; dy = -1; break;
    case MoveKind::UpLeft: dx = -1; dy = -1; break;
    default: break;
    }
}

int BoxRadius(MoveKind m)
{
    return m == MoveKind::SmallBox ? 1 : m == MoveKind::MediumBox ? 2 : m == MoveKind::LargeBox ? 3 : 0;
}
}  // namespace

// ---------------------------------------------------------------- level setup

void World::Load(const Content& content, const Level& level)
{
    content_ = &content;
    this->level = &level;
    multi = level.Multi();
    ResetLocks();  // the original carried open switch doors into the next level
    ResetLevel();
}

void World::ResetLocks()
{
    for (int i = 0; i < 5; ++i) lock[i] = lockHandled[i] = true;
}

void World::ClearShots()
{
    projectiles.clear();
    attackBlocks.clear();
    ++projectileEpoch_;
}

void World::CleanUp()
{
    players.clear();
    walkers.clear();
    multis.clear();
    portals.clear();
    buttons.clear();
    leds.clear();
    launchers.clear();
    flights.clear();
    ClearShots();
}

void World::ForgetPending()
{
    playerDeath_ = resetOnce_ = skipARemove_ = goalReached_ = false;
}

void World::ResetLevel()
{
    CleanUp();
    maps.clear();
    for (size_t s = 0; s < level->screens.size(); ++s)
    {
        maps.push_back(level->screens[s].grid);
        const int z = multi ? int(s) : -1;
        for (int y = 0; y < kGrid; ++y)
            for (int x = 0; x < kGrid; ++x)
            {
                const int v = maps.back()[size_t(y)][size_t(x)];
                if (v != Tile::Empty && v != Tile::Wall) Spawn(v, x, y, z);
            }
    }
}

// Load.whatIsIt: which cells start an entity.
void World::Spawn(int code, int x, int y, int z)
{
    if (IsEnemyCode(code))
    {
        MultiEnemy m;
        m.def = content_->FindEnemy(code);
        if (!m.def) return;  // LoadContent reported it as an error already
        m.x = x;
        m.y = y;
        m.z = z;
        m.h = int(m.def->anims[0].frames[0].size());
        m.w = int(m.def->anims[0].frames[0][0].size());
        multis.push_back(m);
        return;
    }
    switch (code)
    {
    case Tile::PlayerActive:
    case Tile::PlayerWaiting:
    {
        PlayerUnit p;
        p.active = code == Tile::PlayerActive;
        p.number = code;
        p.x = x; p.y = y; p.z = z;
        players.push_back(p);
        break;
    }
    case Tile::WalkerRight: case Tile::FlyerDown:
    case Tile::WalkerLeft: case Tile::FlyerUp:
    {
        Walker w;
        w.number = (code == Tile::WalkerLeft || code == Tile::FlyerUp) ? code - 1 : code;
        w.right = !(code == Tile::WalkerLeft || code == Tile::FlyerUp);
        w.x = x; w.y = y; w.z = z;
        walkers.push_back(w);
        break;
    }
    default:
        if (IsPortal(code)) portals.push_back({x, y, z, code});
        else if (code >= Tile::SwitchFirst && code <= Tile::SwitchDoorLast) buttons.push_back({x, y, z, code});
        else if ((code >= Tile::LedFirst && code <= Tile::LedLast) || (code >= Tile::LedLitFirst && code <= Tile::LedLitLast))
            leds.push_back({x, y, z, code});
        else if (IsLauncher(code))
            launchers.push_back({x, y, z, code});
        break;
    }
}

// ---------------------------------------------------------------- shared predicates

bool World::NoWall(int c) const
{
    if (c > 34 && c < 80) return false;
    if (c == Tile::Edge) return false;
    if (c > 84 && c < 90) return !lock[c - 85];
    if (timeStop > 0 && (c == Tile::Beam || c == 103)) return false;
    return true;
}

bool World::ActiveLocation(int& z, int& y, int& x) const
{
    bool found = false;
    for (const PlayerUnit& p : players)
        if (p.number == Tile::PlayerActive) { z = p.z; y = p.y; x = p.x; found = true; }
    return found;
}

bool World::IsNotGoal(int x, int y, int z) const
{
    for (const PlayerUnit& p : players)
        if (p.goal && p.x == x && p.y == y && p.z == z) return false;
    return true;
}

// TeleportList.theOther / theOtherDim: the first portal of the same number somewhere else.
bool World::OtherPortal(int number, int& x, int& y, int& z) const
{
    for (const Marker& t : portals)
        if (t.number == number && (t.x != x || t.y != y || (multi && t.z != z)))
        {
            x = t.x;
            y = t.y;
            if (multi) z = t.z;
            return true;
        }
    return false;  // a portal without a partner keeps what passes in place
}

bool World::PortalJump(int check, int& x, int& y, int& z) const
{
    if (!IsPortal(check)) return false;
    return OtherPortal(check, x, y, z);
}

// ---------------------------------------------------------------- the step

WorldSignals World::Apply(Input in, int arg)
{
    sig_ = WorldSignals();
    switch (in)
    {
    case Input::Left: MoveActive(MoveKind::Left); break;
    case Input::Right: MoveActive(MoveKind::Right); break;
    case Input::Up: MoveActive(MoveKind::Up); break;
    case Input::Down: MoveActive(MoveKind::Down); break;
    // Switching by hand and hovering wait for their items (switchAble, hoverAble); a player reaching the
    // goal still hands over to the next one (AllGoal).
    case Input::Switch: if (switchAble) { SwitchExact(arg - 1); hover = false; } break;
    case Input::NextForward: if (switchAble) { SwitchRoll(1); hover = false; } break;
    case Input::NextBack: if (switchAble) { SwitchRoll(-1); hover = false; } break;
    case Input::RollForward: if (switchAble) SwitchRoll(1); break;
    case Input::RollBack: if (switchAble) SwitchRoll(-1); break;
    case Input::Hover: if (hoverAble) hover = !hover; break;
    case Input::TimeStop:
        if (timeStop < -999 && timeStopAble) timeStop = 1000;
        break;
    }
    return sig_;
}

// FieldGen.moveActive
void World::MoveActive(MoveKind move)
{
    if (timeStop > -1000) --timeStop;
    moveUnits += 1;
    GenerateButtons();
    if (move == MoveKind::Down) MoveAllPlayersDown();
    else MoveActivePlayers(move);
    if (skipARemove_)
    {
        CleanUp();
        skipARemove_ = false;
        return;
    }
    if (timeStop < 0)
    {
        if (move != MoveKind::Up)
        {
            MoveWalkers();
            MoveMultis(false);
            DoAttackBlocks(false);
            DoProjectiles(false);
        }
    }
    else
    {
        MoveMultis(true);
        DoAttackBlocks(true);
        DoProjectiles(true);
        timeStop -= (special && modeItem == 3) ? 4 : 9;
    }
    CheckButtons();
    GenerateTeleports();
    GenerateLaunchers();
    GenerateLeds();
}

// ---------------------------------------------------------------- death and pickups

void World::PlayerDeath(int y, int x)
{
    if (timeStop < 1)
    {
        playerDeath_ = true;
        hover = false;
        ++deaths;
        deathAnimation = true;
        diedX = x;
        diedY = y;
        ClearShots();
        if (special)
        {
            sig_.gameOver = true;
            deathAnimation = false;
        }
    }
    else
    {
        resetOnce_ = true;
    }
    if (special && modeItem == 3)
    {
        sig_.gameOver = true;
        deathAnimation = false;
        resetOnce_ = false;
    }
}

void World::PlayerFallDeath(int y, int x)
{
    playerDeath_ = true;
    hover = false;
    ++deaths;
    deathAnimation = true;
    diedX = x;
    diedY = y;
    ClearShots();
    if (special)
    {
        sig_.gameOver = true;
        deathAnimation = false;
    }
}

// OtherFunctions.collectable
void World::Collectable(int check, PlayerUnit& p)
{
    if (check > 3 && check < 10)
    {
        if (check == Tile::Goal)
        {
            p.goal = true;
            AllGoal();
        }
        else
        {
            OpenDoors(check);
        }
    }
    else if (check == Tile::TimeStopPickup)
    {
        timeStopAble = true;
    }
    else if (check == Tile::HoverPickup)
    {
        hoverAble = true;
    }
    else if (check == Tile::SwitchPickup)
    {
        switchAble = true;
    }
    else if (check == Tile::Finale)
    {
        p.goal = true;
        AllGoal();
    }
}

void World::OpenDoors(int key)
{
    for (Grid& g : maps)
        for (auto& row : g)
            for (int& c : row)
                if (c == key || c == key + 30) c = Tile::Empty;
}

// ---------------------------------------------------------------- players

// Player.movement
void World::MovePlayer(PlayerUnit& p, MoveKind move)
{
    const int fill = Cell(p.z, p.y, p.x);
    if (fill == Tile::DeathBlock || fill == Tile::Beam || IsAttackCode(fill) || (fill > 39 && fill < 80))
        PlayerDeath(p.y, p.x);
    Cell(p.z, p.y, p.x) = p.number;
    int X = 0, Y = 0;
    const bool fall = (!hover && move == MoveKind::Down && p.jumpCount == 0) ||
                      (p.number == Tile::PlayerWaiting && move == MoveKind::Down && p.jumpCount == 0);
    if (move == MoveKind::Up && p.jumpCount < 1 && p.inJump) p.jumpCount = -1;
    else if (fall) Y = 1;
    else if (move == MoveKind::Left) X = -1;
    else if (move == MoveKind::Right) X = 1;
    else if (move == MoveKind::Up && !p.inJump) { p.inJump = true; p.jumpCount = 3; }
    else if (p.jumpCount > 0) { --p.jumpCount; Y = -1; }
    else if (p.jumpCount < 0) ++p.jumpCount;

    if (!InMap(p.x + X, p.y + Y)) return;
    const int check = Cell(p.z, p.y + Y, p.x + X);
    const bool mayEnter = (p.number == Tile::PlayerActive && check != Tile::PlayerWaiting) ||
                          (check != Tile::PlayerActive && check != Tile::PlayerWaiting && p.number == Tile::PlayerWaiting);
    if (NoWall(check) && mayEnter)
    {
        Cell(p.z, p.y, p.x) = Tile::PlayerTrail;
        p.x += X;
        p.y += Y;
        const int launchX = p.x, launchY = p.y;  // a launcher acts where the step ends, not after a portal
        PlayerCollision(p, check);
        if (resetOnce_)
        {
            resetOnce_ = false;
            p.x -= X;
            p.y -= Y;
            if (move == MoveKind::Down) p.inJump = false;
        }
        if (!playerDeath_) Cell(p.z, p.y, p.x) = p.number;
        if (!playerDeath_ && IsLauncher(check) && p.x == launchX && p.y == launchY) Launch(p, check);
    }
    else if (move == MoveKind::Down)
    {
        p.inJump = false;
    }
}

// A launcher (26..29, not in the original): the player flies on its way, cell by cell within this tick,
// as if walking very fast. What lies on the way acts (keys, items, red, a portal sends it on from the
// partner), the goal ends the flight, another launcher turns it; it stops before a wall, another player
// or the window's edge. A jump in progress ends; two launchers sending it back and forth give up after
// as many cells as a beam between portals.
void World::Launch(PlayerUnit& p, int launcher)
{
    const auto way = [](int code, int& dx, int& dy) {
        dx = code == Tile::LauncherRight ? 1 : code == Tile::LauncherLeft ? -1 : 0;
        dy = code == Tile::LauncherDown ? 1 : code == Tile::LauncherUp ? -1 : 0;
    };
    int dx = 0, dy = 0;
    way(launcher, dx, dy);
    p.jumpCount = 0;
    Flight flight;
    flight.player = int(&p - players.data());
    flight.serial = ++flightSerial;
    flight.cells.push_back({p.x, p.y, p.z, 0});
    for (int step = 0; step < 4 * kGrid * kGrid; ++step)
    {
        if (!InMap(p.x + dx, p.y + dy)) break;
        const int check = Cell(p.z, p.y + dy, p.x + dx);
        if (!NoWall(check) || check == Tile::PlayerActive || check == Tile::PlayerWaiting) break;
        Cell(p.z, p.y, p.x) = Tile::PlayerTrail;
        for (const Marker& m : launchers)  // a launcher it leaves stays one for the rest of the flight
            if (m.x == p.x && m.y == p.y && m.z == (multi ? p.z : m.z)) Cell(p.z, p.y, p.x) = m.number;
        const Marker into{p.x + dx, p.y + dy, p.z, 0};
        p.x += dx;
        p.y += dy;
        PlayerCollision(p, check);
        if (resetOnce_)
        {
            resetOnce_ = false;
            p.x -= dx;
            p.y -= dy;
        }
        if (playerDeath_) break;
        Cell(p.z, p.y, p.x) = p.number;
        const Marker& last = flight.cells.back();
        if (p.x != last.x || p.y != last.y || p.z != last.z)
        {
            if (p.x != into.x || p.y != into.y || p.z != into.z) flight.cells.push_back(into);  // a portal
            flight.cells.push_back({p.x, p.y, p.z, 0});
        }
        if (p.goal) break;
        if (IsLauncher(check)) way(check, dx, dy);
    }
    flights.push_back(std::move(flight));
    if (flights.size() > 8) flights.erase(flights.begin());
}

void World::GenerateLaunchers()
{
    for (const Marker& m : launchers)
    {
        int& c = Cell(m.z, m.y, m.x);
        if (c != Tile::PlayerActive && c != Tile::PlayerWaiting) c = m.number;
    }
}

// Player.checkCol
void World::PlayerCollision(PlayerUnit& p, int check)
{
    if (check == Tile::Empty)
    {
        if (p.y == kGrid - 1) PlayerFallDeath(p.y, p.x);
        return;
    }
    if (check > 9 && check < 21)
    {
        if (!p.goal) PlayerDeath(p.y, p.x);
        else --p.y;
    }
    else if (IsPortal(check))
    {
        OtherPortal(check, p.x, p.y, p.z);
    }
    else if (IsAttackCode(check))
    {
        PlayerDeath(p.y, p.x);
    }
    else if (check == Tile::SecretGate || (check == Tile::SecretGateLocked && secretKey))
    {
        secretKey = false;
        if (special)
        {
            sig_.secretExit = true;
        }
        else
        {
            special = true;
            sig_.secretEntered = true;
            playerDeath_ = true;
            skipARemove_ = true;
        }
    }
    if (check == Tile::SecretKey) secretKey = true;
    if (IsStoryItem(check)) sig_.picked.push_back(check);
    Collectable(check, p);
}

// PlayerList.moveActive
void World::MoveActivePlayers(MoveKind move)
{
    for (size_t i = 0; i < players.size(); ++i)
    {
        PlayerUnit& p = players[i];
        if (p.active && !goalReached_) MovePlayer(p, move);
        else Cell(p.z, p.y, p.x) = Tile::PlayerWaiting;
        if (playerDeath_)
        {
            playerDeath_ = false;
            break;
        }
    }
    goalReached_ = false;
}

// PlayerList.movePlayer: gravity for everyone.
void World::MoveAllPlayersDown()
{
    for (size_t i = 0; i < players.size(); ++i)
    {
        MovePlayer(players[i], MoveKind::Down);
        if (playerDeath_)
        {
            playerDeath_ = false;
            break;
        }
    }
}

// PlayerList.switchActiveRoll
void World::SwitchRoll(int way)
{
    if (players.empty()) return;
    int current = 0;
    for (size_t i = 0; i < players.size(); ++i)
        if (players[i].active)
        {
            current = int(i);
            PlayerUnit& p = players[i];
            p.active = false;
            p.number = Tile::PlayerWaiting;
            Cell(p.z, p.y, p.x) = p.number;
            break;
        }
    // The original searched forever when every player stood in a goal.
    for (size_t tries = 0; tries < players.size(); ++tries)
    {
        if (current + way < 0) current = int(players.size()) - 1;
        else if (current + way > int(players.size()) - 1) current = 0;
        else current += way;
        PlayerUnit& p = players[size_t(current)];
        if (!p.goal)
        {
            p.active = true;
            p.number = Tile::PlayerActive;
            Cell(p.z, p.y, p.x) = p.number;
            return;
        }
    }
}

// PlayerList.switchActiveNum
void World::SwitchExact(int which)
{
    if (which < 0 || which >= int(players.size()) || players[size_t(which)].goal) return;
    for (PlayerUnit& p : players)
        if (p.active)
        {
            p.active = false;
            p.number = Tile::PlayerWaiting;
            Cell(p.z, p.y, p.x) = p.number;
        }
    PlayerUnit& p = players[size_t(which)];
    p.active = true;
    p.number = Tile::PlayerActive;
    Cell(p.z, p.y, p.x) = p.number;
}

// PlayerList.allGoal
void World::AllGoal()
{
    bool all = true;
    for (const PlayerUnit& p : players)
        if (!p.goal)
        {
            all = false;
            SwitchRoll(1);
            goalReached_ = true;
            break;
        }
    if (all) sig_.levelComplete = true;
}

// ---------------------------------------------------------------- walkers and flyers (Enemy)

void World::MoveWalkers()
{
    for (int i = int(walkers.size()) - 1; i > -1; --i)
    {
        MoveWalker(walkers[size_t(i)]);
        if (playerDeath_)
        {
            playerDeath_ = false;
            break;
        }
    }
}

void World::MoveWalker(Walker& e)
{
    Cell(e.z, e.y, e.x) = e.number;
    int X = 0, Y = 0;
    if (e.number == Tile::WalkerRight) X = e.right ? 1 : -1;
    else if (e.number == Tile::FlyerDown) Y = e.right ? 1 : -1;
    if (e.x + X < 0 || e.x + X > kGrid - 1) { X = 0; e.right = !e.right; }
    if (e.y + Y < 0 || e.y + Y > kGrid - 1) { Y = 0; e.right = !e.right; }
    const int check = Cell(e.z, e.y + Y, e.x + X);
    if (NoObject(check) && NoWall(check))
    {
        Cell(e.z, e.y, e.x) = Tile::EnemyTrail;
        e.x += X;
        e.y += Y;
        // Enemy.checkCol
        if (check == Tile::PlayerActive) PlayerDeath(e.y, e.x);
        else if (IsPortal(check)) OtherPortal(check, e.x, e.y, e.z);
        else if (check == Tile::PlayerWaiting)
        {
            if (IsNotGoal(e.x, e.y, e.z)) PlayerDeath(e.y, e.x);
            else e.skip = true;
        }
        if (!playerDeath_)
        {
            if (e.skip)
            {
                e.x -= X;
                e.y -= Y;
                e.right = !e.right;
                e.skip = false;
            }
            Cell(e.z, e.y, e.x) = e.number;
        }
    }
    else if (e.x == 0 || e.x == kGrid - 1 || e.y == 0 || e.y == kGrid - 1)
    {
    }
    else
    {
        e.right = !e.right;
    }
}

// EnemyList.removeSpecific
void World::RemoveWalkerAt(int z, int y, int x)
{
    for (size_t i = 0; i < walkers.size(); ++i)
        if (walkers[i].z == z && walkers[i].y == y && walkers[i].x == x)
        {
            walkers.erase(walkers.begin() + long(i));
            return;
        }
}

// ---------------------------------------------------------------- multi-cell enemies (MultiEnemy)

void World::MoveMultis(bool immuneOnly)
{
    for (int i = int(multis.size()) - 1; i > -1; --i)
    {
        MultiEnemy& m = multis[size_t(i)];
        if (m.def->immune != immuneOnly) continue;
        DoSprite(m);
        if (playerDeath_)
        {
            playerDeath_ = false;
            break;
        }
    }
}

bool World::IsOnline(const MultiEnemy& m) const
{
    const int n = m.def->shutdownLock;
    return !(n >= 1 && n <= 5 && !lock[n - 1]);
}

bool World::MoveThrough(int c) const { return (NoObject(c) && NoWall(c)) || c == Tile::Beam || c == Tile::DeathBlock; }

void World::SpriteStart(const MultiEnemy& m, int w, int h, int& sx, int& sy) const
{
    sx = w > 1 ? m.x - w / 2 : m.x;
    sy = h > 1 ? m.y - h / 2 : m.y;
}

const Grid& World::Frame(const MultiEnemy& m) const
{
    const auto& frames = m.flipped ? m.def->mirrored[size_t(m.anim)] : m.def->anims[size_t(m.anim)].frames;
    return frames[size_t(m.whichSprite)];
}

void World::GenerateSprite(MultiEnemy& m)
{
    int sx, sy;
    SpriteStart(m, m.w, m.h, sx, sy);
    const Grid& f = Frame(m);
    for (int i = 0; i < m.h; ++i)
        for (int j = 0; j < m.w; ++j)
        {
            const int what = f[size_t(i)][size_t(j)];
            const int x = sx + j, y = sy + i;
            if (what == -1 || !InMap(x, y)) continue;
            if (what < Tile::DecoFirst)
            {
                const int check = Cell(m.z, y, x);
                if (check > 0 && check < 4) PlayerDeath(y, x);
                else if (check > 9 && check < 20) RemoveWalkerAt(m.z, y, x);
                if (IsAttackCode(what))
                {
                    AttackBlock a;
                    a.code = what;
                    a.reverse = !m.right;
                    a.z = m.z;
                    a.y = y;
                    a.x = x;
                    a.immune = m.def->immune;
                    attackBlocks.push_back(a);
                }
                Cell(m.z, y, x) = what;
            }
            else
            {
                const int check = Cell(m.z, y, x);
                if (check == 0 || check > 4) Cell(m.z, y, x) = what;
            }
        }
}

void World::RemoveSprite(MultiEnemy& m)
{
    int sx, sy;
    SpriteStart(m, m.w, m.h, sx, sy);
    const Grid& f = Frame(m);
    for (int i = 0; i < m.h; ++i)
        for (int j = 0; j < m.w; ++j)
        {
            const int x = sx + j, y = sy + i;
            if (f[size_t(i)][size_t(j)] == -1 || !InMap(x, y)) continue;
            const int check = Cell(m.z, y, x);
            if (check != Tile::PlayerActive && check != Tile::PlayerWaiting) Cell(m.z, y, x) = Tile::Empty;
        }
}

void World::DoSprite(MultiEnemy& m)
{
    if (!IsOnline(m)) return;
    const EnemyAnim& anim = m.def->anims[size_t(m.anim)];
    const MoveKind move = anim.moves[size_t(m.whichMovement)];
    RemoveSprite(m);
    if (!m.def->canFly && !m.inJump) MoveSprite(m, MoveKind::Down);
    else m.inJump = false;
    if (move == MoveKind::Frozen || move == MoveKind::Stop)
    {
        if (move != MoveKind::Stop) ++m.whichMovement;
        GenerateSprite(m);
        return;
    }
    const bool upward = move == MoveKind::UpLeft || move == MoveKind::UpRight;
    if (move == MoveKind::BigJump)
    {
        MoveSprite(m, MoveKind::Up);
        MoveSprite(m, MoveKind::Up);
        MoveSprite(m, MoveKind::Up);
    }
    else if (upward || move == MoveKind::DownLeft || move == MoveKind::DownRight)
    {
        // Diagonally: sideways first (turning where that is blocked), then up or down.
        MoveSprite(m, move == MoveKind::UpLeft || move == MoveKind::DownLeft ? MoveKind::Left : MoveKind::Right);
        MoveSprite(m, upward ? MoveKind::Up : MoveKind::Down);
    }
    else
    {
        MoveSprite(m, move);
    }
    if (move == MoveKind::Up || upward) m.inJump = true;
    ++m.whichSprite;
    ++m.whichMovement;
    if (m.whichSprite == int(anim.frames.size()))
    {
        int next = 0;
        if (rngEnemy.NextInt(4) == 3) next = rngEnemy.NextInt(int(m.def->anims.size()));
        if (move == MoveKind::NoHover) next = hover ? 1 : 0;
        m.whichSprite = 0;
        m.whichMovement = 0;
        if (next != m.anim) SwitchAnimation(m, next);
    }
    GenerateSprite(m);
}

void World::MoveSprite(MultiEnemy& m, MoveKind move)
{
    if (move == MoveKind::Idle) return;
    int sx, sy;
    SpriteStart(m, m.w, m.h, sx, sy);
    const int endW = m.w - 1, endH = m.h - 1;
    int x = 0, y = 0;
    switch (move)
    {
    case MoveKind::Down: y = 1; break;
    case MoveKind::JustMove: x = m.right ? 1 : -1; break;
    case MoveKind::JustMoveUp: x = m.right ? 1 : -1; y = -1; break;
    case MoveKind::JustMoveDown: x = m.right ? 1 : -1; y = 1; break;
    case MoveKind::Up: y = -1; break;
    case MoveKind::Right: x = 1; break;
    case MoveKind::Left: x = -1; break;
    default: break;
    }
    if (sx + x > -1 && sx + endW + x < kGrid && sy + y > -1 && sy + endH + y < kGrid)
    {
        bool go = true;
        if (x != 0)
        {
            for (int i = 0; i < m.h; ++i)
            {
                const int check = x == -1 ? Cell(m.z, sy + i, sx + x) : Cell(m.z, sy + i, sx + x + endW);
                if (go) go = MoveThrough(check);
            }
        }
        else if (y != 0)
        {
            for (int i = 0; i < m.w; ++i)
            {
                const int check = y == -1 ? Cell(m.z, sy + y, sx + i) : Cell(m.z, sy + y + endH, sx + i);
                if (go) go = MoveThrough(check);
            }
        }
        if (go)
        {
            m.x += x;
            m.y += y;
        }
        else if (y == 0)
        {
            m.right = !m.right;
            m.flipped = !m.flipped;
        }
    }
    else if (sx + x == -1 || sx + endW + x == kGrid)
    {
        m.right = !m.right;
        m.flipped = !m.flipped;
    }
}

void World::SwitchAnimation(MultiEnemy& m, int next)
{
    const Grid& first = m.def->anims[size_t(next)].frames[0];
    const int nh = int(first.size()), nw = int(first[0].size());
    int sx, sy;
    SpriteStart(m, nw, nh, sx, sy);
    if (!(sx > 0 && sx + nw < kGrid + 1 && sy > 0 && sy + nh < kGrid + 1)) return;
    bool go = true;
    if (!m.def->anims[size_t(next)].destroy)
        for (int i = 0; i < nh; ++i)
            for (int j = 0; j < nw; ++j)
                if (go) go = MoveThrough(Cell(m.z, sy + i, sx + j));
    if (!go) return;
    m.h = nh;
    m.w = nw;
    m.anim = next;
    m.whichSprite = 0;
    m.whichMovement = 0;
}

// ---------------------------------------------------------------- attacks (AttackBlock)

void World::DoAttackBlocks(bool immuneOnly)
{
    for (AttackBlock& a : attackBlocks)
        if (!immuneOnly || a.immune) Summon(a);
    for (int i = int(attackBlocks.size()) - 1; i > -1; --i)
        if (attackBlocks[size_t(i)].removeNext) attackBlocks.erase(attackBlocks.begin() + i);
}

void World::Summon(AttackBlock& a)
{
    a.removeNext = true;
    const AttackDef* def = content_->FindAttack(a.code);
    if (!def) return;
    int column = 0;
    if (def->hasColumn) column = rngAttack.NextInt(def->colMin, def->colMax + 1);
    for (const ShotDef& s : def->shots)
    {
        Projectile p;
        p.type = s.move;
        p.reverse = a.reverse;
        p.generation = def->life;
        p.immune = a.immune;
        p.startZ = a.z;
        p.startY = a.y;
        p.startX = a.x;
        if (s.from == ShotFrom::Top)
        {
            p.startY = 0;
            p.startX = (s.col == ShotColumn::Random ? rngAttack.NextInt(kGrid) : column) + s.dx;
        }
        else if (s.from == ShotFrom::Player)
        {
            // The original read the active player three times and crashed when there was none.
            if (!ActiveLocation(p.startZ, p.startY, p.startX)) continue;
            if (s.jitter > 0)
            {
                p.startY += rngAttack.NextInt(-s.jitter, s.jitter + 1);
                p.startX += rngAttack.NextInt(-s.jitter, s.jitter + 1);
            }
        }
        p.x = p.startX;
        p.y = p.startY;
        p.z = p.startZ;
        projectiles.push_back(p);
    }
}

// ---------------------------------------------------------------- projectiles (Projectile)

// A death clears every projectile while one is still being moved; it works on a copy, which goes back
// only while the list it came from still exists.
void World::DoProjectiles(bool immuneOnly)
{
    for (int pass = 0; pass < 2; ++pass)
        for (int i = int(projectiles.size()) - 1; i > -1; --i)
        {
            if (immuneOnly && !projectiles[size_t(i)].immune) continue;
            Projectile p = projectiles[size_t(i)];
            const unsigned epoch = projectileEpoch_;
            if (pass == 0) ReMove(p);
            else ProjectileMove(p);
            if (epoch == projectileEpoch_) projectiles[size_t(i)] = p;
            if (playerDeath_) break;
        }
    for (int i = int(projectiles.size()) - 1; i > -1; --i)
        if (projectiles[size_t(i)].removeNext) projectiles.erase(projectiles.begin() + i);
}

void World::ReMove(Projectile& p)
{
    int dx, dy;
    LineDelta(p.type, dx, dy);
    if (dx || dy) RemoveLine(p, dx, dy);
    else if (const int r = BoxRadius(p.type)) RemoveBox(p, r);
}

void World::ProjectileMove(Projectile& p)
{
    int dx, dy;
    LineDelta(p.type, dx, dy);
    if (dx || dy) CheckMoveLine(p, dx, dy);
    else if (const int r = BoxRadius(p.type)) CheckMoveBox(p, r);
    else if (p.type == MoveKind::Rain) RainStep(p);
    --p.generation;
    if (p.generation == -2) p.removeNext = true;
}

void World::RainStep(Projectile& p)
{
    if (p.generation == 10)
    {
        p.z = p.startZ;
        p.y = p.startY;
        p.x = p.startX;
    }
    p.generation = 0;
    if (Cell(p.z, p.y, p.x) == Tile::Beam) Cell(p.z, p.y, p.x) = Tile::Empty;
    ++p.y;
    if (!InMap(p.x, p.y)) { p.removeNext = true; return; }
    const int check = Cell(p.z, p.y, p.x);
    if (!(NoWall(check) && NoObject(check))) { p.removeNext = true; return; }
    if (!NoPlayer(check, 1))
    {
        if (IsNotGoal(p.x, p.y, p.z)) PlayerDeath(p.y, p.x);
    }
    else if (IsPortal(check))
    {
        OtherPortal(check, p.x, p.y, p.z);
    }
    Cell(p.z, p.y, p.x) = Tile::Beam;
}

void World::CheckMoveLine(Projectile& p, int dx, int dy)
{
    if (p.reverse) { dx = -dx; dy = -dy; }
    int check = Cell(p.startZ, p.startY, p.startX);
    if (NoObject(check) && NoWall(check) && NoPlayer(check, p.generation))
        SetUpLocation(p, p.startZ, p.startY, p.startX, check);
    int nx = p.startX + dx, ny = p.startY + dy, nz = p.startZ;
    for (int steps = 0; steps < kMaxLineCells; ++steps)
    {
        if (playerDeath_ || !InMap(nx, ny)) break;
        check = Cell(nz, ny, nx);
        PortalJump(check, nx, ny, nz);
        if (!NoWall(check)) break;
        if ((NoObject(check) && check != Tile::DeathBlock && NoPlayer(check, p.generation)) ||
            ((check == Tile::DeathBlock || check == Tile::Beam) && p.generation == -1) ||
            (IsEnemyTile(check) && p.generation == 0))
            SetUpLocation(p, nz, ny, nx, check);
        nx += dx;
        ny += dy;
    }
}

void World::CheckMoveBox(Projectile& p, int rad)
{
    for (int i = -rad; i < rad + 1; ++i)
        for (int j = -rad; j < rad + 1; ++j)
        {
            if (playerDeath_) break;
            const int nx = p.startX + j, ny = p.startY + i, nz = p.startZ;
            if (!InMap(nx, ny)) continue;
            const int check = Cell(nz, ny, nx);
            if ((NoWall(check) && NoObject(check) && NoPlayer(check, p.generation)) || IsEnemyTile(check))
                SetUpLocation(p, nz, ny, nx, check);
            else if ((check == Tile::DeathBlock || check == Tile::Beam) && p.generation == -1)
                SetUpLocation(p, nz, ny, nx, check);
        }
}

void World::SetUpLocation(Projectile& p, int z, int y, int x, int check)
{
    const int g = p.generation;
    if (g == 0)
    {
        if (check == Tile::PlayerActive) PlayerDeath(y, x);
        else if (check == Tile::PlayerWaiting) { if (IsNotGoal(x, y, z)) PlayerDeath(y, x); }
        else if (check > 9 && check < 19) { RemoveWalkerAt(z, y, x); Cell(z, y, x) = Tile::Beam; }
        else Cell(z, y, x) = Tile::Beam;
    }
    else if (g == 1 || (g == 2 && check != Tile::Beam)) Cell(z, y, x) = Tile::BeamWarn3;
    else if (g == 3 || (g == 4 && check != Tile::BeamWarn3 && check != Tile::Beam)) Cell(z, y, x) = Tile::BeamWarn2;
    else if (g == 5 || (g == 6 && !(check > 1001 && check < 1004) && check != Tile::Beam)) Cell(z, y, x) = Tile::BeamWarn1;
    else if (g > 6 && !(check > 1000 && check < 1004) && check != Tile::Beam) Cell(z, y, x) = Tile::EnemyTrail;
}

void World::SetUpCutOff(int z, int y, int x, int check, int cutOff)
{
    if ((check == Tile::EnemyTrail && cutOff < 7) || (check == Tile::BeamWarn1 && cutOff < 5) ||
        (check == Tile::BeamWarn2 && cutOff < 3) || (check == Tile::BeamWarn3 && cutOff < 1) ||
        (check == Tile::Beam && cutOff < 1))
        Cell(z, y, x) = Tile::Empty;
}

void World::RemoveLine(Projectile& p, int dx, int dy)
{
    if (p.reverse) { dx = -dx; dy = -dy; }
    const int g = p.generation;
    auto clears = [&](int c) {
        return (NoObject(c) && c != Tile::DeathBlock && NoPlayer(c, g)) ||
               ((c == Tile::DeathBlock || c == Tile::Beam) && g == -1) || (IsEnemyTile(c) && g == 0);
    };
    int check = Cell(p.startZ, p.startY, p.startX);
    if (NoWall(check) && clears(check))
    {
        if (IsEnemyTile(check) && g == 0) RemoveWalkerAt(p.startZ, p.startY, p.startX);
        Cell(p.startZ, p.startY, p.startX) = Tile::Empty;
    }
    int nx = p.startX + dx, ny = p.startY + dy, nz = p.startZ;
    int cutOff = 99;
    for (int steps = 0; steps < kMaxLineCells && InMap(nx, ny); ++steps)
    {
        check = Cell(nz, ny, nx);
        PortalJump(check, nx, ny, nz);
        if (NoWall(check) && cutOff == 99)
        {
            if ((check == Tile::PlayerActive || check == Tile::PlayerWaiting) && g == 0)
            {
                PlayerDeath(ny, nx);
                playerDeath_ = true;
            }
            if (clears(check))
            {
                if (IsEnemyTile(check) && g == 0) RemoveWalkerAt(nz, ny, nx);
                Cell(nz, ny, nx) = Tile::Empty;
            }
        }
        else
        {
            cutOff = g;
            SetUpCutOff(nz, ny, nx, check, cutOff);
        }
        nx += dx;
        ny += dy;
    }
}

void World::RemoveBox(Projectile& p, int rad)
{
    for (int i = -rad; i < rad + 1; ++i)
        for (int j = -rad; j < rad + 1; ++j)
        {
            const int nx = p.startX + j, ny = p.startY + i, nz = p.startZ;
            if (!InMap(nx, ny)) continue;
            const int check = Cell(nz, ny, nx);
            if ((check == Tile::PlayerActive || check == Tile::PlayerWaiting) && p.generation == 0)
            {
                PlayerDeath(ny, nx);
                playerDeath_ = true;
            }
            if ((NoWall(check) && NoObject(check) && NoPlayer(check, 1)) || IsEnemyTile(check))
                Cell(nz, ny, nx) = Tile::Empty;
            else if (p.generation == -1 && (check == Tile::Beam || check == Tile::DeathBlock))
                Cell(nz, ny, nx) = Tile::Empty;
        }
}

// ---------------------------------------------------------------- switches, doors, portals

void World::GenerateButtons()
{
    for (const Marker& b : buttons)
    {
        const int n = b.number;
        if ((n > 79 && n < 85) || (n > 84 && n < 90 && lock[n - 85])) Cell(b.z, b.y, b.x) = n;
    }
}

// ButtonList.checkToOpen
void World::CheckButtons()
{
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        const Marker b = buttons[i];
        if (b.number >= 85) continue;
        const int k = b.number - 80;
        const int check = Cell(b.z, b.y, b.x);
        if (check != 0 && check != b.number)
        {
            lock[k] = false;
            lockHandled[k] = false;
            continue;
        }
        lock[k] = true;
        if (lockHandled[k]) continue;
        for (size_t j = 0; j < buttons.size(); ++j)
        {
            const Marker d = buttons[j];
            if (d.number != check + 5) continue;
            const int c = Cell(d.z, d.y, d.x);
            if (c == Tile::PlayerActive || c == Tile::PlayerWaiting) PlayerDeath(d.y, d.x);
            else if (c > 9 && c < 20) RemoveWalkerAt(d.z, d.y, d.x);
            else if (c != 0 && c != d.number && c != Tile::PlayerTrail && c != Tile::EnemyTrail)
            {
                buttons.erase(buttons.begin() + long(j));
                return;
            }
        }
        lockHandled[k] = true;
    }
}

void World::GenerateTeleports()
{
    for (const Marker& t : portals) Cell(t.z, t.y, t.x) = t.number;
}

// LED fields (not in the original): a player on one lights it. Like portals they are drawn anew every
// tick, so the trail of a player who passed does not cover them. Once every LED of a group shines,
// the laser barriers of that group go, on every screen; a death brings both back (ResetLevel).
void World::GenerateLeds()
{
    if (leds.empty()) return;
    for (Marker& m : leds)
    {
        int& c = Cell(m.z, m.y, m.x);
        if (c == Tile::PlayerActive || c == Tile::PlayerWaiting)
        {
            if (m.number <= Tile::LedLast) m.number += Tile::LedLitFirst - Tile::LedFirst;
            continue;
        }
        c = m.number;
    }
    for (int g = 0; g < 5; ++g)
    {
        bool any = false, dark = false;
        for (const Marker& m : leds)
        {
            const bool lit = m.number >= Tile::LedLitFirst;
            if ((lit ? m.number - Tile::LedLitFirst : m.number - Tile::LedFirst) != g) continue;
            any = true;
            dark = dark || !lit;
        }
        if (!any || dark) continue;
        for (Grid& grid : maps)
            for (auto& row : grid)
                for (int& c : row)
                    if (c == Tile::LaserFirst + g) c = Tile::Empty;
    }
}

// ---------------------------------------------------------------- the reference hash

uint64_t World::StateHash(bool animationFlag) const
{
    uint64_t h = 0xcbf29ce484222325ULL;
    for (const Grid& g : maps)
        for (const auto& row : g)
            for (int v : row) Feed(h, v);
    Feed(h, deaths);
    Feed(h, timeStop);
    Feed(h, hover ? 1 : 0);
    Feed(h, timeStopAble ? 1 : 0);
    for (bool l : lock) Feed(h, l ? 1 : 0);
    Feed(h, animationFlag ? 1 : 0);
    // Not in the original: a locked ability counts only while it is locked, so the reference runs (which
    // never lock one) keep their hashes.
    if (!hoverAble || !switchAble) Feed(h, (hoverAble ? 1 : 0) | (switchAble ? 2 : 0) | 4);
    return h;
}
