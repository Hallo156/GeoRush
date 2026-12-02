// The Einspiel's clock (view/Splash) and its sound (audio/Sting): the card fades in over the sting's rise,
// the stack jumps onto the bell and fans out from it, a light comes up behind; the sting is ProjektZ's,
// its bell struck once the rise is spent. And the sound plays once (MusicTrack without its loop).
#include "Test.h"
#include "audio/Music.h"
#include "audio/Sting.h"
#include "view/Splash.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
double Rms(const WavData& w, double fromMs, double toMs)
{
    const size_t a = size_t(fromMs / 1000.0 * w.rate), b = size_t(toMs / 1000.0 * w.rate);
    double sum = 0;
    for (size_t f = a; f < b; ++f) sum += double(w.samples[f * 2]) * double(w.samples[f * 2]);
    return std::sqrt(sum / double(b - a));
}
}  // namespace

TEST(splash_fades_in_over_the_rise_and_out_at_its_end)
{
    CHECK_EQ(Splash::At(0).alpha, 0.0f);
    const float half = Splash::At(Sting::kRiseMs / 2).alpha;
    CHECK(half > 0.45f && half < 0.55f);
    CHECK_EQ(Splash::At(Sting::kRiseMs).alpha, 1.0f);
    CHECK_EQ(Splash::At(Splash::kMs - Splash::kOutMs).alpha, 1.0f);
    CHECK(Splash::At(Splash::kMs - Splash::kOutMs / 2).alpha < 0.55f);
    CHECK_EQ(Splash::At(Splash::kMs).alpha, 0.0f);
}

TEST(splash_lies_stacked_until_the_bell_then_fans_out_and_lights_up)
{
    CHECK_EQ(Splash::At(Sting::kBellMs - 1).spread, 0.0f);
    CHECK_EQ(Splash::At(Sting::kBellMs - 1).lit, 0.0f);
    CHECK(Splash::At(Sting::kBellMs + 100).spread > 0.4f);  // struck, then settling: fast first
    CHECK_EQ(Splash::At(Sting::kBellMs + Splash::kSpreadMs).spread, 1.0f);
    CHECK_EQ(Splash::At(Sting::kBellMs + Splash::kLightMs).lit, 1.0f);
    CHECK_EQ(Splash::At(Splash::kMs - 10).spread, 1.0f);  // it leaves fanned out, it does not fold up
}

TEST(splash_jumps_onto_the_bell)
{
    CHECK_EQ(Splash::At(Sting::kBellMs - Splash::kPopMs - 1).bump, 1.0f);
    CHECK(std::fabs(Splash::At(Sting::kBellMs).bump - Splash::kPopK) < 1e-4f);
    CHECK(Splash::At(Sting::kBellMs - 50).bump < Splash::At(Sting::kBellMs).bump);
    CHECK(Splash::At(Sting::kBellMs + 50).bump < Splash::At(Sting::kBellMs).bump);
    CHECK_EQ(Splash::At(Sting::kBellMs + Splash::kSpreadMs).bump, 1.0f);
}

TEST(sting_is_stereo_as_long_as_its_tail_and_the_same_every_time)
{
    const WavData w = Sting::Render(44100);
    CHECK_EQ(w.channels, 2);
    CHECK_EQ(w.rate, 44100);
    CHECK_EQ(w.Frames(), size_t(Sting::kLengthMs / 1000.0 * 44100));
    CHECK(w.samples == Sting::Render(44100).samples);
    CHECK(Sting::kLengthMs < Splash::kMs - Splash::kOutMs);  // spent before the card leaves
}

TEST(sting_strikes_the_bell_once_the_rise_is_spent)
{
    const WavData w = Sting::Render(44100);
    if (w.Frames() < size_t(2 * 44100)) { CHECK(false); return; }
    CHECK(Rms(w, 300, 900) > 1500);                                        // the rise is heard
    CHECK(Rms(w, Sting::kBellMs - 80, Sting::kBellMs) * 1.5 < Rms(w, Sting::kBellMs, Sting::kBellMs + 120));  // the bell lands
    int peak = 0;
    for (int16_t s : w.samples) peak = std::max(peak, std::abs(int(s)));
    CHECK(peak < 32000);                                                   // inside full scale
    CHECK_EQ(int(w.samples[w.samples.size() - 1]), 0);                     // and silent at its end
    CHECK(w.samples[0] == w.samples[1]);                                   // both channels alike
}

TEST(music_once_plays_to_its_end_and_falls_silent)
{
    WavData d;
    d.channels = 1;
    d.rate = 10;
    d.samples = {1000, 2000, 3000};
    MusicTrack t;
    t.Set(std::move(d), false);
    t.SetVolume(50);
    CHECK(!t.Done());
    int16_t out[5 * 2];
    t.Mix(out, 5, 2);
    const int16_t want[5] = {500, 1000, 1500, 0, 0};
    for (int f = 0; f < 5; ++f) CHECK_EQ(int(out[f * 2]), int(want[f]));
    CHECK(t.Done());
}
