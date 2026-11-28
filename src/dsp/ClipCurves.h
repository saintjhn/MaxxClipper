#pragma once

#include <algorithm>
#include <cmath>

namespace maxxclipper::dsp
{
enum class ClipMode { softClassic, softPro, hard };

class ClipCurve
{
public:
    ClipCurve(double threshold, ClipMode selectedMode, double softMix = 1.0,
              double amount = 0.5) noexcept
        : level(std::max(threshold, 1.0e-12)),
          mode(selectedMode),
          mix(std::clamp(softMix, 0.0, 1.0)),
          knee(mode == ClipMode::softPro
                   ? level * std::pow(10.0, -24.0 * std::clamp(amount, 0.25, 1.0) / 20.0)
                   : level)
    {
    }

    double operator()(double input) const noexcept
    {
        const auto hard = std::clamp(input, -level, level);
        if (mode == ClipMode::hard || mix == 0)
            return hard;

        double soft = input;
        if (mode == ClipMode::softClassic)
        {
            constexpr double tanhOne = 0.7615941559557649;
            soft = level * std::tanh(input / level) / tanhOne;
        }
        else if (const auto magnitude = std::abs(input); magnitude > knee)
        {
            soft = std::copysign(std::min(level, std::sqrt(knee * magnitude)), input);
        }
        return hard + mix * (soft - hard);
    }

private:
    double level;
    ClipMode mode;
    double mix, knee;
};

inline double clip(double input, double level, ClipMode mode,
                   double softMix = 1.0, double amount = 0.5) noexcept
{
    return ClipCurve(level, mode, softMix, amount)(input);
}
}
