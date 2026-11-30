#include "Palette.h"

#include "Rules.h"

#include <algorithm>
#include <cstdlib>

namespace
{
const Rgb kWhite{255, 255, 255};
const Rgb kBlack{0, 0, 0};
constexpr double kFactor = 0.7;  // java.awt.Color.FACTOR
}  // namespace

Rgb Palette::Brighter(Rgb c)
{
    int r = c.r, g = c.g, b = c.b;
    const int i = int(1.0 / (1.0 - kFactor));
    if (r == 0 && g == 0 && b == 0) return {uint8_t(i), uint8_t(i), uint8_t(i)};
    if (r > 0 && r < i) r = i;
    if (g > 0 && g < i) g = i;
    if (b > 0 && b < i) b = i;
    return {uint8_t(std::min(int(r / kFactor), 255)), uint8_t(std::min(int(g / kFactor), 255)),
            uint8_t(std::min(int(b / kFactor), 255))};
}

Rgb Palette::Darker(Rgb c)
{
    return {uint8_t(std::max(int(c.r * kFactor), 0)), uint8_t(std::max(int(c.g * kFactor), 0)),
            uint8_t(std::max(int(c.b * kFactor), 0))};
}

void Palette::Reset()
{
    *this = Palette();
}

// ColorS.changeColors. Portals used to step brighter and darker from their last value and drift
// darker over a long level; they now alternate between the base colour and its brighter one.
void Palette::Tick(JavaRandom& fx)
{
    if (bright_)
    {
        buttonRed_ = doorRed_;
        buttonWhite_ = false;
        bright_ = false;
    }
    else
    {
        buttonWhite_ = true;
        const int r = fx.NextInt(255), g = fx.NextInt(255), b = fx.NextInt(255);
        rainbow_ = {uint8_t(r), uint8_t(g), uint8_t(b)};
        bright_ = true;
    }
    doorRed_ = std::abs(doorStep_) * 50;
    if (--doorStep_ == -5) doorStep_ = 5;
    // The finale tile's fade used to advance once per cell per repaint; it now steps once per tick.
    if (fade_ > 255) { fadeBack_ = true; fade_ = 255; }
    else if (fade_ < 0) { fadeBack_ = false; fade_ = 0; }
    fadeColor_ = {uint8_t(fade_), uint8_t(fade_), uint8_t(fade_)};
    fade_ += fadeBack_ ? -10 : 10;
}

Rgb Palette::DoorColor(const ColorSpec& s, int red) const
{
    return {uint8_t(red), s.base.g, s.base.b};
}

Rgb Palette::Spec(const Tiles& tiles, const ColorSpec& s, const PaletteContext& ctx) const
{
    switch (s.effect)
    {
    case ColorEffect::Fixed: return s.base;
    case ColorEffect::Rainbow: return rainbow_;
    case ColorEffect::Rainbow2: return ctx.timeStopAble ? kWhite : rainbow_;
    case ColorEffect::Key: return bright_ ? kWhite : s.base;
    case ColorEffect::Portal: return bright_ ? Brighter(s.base) : s.base;
    case ColorEffect::Button:
    {
        if (buttonWhite_) return kWhite;
        const TileDef* door = tiles.Find(s.door);
        return door ? DoorColor(door->color, buttonRed_) : kWhite;
    }
    case ColorEffect::Door:
        if (ctx.locks && !ctx.locks[s.lock - 1]) return kWhite;
        return DoorColor(s, doorRed_);
    case ColorEffect::Fade: return fadeColor_;
    case ColorEffect::EnemyTrail: return ctx.deathsThisLevel > 4 ? s.base : kWhite;
    }
    return kBlack;
}

// ColorS.getColorS. Locked switch doors used to fall through to grey while time stood still; they
// keep their own colour now.
Rgb Palette::Color(const Tiles& tiles, int code, const PaletteContext& ctx) const
{
    const TileDef* td = tiles.Find(code);
    if (ctx.timeStop > 1)
    {
        if (ctx.secretFinale && td)
        {
            if ((code >= Tile::EnemyTrail && code <= Tile::BeamWarn3) || code == Tile::Beam || code == Tile::DeathBlock)
                return td->color.base;
        }
        if (ctx.secretFinale && IsAttackCode(code)) return tiles.attack;
        if (td && td->hasTimestop) return Spec(tiles, td->timestop, ctx);
        return kBlack;
    }
    if (td) return Spec(tiles, td->color, ctx);
    if (IsAttackCode(code)) return tiles.attack;
    if (IsEnemyCode(code)) return tiles.enemyMarker;
    return tiles.unknown;
}
