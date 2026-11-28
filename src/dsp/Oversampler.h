#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <map>
#include <tuple>
#include <vector>

namespace maxxclipper::dsp
{
enum class FilterPhase { linear, minimum };

class Oversampler
{
public:
    using KernelCache = std::map<std::tuple<unsigned, double, FilterPhase>, std::vector<double>>;

    // Prepare on a non-realtime thread. cutoff is a fraction of host Nyquist.
    void prepare(unsigned requestedFactor, unsigned order, double cutoff, FilterPhase phase,
                 KernelCache* cache = nullptr)
    {
        stages = 0;
        for (auto factor = std::clamp(requestedFactor, 1u, 256u); factor > 1; factor >>= 1)
            ++stages;
        order = std::clamp(order, 16u, 128u);
        order += order % 2;
        latency = stages != 0 && phase == FilterPhase::linear ? order : 0;
        for (unsigned index = 0; index < stages; ++index)
        {
            // Doubling the final stage order makes summed roundtrip group delay
            // exactly order host samples for every factor above unity.
            const auto stageOrder = index + 1 == stages ? 2 * order : order;
            const auto frequency = index == 0 ? 0.25 * std::clamp(cutoff, 0.5, 0.98) : 0.225;
            const auto design = [=]
            {
                auto kernel = lowpass(stageOrder, frequency);
                if (phase == FilterPhase::minimum)
                    makeMinimumPhase(kernel);
                return kernel;
            };
            if (cache != nullptr)
            {
                const auto key = std::make_tuple(stageOrder, frequency, phase);
                auto [entry, inserted] = cache->try_emplace(key);
                if (inserted)
                    entry->second = design();
                filters[index].prepare(entry->second);
            }
            else
                filters[index].prepare(design());
        }
    }

    unsigned latencySamples() const noexcept { return latency; }

    void reset() noexcept
    {
        for (unsigned index = 0; index < stages; ++index)
            filters[index].reset();
    }

    template <typename Clip>
    double process(double sample, const Clip& clip) noexcept
    {
        return processStage(0, sample, clip);
    }

private:
    static constexpr double pi = 3.14159265358979323846;

    struct History
    {
        std::vector<double> samples;
        std::size_t head = 0;

        void push(double sample) noexcept
        {
            head = head == 0 ? samples.size() - 1 : head - 1;
            samples[head] = sample;
        }

        double dot(const std::vector<double>& taps) const noexcept
        {
            auto pos = head;
            double sum = 0;
            for (double tap : taps)
            {
                sum += tap * samples[pos];
                if (++pos == samples.size())
                    pos = 0;
            }
            return sum;
        }

        void reset() noexcept
        {
            std::fill(samples.begin(), samples.end(), 0.0);
            head = 0;
        }
    };

    struct Stage
    {
        History up, down;
        std::array<std::vector<double>, 2> interpolator;
        std::vector<double> decimator;

        void prepare(const std::vector<double>& kernel)
        {
            decimator = kernel;
            for (auto& branch : interpolator)
                branch.clear();
            for (std::size_t i = 0; i < kernel.size(); ++i)
                interpolator[i % 2].push_back(2 * kernel[i]);
            up.samples.assign(interpolator[0].size(), 0);
            down.samples.assign(kernel.size(), 0);
            reset();
        }

        void reset() noexcept
        {
            up.reset();
            down.reset();
        }
    };

    template <typename Clip>
    double processStage(unsigned index, double sample, const Clip& clip) noexcept
    {
        if (index == stages)
            return clip(sample);

        auto& filter = filters[index];
        filter.up.push(sample);
        filter.down.push(processStage(index + 1, filter.up.dot(filter.interpolator[0]), clip));
        const auto output = filter.down.dot(filter.decimator);
        filter.down.push(processStage(index + 1, filter.up.dot(filter.interpolator[1]), clip));
        return output;
    }

    static void normalize(std::vector<double>& kernel)
    {
        double sum = 0;
        for (double tap : kernel)
            sum += tap;
        for (auto& tap : kernel)
            tap /= sum;
    }

    static std::vector<double> lowpass(unsigned order, double cutoff)
    {
        std::vector<double> kernel(order + 1);
        for (unsigned i = 0; i <= order; ++i)
        {
            const auto n = static_cast<double>(i) - order / 2.0;
            const auto angle = 2 * pi * i / order;
            const auto window = 0.42 - 0.5 * std::cos(angle) + 0.08 * std::cos(2 * angle);
            kernel[i] = window * (n == 0 ? 2 * cutoff : std::sin(2 * pi * cutoff * n) / (pi * n));
        }
        normalize(kernel);
        return kernel;
    }

    static void fft(std::vector<std::complex<double>>& bins, bool inverse)
    {
        const auto size = bins.size();
        for (std::size_t i = 1, j = 0; i < size; ++i)
        {
            auto bit = size >> 1;
            for (; (j & bit) != 0; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(bins[i], bins[j]);
        }
        for (std::size_t span = 2; span <= size; span *= 2)
        {
            const auto step = std::polar(1.0, (inverse ? 2 : -2) * pi / span);
            for (std::size_t offset = 0; offset < size; offset += span)
            {
                std::complex<double> weight = 1;
                for (std::size_t i = 0; i < span / 2; ++i)
                {
                    auto& first = bins[offset + i];
                    auto& second = bins[offset + i + span / 2];
                    const auto weighted = weight * second;
                    second = first - weighted;
                    first += weighted;
                    weight *= step;
                }
            }
        }
        if (inverse)
            for (auto& bin : bins)
                bin /= static_cast<double>(size);
    }

    static void makeMinimumPhase(std::vector<double>& kernel)
    {
        // Homomorphic FIR design from the log magnitude of the linear prototype.
        std::size_t size = 1;
        while (size < 64 * kernel.size())
            size *= 2;
        std::vector<std::complex<double>> bins(size);
        std::copy(kernel.begin(), kernel.end(), bins.begin());
        fft(bins, false);
        for (auto& bin : bins)
            bin = std::log(std::max(1.0e-8, std::abs(bin)));
        fft(bins, true);
        for (std::size_t i = 1; i < size / 2; ++i)
            bins[i] *= 2;
        std::fill(bins.begin() + size / 2 + 1, bins.end(), 0);
        fft(bins, false);
        for (auto& bin : bins)
            bin = std::exp(bin);
        fft(bins, true);
        for (std::size_t i = 0; i < kernel.size(); ++i)
            kernel[i] = bins[i].real();
        normalize(kernel);
    }

    std::array<Stage, 8> filters;
    unsigned stages = 0;
    unsigned latency = 0;
};
}
