// The music output: a waveOut thread that plays one looping track. Without an audio device every
// call is a silent no-op, so the game runs anyway (the original crashed at start in that case).
#pragma once
#include "audio/Music.h"

#include <string>

namespace Audio
{
void Init();
void Shutdown();
bool Play(const std::wstring& path);  // loads and loops the file; the previous track is freed
void PlayOnce(WavData&& sound);       // plays it once, then silence (the Einspiel's sting)
void Stop();
void SetVolume(float percent);        // 0..100
void SkipForward(double seconds);
bool Available();
}  // namespace Audio
