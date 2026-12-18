# Tried, or looked at, and not done

## clang-cl, as ToneWerk builds it

**Verdict: no.** It is not among the installed Build Tools, so everyone who builds would have to install it, for two small vector
types. `api/vec4.h` and `wire_simd.hpp` hold them as intrinsics and MSVC builds everything (2026-12-17). The load is in
each instrument's README.

## Banks as C++ source text

**Verdict: no.** ToneWerk writes each bank as a 30-110 MB source file at build time, because it must build on three systems; its own
notes give about 3 GB of memory for the largest. On Windows a resource does it at once.

## A picture behind the panels

**Verdict: no** (the user, 2026-12-17: no photorealism). ToneWerk had one; removed with its credit.

## Trusting the tests and pluginval for the finished plug-in

**Verdict: not enough** (2026-12-17). The sound banks of the Clavinet and Upright Light were linked into the static library JUCE makes of the shared code,
and the linker dropped them from the DLL. The tests passed (a program of their own, with the banks in), pluginval 1.0.4 at level 10 passed (it does not
ask for sound), and both instruments were silent in every host. The only sign was "hybrid bank: too small" in pluginval's log. Now `viewer --check` plays
every instrument of the finished plug-in, and `build.ps1 -Test` runs it.

## Installers (2026-12-18)

- **24-bit sample packs: no.** The packs store each sample normalised to full scale in 16 bits with its gain beside it, so even a
  pianissimo layer has its quantisation noise ~96 dB under its own peak, far below the recordings' own noise. 24 bits: 50 % larger, nothing heard.
- **The piano's installer elsewhere (Cloudflare) for GitHub's 2 GB limit: not needed.** LZMA takes TommyPiano's 2.1 GB of packs to 877 MB.
  (`lzma2/ultra64` runs the 32-bit compiler out of memory; `lzma2/max` with `LZMAUseSeparateProcess=yes` works.)
- **FLAC packs: not now.** FLAC would make the packs ~20-50 % of their size on disk too, but the plug-in would decode at every load; the
  download is already under the limit.
  **Update 2026-12-18:** measured on the whole packs, FLAC (level 8) is far better than LZMA: salamander 1240 -> 270 MB, upright 265 -> 63,
  upright2 243 -> 63, cp80 243 -> 39 (2.0 GB -> 435 MB; LZMA's installer was 877 MB), bit-identical, all four decoded in ~2 s. Still not
  in the plug-in: it memory-maps the raw packs, so every copy in a song shares one set of pages and nothing is read until played;
  decoding would give each copy 1.3 GB of its own RAM. FLAC belongs in the download, decoded once at install.

## Code signing through SignPath Foundation (2026-12-18)

**Verdict: no.** Their answer to the application was no free signing for these; paid, it is about 500 USD per project, and every
instrument is its own repository and project. The installers stay unsigned (the READMEs say *More info*, *Run anyway*); a certificate
in the user's own name (Certum's open-source one, or Microsoft's Artifact Signing) would sign all of them at once, if ever.
