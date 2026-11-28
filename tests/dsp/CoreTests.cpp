#include "ClipCurves.h"
#include "Oversampler.h"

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

double aliasMagnitude(unsigned factor)
{
    Oversampler sampler;
    sampler.prepare(factor, 64, 0.9, FilterPhase::linear);
    constexpr double pi = 3.14159265358979323846;
    const auto saturate = [](double sample)
    {
        return clip(sample, std::pow(10.0, -6.0 / 20.0), ClipMode::softClassic);
    };
    std::complex<double> bin = 0;
    for (int i = 0; i < 882; ++i)
    {
        const auto source = std::pow(10.0, -1.0 / 20.0)
                          * std::sin(2 * pi * 2000 * i / 44100);
        const auto output = sampler.process(source, saturate);
        if (i >= 441)
            bin += output * std::polar(1.0, -2 * pi * 18100 * i / 44100);
    }
    return std::abs(bin) * 2 / 441;
}

void checkOversampling()
{
    const auto identity = [](double sample) { return sample; };
    for (unsigned factor = 1; factor <= 256; factor *= 2)
    {
        Oversampler sampler;
        sampler.prepare(factor, 32, 0.9, FilterPhase::linear);
        const auto expected = factor == 1 ? 0u : 32u;
        expect(sampler.latencySamples() == expected, "Linear-phase reported latency");
        double peak = 0;
        unsigned peakAt = 0;
        for (unsigned i = 0; i < 80; ++i)
        {
            const auto value = std::abs(sampler.process(i == 0 ? 1.0 : 0.0, identity));
            if (value > peak)
            {
                peak = value;
                peakAt = i;
            }
        }
        expect(peak > 0.5 && peakAt == expected, "Impulse peak matches reported delay");
    }
    Oversampler minimum;
    minimum.prepare(16, 32, 0.9, FilterPhase::minimum);
    expect(minimum.latencySamples() == 0, "Minimum-phase nominal latency");
    double dc = 0;
    for (int i = 0; i < 128; ++i)
        dc = minimum.process(1.0, identity);
    expect(std::abs(dc - 1.0) < 1.0e-3, "Minimum-phase DC response");

    const auto alias1 = aliasMagnitude(1);
    const auto alias16 = aliasMagnitude(16);
    expect(alias1 > 1.0e-6, "1x produces a measurable 26 kHz foldback");
    expect(alias16 < alias1 * 0.01, "16x suppresses the 18.1 kHz alias by at least 40 dB");
    std::cout << "18.1 kHz alias magnitudes, 1x / 16x: " << alias1 << " / " << alias16 << '\n';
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
    checkOversampling();
    if (failures == 0)
        std::cout << "DSP checks passed\n";
    return failures == 0 ? 0 : 1;
}
