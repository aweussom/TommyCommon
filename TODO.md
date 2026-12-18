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

## TommySampler: our own sampler for the JJazzLab fork, instead of FluidSynth (planned 2026-12-18)

- The user: replace FluidSynth with our own sampler and better banks, "good enough for a dance at the local hall", no perfection sought.
  a strict SFZ subset, one instrument, no filters, envelopes or CC modulation, and belongs to their project; it stays there. No double work.
- sfizz reads SFZ only, not SF2 (checked in its source). An SF2 bank must be converted (Polyphone can) or come as SFZ.
- Replacing FluidSynth means 16 channels, program and bank changes, CC7/10/11/64/91/93 per channel, GM/GS reset, and a map from programs to
  SFZ instruments. sfizz does none of that by itself: TommySampler's own work.
- Banks: VSCO 2 CE (CC0, SFZ included; `../../ext/vsco2ce`) for orchestra and upright; GeneralUser GS (permissive) or FluidR3_GM (MIT) for the
  rest of GM. Musyng Kite: no (licence unclear, built from other people's samples).
