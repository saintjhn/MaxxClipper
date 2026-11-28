# MaxxClipper

MaxxClipper is an oversampled clipper and saturator built with C++17 and JUCE 8. It includes HardClip, SoftClassic and SoftPro, adjustable soft saturation, online and offline oversampling up to 256×, and a transfer plot, meters and waveform preview.

[![Build](https://github.com/saintjhn/MaxxClipper/actions/workflows/build.yml/badge.svg)](https://github.com/saintjhn/MaxxClipper/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/saintjhn/MaxxClipper)](https://github.com/saintjhn/MaxxClipper/releases/latest)

## Plugin status

CMake defines VST3 and AU targets on macOS and a VST3 target on Windows. GitHub Actions builds a universal binary for macOS and an x64 binary for Windows. When a release is available, download its platform archive and `SHA256SUMS.txt` from [GitHub Releases](https://github.com/saintjhn/MaxxClipper/releases).

- **macOS:** Copy `MaxxClipper.vst3` to `~/Library/Audio/Plug-Ins/VST3`, or copy `MaxxClipper.component` to `~/Library/Audio/Plug-Ins/Components`. Restart the host and rescan plugins. An unsigned release may be blocked by Gatekeeper. Check the release notes and use Apple's [guidance for opening software safely](https://support.apple.com/en-us/102445).
- **Windows and FL Studio:** Close FL Studio, run `MaxxClipper-<version>-Windows-Setup.exe`, and approve the UAC prompt. Open FL Studio and choose **Options → Manage plugins → Find installed plugins**. Look for **MaxxClipper** under effects in the Mixer. The installer targets Windows x64 and may show a SmartScreen prompt because it is unsigned.
- **Manual Windows install:** Extract the Windows ZIP and copy the entire `MaxxClipper.vst3` bundle into `C:\Program Files\Common Files\VST3`, then rescan. Keep the bundle structure intact. FL Studio supports VST3 directly. A loose `.dll` is the legacy VST2 format.

## Build the plugin

Run CMake with Xcode command line tools on macOS or Visual Studio with Desktop development with C++ on Windows. The native build workflow runs these commands.

```sh
# macOS
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'
cmake --build build --config Release
```

```powershell
# Windows Developer PowerShell
cmake -S . -B build -A x64
cmake --build build --config Release
```

Bundles are under `build/MaxxClipper_artefacts/Release`.

## Ceiling and Output Gain Assistant

The optional ceiling is a final sample-peak cap. Set it at or above the computed clip level to avoid extra clipping and aliasing. The processor raises a lower setting to the computed level. To estimate output gain against the requested ceiling, select **Measure peak**, play the loudest material, then select **Stop capture**. **Apply gain** is the only step that changes output gain. The estimate uses measured samples with 0.1 dB of margin. It does not predict intersample peaks.

Silence bypass suspends wet processing after 100 ms below −190 dBFS and fades it back in on input. The RMS time control sets the time constant of the exponential meter. Peak and RMS gain difference compare the latency-aligned pre-clip signal and the downsampled wet signal before output gain. Click the meter panel to reset maxima.

## Build and test the DSP core

With CMake 3.22 or later and a C++17 compiler, run these commands from the repository root. This build does not download JUCE.

```sh
cmake -S . -B build-dsp -DCMAKE_BUILD_TYPE=Release -DMAXXCLIPPER_BUILD_PLUGIN=OFF
cmake --build build-dsp --config Release
ctest --test-dir build-dsp -C Release --output-on-failure
```

See [local verification](docs/VERIFY.md) for the tested Linux toolchain, DSP results, latency, and the pending plugin build and install checks.

## Run the reference tools

With Python 3, install the dependencies into a virtual environment and run:

```sh
python -m pip install numpy scipy matplotlib
python Tools/measure_softclassic_aliasing.py
python Tools/compare_clip_curves.py
```

The transfer-curve script saves `Tools/clip_transfer_curves.png`. The aliasing harness measures a standalone reference renderer.

## License

MaxxClipper is proprietary. See [LICENSE](LICENSE). JUCE has separate licensing terms for distribution of plugins built with it.
