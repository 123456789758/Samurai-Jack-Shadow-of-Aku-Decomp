# Samurai Jack: The Shadow of Aku

A work-in-progress decompilation of *Samurai Jack: The Shadow of Aku* (GameCube, 2004).

This repository does **not** contain any game assets or assembly. You need your own copy of the
game to build it.

Supported versions:

- `GJCE8P`: USA

The build produces a byte-identical `main.dol`. The game was compiled with SN Systems ProDG
(GCC 2.95), and Nintendo's Dolphin SDK (April 2003) with Metrowerks CodeWarrior.

## Progress

| | Code (fuzzy) | Code (matched) | Functions matched | Files linked | Data matched |
|---|---:|---:|---:|---:|---:|
| **Game code** | 95.21% | 53.21% | 5158 / 5961 | 64 / 206 | 22.36% |
| **Dolphin SDK** | 100% | 100% | 1485 / 1485 | 99 / 99 | 100% |
| **Third-party libraries** | 99.41% | 95.48% | 1028 / 1050 | 176 / 179 | 57.04% |
| **All** | **96.40%** | **65.04%** | **7671 / 8498** | **339 / 514** | **32.32%** |

- **Fuzzy:** how close the compiled code is to the original overall, instruction by instruction.
- **Matched:** code in functions that compile to exactly the original's instructions.
- **Linked:** files that match completely and are linked into `main.dol` from source.

`ninja` prints these numbers at the end of every build; `build/GJCE8P/report.json` has them per
file and per function.

### Game code

The game code (`c:/ad/jack/src/...` in the original build) is C++ with STLport 4.5. It is split into
206 files, and every one of them has a source, at least as a first draft.

| Directory | Contents | Code (fuzzy) | Code (matched) | Functions matched | Files linked |
|---|---|---:|---:|---:|---:|
| `jackmain` | the game: player, enemies and their AI, menus, levels, HUD, saves | 94.95% | 45.67% | 2224 / 2671 | 10 / 61 |
| `game` | shared gameplay code: animation player, guns, cameras, paths, sound buses, character previews | 95.74% | 67.03% | 228 / 262 | 1 / 9 |
| `elem/mud` | engine framework: node graphs, effects, Lua bindings, menus, rendering | 96.07% | 63.76% | 1712 / 1912 | 14 / 59 |
| `elem/bent` | engine base: memory, timers, maths, containers, files, controller input | 95.72% | 69.06% | 442 / 491 | 27 / 40 |
| `elem/twig` | resource types and lookup tables | 100% | 100% | 31 / 31 | 1 / 2 |
| `elem/rancid` | the GameCube renderer core: GX setup, video modes, matrix stack | 91.72% | 41.30% | 40 / 51 | 0 / 1 |
| `elem` (other) | sound, music, materials, textures, camera, lights, skinning, animation, terrain collision | 94.13% | 56.63% | 481 / 543 | 11 / 34 |

### Libraries

| Library | Source | Status |
|---|---|---|
| Dolphin SDK | Nintendo, built with MWCC | all 99 files matching |
| Lua 5.0 | [lua.org](https://www.lua.org) | all files matching, plus the game's allocator |
| SN ProDG runtime (libsn, libgcc2, libm) | via the [Resident Evil 4 decomp](https://github.com/adonis-singh/re4) | all files matching |
| newlib 1.8.2 libc | [sourceware.org](https://sourceware.org/newlib/); SN's own files and changes via the [Resident Evil 4 decomp](https://github.com/adonis-singh/re4) | all files matching, with SN's changes |
| Doug Lea's malloc 2.7.2 | [gee.cs.oswego.edu](https://gee.cs.oswego.edu/dl/html/malloc.html) | matching, with the game's changes |
| Bink (RAD Game Tools) | the [Night of 100 Frights decomp](https://github.com/mitsevox/n100f); names via the [BFBB decomp](https://github.com/bfbbdecomp/bfbb) ([`src/bink/README.md`](src/bink/README.md)) | 13 of 16 files matching; `binkread.c`, `yuv.cpp` and the sound backend mostly |

## Dependencies

The compilers (Metrowerks CodeWarrior and SN Systems ProDG),
[decomp-toolkit](https://github.com/encounter/decomp-toolkit) and
[objdiff](https://github.com/encounter/objdiff) are downloaded automatically by the build. You only
need Python and ninja.

### Windows

Use native tooling; WSL or msys2 are **not** required. (Under WSL, [objdiff](#diffing) gets no
file system notifications, so it can't rebuild automatically.)

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
- Install [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`, or run
  `pip install ninja`.

### macOS and Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages)
  (`brew install ninja` on macOS).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, is downloaded
and used automatically to run the compilers.

## Building

1. Clone the repository.
2. Copy your game's disc image to `orig/GJCE8P`. Supported formats: ISO (GCM), RVZ, WIA, WBFS,
   CISO, NFS, GCZ, TGC. After the first build, the image can be deleted to save space.
3. Configure and build:

   ```sh
   python configure.py
   ninja
   ```

A successful build ends with `build/GJCE8P/main.dol: OK`.

## Diffing

After the first build, an `objdiff.json` exists in the project root. Download the latest release of
[objdiff](https://github.com/encounter/objdiff) and set `Project directory` in its project settings;
the configuration loads automatically.

Select an object in the left sidebar to diff it. Changes to source files, headers, `configure.py`,
`splits.txt` or `symbols.txt` rebuild automatically.

![](assets/objdiff.png)

## Notes for contributors

- **Linking:** the original was linked with SN Systems' linker, while this project links with
  Metrowerks' `mwld`. The differences (no dead-stripping, small-data addressing, linker-defined
  symbols) are handled by post-processing scripts in `tools/`. They are documented in
  [`CLAUDE.md`](CLAUDE.md), along with the compiler flags for each library and what has been
  learned about matching the game code. Notes on individual files are in
  [`notes/units.md`](notes/units.md).
- **Symbols:** the initial `symbols.txt` was generated with a decomp-toolkit build patched for
  ProDG code (`dtk-prodg.exe`, built from [`dtk-prodg.patch`](dtk-prodg.patch)). The regular build
  uses stock decomp-toolkit.

### Ghidra

To analyze the game in [Ghidra](https://github.com/NationalSecurityAgency/ghidra), import
`main.dol` into a project (e.g. with the GameCubeLoader extension) and close the project. Then copy
the decomp's function bounds, names, data types, source files and SDK/Lua prototypes into it:

```sh
python tools/ghidra/sync.py --ghidra <ghidra install dir> path/to/Project.gpr
```

Add `--analyze` on a freshly imported program. Run it again whenever `symbols.txt` gains names;
edits made in Ghidra are kept.

To read Ghidra's decompilation of a file next to its assembly, export it (the project is opened
read-only and must not be open in Ghidra):

```sh
python tools/ghidra/decompile.py --ghidra <ghidra install dir> path/to/Project.gpr elem/bent/scope.cpp
```

The C is written to `build/ghidra/decomp/<unit>.c`. Address ranges (`80180B00-80182020`) work too.

## References

- [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and the
  [dtk-template](https://github.com/encounter/dtk-template) this project is based on
- [objdiff](https://github.com/encounter/objdiff), the diffing tool
- [Discord: GC/Wii Decompilation](https://discord.gg/hKx3FJJgrV)
