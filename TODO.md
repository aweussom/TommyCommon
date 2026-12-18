# Open

- An installer for all three, one file, no questions. Until then: copy the `.vst3` folders, or `build.ps1 -Install`.
- The licence of this shell. It is GPL-3.0-or-later because it is ToneWerk's code; the notes recommended MIT for a shared part,
  which would mean writing it anew.
- pluginval 1.0.4, level 10, seed 0x2026: passed on all five (TommyEPiano, TommyOrgan, TommyPiano, TommyLeslie, TommyDrums), 2026-12-18, with
  the banks and kits inside. Its VST3 validator part was not run. Run it again before a release.
- MIDI Program Change can be switched only in the host's parameter list, not on the panel.

## TommyMaster and TommyFX (planned 2026-12-17)

- **TommyFX installed 2026-12-18** (`effects/TommyFX`, private repo, tests and pluginval level 10 pass). The user heard the examples:
  mostly good; wah D chosen; Plate as one type with three plates; a compact tabbed panel.

- The user wants Airwindows' source (MIT) inside our own plug-ins: fewer installers.
- TommyFX: hall/plate, chorus, flanger, phaser, tremolo/autopan, wah, delay in tempo, compressor, presence, equalizer. Amplifiers wait for a guitar.
- All seven reverbs of the listening page go in as a choice (the user, 2026-12-17: they differ, most are discreet, no reason to leave any out):
  kCathedral5, kGuitarHall2, Verbity2, kPlate140, kPlate240, kPlateA, kWoodRoom. The user turns length, pre-delay, tone and amount.
- TommyMaster: equalizer, glue compressor, tape, Air4, NC-17, a clip guard last. The equalizer code is shared with TommyFX.
- **The user's verdict 2026-12-18, by ear:** the differences are small, but tape (ToTape9) + Air4, and tape + Air4 + NC-17 at 3 dB, both have
  clearly more body and a firmer low end. Those two are the core of TommyMaster.
- The user, 2026-12-18: TommyFX is mostly good; perhaps three plates are one too many. kPlateA is Airwindows' first generation (A to D, after
  the Abbey Road plates); kPlate240 and kPlate140 are the next, 140 the newest. kPlateA is the only short plate (1.3 to 1.9 s). Waiting for the
  user to choose which goes; nothing is saved in a project yet, so the list can still change.
- The user picks by ear from the listening page (the groups marked NY). Prototype and render scripts: `build/fx-proto/` (not tracked).
- Verbity2 is too large for the stack: create the Airwindows classes on the heap.
- kPlate140 and kPlate240 ring 2.3 to 2.5 s at their shortest setting: too long if a style wants a short plate.

## TommyRompler: our own sample player for the JJazzLab fork, instead of FluidSynth (2026-12-18)

- Its own repo, `../sampler/TommyRompler` (named by the user: a rompler plays sample sets, it records nothing; the sampling robot is
- One instance per JJazzLab track (the user): it gets that channel's events with the channel kept, plus GM System On and the drum-setup
  SysEx. No CC91/93 sends: TommyFX is the only effect.
- Banks: VSCO 2 CE (CC0) for orchestra and the two uprights; GeneralUser GS (permissive) or FluidR3_GM (MIT) for the rest of GM; the user's
  REVO kits (TommyDrums) for drums. Musyng Kite: no (licence unclear).
- Later, the user's idea: the Tommy instruments inside it, so a Genos style "just works" (voice map, ranges, doubling).
