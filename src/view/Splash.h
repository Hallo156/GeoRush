// The Einspiel: PorismDIMs Studios' mark before the menu, as ProjektZ opens with it (survey rounds 24,
// 25). Here only its clock: where the card stands `el` ms in. It lands on the sting's two beats
// (audio/Sting.h), so moving the sound moves the picture. Drawn by DrawSplash (game_windows.inl).
#pragma once
#include "audio/Sting.h"

namespace Splash
{
constexpr double kMs = 3500;       // the card: in over the rise, standing, out over kOutMs
constexpr double kOutMs = 540;     // how long it takes to leave
constexpr double kLightMs = 300;   // the light behind it comes up from the bell
constexpr double kSpreadMs = 360;  // the panels fan out from the bell
constexpr double kPopMs = 100;     // the stack grows over this long, ending on the bell...
constexpr float kPopK = 1.12f;     // ...to this much bigger

struct Motion
{
    float alpha = 0;   // 0 the ground alone .. 1 the card in full
    float lit = 0;     // the light behind the mark, 0..1
    float spread = 0;  // 0 the three panels stacked on the front one .. 1 fanned out
    float bump = 1;    // how much bigger the mark is than drawn (the jump on the bell)
};

Motion At(double el);
}  // namespace Splash
