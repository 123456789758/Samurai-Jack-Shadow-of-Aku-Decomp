Samurai Jack: The Shadow of Aku
=============
<!--
Badges, once the repository is published (replace OWNER/REPO):
[![Build Status]][actions] [![Code Progress]][progress] [![Data Progress]][progress]

[Build Status]: https://github.com/OWNER/REPO/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/OWNER/REPO/actions/workflows/build.yml
[Code Progress]: https://decomp.dev/OWNER/REPO.svg?mode=shield&measure=code&label=Code
[Data Progress]: https://decomp.dev/OWNER/REPO.svg?mode=shield&measure=data&label=Data
[progress]: https://decomp.dev/OWNER/REPO
-->

A work-in-progress decompilation of *Samurai Jack: The Shadow of Aku* (GameCube, 2004).

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Supported versions:

- `GJCE8P`: USA

Status
======

The game itself was compiled with SN Systems ProDG (GCC 2.95); Nintendo's Dolphin SDK (April 2003) was
compiled with Metrowerks CodeWarrior. The build produces a byte-identical `main.dol`.

Decompiled so far:

| Library | Source | Status |
|---|---|---|
| Dolphin SDK | Nintendo, built with MWCC | most files matching; a few `NonMatching` |
| Lua 5.0 | [lua.org](https://www.lua.org) | 22 of 24 files matching |
| SN ProDG runtime (libsn, libgcc2, libm) | via the [Resident Evil 4 decomp](https://github.com/adonis-singh/re4) | matching |
| newlib 1.8.2 libc | [sourceware.org](https://sourceware.org/newlib/) | the files SN left unmodified |
| Doug Lea's malloc 2.7.2 | [gee.cs.oswego.edu](https://gee.cs.oswego.edu/dl/html/malloc.html) | matching, with the game's changes |
| Bink (RAD Game Tools) | names via the [BFBB decomp](https://github.com/bfbbdecomp/bfbb) (https://github.com/joeyballentine/bfbb/tree/duplotron) | `radcb.c` matching; the rest is named only |

The game code itself (`c:/ad/jack/src/...` in the original build, C++ with STLport 4.5) is split into
189 detected files; `elem/bent/timer.cpp` is the first one matched.

Dependencies
============

Windows
--------

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.  
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

macOS
------

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Linux
------

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

The compilers (Metrowerks CodeWarrior and SN Systems ProDG), [decomp-toolkit](https://github.com/encounter/decomp-toolkit)
and [objdiff](https://github.com/encounter/objdiff) are downloaded automatically by the build.

Building
========

- Clone the repository.

- Copy your game's disc image to `orig/GJCE8P`.
  - Supported formats: ISO (GCM), RVZ, WIA, WBFS, CISO, NFS, GCZ, TGC
  - After the initial build, the disc image can be deleted to save space.

- Configure:

  ```sh
  python configure.py
  ```

- Build:

  ```sh
  ninja
  ```

  A successful build ends with `build/GJCE8P/main.dol: OK`.

Diffing
=======

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](assets/objdiff.png)

Notes for contributors
======================

The original was linked with SN Systems' linker, while this project links with Metrowerks' `mwld`.
The differences (no dead-stripping, small-data addressing, linker-defined symbols) are handled by
post-processing scripts in `tools/` and are documented, along with the per-library compiler flags, in
[`CLAUDE.md`](CLAUDE.md).

The initial `symbols.txt` was generated with a decomp-toolkit build patched for ProDG code
(`dtk-prodg.exe`, built from [`dtk-prodg.patch`](dtk-prodg.patch)); the regular build uses stock
decomp-toolkit.

To analyze the game code in [Ghidra](https://github.com/NationalSecurityAgency/ghidra), import
`main.dol` into a project (e.g. with the GameCubeLoader extension), close the project, then copy the
decomp's function bounds, names, data types, source files and SDK/Lua prototypes into it:

```sh
python tools/ghidra/sync.py --ghidra <ghidra install dir> path/to/Project.gpr
```

Add `--analyze` on a freshly imported program. Re-run it whenever `symbols.txt` gains names; edits made
in Ghidra are kept.

References
==========

- [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and the [dtk-template](https://github.com/encounter/dtk-template) this project is based on
- [objdiff](https://github.com/encounter/objdiff) (local diffing tool)
- [decomp.dev](https://decomp.dev) (decompilation progress hub)
- [Discord: GC/Wii Decompilation](https://discord.gg/hKx3FJJgrV)
