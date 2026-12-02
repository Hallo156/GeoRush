#include "Music.h"

#include <algorithm>
#include <cstring>

namespace
{
uint32_t U32(const std::vector<uint8_t>& b, size_t p)
{
    return uint32_t(b[p]) | uint32_t(b[p + 1]) << 8 | uint32_t(b[p + 2]) << 16 | uint32_t(b[p + 3]) << 24;
}
uint16_t U16(const std::vector<uint8_t>& b, size_t p) { return uint16_t(b[p] | b[p + 1] << 8); }
}  // namespace

bool ParseWav(const std::vector<uint8_t>& b, WavData& out, std::string& error)
{
    out = WavData();
    if (b.size() < 12 || std::memcmp(&b[0], "RIFF", 4) != 0 || std::memcmp(&b[8], "WAVE", 4) != 0)
    {
        error = "not a RIFF/WAVE file";
        return false;
    }
    bool haveFmt = false;
    int bits = 0;
    size_t p = 12;
    while (p + 8 <= b.size())
    {
        const uint32_t size = U32(b, p + 4);
        const size_t body = p + 8;
        if (body + size > b.size() && std::memcmp(&b[p], "data", 4) != 0)
        {
            error = "a chunk runs past the end of the file";
            return false;
        }
        if (std::memcmp(&b[p], "fmt ", 4) == 0 && size >= 16)
        {
            uint16_t tag = U16(b, body);
            out.channels = U16(b, body + 2);
            out.rate = int(U32(b, body + 4));
            bits = U16(b, body + 14);
            if (tag == 0xFFFE && size >= 40) tag = U16(b, body + 24);  // the sub-format's first two bytes
            if (tag != 1)
            {
                error = "only PCM audio is supported";
                return false;
            }
            haveFmt = true;
        }
        else if (std::memcmp(&b[p], "data", 4) == 0)
        {
            if (!haveFmt) { error = "data before fmt"; return false; }
            if (bits != 16 || out.channels < 1 || out.channels > 2) { error = "only 16-bit mono or stereo is supported"; return false; }
            const size_t bytes = std::min<size_t>(size, b.size() - body) & ~size_t(out.channels * 2 - 1);
            out.samples.resize(bytes / 2);
            std::memcpy(out.samples.data(), &b[body], bytes);
            return true;
        }
        p = body + size + (size & 1);
    }
    error = "no data chunk";
    return false;
}

void MusicTrack::Set(WavData&& data, bool loop)
{
    data_ = std::move(data);
    pos_ = 0;
    loop_ = loop;
}

void MusicTrack::SetVolume(float percent)
{
    float v = percent / 100.0f;
    if (v >= 1.0f) v = 0.99f;
    if (v <= 0.0f) v = 0.01f;
    gain_ = v;
}

void MusicTrack::SkipForward(double seconds)
{
    const size_t frames = data_.Frames();
    if (!frames) return;
    pos_ = loop_ ? (pos_ + size_t(seconds * data_.rate)) % frames : std::min(frames, pos_ + size_t(seconds * data_.rate));
}

void MusicTrack::Mix(int16_t* out, int frames, int channels)
{
    const size_t total = data_.Frames();
    if (!total)
    {
        std::memset(out, 0, size_t(frames) * size_t(channels) * sizeof(int16_t));
        return;
    }
    const int src = data_.channels;
    for (int f = 0; f < frames; ++f)
    {
        if (pos_ >= total)  // played once: silence from here
        {
            for (int c = 0; c < channels; ++c) out[f * channels + c] = 0;
            continue;
        }
        const int16_t* in = &data_.samples[pos_ * size_t(src)];
        for (int c = 0; c < channels; ++c)
        {
            const int s = in[c < src ? c : src - 1];
            out[f * channels + c] = int16_t(std::clamp(int(s * gain_), -32768, 32767));
        }
        if (++pos_ == total && loop_) pos_ = 0;
    }
}
