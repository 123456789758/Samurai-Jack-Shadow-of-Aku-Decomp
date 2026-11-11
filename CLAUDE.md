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
| dolphin SDK | dolsdk2004 and other decomps | MWCC GC/1.2.5n | April 2003 SDK; some files differ from 2004; all files matching |
| lua | Lua 5.0 | ProDG 3.9.3 `-O3 -G8 -mps-float` | floats, `LUA_OPNAMES` and the allocator via `src/lua/luauser.h`; `l_realloc`/`l_free` are a game C++ file between lzio.c and lcode.c (`lua/unk_801AC9E4.cpp`, game flags); `math_sin`/`math_cos` and `asin`/`acos` call each other's libm function in the original |
| sn | RE4 decomp (adonis-singh/re4 `src/lib`) | ProDG 3.9.3, per-group flags | SJ's libsn is a slightly different version than RE4's (see comments in each file) |
| sn/fdlibm | newlib 1.8.2 libm | ProDG 3.9.3, **as C** | SN's copy sizes the static arrays; unused scalar consts are kept in `.sdata2`; the only double functions linked are `fmod` and `ceil` (after `mbtowc_r.c`) |
| newlib | newlib 1.8.2 libc, SN's changes via the RE4 decomp | ProDG 3.9.3 `-O2 -mstrict-align -DMB_CAPABLE -fno-common` against `include/prodg` | all files matching; SN's rewrites without `-mstrict-align` (see below) |
| bink | RAD Bink, via the n100f decomp | ProDG 3.5 `-O2 -G0` | 13 of 16 files matching, the other three mostly; see "Bink" below and `src/bink/README.md` |
| dlmalloc | Doug Lea's malloc 2.7.2 | ProDG 3.9.3 `-O3 -G8` | game-modified; changes marked "Samurai Jack" in the source |
| STLport | STLport 4.5.3 headers (`include/stlport`) | with the game code | header-only; template copies live in each game file |

The game's own engine (`c:/ad/jack/src/{jackmain,elem/mud,rancid,twig,bent}`) is in-house code, not a
library. No other middleware is linked.

## Game code (C++)

- Built with ProDG (3.9.3 assumed; 3.5–3.9.3 give identical code so far) and `cflags_game`:
  `-O3 -mcpu=750 -G8 -mps-float -fno-exceptions -fno-weak`, plus **STLport 4.5.3** in header-only mode
  (`-D_STLP_NO_OWN_IOSTREAMS -D_STLP_NO_THREADS`). STLport is vendored in `include/stlport`; its
  `config/stl_gcc.h` is patched to find ProDG's headers in `include/prodg`. `-D_STLP_NO_IOSTREAMS`
  is ours: ProDG has no iostream headers for STLport's wrapper mode, which `<string>` pulls in. This was calibrated by
  compiling STLport's `__node_alloc::_S_chunk_alloc`/`_M_allocate`, which match the ~110 copies in the
  DOL (one per file that uses containers; SN's linker kept every copy).
- `-fno-weak` is part of the original flags: without it, implicit member functions (e.g. a
  synthesized virtual destructor) and vtables become weak COMDAT copies emitted at the end of the
  file. With it, vtables are ordinary global objects in `.rodata`, compiler-generated functions are
  emitted where they're first needed, and copies of uninlined inline/template functions are
  file-local. It also explains the zero block below (GCC warns that inline-function statics end up
  in "multiple copies").
- `tools/prodg_cmp.py` compiles one file and compares its functions with the DOL's (quick loop while
  matching; confirm with a full build).
- `-mps-float` matters: without it, functions with float conversions get a smaller stack frame.
- Layout of a file's `.text`: non-inlinable (large) functions in source order;
  `__static_initialization_and_destruction_0`; the deferred small functions in source order (a
  function defined *later* is never inlined into an earlier one); `_GLOBAL_.I.*`/`_GLOBAL_.D.*`
  (0x2C each, listed in the ctor/dtor tables). Whether a small function is deferred is GCC's
  inlinability check, which counts RTL instructions *before* optimization (including inlined
  callees and loads that CSE later merges): disk.cpp's read function only stays out of line with an
  extra accessor inline in the scheduling helper.
- A file's `.rodata` starts with `"bad_alloc"` (`std::bad_alloc::what()` from ProDG's `<new>`), so
  game files include `<new>` (directly or through STLport). A few don't: elem/mud/configtable.cpp
  only uses Lua and has no `bad_alloc`, so its start shows only as the code after the previous
  file's `_GLOBAL_.I.*` stub. Float literals are in `.rodata`.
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
  unit's slot via splits.txt. An object that also has `.dtors` entries can't own both slots, so the
  fixup drops the `.dtors` table and makes its `_GLOBAL_.I/.D.*` functions global (they get their
  names in symbols.txt; the entry stays in the generated assembly). It keeps the `.ctors` entry if
  the unit has a `.ctorsdtors` range (unk_8018BE6C.cpp), and drops it too otherwise (disk.cpp).
