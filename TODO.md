# Open

- An installer for all three, one file, no questions. Until then: copy the `.vst3` folders, or `build.ps1 -Install`.
- The licence of this shell. It is GPL-3.0-or-later because it is ToneWerk's code; the notes recommended MIT for a shared part,
  which would mean writing it anew.
- pluginval has not been run on the three plug-ins.
- MIDI Program Change can be switched only in the host's parameter list, not on the panel.
- The rotary speaker as an effect plug-in of its own (the user asked, 2026-12-17). `organ/TommyTone/engine/b_whirl` stands alone: mono
  in, stereo out, and needs only `cfgParser.h` and `midi.h`. The shell here makes instruments only, so it needs a small processor and panel.
