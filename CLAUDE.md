# common: rules for the shared shell

Read `README.md` first. Directions for all the instruments are in `../elpiano/TommyEPiano/CLAUDE.md`.

- **Windows 11 and VST3 only; everything else is deleted, not switched off** (the user, 2026-12-17).
- **The panel is plain, drawn JUCE controls. Nothing photorealistic** (the user, 2026-12-17): no pictures, no wood, no chrome.
  An organ's drawbars are sliders with a coloured cap.
- **No product is named in the shell.** What differs goes into `source/Product.h`.
- Saved in projects, so never renamed or reordered: parameter and control ids, the order of instruments, `Product::name`. New
  ones go at the end. The place of a factory preset is its MIDI program.
- **Audio thread:** nothing is allocated, freed, locked or printed. The loader thread builds engines; the hand-over goes through
  `pending_` and `retired_`. A control with `live = true` goes to the playing engine (`setControl`); any other change builds a new
  engine in the background and the old one rings out.
- A `CcLink` acts on the audio thread at the sample it arrives, so it works in an offline render; the parameter follows later.
- No fast math (the engines' `key_voice.cpp` refuses it).
- A change here is a change to four instruments (Wepiano, Worgan, Wpiano, Wacoustic): run all four with `-Test`. Without `-Test` the script does not
  rebuild `Tests.exe`, so `[.cpu]` then measures the old code.
- Files from ToneWerk keep their author's SPDX line and style.
