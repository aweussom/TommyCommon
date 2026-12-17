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
