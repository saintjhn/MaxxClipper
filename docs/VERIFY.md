# Local verification

## Build and tests

Host: Linux x86-64, GCC 14.2, CMake 3.31.6. These commands completed successfully:

```sh
cmake -S . -B build-dsp -DCMAKE_BUILD_TYPE=Release -DMAXXCLIPPER_BUILD_PLUGIN=OFF
cmake --build build-dsp --config Release
ctest --test-dir build-dsp -C Release --output-on-failure
python3 Tools/check_release_version.py v0.1.0
```

CTest ran one executable. It passed its clip-curve, saturator crossfade, impulse latency, minimum-phase DC, and alias regression checks. A -1 dBFS 2 kHz sine at 44.1 kHz produced an 18.1 kHz alias with magnitude `3.53708e-05` at 1× and `1.31988e-09` at 16×, a reduction of 88.6 dB for that component.

CMake fetched JUCE 8.0.8 at commit `d6181bde38d858c283c3b7bf699ce6340c050b5d`. Both plugin translation units passed the following header-level C++ check:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -fsyntax-only \
  -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=0 \
  -Isrc/dsp -Isrc/plugin -Isrc/ui -Ibuild-plugin/_deps/juce-src/modules \
  src/plugin/PluginProcessor.cpp src/ui/PluginEditor.cpp
```

| Platform | Format | Result |
|---|---|---|
| Linux x86-64 | VST3 | CMake configuration reached JUCE's helper build, which stopped at missing `X11/Xlib.h`. The owner opted to skip the Linux plugin build. |
| macOS | VST3, AU | Native build and host validation pending. |
| Windows | VST3 | Native build and host validation pending. |

## Latency

Measured impulse peaks match the linear-phase core's reported latency at order 32. The processor uses order 64 and applies padding where needed to align active, offline, and bypass paths. The host-facing column follows the code and still needs verification in a host.

| Factor | Core linear, order 32 (measured samples) | Core linear, order 64 (samples) | Core minimum, reported samples | Plugin reports (samples) |
|---|---:|---:|---:|---:|
| 1× | 0 | 0 | 0 | 64 |
| 2× | 32 | 64 | 0 | 64 |
| 4× | 32 | 64 | 0 | 64 |
| 8× | 32 | 64 | 0 | 64 |
| 16× | 32 | 64 | 0 | 64 |
| 32× | 32 | 64 | 0 | 64 |
| 64× | 32 | 64 | 0 | 64 |
| 128× | 32 | 64 | 0 | 64 |
| 256× | 32 | 64 | 0 | 64 |

Minimum-phase filters have frequency-dependent group delay. Phase-setting transitions use a warmup and crossfade. Validate the transition in a host, particularly at 128× and 256× where both processing paths are active during the transition.

## pluginval

Strictness 5 was skipped. The tool is absent and no plugin bundle was generated in this environment. On a native build machine, download the platform asset from the [official pluginval releases](https://github.com/Tracktion/pluginval/releases), extract it, and run:

```text
pluginval --strictness-level 5 --validate <path-to-MaxxClipper.vst3>
```

Use the executable inside the app bundle on macOS or `pluginval.exe` on Windows. Also validate the AU on macOS. Open the plugin in a host and check automation, session recall, bypass, offline rendering, and reported latency.

## Remaining work

- Expose the DSP core's cutoff and FIR order controls to the plugin. The current wrapper uses order 64 and a cutoff fraction of 0.9.
- Add the final ceiling, Output Gain Assistant, silence bypass, gain-difference metering, and configurable RMS window from the broader product design.
- Peak and RMS maxima are sampled by the GUI timer. A short peak can occur between GUI polls.
- Replace the copyright placeholder, obtain review of the proprietary license, check the product name before sale, and confirm JUCE commercial licensing.