- ProDG writes dependency files (`-Wp,-MD`, rewritten by `tools/prodg_depfile.py`), so header edits
  rebuild their users; ProDG 3.5's preprocessor can't, so Bink objects get none.
- Game files were split automatically (189 units, `tools/tu_detect.py` + `tools/tu_splits.py`) using these markers: `bad_alloc` anchors and
  private string/float references for text↔rodata, ctor/dtor stubs and duplicated linkonce bodies for
  file ends, and a reference-maximizing monotone assignment for the data sections. Data boundaries
  follow dtk's coarse symbols and need checking when a file is matched (e.g. timer.cpp's `.sbss`
  really starts at `803C03F0`: an 8-aligned `s64` forces it). Two `bad_alloc` strings in one unit's
  `.rodata` mean two files (memdebug_common.cpp held the heap wrappers' file too; the detected
  unk_80190F58/unk_80191FEC units were four files: the timer manager, unk_80191A1C.cpp,
  unk_80191CA8.cpp and unk_801920F4.cpp; unk_8018A2F4.cpp is one empty function, split from
  unk_8018A2F8.cpp). dtk can type a `bad_alloc` as floats (at `80244288`, `80243B94`), so
  search the DOL bytes. A vtable entry pointing into the next unit means the boundary is too early
  (vallocator.cpp). A `.bss` gap before a unit's 32-aligned buffer needs `align:32` on the buffer's
  symbol, or the NonMatching unit's assembly places it 8-aligned (unk_80191CA8.cpp).
  A `_GLOBAL_.I.*` stub that calls the previous unit's `__static_initialization_and_destruction_0`
  means the file boundary is earlier: the static initializer and the deferred functions after it
  belong to the next file (unk_800FD99C.cpp, unk_801097B0.cpp were split off the end of the
  detected units before them). Likewise a vtable entry pointing to the next unit's first function
  (unk_801099C4.cpp's `delete this` override).
- Most engine files call `fn_8017260C` (twig/Resource.cpp, registers a resource type) from their
  static initializer, once per type header they include (`src/elem/twig/restype.h`, list there).
  The original has no `.sbss` storage for these; the draft's static registrar objects add a byte
  each, so such files can't link as Matching yet.
- Files that include the node graph header have an unreferenced `"NULL"` right after
  `bad_alloc`: an unused inline function returning a string literal emits it
  (`fn_nodegraph_inline` in `src/elem/mud/nodegraph.h`). Copies of `__node_alloc`'s
  `_S_chunk_alloc`/`_M_allocate` (without `_M_deallocate`) in files without containers come from
  an unused inline calling `__node_alloc::allocate` (`src/elem/unk_nodealloc.h`); it often goes
  with the 48 zero bytes of `unk_static48.h`, but adding it there breaks matched bent files.
- GCC 2.95 vtable deltas are relative to the class that introduced the function: in a class whose
  vtable pointer is shared with a base at a non-zero offset, the base's entries carry `-offset`
  and the class's own virtuals 0 (the sim object of `src/elem/unk_80149CAC.h`, task at 0x58).
- A vtable that points to another file's functions of a base class means those are ordinary
  (non-inline) members: inline ones would have file-local copies (unk_800FD99C.cpp's class, used by
  unk_80107F98.cpp). A virtual function that is a bare `blr` and returns a pointer returns `this`.
- Matched files may call other units' functions by their unmangled names (`extern "C"` in the
  caller, e.g. disk.cpp's `fn_80153668`): renaming such a symbol in symbols.txt breaks the link, so
  the callee's draft needs `extern "C"` too.
- Some files were built at `-O2` (`cflags_game_O2`), e.g. the `gamecube/` ones: there all functions
  stay in source order (at `-O3` small ones are deferred to the end). Varargs functions are never
  deferred.
- The engine uses `#pragma interface`/`#pragma implementation`: a header's inline functions (e.g. a
  constructor) and its classes' vtables are emitted, non-weak and in header order, by the one `.cpp`
  that implements it. `#pragma implementation` must come before the `#line`, or it isn't accepted. It names the header
  by its basename (`#pragma implementation "unk_80116DBC.h"`); with the include path
  (`"elem/mud/..."`) it silently does nothing, and the header's vtables and inlines go missing.
- Vtables are `_vt.<class>` in `.rodata` (GCC 2.95 layout: `{0,0}` entries + a `{0,0}` terminator).
  Without `-fno-weak` they'd be `.gnu.linkonce.d.*`; `tools/mw_object_fixup.py` still renames any
  linkonce section to its base section (`LINKONCE_TARGETS`).
- mwld drops an object nothing references (ProDG objects have no `.comment`); list one of its
  symbols under `force_active` in `config/GJCE8P/config.yml`.
- Strings are real names: `__FUNCTION__` gives method names ("allocate"; "__nw"/"__vn" are operator
  new/new[]), stringized assert conditions give field names ("next->prev == this"). A string with no
  reference (e.g. a header path) comes from an argument that was dropped: an unused inline
  parameter, or a `file = __FILE__` default argument (memdebug.h).
