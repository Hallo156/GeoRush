// The tile codes and what the rules make of them. The numbers are a contract with every level and
// sprite in data/: never renumber one.
#pragma once

namespace Tile
{
constexpr int Empty = 0;
constexpr int PlayerActive = 1;
constexpr int PlayerWaiting = 2;
constexpr int Goal = 4;
constexpr int KeyFirst = 5, KeyLast = 9;          // a key opens the door 30 above it (35..39)
constexpr int WalkerRight = 10, WalkerLeft = 11;  // walks left and right
constexpr int FlyerDown = 15, FlyerUp = 16;       // flies up and down
constexpr int Beam = 19;                          // a projectile at full strength
constexpr int DeathBlock = 20;
constexpr int PortalFirst = 30, PortalLast = 34;
constexpr int DoorFirst = 35, DoorLast = 39;
constexpr int Wall = 40;
constexpr int SwitchFirst = 80, SwitchLast = 84;   // held switch opens the switch door 5 above it
constexpr int SwitchDoorFirst = 85, SwitchDoorLast = 89;
constexpr int Finale = 98;                         // a goal that fades
constexpr int Edge = 99;                           // black, solid
constexpr int SecretGate = 660;                    // enters the secret mode (in it: leaves the level)
constexpr int SecretGateLocked = 661;              // as 660, once the secret key was taken
constexpr int SecretKey = 662;
constexpr int PlayerTrail = 999;
constexpr int EnemyTrail = 1000;
constexpr int BeamWarn1 = 1001, BeamWarn2 = 1002, BeamWarn3 = 1003;
constexpr int AttackFirst = 2001, AttackLast = 2199;  // a sprite cell that fires an attack
constexpr int DecoFirst = 2200;                       // sprite cells from here on only paint empty cells
constexpr int TimeStopPickup = 9999;
}  // namespace Tile

constexpr bool IsAttackCode(int c) { return c > 2000 && c < 2200; }
constexpr bool IsEnemyCode(int c) { return c < -1; }
constexpr bool IsPortal(int c) { return c > 29 && c < 35; }
constexpr bool IsEnemyTile(int c) { return c > 9 && c < 20; }  // OtherFunctions.enemy

// OtherFunctions.noObject: cells a walker or a projectile may enter.
constexpr bool NoObject(int c) { return !((c > 3 && c < 30) || c == 98); }

// OtherFunctions.noPlayer: player cells count as free only to a projectile at the moment it strikes.
constexpr bool NoPlayer(int c, int generation) { return !(c > 0 && c < 4) || generation == 0; }

constexpr bool InMap(int x, int y) { return x > -1 && x < 24 && y > -1 && y < 24; }
