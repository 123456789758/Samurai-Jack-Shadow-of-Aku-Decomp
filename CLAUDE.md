# Samurai Jack: The Shadow of Aku (GJCE8P) decomp — notes

Built on dtk-template. `python configure.py && ninja`; success means `build/GJCE8P/main.dol: OK`
(SHA1 match). Always confirm that line after a change, not just the progress numbers.

## How the original was built

- The game and all third-party code were compiled with **SN Systems ProDG** (GCC 2.95) and linked with
  **SN's linker**. Only Nintendo's prebuilt SDK libraries (April 2003) were compiled with MWCC.
- We link with **mwld**, which behaves differently from SN's linker. The workarounds live in
  `tools/mw_object_fixup.py` (compile post-process) and `tools/sda_fixup.py` (link post-process):
  - SN never dead-strips: every `.comment` symbol is force-active.
  - SN doesn't merge inline-function statics: `$localstatic` weak objects are made local.
  - SN reaches `.sdata2` through r13: mwld's r2 references are rewritten after linking.
  - ProDG 3.5 objects contain an empty `.sbss2`, which mwld rejects: it is neutralized.
  - mwld crashes on any symbol named `_ctors`/`_dtors` (`os/__ppc_eabi_init.c` renames them by
    `#define`) and drops weak definitions that have a strong duplicate (SN kept both; make them
    `static`).
- The startup code's register setup and `.bss`/`.sbss` bounds are literals, not relocations
  (`block_relocations` in `config/GJCE8P/config.yml`); `config/GJCE8P/ldscript.tpl` reproduces SN's
  stack and arena placement.

## Compilers

- ProDG units use `mw_version: "ProDG/<ver>"` (rule `prodg` in `tools/project.py`; `ngccc.exe` needs
  `SN_NGC_PATH`, which the rule sets). Versions available: 3.5, 3.7, 3.8.1, 3.9.3.
- ProDG has no usable SDK headers: `include/dolphin` is MWCC-only. ProDG units declare the SDK
  prototypes they need locally. ProDG's own headers (SN-modified newlib 1.8.2 + GCC ginclude) are
  in `include/prodg`.
- decomp.me has no ProDG GameCube compiler, so ProDG units get no scratch config.

## Libraries (configure.py `config.libs`)

| lib | source | compiler / flags | notes |
|---|---|---|---|
| dolphin SDK | dolsdk2004 and other decomps | MWCC GC/1.2.5n | April 2003 SDK; some files differ from 2004 |
| lua | Lua 5.0 | ProDG 3.9.3 `-O3 -G8 -mps-float` | floats via `src/lua/luauser.h`; `math_sin`/`math_cos` and `asin`/`acos` call each other's libm function in the original |
| sn | RE4 decomp (adonis-singh/re4 `src/lib`) | ProDG 3.9.3, per-group flags | SJ's libsn is a slightly different version than RE4's (see comments in each file) |
| sn/fdlibm | newlib 1.8.2 libm | ProDG 3.9.3, **as C** | SN's copy sizes the static arrays; unused scalar consts are kept in `.sdata2` |
| newlib | newlib 1.8.2 libc | ProDG 3.9.3 `-O2 -mstrict-align` against `include/prodg` | only files SN left unmodified match (not stdio's fopen/vfprintf, strtod, strerror) |
| bink | RAD Bink | ProDG 3.5 | only `radcb.c` decompiled; ~275 names come from BFBB's symbol map |
| dlmalloc | Doug Lea's malloc 2.7.2 | ProDG 3.9.3 `-O3 -G8` | game-modified; changes marked "Samurai Jack" in the source |
| STLport | STLport 4.5.3 headers (`include/stlport`) | with the game code | header-only; template copies live in each game file |

The game's own engine (`c:/ad/jack/src/{jackmain,elem/mud,rancid,twig,bent}`) is in-house code, not a
library. No other middleware is linked.

## Game code (C++)

- Built with ProDG (3.9.3 assumed; 3.5–3.9.3 give identical code so far) and `cflags_game`:
  `-O3 -mcpu=750 -G8 -mps-float -fno-exceptions`, plus **STLport 4.5.3** in header-only mode
  (`-D_STLP_NO_OWN_IOSTREAMS -D_STLP_NO_THREADS`). STLport is vendored in `include/stlport`; its
  `config/stl_gcc.h` is patched to find ProDG's headers in `include/prodg`. This was calibrated by
  compiling STLport's `__node_alloc::_S_chunk_alloc`/`_M_allocate`, which match the ~110 copies in the
  DOL (one per file that uses containers; SN's linker kept every copy).
- `tools/prodg_cmp.py` compiles one file and compares its functions with the DOL's (quick loop while
  matching; confirm with a full build).
- `-mps-float` matters: without it, functions with float conversions get a smaller stack frame.
- Layout of a file's `.text`: non-inlinable (large) functions in source order;
  `__static_initialization_and_destruction_0`; the deferred small functions in source order (a
  function defined *later* is never inlined into an earlier one); `_GLOBAL_.I.*`/`_GLOBAL_.D.*`
  (0x2C each, listed in the ctor/dtor tables); then `.gnu.linkonce.t.*` template/inline copies.
- A file's `.rodata` starts with `"bad_alloc"` (`std::bad_alloc::what()` from ProDG's `<new>`), so every
  game file must include `<new>` (directly or through STLport). Float literals are in `.rodata`.
- Variable order in `.sbss`/`.bss`: function-local statics first, then globals with dynamic
  initializers, then the rest in declaration order (unused ones too). `= 0` initializers go to `.sdata`.
