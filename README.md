# Tommy instruments: the common part

**[Download all the Tommy instruments for Windows (TommyInstruments-Setup.exe, 2 MB)](https://github.com/aweussom/TommyCommon/releases/latest/download/TommyInstruments-Setup.exe)**: tick the ones you
want; it fetches each from its own repository and installs it. Windows 10 or 11, 64-bit; it installs the VST3 plug-in where every host looks for it. Windows may say the installer is from an
unknown publisher (it is not code-signed): click *More info*, then *Run anyway*. Uninstall it under *Settings > Apps*.

The installers are made by `installer/make.ps1` (Inno Setup 6): `pwsh -File common\installer\make.ps1 piano\TommyPiano 0.1.0`, or `all`.

**Releases are built on GitHub** (`.github/workflows/plugin.yml`, called by each plug-in's `release.yml`): push a tag `v1.2.3` to a
plug-in's repository and GitHub builds it from the public sources (TommyPiano fetches its samples, ~20 minutes), runs the tests, makes the
installer and publishes the release. *Actions > release > Run workflow* builds without releasing, to try.

A set of VST3 instruments and effects for Windows 11, forks of the best open instruments with one panel for all, and this repository is
what they share: the panel and its parameters, the build script, the tests' viewer. Each plug-in is a repository of its own, in a folder
beside this one; none builds without it.

**What they are for.** They were made for playing along with Yamaha arranger styles (Genos, and older Tyros and PSR styles) in a fork of
[JJazzLab](https://github.com/jjazzboss/JJazzLab): the voices those styles use most, at one level with each other, chosen by program
change or by name, with one effect rack per track. They are ordinary VST3 plug-ins, though, and play in any host, for anything.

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

## Code signing policy

Free code signing provided by [SignPath.io](https://about.signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).
Releases are built on GitHub from this repository (`.github/workflows/release.yml`) and signed only from those builds.

- Committers and reviewers: [aweussom](https://github.com/aweussom)
- Approvers: [aweussom](https://github.com/aweussom)

**Privacy policy:** this program will not transfer any information to other networked systems unless specifically requested by the
user or the person installing or operating it. The installer that installs several Tommy instruments at once fetches only the
installers of the plug-ins the user ticks, from their GitHub releases.
