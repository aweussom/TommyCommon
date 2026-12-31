# Where this comes from

ToneWerk 0.5.2, commit `12d3a44` (https://github.com/Michi71/ToneWerk), GPL-3.0-or-later, taken 2026-12-17:

| Here | There |
|---|---|
| `source/` | `source/` |
| `fx/` | `engine/fx/` |
| `hybrid/` | `engine/hybrid/`, `engine/adapters/hybrid_engine.cpp`; the banks lie with the instruments |
| `api/sound_engine.h` | `engine/adapters/sound_engine.h` |
| `tests/` (Humanize, Limiter, MidiLearn, Resampler, Reverb) | `tests/` |
| `assets/fonts/` | `assets/fonts/` |

Changed:

- What named ToneWerk or its three engines now comes from `source/Product.h`.
- Engines are stereo, know the MIDI channel, and may have live controls.
- A product may tell a delay its engines take of themselves (`Product::engineLatencyMs`): it is added to the latency the host is told.
- The panel is in Inter. In ToneWerk the font is loaded but not used: JUCE asks only the default look for a typeface.
- No background picture.
- MSVC: `api/vec4.h` replaces the compiler vectors of GCC and Clang; the banks are Windows resources instead of source text.
- In `hybrid/src/core` the changes are marked `TOMMY`.