- `__FILE__` must be the original path: start the file with `#line 2 "c:/ad/jack/src/<path>"`, and pin
  assert line numbers with `#line N` where needed. Asserts are `ELEM_ASSERT` (`src/elem/bent/debug.h`).
- Constant addresses like the OS bus clock (`0x800000F8`) must be read as a struct member through a
  constant pointer to get `lis 0x8000` + `lwz 0xF8`.
- A call to `strcpy`/`strlen` with a string literal is folded by the compiler; if the original calls
  them, the literal went through an inline helper's parameter.
- Debug prints are compiled out but their argument formatting code remains (e.g. timer reports).
- `tools/mw_object_fixup.py` renames a C++ object's `.ctors` to `.ctorsdtors` and gives it the
  unit's slot via splits.txt. Files that also have `.dtors` entries aren't supported yet: one unit can
  only own one range of `.ctorsdtors`.
- Game files were split automatically (189 units, `tools/tu_detect.py` + `tools/tu_splits.py`) using these markers: `bad_alloc` anchors and
  private string/float references for text↔rodata, ctor/dtor stubs and duplicated linkonce bodies for
  file ends, and a reference-maximizing monotone assignment for the data sections. Data boundaries
  follow dtk's coarse symbols and need checking when a file is matched (e.g. timer.cpp's `.sbss`
  really starts at `803C03F0`: an 8-aligned `s64` forces it).

## Matching the SDK

- **bfbbdecomp/bfbb links the identical SDK build** (same build timestamps, e.g. OS "Apr 17 2003
  12:33:06"). Its files only contain the functions BFBB's link kept (mwld dead-strips), so merge them
  function by function into the dolsdk2004 files instead of copying whole files. doldecomp/mkdd
  (Jul 2003 SDK) fills a few more gaps. Older SDKs (tww, re4, ...) often match where 2004 changed.
- Typical 2003-vs-2004 differences: build-date strings/macros, functions that only exist in 2004
  (check the DOL span before deleting: the next unit must start where the trimmed one ends), masks such
  as `&= 0x7F`, extra 2004 statements, and a different global order (which shifts `.sbss`).
- The 2003 MWCC fails on paths longer than Windows' MAX_PATH; compile other projects' files from a
  short path (e.g. a `subst` drive letter).

## splits.txt / symbols.txt rules

These break the build (SHA1 mismatch or dtk errors) without an obvious message:

- Split ends must be 4-byte aligned, with exact symbol sizes and a label at each unit's end.
- Weak data symbols must be `scope:local` in symbols.txt.
- `lbl_802B2150` (a binary blob) must stay `noreloc`.

## Bink names

The BFBB decomp's Bink sources (including the `duplotron` branch) are mostly empty stubs and not a
usable reference. The ~275 names come from BFBB's symbol map (GQPE78), aligned against this DOL by
function-size sequence; SJ's Bink is a slightly different version (its sound module and the binkngc
helpers sit elsewhere).

## GCC 2.95 matching notes

- A constant address is emitted as `lis`/`ori` + `lwz 0(r)`; a struct member through a constant pointer
  (`((T*)0x80000000)->field`) is emitted as `lis` + `lwz off(r)`.
- In C, an unsized `static const` array (`x[] = {...}`) goes to `.rodata`; a sized one (`x[2]`) can go
  to small data. C keeps unused `static const` scalars; C++ drops them.
- At `-O3`, small inlinable functions are emitted at the end of the file; functions that can't be
  inlined (e.g. varargs) stay where they are defined. Use this to tell unit boundaries.

## Ghidra

`tools/ghidra/sync.py` pushes symbols.txt/splits.txt and the SDK/Lua/libc prototypes into a Ghidra
project through headless Jython scripts (the project must be closed). Ghidra quirks it handles:

- Functions that start with `b` into their own body (strcasecmp, DLLookup, DLOverlap, OSReset's
  `Reset`) are made thunks with a split-off `FUN_`; auto-analysis does this again, so the post pass
  always runs once more with `-noanalysis`.
- Jython's `except Exception` doesn't catch Java exceptions (also catch `java.lang.Throwable`).
- Ghidra's C parser needs preprocessed input (ngccc `-E`) without `__declspec`/`__attribute__`, inline
  bodies or `__builtin_va_list`, and leaves the calling convention unknown (set to default).
- The demangler turns `$localstatic` constants such as `_half$localstatic0$sqrtf__Ff` into functions;
  the post pass removes them.

## Working conventions

- Functions that can't be matched keep their real body (or a stub when nothing better exists) with a
  `NON-MATCHING` comment in the function body; the file is then `NonMatching` in configure.py.
- Names that aren't known stay as address names (`fn_XXXXXXXX`, `lbl_XXXXXXXX`); don't invent "real"
  names.
- Game code (C++) uses placeholder names for everything until it matches; real names come later in a
  separate documentation pass. Classes are `Class_XXXXXXXX` (address of the constructor, or of the
  first method if there is none), methods keep `fn_XXXXXXXX` as their name, fields are `unkXX` (hex
  offset) and globals/statics `lbl_XXXXXXXX`. symbols.txt then holds the mangled placeholder names.
  Names that are established facts are fine (e.g. GCC's `__builtin_new`, which the STL calls).
- When copying a transcribed asm unit from another decomp, convert every literal `b .+0xNNN` that leaves
  the unit into a symbol — those are only valid at that game's addresses.
- dtk with `symbols_known: true` only analyzes code from declared function starts: hand-written asm
  blocks with several entry points need a symbol per routine (both in the source and symbols.txt).
