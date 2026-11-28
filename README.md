# MaxxClipper

MaxxClipper is an oversampled clipper and saturator built with C++17 and JUCE 8. It includes HardClip, SoftClassic and SoftPro, adjustable soft saturation, online and offline oversampling up to 256×, and a transfer plot, meters and waveform preview.

CI status badge: TODO. Latest release badge: TODO.

## Plugin status

CMake defines VST3 and AU targets on macOS and a VST3 target on Windows. Native builds, installation, and host validation are pending. No binaries have been published.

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

MaxxClipper is proprietary. The copyright holder is still recorded as a placeholder in [LICENSE](LICENSE). JUCE has separate licensing terms for distribution of plugins built with it.
