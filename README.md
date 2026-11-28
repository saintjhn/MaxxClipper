# MaxxClipper

MaxxClipper is a clipper and saturator plugin in development. This checkout contains Python reference tools that compare clipping curves and measure SoftClassic aliasing at several oversampling factors.

## Plugin status

The planned formats are VST3 and AU on macOS and VST3 on Windows. Build, download, and installation instructions are pending a buildable plugin and validated release artifacts.

## Run the reference tools

With Python 3, install the dependencies into a virtual environment and run:

```sh
python -m pip install numpy scipy matplotlib
python Tools/measure_softclassic_aliasing.py
python Tools/compare_clip_curves.py
```

The transfer-curve script saves `Tools/clip_transfer_curves.png`. The aliasing harness measures a standalone reference renderer.

## License

MaxxClipper is proprietary. The copyright holder is still recorded as a placeholder in LICENSE. JUCE has separate licensing terms for distribution of plugins built with it.
