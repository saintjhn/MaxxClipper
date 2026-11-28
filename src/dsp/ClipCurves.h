#pragma once

#include <algorithm>
#include <cmath>

namespace maxxclipper::dsp
{
enum class ClipMode { softClassic, softPro, hard };

inline double clip(double input, double level, ClipMode mode,
                   double softMix = 1.0, double amount = 0.5) noexcept
{
    level = std::max(level, 1.0e-12);
    const auto hard = std::clamp(input, -level, level);
    if (mode == ClipMode::hard || softMix <= 0)
        return hard;

    double soft = input;
    if (mode == ClipMode::softClassic)
    {
        constexpr double tanhOne = 0.7615941559557649;
        soft = level * std::tanh(input / level) / tanhOne;
    }
    else
    {
        const auto widthDb = 24.0 * std::clamp(amount, 0.25, 1.0);
        const auto knee = level * std::pow(10.0, -widthDb / 20.0);
        const auto magnitude = std::abs(input);
        if (magnitude > knee)
            soft = std::copysign(std::min(level, std::sqrt(knee * magnitude)), input);
    }
    return hard + std::clamp(softMix, 0.0, 1.0) * (soft - hard);
}
}
