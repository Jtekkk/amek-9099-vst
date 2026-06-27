# Measurements

These plots characterise the AMEK 9099 engine. They are generated from the
**real processor** by the `Amek9099Measure` console app (`Tools/Measure.cpp`),
which drives test signals through the plugin exactly as a host would and writes
the CSV data plus an SVG plot for each.

CI regenerates them on every push and uploads the SVGs as a build artifact, so
the plots always reflect the current DSP.

| File | What it shows |
| --- | --- |
| `frequency_response.*` | EQ magnitude response for a LF +6 / HMF −6 / HF +6 setting |
| `static_curve.*` | Compressor input-vs-output transfer (4:1 @ −30 dB, 6 dB knee) |
| `thd_vs_level.*` | Line-amp total harmonic distortion vs input level at full Drive |

To regenerate locally:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Amek9099Measure
./build/Amek9099Measure_artefacts/Release/Amek9099Measure measurements
```
