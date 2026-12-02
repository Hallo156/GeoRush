#include "audio/Sting.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
enum Wave { Sine, Triangle, Saw };

// Deterministic xorshift noise, as ProjektZ's synth: a given sting renders bit for bit the same.
struct Noise
{
    uint32_t s;
    explicit Noise(uint32_t seed) : s(seed ? seed : 0x1234567u) {}
    double Next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return double(s & 0xFFFFFF) / 0x7FFFFF - 1.0;
    }
};

double Osc(Wave w, double ph)
{
    const double f = ph - std::floor(ph);
    switch (w)
    {
    case Sine: return std::sin(ph * 6.283185307179586);
    case Triangle: return f < 0.5 ? 4 * f - 1 : 3 - 4 * f;
    default: return 2 * f - 1;
    }
}

double Note(double semisFromA4) { return 440.0 * std::pow(2.0, semisFromA4 / 12.0); }

// One enveloped tone, swept exponentially from f0 to f1, mixed into buf from `start`: a linear attack, an
// exponential tail, a short fade against a click at its end; `lp` in (0, 1) a one-pole low pass.
void Tone(std::vector<double>& buf, int rate, int start, Wave w, double f0, double f1, double sec, double attack, double gain,
          double noiseMix, uint32_t seed, double lp = 0)
{
    const int n = int(sec * rate);
    if (n <= 1) return;
    const int atk = std::max(1, int(attack * rate)), fade = std::min(96, n / 4);
    Noise mod(seed * 2654435761u + 1u);
    double ph = 0, low = 0;
    const double lr = std::log(std::max(1e-4, f1 / f0));
    for (int i = 0; i < n && size_t(start + i) < buf.size(); ++i)
    {
        const double t = double(i) / n, freq = f1 != f0 ? f0 * std::exp(lr * t) : f0;
        ph += freq / rate;
        double env = i < atk ? double(i) / atk : std::exp(-4.2 * double(i - atk) / double(n - atk));
        if (i >= n - fade) env *= double(n - i) / fade;
        double v = Osc(w, ph);
        if (noiseMix > 0) v = v * (1 - noiseMix) + mod.Next() * noiseMix;
        if (lp > 0 && lp < 1)
        {
            low += (v - low) * lp;
            v = low;
        }
        buf[size_t(start + i)] += v * env * gain;
    }
}
}  // namespace

namespace Sting
{
// ProjektZ's SFX_LOGO, note for note: a sustained low ground, a filtered fifth rising (220 -> 330 Hz) over
// kRiseMs, and once that is spent the open bell stack (a fifth, an octave and its fifth above) from
// kBellMs, all under a feedback echo; soft-clipped into 16 bits. Only the level is set for this game:
// as loud as the menu's music (Music1), measured.
WavData Render(int rate)
{
    const int n = int(kLengthMs / 1000.0 * rate), bell = int(kBellMs / 1000.0 * rate);
    const double rise = kRiseMs / 1000.0;
    std::vector<double> b(size_t(n), 0.0);
    const uint32_t sd = 0x9E3779B9u ^ (20u * 2246822519u);  // ProjektZ's seed for its SFX_LOGO (20)
    Tone(b, rate, 0, Sine, Note(-24), Note(-24), 1.90, 0.55, 0.27, 0.00, sd);
    Tone(b, rate, 0, Saw, Note(-12), Note(-5), rise, 0.45, 0.15, 0.03, sd + 1, 0.30);
    Tone(b, rate, 0, Saw, Note(-12) * 1.004, Note(-5) * 1.004, rise, 0.45, 0.11, 0.03, sd + 2, 0.30);
    Tone(b, rate, bell, Sine, Note(7), Note(7), 1.00, 0.03, 0.165, 0.00, sd + 3, 0.45);
    Tone(b, rate, bell, Triangle, Note(12), Note(12), 1.00, 0.03, 0.110, 0.00, sd + 4, 0.55);
    Tone(b, rate, bell, Sine, Note(19), Note(19), 0.85, 0.03, 0.077, 0.00, sd + 5, 0.60);
    const int d = int(0.16 * rate);
    for (int i = d; i < n; ++i) b[size_t(i)] += b[size_t(i - d)] * 0.32;
    const int fade = std::min(n / 8, int(0.006 * rate));  // the echo's tail lands on zero
    for (int i = 0; i < fade; ++i) b[size_t(n - 1 - i)] *= double(i) / fade;
    WavData w;
    w.channels = 2;
    w.rate = rate;
    w.samples.resize(size_t(n) * 2);
    constexpr double kLevel = 0.67;  // ProjektZ plays it near full scale; here as loud (RMS) as Music1
    for (int i = 0; i < n; ++i)
    {
        const int s = int(std::lround(std::tanh(b[size_t(i)] * 1.15) * 30000.0 * kLevel));
        w.samples[size_t(i) * 2] = w.samples[size_t(i) * 2 + 1] = int16_t(std::clamp(s, -32768, 32767));
    }
    return w;
}
}  // namespace Sting
