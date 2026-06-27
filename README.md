# Tekk Engineering Audio Labs — bx_console AMEK 9099

**Legendary analog sound with an incredible feature set.**

Released at the turn of the millennium with the slogan *"Artistry in Analogue"*,
the 9098i Console designed by Rupert Neve (the designer) was one of the highest
achievements in analog console design. Today it becomes Tekk Engineering Audio
Labs's most fully-featured console plugin with the release of the **bx_console
AMEK 9099** — a complete TMT channel strip: filters, a 4-band musical EQ and a
full expander / gate / compressor / limiter dynamics section, all in one plugin.

---

## Highlights

- Tekk Engineering Audio Labs's most extensive **TMT** console emulation, based
  on the legendary AMEK 9098i Console.
- Full-featured channel strip: **Compressor, Limiter, Clipper, 4-Band EQ**,
  wide-ranging **High Pass / Low Pass** filters, and a newly designed
  **Expander / Gate**.
- **"Sheen"** and **"Glow"** modes alter the behaviour of the shelving filters
  for smoother boosts and cuts.
- **"Notch"** function on the parametric EQ bands to eliminate problem areas
  without affecting neighbouring bands.
- **Mono Maker** centres low frequencies for a stable image; **Stereo Width**
  expands or narrows the field.
- Specially designed **Noise Gate** with a sidechain filter and **Key Listen**.
- **Auto Listen** solos the frequency band you're adjusting so you hear your
  changes in detail.
- **Ambience** monitors exactly what the compressor is removing.
- The onboard EQ can operate as a **dynamics sidechain filter** for precise,
  frequency-dependent compression.
- **TMT** — Tolerance Modeling Technology — gives every channel its own subtle
  component variances for greater width, depth and dimension.

---

## What is TMT?

A real analog console is built from thousands of components, each within a
manufacturing tolerance. No two channel strips are ever truly identical: their
corner frequencies, band gains, Q values and saturation points all drift by a
fraction. Summed across a mix, those tiny differences are a large part of why a
console sounds wide and three-dimensional rather than like one filter copied
many times.

The AMEK 9099 reproduces that with a **deterministic** set of per-channel
offsets derived from a **TMT Channel** number (1–72). Pick a different channel
number on each track — or let **TMT Stereo** place the two sides of one instance
on neighbouring slots — and you recreate that analog spread. Because the
offsets are deterministic, a session recalls bit-for-bit, and the **TMT Amount**
control dials the effect from "perfectly matched digital" all the way to a
loose, lively desk. (See `Source/DSP/TmtModel.h`.)

---

## Signal flow

```
Input trim / Ø  ─►  Filters (HPF/LPF) ─►  4-Band EQ ─►  Line-amp Drive
                                                              │
                          ┌───────────────────────────────────┘
                          ▼
        Expander/Gate ─►  Compressor ─►  Limiter (+ Clip)
                          │ (sidechain optionally keyed from the EQ'd signal)
                          ▼
              Mono Maker / Stereo Width ─►  Output trim
```

The colour and dynamics core runs **oversampled** (4×) in the upper engine modes
so the line-amp saturation and limiter clip stay alias-free; the EQ and filters
track the engine's rate. The two stereo sides each carry their own TMT-voiced EQ
and line amp, while the dynamics and stereo stages are stereo-linked so the
centre image never wanders.

| Engine mode | Oversampling | Latency |
| --- | --- | --- |
| Eco | none | 0 samples |
| Natural | 4× minimum-phase IIR | low (tracking & mixing) |
| Studio | 4× linear-phase FIR | reported to the host |

---

## Controls

**Input / TMT** — Input trim, Output trim, Phase invert (Ø), Drive (line-amp
saturation), TMT Channel, TMT Amount, TMT Stereo, Bypass.

**Filters** — High-pass (16–400 Hz) and Low-pass (3–35 kHz), each 4th-order
Butterworth, switchable.

**Equaliser** — four bands with a live response display:
- **LF** shelf (20–600 Hz) with *Glow* (gentle resonant shelf) and *Bell*.
- **LMF** parametric (60 Hz–2 kHz, Q 0.4–8) with *Notch*.
- **HMF** parametric (400 Hz–16 kHz, Q 0.4–8) with *Notch*.
- **HF** shelf (1.5–18 kHz) with *Sheen* (airy smooth shelf) and *Bell*.

**Dynamics** — Expander/Gate (threshold, range, attack, release, sidechain HPF,
Key Listen), Compressor (threshold, ratio, attack, release, makeup, soft knee,
Auto gain, Ambience, sidechain HPF) and Limiter (ceiling, release, Clip). The
whole section can be keyed from the EQ'd signal (*SC=EQ*).

**Output** — Mono Maker (collapse below a chosen frequency to mono), Stereo
Width (0–200 %), Auto Listen.

---

## Building

The project is JUCE 8 + CMake. JUCE is fetched automatically.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Targets:

- `Amek9099` — the plugin (VST3 / Standalone, plus AU on macOS).
- `Amek9099Tests` — headless DSP smoke tests (run in CI on all platforms).
- `Amek9099Measure` — offline characterisation harness (writes the plots in
  `measurements/`).

Built artifacts land under `build/Amek9099_artefacts/Release/`.

## Testing & CI

`Tests/SmokeTest.cpp` asserts the engine contract: each EQ band and filter moves
level where it should, every dynamics stage engages, true bypass is bit-exact,
TMT genuinely decorrelates the two sides, plugin state round-trips, and the path
stays finite when everything is driven hard and oversampled. GitHub Actions
builds on Linux / macOS / Windows, runs the smoke tests, validates the VST3 with
**pluginval** (strictness 10) and uploads the plugin and measurement plots. On
Windows it also packages a branded **NSIS installer** (`installer/Amek9099.nsi`)
that drops the VST3 into the shared VST3 folder and registers an Add/Remove
Programs entry, with the standalone app as an optional component and a looping
TEAL soundtrack (shipped as a small OGG, transcoded to MP3 at build time) playing
while the wizard is open.

## Project layout

```
Source/
  Parameters.h          parameter ids
  Build.h               plugin name / TMT channel count
  Presets.h             factory presets
  PluginProcessor.*     APVTS, engine wiring, oversampling, metering, state
  PluginEditor.*        console-strip UI, EQ curve, meters, preset browser
  DSP/
    TmtModel.h          Tolerance Modeling Technology
    Biquad.h            RBJ biquad + magnitude response
    ConsoleEq.h         filters + 4-band EQ (Sheen/Glow/Notch)
    Dynamics.h          expander/gate, compressor, limiter, clip, SC filters
    LineAmp.h           channel line-amp / transformer saturation
    StereoTools.h       Mono Maker + Stereo Width
    ConsoleStrip.h      the full stereo strip orchestrator
Tests/SmokeTest.cpp     headless DSP tests
Tools/Measure.cpp       characterisation harness
```

---

## Legal Disclaimer

The Tekk Engineering Audio Labs bx_console AMEK 9099 was developed by Tekk
Engineering Audio Labs using its own modeling techniques, and one of the
products studied was the AMEK 9098i Console. Rupert Neve is a registered
trademark of RND (Rupert Neve Designs), which is unaffiliated with Tekk
Engineering Audio Labs. RND has not licensed any intellectual property for use
in the bx_console AMEK 9099, nor have they endorsed or supported the bx_console
AMEK 9099 in any manner.
