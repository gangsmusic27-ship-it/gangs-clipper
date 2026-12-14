#pragma once

#include <algorithm>
#include <cmath>

namespace gangs
{
inline constexpr float defaultThresholdDb = -2.14f;

// The reference knob has 127 nonzero positions in units of 1/128 full scale.
inline float thresholdFromDb (float db) noexcept
{
    const auto steps = std::lround (128.0f * std::pow (10.0f, db / 20.0f));
    return static_cast<float> (std::clamp (steps, 1L, 127L)) / 128.0f;
}

// Static, odd-symmetric response. expm1 preserves accuracy close to the knee.
inline float softClip (float input, float threshold) noexcept
{
    const auto magnitude = std::abs (input);

    if (magnitude <= threshold)
        return input;

    const auto headroom = 1.0f - threshold;
    const auto clipped = threshold - headroom * std::expm1 ((threshold - magnitude) / headroom);
    return std::copysign (clipped, input);
}
}
