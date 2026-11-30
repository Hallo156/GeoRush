// Bit-exact java.util.Random. The original drew its random attack positions and enemy animation
// choices from java.util.Random; with the same generator and the same seed the port makes the same
// choices, which is what lets the reference runs from the Java original check the port tick for tick.
#pragma once
#include <cstdint>

class JavaRandom
{
public:
    explicit JavaRandom(int64_t seed = 0) { SetSeed(seed); }

    void SetSeed(int64_t seed) { state_ = (uint64_t(seed) ^ kMultiplier) & kMask; }

    int32_t Next(int bits)
    {
        state_ = (state_ * kMultiplier + 0xBULL) & kMask;
        return int32_t(uint32_t(state_ >> (48 - bits)));
    }

    int32_t NextInt() { return Next(32); }

    // Random.nextInt(bound): uniform in [0, bound). bound must be positive.
    int32_t NextInt(int32_t bound)
    {
        int32_t r = Next(31);
        const int32_t m = bound - 1;
        if ((bound & m) == 0) return int32_t((int64_t(bound) * int64_t(r)) >> 31);
        // Java's loop condition relies on int overflow: "u - r + m < 0" means the sum left int range.
        for (int32_t u = r; int64_t(u) - (r = u % bound) + m > INT32_MAX; u = Next(31)) {}
        return r;
    }

    // Random.nextInt(origin, bound) from Java 17 on (RandomSupport.boundedNextInt): uniform in [origin, bound).
    int32_t NextInt(int32_t origin, int32_t bound)
    {
        int32_t r = NextInt();
        if (origin >= bound) return r;
        const int64_t span = int64_t(bound) - int64_t(origin);
        if (span > INT32_MAX)
        {
            while (r < origin || r >= bound) r = NextInt();
            return r;
        }
        const int32_t n = int32_t(span), m = n - 1;
        if ((n & m) == 0) return (r & m) + origin;
        for (int32_t u = int32_t(uint32_t(r) >> 1); int64_t(u) + m - (r = u % n) > INT32_MAX;
             u = int32_t(uint32_t(NextInt()) >> 1)) {}
        return r + origin;
    }

private:
    static constexpr uint64_t kMultiplier = 0x5DEECE66DULL;
    static constexpr uint64_t kMask = (1ULL << 48) - 1;
    uint64_t state_ = 0;
};