- Byte constants: a store through a `u8*` loads 0xFF, a store to a local struct's field gets -1.
- Small-data addressing is decided when a variable's RTL is first made: an `extern` declared while
  its class is still incomplete gets absolute `lis`/`addi` addressing even if it lands in `.sbss`
  (the color constants in unk_8018246C.cpp). dtk can't symbolize addresses that go through
  `ctr`/`lr` (GCC uses them as spare registers), so `prodg_cmp.py` shows those as false diffs.
- A function-local static object with a constructor gets a guard named `_.tmp_0.N` in `.sbss`, and
  the object itself is `name.N`; unused file-scope statics are still emitted (after the locals).
- Template static data members exist once: with `-fno-weak`, GCC 2.95 leaves those with an
  initializer undefined (for an explicit instantiation; STLport's `__node_alloc` free list and
  start/end/heap size are defined in the first jackmain files) and makes the others common symbols
  (`_Node_Alloc_Lock::_S_lock`, the first common at the end of `.sbss`).
- Copies of the same helper exist in several files, but calls go to the *first* copy in link order
  (disk.cpp calls ResourceFile.cpp's round-up; every STL file calls jackmain's `__node_alloc`
  functions). For a template copy, name the first copy in symbols.txt and the file's own copy with
  the same name and `scope:local`: the fixup redirects the file's calls (its copy is renamed
  `name$local`). For a non-template helper, declare the callee extern and define the file's own copy
  separately. Rebuild the object after such symbols.txt/splits.txt changes (they aren't
  dependencies of the compile).
- objdiff pairs functions by name, so a NonMatching unit with a source still needs the mangled
  names in symbols.txt. Its template copies get the fixup's name, `name$local` with `scope:local`:
  with the plain name, the unit's assembly would call its own copy instead of the first one. A
  `_GLOBAL_.I.*` listed in another unit's ctor table must stay global (dtk renames a local one).
  dtk appends `_<address>` to any `scope:local` symbol that another unit references, so a target
  name like `name_80171CFC` means the symbol is really global (or a template's first copy, whose
  later copies then need `$local`, e.g. `unk_80155148.cpp`'s `search`/`rfind`). Static
  initializer stubs are `_GLOBAL_.I/D.<first global>` as the draft names them, not `fn_XXXXXXXX`.
  Functions that C code calls (dlmalloc's MORECORE, the `extern "C"` heap wrappers) are
  `extern "C"` in their own file. Rebuild the `build/GJCE8P/src` objects after renaming.
- STLport's string error paths are `puts(msg); abort()` (`__stl_throw_length_error` with
  exceptions off). A `bl abort` ends dtk's function, so the next routine needs its own symbol
  (`_M_deallocate` after `_M_throw_length_error`).
- STLport algorithm inlining depends on the comparator's size: in unk_801831B8.cpp the comparator
  needs reference parameters and an inline `strcmp` helper so that `__insertion_sort` stays out of
  line and `__final_insertion_sort` is inlined into `sort`. A `memmove` guarded by `last != first`
  is STLport's `copy` (`__copy_trivial`), whose inline layers count towards deferral.
- Float/double constants are emitted with each function (the pool is per function), in the order
  the functions are output: two functions using the same constant each get a copy
  (unk_80194040.cpp).
- A 64-bit argument takes an odd/even register pair, so after `this` it goes in r5:r6 and r4 is
  left unset (`Class_801992F4::fn_80199430(long long)`).
- An object's alignment comes from its type: a `.bss` gap before a unit's first object can mean
  8-aligned storage (unk_801831B8.cpp's in-place array has a `double` in a union, which also explains
  the padding word after it). A gap after a unit's last object can be the next unit's alignment
  (sn/ppcdown.c's `.bss` is 32-aligned, 8 bytes after the R250 generator's static instance).
- About 50 game files have an unreferenced, 8-aligned, 48-byte block of zeros in `.rodata`: a
  zero-initialized `static const` local of an inline function in a widely included header. GCC 2.95
  emits such statics where it parses the inline function, even if it's never used (a `static const`
  at namespace scope or an unused `static const` member is not emitted). Its real type is unknown
  (8-aligned: doubles or s64s); `src/elem/unk_static48.h` reproduces it. In the original it comes
  after the file's own constants, so files include that header last.
- A function-local `static std::auto_ptr<T> p(new T(...))` gives a guard in `.sbss` and an
  `atexit(__tcf_0)` cleanup that deletes the object (the timer/event manager in unk_80192DE8.cpp).
- `prodg_cmp.py` shows `bne <next function>` for some branches: ProDG leaves them as relocations
  against the section, so dtk names the nearest symbol. Not a real difference.
- `tools/prodg_cmp.py` makes brute-forcing statement/operand orders cheap; register-allocation
  differences usually come from how many inline-parameter copies a value goes through.
