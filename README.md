# common

What the Tommy plug-ins share. All are VST3 for Windows 11.

| Plug-in | Folder | What | Uses from here |
|---|---|---|---|
| TommyEPiano | `elpiano/` | electric pianos, Clavinet, FM | everything |
| TommyOrgan | `organ/` | tonewheel, combo and theatre organs | everything |
| TommyPiano | `piano/` | acoustic pianos, electric grand | everything |
| TommyLeslie | `effects/` | rotary speaker, an effect | look, build script |
| TommyDrums | `drums/` | sampled drum kits, private | look, build script |
| TommyFX | `effects/` | equalizer, compressor, modulation, delay, reverb for one track | look, build script |
| TommyRompler | `sampler/` | plays sample sets by bank and program, for Genos styles in JJazzLab | build script |

Renamed on 2026-12-18: TommyTines is TommyEPiano, TommyTone TommyOrgan, TommyTiano (first TommyGrand) TommyPiano, TommyToms (first
TommyDrum) TommyDrums. Only the names a person sees changed: the plug-in codes, and with them the ids a host saves, are the same, and so
are the tags inside a saved state and the preset folders (`Product::name`, and `TommyDrum` in TommyDrums). A project saved with an old name
opens with the new one in a host that finds plug-ins by their id; a host that names the file (`TommyTiano.vst3`) must be told the new one.

Planned: TommyMaster, effects for the main mix (`TODO.md`).

The shell is the panel, presets, MIDI learn, resampler, reverb, limiter and the MK8 effect chain. It comes from ToneWerk (`UPSTREAM.md`), GPL-3.0-or-later.

An instrument adds two things:

- **a product table**, `product/Product.cpp`, which fills in `source/Product.h`: names, instruments, controls, modules, presets;
- **an engine** behind `api/sound_engine.h`.

## Building

Windows 11. Needed: the Visual Studio 2022 Build Tools with C++ (their CMake and Ninja are used), JUCE 9.0.5 in `../../JUCE`, and
for TommyPiano Python with NumPy. From `instruments/`:

```
pwsh -File common\build.ps1 elpiano\TommyEPiano            # build
pwsh -File common\build.ps1 elpiano\TommyEPiano -Test      # build and test; no sound card or MIDI port is opened
pwsh -File common\build.ps1 elpiano\TommyEPiano -Install   # build and copy to %LOCALAPPDATA%\Programs\Common\VST3
```

It runs at idle priority on half the cores. The plug-in is one `.vst3` folder with everything inside, the C++ runtime too; copy the whole folder
to use it on another PC.

`build\Tests.exe` has more, all silent. Set `TOMMY_OUT` to a folder for the files:

| Tag | What |
|---|---|
| `[.snapshot]` | pictures of the panel |
| `[.render]` | a WAV of every instrument |
| `[.renderpresets]` | WAVs of the factory presets in `TOMMY_PRESETS` ("16 17") |
| `[.cpu]` | load per instrument |
| `[.levels]` | levels (organ) |

To listen from another machine: `python common/tools/listen.py <folder> <address> 9093` serves what `[.render]` wrote as a web page.
Give it the Tailscale address, not 0.0.0.0.

To see the panels of installed plug-ins without a host, a sound card or MIDI: build `common\tools\viewer` with `build.ps1`, then run
`common\tools\viewer\build\viewer_artefacts\Release\viewer.exe <plugin.vst3> ...`.
With `--check` it plays a key on every instrument of the finished plug-in, unheard, and fails if one is silent (`-Test` does this);
`--check --programs=127/0/0,127/8/73` does it for kits chosen by bank and program.
With `--sound` first they play through Windows' default output, and MIDI keyboards play the window in front.

## MIDI

In the three instruments on the shell CC11 is expression (the swell pedal in TommyOrgan). A program change loads the factory preset of that number only
when the parameter **MIDI Program Change** is on; it is off from the start, and no preset changes it.
