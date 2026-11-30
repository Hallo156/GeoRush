// Tile colours over time (the original ColorS). Most colours are fixed in tiles.json; keys, switches,
// portals, the goal and the switch doors change with every game tick, and time stop has its own palette.
#pragma once
#include "Content.h"
#include "JavaRandom.h"

struct PaletteContext
{
    int timeStop = -1000;
    bool timeStopAble = false;
    const bool* locks = nullptr;  // five switch-door locks, true = closed
    bool secretFinale = false;    // the last level of the secret mode colours beams and trails while time stands still
    int deathsThisLevel = 0;      // enemy trails show from the fifth death in a level on
};

class Palette
{
public:
    void Reset();
    void Tick(JavaRandom& fx);  // one game tick
    Rgb Color(const Tiles& tiles, int code, const PaletteContext& ctx) const;

    static Rgb Brighter(Rgb c);  // java.awt.Color.brighter
    static Rgb Darker(Rgb c);    // java.awt.Color.darker

private:
    bool bright_ = false;      // keys and switches white, portals brighter
    int doorStep_ = 5;         // the switch doors' red runs 250..0..200 and round again
    int doorRed_ = 0;          // red part of every switch door this tick
    int buttonRed_ = 0;        // a switch shows its door's colour as of the last dark tick...
    bool buttonWhite_ = false; // ...or white on a bright tick
    Rgb rainbow_{};
    int fade_ = 0;
    bool fadeBack_ = false;
    Rgb fadeColor_{};

    Rgb Spec(const Tiles& tiles, const ColorSpec& s, const PaletteContext& ctx) const;
    Rgb DoorColor(const ColorSpec& s, int red) const;
};
