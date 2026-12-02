// The Einspiel's sound: PorismDIMs Studios' opening sting as ProjektZ makes it (its src/audio/Synth.cpp,
// SFX_LOGO): a low ground, a filtered rise of a fifth, an open bell stack once the rise is spent, an echo.
// For now (DEV, survey round 24): it will likely change once the game's sound as a whole is reworked.
#pragma once
#include "audio/Music.h"

namespace Sting
{
constexpr double kRiseMs = 1150;    // the rise (220 -> 330 Hz) ends here...
constexpr double kBellMs = 1250;    // ...and the bell strikes here: the picture lands on both
constexpr double kLengthMs = 2400;  // spent before the card starts to leave

// Stereo, 16 bit, `rate` frames a second, kLengthMs long; the same every time.
WavData Render(int rate = 44100);
}  // namespace Sting
