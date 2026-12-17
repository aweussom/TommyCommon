# Open

- An installer for all three, one file, no questions. Until then: copy the `.vst3` folders, or `build.ps1 -Install`.
- The licence of this shell. It is GPL-3.0-or-later because it is ToneWerk's code; the notes recommended MIT for a shared part,
  which would mean writing it anew.
- pluginval 1.0.4, level 10, seed 0x2026, passed on all four plug-ins 2026-12-17, before the banks were moved into the plug-in itself; rerun it. Its VST3 validator part was not run.
- MIDI Program Change can be switched only in the host's parameter list, not on the panel.
- The rotary speaker as an effect plug-in of its own (the user asked, 2026-12-17). `organ/TommyTone/engine/b_whirl` stands alone: mono
  in, stereo out, and needs only `cfgParser.h` and `midi.h`. The shell here makes instruments only, so it needs a small processor and panel.

## TommyMaster and TommyFX (planned 2026-12-17, nothing built)

- The user wants Airwindows' source (MIT) inside our own plug-ins: fewer installers.
- TommyFX: hall/plate, chorus, flanger, phaser, tremolo/autopan, wah, delay in tempo, compressor, presence, equalizer. Amplifiers wait for a guitar.
- All seven reverbs of the listening page go in as a choice (the user, 2026-12-17: they differ, most are discreet, no reason to leave any out):
  kCathedral5, kGuitarHall2, Verbity2, kPlate140, kPlate240, kPlateA, kWoodRoom. The user turns length, pre-delay, tone and amount.
- TommyMaster: equalizer, glue compressor, tape, Air4, NC-17, a clip guard last. The equalizer code is shared with TommyFX.
- The user picks by ear from the listening page (the groups marked NY). Prototype and render scripts: `build/fx-proto/` (not tracked).
- Verbity2 is too large for the stack: create the Airwindows classes on the heap.
- kPlate140 and kPlate240 ring 2.3 to 2.5 s at their shortest setting: too long if a style wants a short plate.