- More codegen tells: a `memcpy` whose two pointer arguments are both `char*` gets a `crclr` (like a
  varargs call), so the original passed a `void*`. A switch's decision tree depends on its case list,
  including cases that share the `default` body (`case 9: default:` in disk.cpp); separate `return`s
  for equal values stay separate tree nodes. A field written by callbacks may be `volatile` (it
  changes how the loop optimizer addresses it). Member-initializer vs. constructor-body assignments
  change the store order.
- Stack temporaries in inlined code: GCC 2.95's inliner keeps an argument's address as a constant only
  when the parameter is read-only (`integrate.c`), so the temporary's fields are read back from
  registers (`stfs f1,0x8(r1)` ...). References and `this` get a pointer register instead
  (`addi r9,r1,8`; `lfs 0x4(r9)`). The vector helpers in unk_8018D264.cpp take `const Vec` by value
  for that reason; assigning a whole vector is a word copy (`lwz`/`stw`). Scalar (pointer)
  parameters are substituted with a constant address too, except when the argument is the frame
  base itself (a local at offset 0 is a bare register), so the same inline can give different
  registers in two functions (unk_8018C784.cpp). When brute-forcing such code, also check the
  function order: an extra inline layer is what keeps a small function from being deferred.
- `-ds`/`-dG`/`-dL` etc. work with ProDG's `cc1plus.exe` (run it on `ngccc -E` output) and write
  RTL dumps next to the input; GCSE (`.gcse`) moves address computations after a test.
- Deferral threshold (GCC 2.95 `integrate.c`): a function is inlinable, and so deferred at -O3, if
  its RTL right after expansion (with inlined callees, before any optimization) has fewer than
  `8 * (8 + number of arguments)` insn/jump_insn/call_insn entries after the parameter copies
  (`this` counts as an argument). Count them in the `-dr` dump. A function that comes out
  deferred but isn't in the original needs that many more insns from inline layers that optimize
  away (accessors, small helpers); unk_8018BE6C.cpp and packablepool.cpp needed 2-17 more. A helper
  that returns `bool` usually changes the code (the value gets materialized), accessors don't.
- Inline member functions of a class whose vtable is emitted in the file are emitted too (all of
  them, non-weak), so a polymorphic class defined in a .cpp can't have unused inline helpers, nor an
  inline constructor: its users initialize it after `new` with the implicit one
  (unk_801844C4.cpp). The same goes for a header class whose key method is in the file: the timer
  manager (unk_80190F58.cpp) emits every inline member of its task and list classes in header order,
  so a helper that only other files use has to be a non-member (`fn_80191558_inline2`).
- The blocks of a `switch` come in the source order of its cases (the decision tree is sorted by
  value), and GCC cross-jumps identical tails, e.g. two `delete node` paths that end in the same
  jump (unk_801844C4.cpp).
- An implicit virtual destructor is queued where its class is defined: define the class after
  functions that must come before it in the deferred list (unk_8018BE6C.cpp).
- The engine's list iterators (`Class_8018BE6C_It`) have a user-defined copy constructor: that
  makes them BLKmode, so every `begin()`/`end()` temporary gets an 8-aligned stack slot and a store
  (`stw r31,0x10(r1)` before each comparison). `it = list.begin()` stores a temporary, but
  `Iterator it = list.begin()` doesn't. `!=` between iterators compiles to a materialized 0/1.
- A downcast of a pointer to a non-first base (`static_cast<Derived*>(node)`) checks for null.
  The unchecked `node - 0x24` comes from casting `this` (a CRTP node base's
  `static_cast<T*>(this)`, `Class_80182020_Node` in circular.h); `static_cast<T&>(*p)` still checks.
- Pointer arithmetic order (`add rX, rOff, rBase` vs `rBase, rOff`) and which value stays in a
  register can depend on an extra inline layer (circular.h's free list pushes through an inline
  taking `T*`).
- A float constant stored with `li`/`lis` + `stw` (0 and ±1.0f in the matrix code of
  unk_80194800.cpp) was written as its bit pattern through an integer pointer; `x = 0.0f` always
  gives a pool `lfs` + `stfs`.
- `mr r11, r3` before storing through the first argument: the function returns that argument
  (`Mat& f(Mat& m) { ...; return m; }`). A function returning a class by value gets the result
  address in r3 and its arguments from r4; identical `return Vec(...)` tails in different branches
  are not cross-jumped.
- A chained assignment `a = b = c = 0.0f` stores c, b, a in that order.
- A `memcpy` `crclr` isn't avoided by casting the arguments to `void*`; they have to go through an
  inline function's `void*` parameters (unk_80191CA8.cpp, disk.cpp).
- An `mr rSaved, r0` right after computing a value (`srwi r0,...`) means the expression was written
  more than once and CSE'd (`n / 2` three times in the timer manager's merge sort), not stored in a
  variable. A value left in r3 before a `blrl` is the callback's argument.
