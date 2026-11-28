#include "ClipCurves.h"

#include <cmath>
#include <iostream>

using namespace maxxclipper::dsp;

namespace
{
int failures = 0;

void expect(bool condition, const char* description)
{
    if (!condition)
    {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}
}

int main()
{
    constexpr double level = 0.5;
    expect(clip(level, level, ClipMode::softClassic) == level, "Classic threshold");
    expect(clip(-level, level, ClipMode::softClassic) == -level, "Classic symmetry");
    expect(clip(0.02, level, ClipMode::softPro) == 0.02, "Pro below knee");
    const auto knee = level * std::pow(10.0, -12.0 / 20.0);
    expect(std::abs(clip(level, level, ClipMode::softPro) / knee
                    - std::pow(10.0, 6.0 / 20.0)) < 1.0e-12, "Pro maps 12 dB into 6 dB");
    expect(clip(4.0, level, ClipMode::hard) == level, "Hard positive limit");
    expect(clip(-4.0, level, ClipMode::hard) == -level, "Hard negative limit");
    expect(clip(4.0, level, ClipMode::softClassic, 0.0) == level, "Zero soft mix");
    if (failures == 0)
        std::cout << "Clip curve checks passed\n";
    return failures == 0 ? 0 : 1;
}
