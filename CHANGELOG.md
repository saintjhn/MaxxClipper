# Changelog

This project follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and [Semantic Versioning](https://semver.org/).

## [0.1.1] - Unreleased

### Added

- Windows x64 setup executable that installs MaxxClipper into the standard VST3 directory and includes FL Studio scanning instructions.
- CI smoke test for the Windows installer.

## [0.1.0]

### Added

- HardClip, SoftClassic, SoftPro, and adjustable soft saturation.
- FIR oversampling up to 256× with linear- and minimum-phase modes and separate online and offline factor controls.
- Smoothed input and output gain, click-free bypass ramps, and persistent parameters.
- Editor with a transfer plot, peak and RMS metering, waveform preview, and zoom.
- DSP tests for clipping, alias rejection, and linear-phase latency.
- Optional output ceiling, peak-based Output Gain Assistant, and silence bypass.
- FIR order and cutoff controls, configurable RMS time, gain-difference metering, and resettable maxima.
- Python reference tools for clip transfer curves and SoftClassic aliasing measurements.