- An `if` around a whole block can hide behind a branch whose target `prodg_cmp.py` normalizes
  (`beq L`): when the full build fails, diff the DOL bytes (the timer manager's update skips the
  frame when its bucket is empty).
- Float branches: a false `>=`/`<=` test is `cror un,eq,gt` (`lt`) + `bns`; `bso` with the same
  `cror` is that jump inverted (an empty or cross-jumped then-arm, e.g. `if (d <= r) {X} else ...`
  with a second copy of X elsewhere). `<`/`>` give plain `blt`/`bge`/`bgt`/`ble`. A conditional
  move on `>=` becomes `fsel` (jump.c) whenever the jump condition is a plain one, which is
  context-dependent: unk_8018F7D0.cpp's maximum is still unmatched.
- Matrix element access (unk_8018D6C8.cpp, an `-O2` file): `m[i][j]` through `Mat::operator[]`
  keeps row pointers in registers, the original indexes `m.unk0[i][j]`; for a variable diagonal
  `m.unk0[i][i]` folds to `mulli 20`, while the original's `i*4 + i*16` comes from an inline
  accessor `(m, r, c)` (row and column are separate parameter copies). Writing a quaternion's
  fields through a setter inline avoids the temporary + word copy of `q = Quat(...)`, and an inline
  with the bounds as parameters keeps `hi - lo` from being folded to a constant.
- `if (c) { f(a); } else { f(b); }` with an inline `f` gives one copy of `f` that the other
  branches jump to (cross-jumping), which a single `f(c ? a : b)` doesn't (`fn_80191498`).
- Results computed into locals before the stores to an output reference avoid the input reloads
  GCC emits when the output may alias the inputs (the matrix-vector products in
  unk_80194800.cpp). Whether a field copy goes through an address register depends on the form:
  `Vec t(*(const Vec*)p)` and `Vec t = accessor()` give different code.
- `tools/prodg_cmp.py` writes to `build/prodg_cmp`; set `PRODG_CMP_DIR` to run several at once.
- A helper that one file inlines and another only calls (`bl`), with out-of-line copies in just one
  unit, is an inline in a `#pragma interface` header that unit implements; an inline defined
  later in the header than its user stays a call there (the bounding box tree's refit in
  unk_8017CF2C.h, emitted by unk_8017E22C.cpp). An out-of-line inline copy that writes through
  r3 without copying it first is a `void` method, not a constructor (constructors return `this`).
- A 64-bit mask held in a `long long` variable stays one DImode constant until after reload, so its
  32-bit halves are loaded separately even when equal; a literal operand is split word by word at
  expansion and CSE merges equal halves (the Morton decoder in unk_8017CF2C.cpp). `fold`
  reassociates `(x & C) & m` with a literal `C`.
- The operand order of `p + n` follows expansion order (an inline `begin()` is pre-expanded);
  `(T*)(n * sizeof(T) + (unsigned long)p)` gives the index-first `add` (the scratch vector).
- GCC 2.95 only turns explicit `return f(...)` self-calls into loops: a recursive walker whose
  last call is a branch to its top was written as a loop. A `for (;;)` with the test at the top
  isn't rotated, a `while (c)` loop is.
- An inline's by-value parameter whose address is taken keeps its own stack slot until the end of
  the block; a `const T&` parameter bound to an rvalue (a cast) uses a temporary that the next
  statement reuses (two `push_back`s sharing `0x8(r1)`).
- An STLport `vector` is 16 bytes with GCC 2.95: start, finish, the (empty) allocator, end of
  storage. A "capacity" test against `+0xC` is a vector, not a three-pointer struct.
- `Class_80107BB0_Vec` (the in-place vector) erases itself in its destructor: as a member, the
  erase's `memmove` guard and end-pointer store stay in the owner's destructor; for a dying local
  it folds down to the empty destroy loop (the renderable's destructor in unk_80132524.cpp).
- The renderables' list of "cells" is the shadows that fall on them (unk_8013864C.cpp's shadow has
  the flag, bounds, caster and receiver vector the renderable code uses); look for a later unit's
  class before inventing a placeholder struct for a pointed-to layout.
- A base virtual that is a bare `blr` can still take arguments: give it the signature the
  overrides use (the renderable's slots 3, 4, 14, 17), then rename its symbol to the new mangling.
- A header is `#pragma interface` when its small functions sit in one unit's deferred block, no
  other file calls them out of line, and every derived vtable elsewhere points at that unit's copy
  of the base virtuals (`elem/mud/nodegraph.h`: the node accessors and default virtuals). An
  implicit destructor of a class whose vtable is in another file is an external call; declare it
  as an explicit inline (`virtual ~Class_8010DED8() {}`) for it to be inlined into the derived
  destructors. A derived class with no members gets a destructor whose own vptr store is dead,
  so its vtable entry looks like the base's destructor (nodemenu.cpp's `Class_801148FC`).
  Written as `{}`, such a destructor keeps the vptr store; the implicit one passes its arguments
  straight to the base destructor.
