// Music playback without a device: reads a WAV file, loops it, applies the volume and skips ahead.
// The platform's waveOut thread asks Mix for every buffer.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct WavData
{
    int channels = 0, rate = 0;
    std::vector<int16_t> samples;  // interleaved frames
    size_t Frames() const { return channels ? samples.size() / size_t(channels) : 0; }
};

// 16-bit PCM in a RIFF/WAVE file, plain or WAVE_FORMAT_EXTENSIBLE, other chunks (JUNK, LIST) skipped.
bool ParseWav(const std::vector<uint8_t>& bytes, WavData& out, std::string& error);

class MusicTrack
{
public:
    // `loop` false: played once, then silence (Done).
    void Set(WavData&& data, bool loop = true);
    void Clear() { data_ = WavData(); pos_ = 0; loop_ = true; }
    bool Done() const { return !loop_ && pos_ >= data_.Frames(); }
    bool Empty() const { return data_.Frames() == 0; }
    int Channels() const { return data_.channels; }
    int Rate() const { return data_.rate; }
    size_t Position() const { return pos_; }

    // 0..100 like the original's slider: the gain is volume/100, kept inside 0.01..0.99 as it was.
    void SetVolume(float percent);
    float Gain() const { return gain_; }

    // Moves ahead by `seconds`; past the end it carries on from the start.
    void SkipForward(double seconds);

    // Fills `frames` frames of `channels` channels; loops the track, silence without one.
    void Mix(int16_t* out, int frames, int channels);

private:
    WavData data_;
    size_t pos_ = 0;
    bool loop_ = true;
    float gain_ = 0.5f;
};
