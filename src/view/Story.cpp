// The figure of the story: the player's cube as a square jelly in a mood (DEV's choice, survey rounds 16
// to 20). Pure: a pose is a function of the mood and the time in its cycle; every cycle repeats without
// a seam.
#include "Look.h"

#include <cmath>

namespace
{
constexpr float kPi = 3.14159265f;

// The front, from the cube standing still: squashed or stretched about its bottom middle (`sx`, `sy`).
void Body(Pose& p, float sx, float sy)
{
    const float bx[4] = {-0.5f, 0.5f, 0.5f, -0.5f}, by[4] = {-1, -1, 0, 0};
    for (int i = 0; i < 4; ++i)
    {
        p.cx[i] = 0.5f + bx[i] * sx;
        p.cy[i] = 1 + by[i] * sy;
    }
}
}  // namespace

double PoseCycleMs(Mood mood)
{
    switch (mood)
    {
    case Mood::Elan: return 1800;
    case Mood::Plot: return 2600;
    case Mood::Ask: return 2400;
    default: return 2400;
    }
}

Pose PoseAt(Mood mood, double ms)
{
    Pose p;
    const double period = PoseCycleMs(mood);
    const float u = float(std::fmod(ms < 0 ? 0 : ms, period) / period);  // 0..1 over one cycle
    const float wave = std::sin(u * 2 * kPi);
    switch (mood)
    {
    case Mood::Normal:
        // Breathing, a blink now and then.
        Body(p, 1 - 0.03f * wave, 1 + 0.04f * wave);
        p.lookX = -0.3f + 0.15f * std::sin(u * 2 * kPi + 1);  // towards its words
        p.open = std::fabs(u - 0.62f) < 0.03f ? 0.1f : 1.0f;
        break;
    case Mood::Elan:
        // Stretching up and looking up at a slant: the chin forward (its back top edge lower), its front
        // rolling back at the bottom and at the top; sparks flying off it.
        Body(p, 0.9f - 0.02f * wave, 1.14f + 0.05f * wave);
        p.lookY = -0.9f;
        p.backDrop = 0.15f;
        p.frontBack = 0.8f;
        p.frontCurve = 3;
        p.frontTop = 0.6f;
        p.sparks = 5;
        p.sparkT = u;
        p.glow = 0.3f + 0.15f * wave;
        break;
    case Mood::Plot:
        // Crouched low, a narrow visor looking down, darker.
        Body(p, 1.12f + 0.02f * wave, 0.84f - 0.02f * wave);
        p.lookY = 0.8f;
        p.slit = 1;
        p.lookX = -0.45f + 0.1f * wave;
        p.tint = -0.35f;
        break;
    case Mood::Ask:
        // One top corner pulled up, the visor up and aside, dots coming one by one.
        Body(p, 1, 1);
        p.cy[0] -= 0.2f + 0.04f * wave;
        p.cy[1] += 0.03f;
        p.lookX = 0.45f;
        p.lookY = -0.65f;
        p.dots = int(u * 4.0f) % 4;
        break;
    }
    return p;
}