- A polymorphic class whose virtual functions are all inline (no key method) gets a vtable and
  virtual copies in every file that constructs it; with SN's linker the vtable reference goes to
  the first copy, so the file's own copies sit unreferenced (the locator node: first copies in
  jackmain/pignodes.cpp, unused ones and a vtable after the 48 zero bytes in
  elem/mud/unk_801055C0.cpp). Name them like template copies (`$local`).
- Count a base class's vtable entries before giving it virtuals: the particle components' root
  `Class_8011FDF4` has only its inline destructor (a 0x18 vtable), and the eight component
  virtuals start in `Class_801201F0`. A polymorphic base whose destructor is its only virtual
  gets a vtable and destructor copy in every file with a derived inline destructor (first copies
  in elem/mud/unk_80116DBC.cpp); the derived destructors store that root vtable, because the
  stores of their own are dead.
- Secondary vtables are `_vt.<Derived>.<Base>`; a derived class that overrides none of a
  secondary base's virtuals reuses its parent's (the joint node stores the transform's
  `_vt.14Class_8011BA24.14Class_800FD1E0`). Thunk entries with a delta of minus the base's offset
  mean the class overrides those functions.
- A file without a static initializer emits its STLport template copies (`__node_alloc`, `find`)
  *before* its own functions, so such copies right after another file's `_GLOBAL_.I.*` stub start
  the next file (`unk_801053E8.cpp` begins with the pair at `801051D4`). Templates are
  instantiated when an inline function's body is parsed, even if that inline is never emitted:
  that is where the unreferenced `__node_alloc` and `find` copies come from.
