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
