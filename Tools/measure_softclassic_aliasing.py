"""Measure alias energy for a standalone SoftClassic reference renderer.

Run with Python 3, NumPy and SciPy. Periodic FFT convolution measures steady
state with no startup transient. The source is synthesized at each internal
rate, and the reference decimator uses a Kaiser-windowed linear-phase FIR.
"""

import numpy as np
from scipy.signal import firwin

SAMPLE_RATE = 48_000
TONE_HZ = 2_000
FRAMES = 480
REFERENCE_FACTOR = 256


def db_to_amplitude(db):
    return 10 ** (db / 20)


def render_clip(factor):
    time = np.arange(FRAMES * factor) / (SAMPLE_RATE * factor)
    source = db_to_amplitude(-1) * np.sin(2 * np.pi * TONE_HZ * time)
    level = db_to_amplitude(-6)
    return level * np.tanh(source / level) / np.tanh(1)


def decimate(signal, factor):
    if factor == 1:
        return signal
    taps = firwin(256 * factor + 1, 22_000, window=("kaiser", 10),
                  fs=SAMPLE_RATE * factor)
    response = np.fft.rfft(taps, n=signal.size)
    filtered = np.fft.irfft(np.fft.rfft(signal) * response, n=signal.size)
    return filtered[::factor]


def mean_square_from_fft(signal):
    spectrum = np.fft.rfft(signal) / signal.size
    power = np.abs(spectrum) ** 2
    return power[0] + power[-1] + 2 * power[1:-1].sum()


def measure(reference_factor):
    # Keep only genuine harmonics at or below the host Nyquist frequency.
    # The reference FFT uses the same bin spacing as every measured render.
    reference = render_clip(reference_factor)
    coefficients = np.fft.rfft(reference) / reference.size
    nyquist_bin = FRAMES // 2

    rows = []
    for factor in (1, 4, 16):
        rendered = decimate(render_clip(factor), factor)
        count = FRAMES * factor
        clean_spectrum = np.zeros(count // 2 + 1, dtype=complex)
        clean_spectrum[:nyquist_bin + 1] = coefficients[:nyquist_bin + 1] * count
        if factor == 1:
            # Positive and negative Nyquist meet in a single real FFT bin.
            clean_spectrum[-1] = 2 * clean_spectrum[-1].real
        baseline = decimate(np.fft.irfft(clean_spectrum, n=count), factor)

        # Complex subtraction retains aliases that land on genuine harmonics.
        alias_power = mean_square_from_fft(rendered - baseline)
        output_power = mean_square_from_fft(rendered)
        rows.append((factor, alias_power, 10 * np.log10(alias_power / output_power)))
    return np.array(rows)


def main():
    rows = measure(REFERENCE_FACTOR)
    higher_reference = measure(2 * REFERENCE_FACTOR)
    np.testing.assert_allclose(rows[:, 2], higher_reference[:, 2], atol=0.01, rtol=0)
    print("Factor   Alias mean square   Alias dBFS (RMS)   dB rel. output")
    for factor, power, relative_db in rows:
        print(f"{factor:4.0f}x    {power:17.6e}   {10*np.log10(power):16.2f}"
              f"   {relative_db:14.2f}")


if __name__ == "__main__":
    main()