- A test whose branches were merged leaves a bare `andi.` without a branch: `else if (f & 0x80)`
  with the same store as the `else` (gameshader.cpp's `fn_80103724`).
- Template functions instantiated at the end of the file are inlined into each other; a plain
  function calling a template keeps the call (the node registry's create functions call their
  allocation template, emitted after all of them). Its `if (p) return new (p) T; return 0;` gives
  the explicit `li r3, 0` that a bare `new (p) T` merges away.
- At `-O3` small ordinary (non-`inline`) functions are deferred too, and stay global, so a
  deferred function other files call can live in the `.cpp` (its assert has the `.cpp`'s
  `__FILE__`, cellportalgraph.cpp's `fn_800FB7C0`). Its string literals are emitted when it is
  compiled, so they sit in `.rodata` at its place in the source, before later functions' floats;
  its float constants come at the end with its code.
- An assert text with a macro already expanded (`"(lua_type(L, stkid) == 5)"` for
  `lua_istable(L, stkid)`) went through one more macro layer before `ELEM_ASSERT` stringized it
  (configtable.cpp). That file also uses Lua 4's compatibility macros: `lua_ref(L, lock)` is
  the `luaL_ref`/"unlocked references are obsolete" pair.
- `const` on a local changes its register allocation (the distances in the tree's insertion), and
  `const T& r = f()` keeps the returned temporary's address in a register.
- Files differ in how they write list loops: `It it; for (it = begin(); ...)` and
  `for (It it = begin(); ...)` give different stack stores, so try both. A test written as an
  early return (`if (!c) return 0; ...; return 1;`) is what gives the original's block layout
  in the sim object code.
- More split corrections: `unk_8015A22C`/`unk_8015A394` (two Lua binding files),
  `unk_8015D6A8`/`unk_8015DA50` (video modes, then the 2D batch), and `unk_801708C0`/`unk_80171F9C`.
  The curve sampler after the node registry's `_GLOBAL_.D.*` starts a file without `<new>`
  (no `bad_alloc`), which also holds the key search at `80172418` before `twig/Resource.cpp`.
- Hand-written asm in game files (the paired-single skinning and reflection routines) is
  reproduced as top-level `asm()` blocks (`asm_regs.h` spelling, as in `sn/ppcdown.c`). GCC emits
  them in whatever section is current: after `bad_alloc` that is `.rodata`, so start with
  `asm("\t.text\n")`. NgcAs crashes silently (0xC00000FD, no object, exit code 0) on branches
  outside `.text` and on duplicate labels; `prodg_cmp.py` then compares a stale `out.s`.
- A function whose `asm()` ends in its own `blr` (the GQR setters, a `dcbz` loop in
  `unk_8016AD5C.cpp`) leaves the compiler's `blr` as a separate 4-byte dtk function; put a label
  for it at the end of the asm, with `.type <label>, @function` and `.size <label>, 4` so objdiff
  has an instruction to compare (unk_8016AD5C.cpp). At `-O3` such setters get inlined, which duplicates the labels.
  The original calls them out of line, and `unk_8016AD5C.cpp` is an `-O2` file.
- A static array of objects whose element type has a destructor (even `{}`) gets a destroy loop and a
  `_GLOBAL_.D.*` (the clip planes in `unk_801697F4.cpp`); `Class_80191A44_Vec` has an element-destroy
  destructor (an empty loop before `~Class_80191A44`).
- File-scope `static const` tables are emitted at the end of the file, after the string literals
  of the static initializer: the node type registry's names come before its 52 attribute tables,
  and each table's strings come right before it.

## Matching the SDK

- **bfbbdecomp/bfbb links the identical SDK build** (same build timestamps, e.g. OS "Apr 17 2003
  12:33:06"). Its files only contain the functions BFBB's link kept (mwld dead-strips), so merge them
  function by function into the dolsdk2004 files instead of copying whole files. doldecomp/mkdd
  (Jul 2003 SDK) fills a few more gaps. Older SDKs (tww, re4, ...) often match where 2004 changed.
- Typical 2003-vs-2004 differences: build-date strings/macros, functions that only exist in 2004
  (check the DOL span before deleting: the next unit must start where the trimmed one ends), masks such
  as `&= 0x7F`, extra 2004 statements, and a different global order (which shifts `.sbss`).
- Prefer the older SDK copies (marioparty4, tww, oot-gc) over tp's 2004 `libs/dolphin` when a
  function differs: SJ's OSFatal has no EXI/retrace-callback resets (the EXI unlock loop is in
  `Halt`), GXEndDisplayList checks the dirty state instead of calling GXFlush, the DVD file
  functions have oot-gc's assert line numbers. The DVD asserts are `OSPanic`s even in release.
- dvdfs.c calls newlib's `_tolower` (SN's libc), not `tolower`.
- Unused statics still take `.sbss` space, and declaration order sets the layout (dvd.c has no
  `MotorState`; GXFifo.c's `CPUFifo`/`GPFifo` are static and come first). Data splits of a
  formerly stubbed file need checking once its strings exist (dvdfs/dvd `.data` boundary).
- The AX compressor table and DSP microcode (`ax/AXComp.c`, `ax/DSPCode.c`) are extracted from
  main.dol at build time like `LogoData`, declared as byte arrays (SJ's microcode is a different
  build from the 2004 SDK's). OSFont.c follows marioparty4's `ReadROM`/`ReadFont`, and
  `OSLoadFont` resets `SheetImage`.
- objdiff pairs functions by name, so a NonMatching unit at 100% can still have its functions in
  the wrong order: check the link (Matching) before trusting the score. Functions in reverse
  source order mean `-inline deferred` (OdemuExi2/DebuggerDriver.c, as in sms/oot-gc/pikmin2).
- Other decomps link with mwld, which dead-strips unreferenced functions, so their sources never
  verified the standalone copies that SN's linker kept (DebuggerDriver.c's `DBGWriteMailbox`;
  its register order needed a local in `DBGEXIDeselect`, unlike every other decomp's version).
- The 2003 MWCC fails on paths longer than Windows' MAX_PATH; compile other projects' files from a
  short path (e.g. a `subst` drive letter).

## splits.txt / symbols.txt rules

These break the build (SHA1 mismatch or dtk errors) without an obvious message:

- `.text` split ends must be 4-byte aligned, with exact symbol sizes and a label at each unit's
  end. Data split ends can be unaligned (dvdfs.c's `.data` ends at `802C6797`).
- For a Matching C unit, the data splits and symbols must match the object exactly for objdiff's
  data score (it counts a section only if it matches 100%): no alignment padding inside the
  range, and symbols.txt entries with the object's names and sizes (string literals can stay
  `lbl_` names). dtk accepts the padding gap before an aligned split; when the gap is larger than
  8 bytes, give the next split the alignment (`align:32`, AXComp.c's `.data`, OSRtc.c's `.bss`),
  otherwise dtk makes an `auto_` unit of it.
- Weak data symbols must be `scope:local` in symbols.txt.
- `LogoData` (Bink's logo movie, a binary blob) must stay `noreloc`.

Bytes no split claims become `auto_NN_<addr>_<section>` units. Data a unit references but its split
misses belongs to that unit (GXFifo.c's `.sbss`, OSFatal.c's `.bss`). Data-only files have no
`.text` to anchor them (lua/lopcodes.c, ax/AXComp.c, ax/DSPCode.c). Padding before an asm-only unit
goes inside its range, so the asm reproduces it.

What stays: the `-1` header and zero terminator of `__CTOR_LIST__`, and `__DTOR_LIST__`. These
are linker output. Every file with a static initializer owns its ctor slot; a file with both
owns only the ctor slot (see the fixup notes above). Also staying: the commons, the uninitialized
globals at the end of `.bss`/`.sbss` (`errno`, STLport's `_S_lock`, the GX state globals). dtk's
`common` split attribute emits `.comm`, which mwld allocates outside small data, so their sda21
references fail to link. After adding a unit's `.ctorsdtors` range, delete its object: the
fixup's decision is made at compile time.

## Bink

The sources come from the Night of 100 Frights decomp (mitsevox/n100f), adapted to SJ's 
slightly newer Bink build; `src/bink/README.md` lists the provenance, every change and 
the FFT/IJG notices. The BFBB decomp's Bink sources are mostly empty stubs and its 
headers are RAD's own: don't use them. Notes:

- SJ's Bink is built with `-G0`: every global is reached with `lis`/`addi`, and RAD's 8-byte
  alignment objects (`zigzagalign` etc., zeros) sit in `.rodata` next to their tables, which
  shows the declaration order and alignment that n100f's build (with `.sdata2`) can't.
- The names first came from BFBB's symbol map, aligned by function-size sequence, and were off by
  one in places: `binkread.c`'s small setters and most of `yuv.cpp`'s converters (renamed from
  n100f's source order). n100f's macro order is authoritative.
- `LogoData` is extracted from main.dol at build time (`extract` in config.yml, included as
  `bink/LogoData.inc` from `build/GJCE8P/include`), so its bytes stay out of the repository.
- ProDG can't use `include/dolphin`; the SDK declarations are in `src/bink/ngcsdk.h`.
- The sound backend (`bink/ngcsnd.c`) is a different design from n100f's (main-memory ring
  streamed to ARAM, three Unlock variants); it was written from the DOL. The ARAM allocator pair
  comes from the game through `BinkSetSoundSystem(BinkOpenNGCSound, &pair)`
  (`elem/mud/gamecube/unk_8014FA34.cpp`).

## newlib (SN's libc)

- SN's libc is newlib 1.8.2 with changes. The file boundaries follow newlib's archive order
  (`Makefile.am`, mostly alphabetical per directory) in the order the linker pulled the files in.
  A second run (setjmp, vfprintf, strtol, locale, reent, envlock, mbtowc_r) comes after string/.
- The RE4 decomp (adonis-singh/re4, `game/*.cpp` units) has SN's names for the files and
  functions newlib doesn't have: `sn_malloc` (stubs that panic "An external call has been made to
  'malloc'"), `strtod2`, `vfiprintf`, `math_support` (`sn_floor`/`sn_fmod`/`sn_log`/`sn_log10`),
  `fopen` (`snstd`, `_sn_sinit`, `_cleanup_r`, `_sn_iobf`), `fread`'s `memcpyalpha` and
  vfprintf's `fftoa`/`itoa`/`strround`. These files are in `newlib/libc/sn/`. SJ's version has
  a few extra functions (vfprintf.c's `fn_801BAD08`, `vfiprintf`'s wrapper).
- Every newlib file matches. The sources are stock 1.8.2 where SN didn't change a file; RE4's
  reconstructions (`src/game/*.c` there, matching for RE4 too) for fread, refill, ungetc,
  makebuf, strtod2, math_support, vfprintf and parts of fopen; and edits marked
  "Samurai Jack:" for the rest. SN's changes: no buffer frees (fclose, fseek, wsetup), no
  vsprintf_r/vsnprintf_r, vsnprintf returns -1 when the output didn't fit, abort only calls
  `_exit`, the heap goes through `_register_malloc` (sn_malloc, strdup's `_strdup_r`), strerror
  has no socket errors, fopen.c combines findfp.c with a 10-FILE pool and `_sn_IO_buf`.
- Flags: `cflags_newlib` (`-O2 -mstrict-align -DMB_CAPABLE -fno-common`; MB_CAPABLE for locale
  and mbtowc_r's JIS tables). SN's rewritten files fopen, fputs, fwrite, vfprintf and vfiprintf
  were built without `-mstrict-align` (word struct copies instead of byte copies), while
  printf.c and getenv_r.c need it. `CHECK_INIT` calls `_sn_sinit` without a prototype
  (`stdio/local.h`; the call gets a `crclr`).
- SN's linker kept every object it pulled in: objects nothing calls need `force_active`
  (vsprintf, sn_buf). Unused `static const` scalars still end up in `.sdata2`, which is how
  math_support's constants show SN's file layout (an extra infinity, shared two54/zero).
- `errno` is a common symbol at the end of `.sbss`, not in errno.c's split.
- Game code calls `vsnprintf`, `strdup` and `ceil` by name. ProDG's `<stdio.h>` (`size_t` is
  `unsigned int`) comes in through STLport's `<new>` in some files but not others.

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

`tools/ghidra/decompile.py` exports Ghidra's decompilation of a unit (as named in splits.txt) or an
address range to `build/ghidra/decomp/<unit>.c`, opening the project read-only. Useful for the
structure of large functions (inlined STLport code, struct layouts, which helpers another unit
emits out of line); the asm is still what has to match.

## Working conventions

- Functions that can't be matched keep their real body (or a stub when nothing better exists) with a
  `NON-MATCHING` comment in the function body; the file is then `NonMatching` in configure.py.
- Game files are written as first drafts for now: one compile/compare pass to catch real mistakes,
  `// NON-MATCHING: first draft` on whatever doesn't match, then the next file. Fully matching
  them comes later.
- unk_8017E22C.cpp is built at `-O2` (its functions call each other instead of inlining). With
  `#pragma implementation`, all of a header's inline functions are emitted, accessors included.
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
