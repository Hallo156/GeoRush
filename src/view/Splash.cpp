#include "view/Splash.h"

#include <algorithm>

namespace Splash
{
// As ProjektZ's RenderSplash: in over the rise and out over kOutMs, both in milliseconds so the card's
// length only decides how long the finished mark stands; the light and the fan from the bell, the fan
// eased out (struck, then settling); the stack grows over the kPopMs before the bell and comes back
// down as the panels travel. Nothing folds up again while the card leaves.
Motion At(double el)
{
    Motion m;
    const double outAt = kMs - kOutMs;
    const double in = el < Sting::kRiseMs ? el / Sting::kRiseMs : el > outAt ? (kMs - el) / kOutMs : 1.0;
    m.alpha = std::clamp(float(in), 0.0f, 1.0f);
    if (el >= Sting::kBellMs)
    {
        const float u = std::min(1.0f, float((el - Sting::kBellMs) / kLightMs));
        m.lit = u * u * (3 - 2 * u);
        const float v = std::min(1.0f, float((el - Sting::kBellMs) / kSpreadMs));
        m.spread = 1 - (1 - v) * (1 - v);
    }
    const double popAt = Sting::kBellMs - kPopMs;
    if (el >= popAt)
    {
        const float g = float((el - popAt) / kPopMs);
        m.bump = g < 1 ? 1 + (kPopK - 1) * (1 - (1 - g) * (1 - g)) : 1 + (kPopK - 1) * (1 - m.spread);
    }
    return m;
}
}  // namespace Splash
