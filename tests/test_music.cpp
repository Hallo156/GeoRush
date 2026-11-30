// The music without a device: the WAV reader (the shipped files are WAVE_FORMAT_EXTENSIBLE with a
// JUNK chunk), the loop, the volume and the skip ahead on a sideways step.
#include "Test.h"
#include "audio/Music.h"

#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
void Put16(std::vector<uint8_t>& b, int v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }
void Put32(std::vector<uint8_t>& b, uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (i * 8))); }
void PutTag(std::vector<uint8_t>& b, const char* t) { b.insert(b.end(), t, t + 4); }

// A WAV file of `samples` (interleaved) with a JUNK chunk first, optionally in the extensible format.
std::vector<uint8_t> MakeWav(int channels, int rate, const std::vector<int16_t>& samples, bool extensible, int bits = 16)
{
    std::vector<uint8_t> fmt;
    Put16(fmt, extensible ? 0xFFFE : 1);
    Put16(fmt, channels);
    Put32(fmt, uint32_t(rate));
    Put32(fmt, uint32_t(rate * channels * bits / 8));
    Put16(fmt, channels * bits / 8);
    Put16(fmt, bits);
    if (extensible)
    {
        Put16(fmt, 22);
        Put16(fmt, bits);
        Put32(fmt, 3);
        Put16(fmt, 1);  // KSDATAFORMAT_SUBTYPE_PCM: 00000001-0000-0010-8000-00aa00389b71
        const uint8_t rest[14] = {0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71};
        fmt.insert(fmt.end(), rest, rest + 14);
    }
    std::vector<uint8_t> body;
    PutTag(body, "WAVE");
    PutTag(body, "JUNK");
    Put32(body, 6);
    for (int i = 0; i < 6; ++i) body.push_back(0);
    PutTag(body, "fmt ");
    Put32(body, uint32_t(fmt.size()));
    body.insert(body.end(), fmt.begin(), fmt.end());
    PutTag(body, "data");
    Put32(body, uint32_t(samples.size() * 2));
    for (int16_t s : samples) Put16(body, s);
    std::vector<uint8_t> file;
    PutTag(file, "RIFF");
    Put32(file, uint32_t(body.size()));
    file.insert(file.end(), body.begin(), body.end());
    return file;
}

WavData Mono(int rate, std::vector<int16_t> samples)
{
    WavData w;
    w.channels = 1;
    w.rate = rate;
    w.samples = std::move(samples);
    return w;
}
}  // namespace

TEST(music_reads_the_shipped_tracks)
{
    for (const char* name : {"Music1.wav", "Music5.wav"})
    {
        std::ifstream f(RepoPath("data/music/") + name, std::ios::binary);
        CHECK(f.good());
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        WavData w;
        std::string error;
        CHECK(ParseWav(bytes, w, error));
        CHECK_EQ(error, std::string());
        CHECK_EQ(w.channels, 2);
        CHECK_EQ(w.rate, 48000);
        CHECK(w.Frames() > size_t(48000));
    }
}

TEST(music_reads_plain_and_extensible_wavs_past_a_junk_chunk)
{
    const std::vector<int16_t> s = {1, -1, 300, -300, 32767, -32768};
    for (bool ext : {false, true})
    {
        WavData w;
        std::string error;
        CHECK(ParseWav(MakeWav(2, 44100, s, ext), w, error));
        CHECK_EQ(w.channels, 2);
        CHECK_EQ(w.rate, 44100);
        CHECK_EQ(int(w.Frames()), 3);
        CHECK(w.samples == s);
    }
}

TEST(music_refuses_what_it_cannot_play)
{
    WavData w;
    std::string error;
    CHECK(!ParseWav(MakeWav(1, 8000, {0, 0}, false, 8), w, error));
    CHECK(!error.empty());
    error.clear();
    std::vector<uint8_t> cut = MakeWav(1, 8000, {1, 2, 3}, false);
    cut.resize(20);
    CHECK(!ParseWav(cut, w, error));
    CHECK(!error.empty());
    error.clear();
    CHECK(!ParseWav({'n', 'o', 'p', 'e'}, w, error));
    CHECK(!error.empty());
}

TEST(music_loops_and_applies_the_volume)
{
    MusicTrack t;
    t.Set(Mono(10, {1000, -1000, 2000}));
    t.SetVolume(50);
    int16_t out[8 * 2];
    t.Mix(out, 8, 2);
    const int16_t want[8] = {500, -500, 1000, 500, -500, 1000, 500, -500};
    for (int f = 0; f < 8; ++f)
    {
        CHECK_EQ(int(out[f * 2]), int(want[f]));
        CHECK_EQ(int(out[f * 2 + 1]), int(want[f]));  // a mono track fills both channels
    }
    t.SetVolume(0);
    CHECK(t.Gain() > 0.009f && t.Gain() < 0.011f);
    t.SetVolume(100);
    CHECK(t.Gain() > 0.989f && t.Gain() < 0.991f);
}

TEST(music_skips_ahead_and_wraps_at_the_end)
{
    MusicTrack t;
    t.Set(Mono(100, std::vector<int16_t>(250, 0)));  // 2.5 seconds
    CHECK_EQ(int(t.Position()), 0);
    t.SkipForward(1.0);
    CHECK_EQ(int(t.Position()), 100);
    t.SkipForward(1.0);
    CHECK_EQ(int(t.Position()), 200);
    t.SkipForward(1.0);  // past the end: on from the start
    CHECK_EQ(int(t.Position()), 50);
    MusicTrack empty;
    empty.SkipForward(1.0);
    int16_t out[4] = {7, 7, 7, 7};
    empty.Mix(out, 2, 2);
    for (int16_t v : out) CHECK_EQ(int(v), 0);
}
