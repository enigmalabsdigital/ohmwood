# Ohmwood

A polyphonic analog-style synthesizer: three oscillators, noise, a 4-pole ladder filter,
filter and loudness contours, glide, and oscillator-3/noise modulation, in up to 16 voices
(Poly, Mono legato, or Unison). A tempo-syncable LFO (6 shapes, to pitch, filter and volume,
with fade-in) and chorus, ping-pong delay and reverb effects. The window is resizable.
Built with JUCE and C++20.

Formats: VST3 and Standalone on macOS and Windows, plus AU on macOS.

## Build

Requires CMake 3.22+ and a C++20 compiler (Xcode on macOS, Visual Studio 2022 on Windows).

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release   # DSP tests
```

JUCE comes from `/Applications/JUCE` if present (or `-DOHMWOOD_JUCE_DIR=...`); otherwise
CMake downloads JUCE 9.0.1. On macOS the AU and VST3 are copied into
`~/Library/Audio/Plug-Ins` after each build. On Windows, copy
`build/Ohmwood_artefacts/Release/VST3/Ohmwood-EnigmaLabs.vst3` into `C:\Program Files\Common Files\VST3`.

The GitHub Actions workflow builds macOS (universal) and Windows on every push and uploads
the plugins as artifacts.

## Layout

- `src/dsp/` — the sound engine, plain C++ with no JUCE dependency (oscillators, ladder
  filter, envelopes, LFO, voice, polyphonic engine, 2x oversampling decimator, effects).
- `src/plugin/` — JUCE processor, parameters, factory presets, editor.
- `tests/` — DSP tests.
- `tools/snapshot.cpp` — renders the panel to a PNG without a host:
  `cmake -B build -DOHMWOOD_TOOLS=ON && cmake --build build --target OhmwoodSnapshot`, then
  `build/OhmwoodSnapshot_artefacts/Release/OhmwoodSnapshot panel.png [preset index] [scale]`.
  `--check-presets` validates and level-checks every factory preset; `--render "Preset" out.flac
  bass|lead|chords|arp` records a demo clip.
- `site/` — the landing page (static HTML/CSS/JS, no build step). Deploy on Vercel with
  **Root Directory = `site`** and the "Other" framework preset. Demo clips and the panel image in
  `site/media/` come from the snapshot tool. When installers are hosted, put their URLs in
  `DOWNLOADS` at the bottom of `site/main.js`.

User presets are saved as `.ohmwood` files in `Documents/Ohmwood/Presets`.
