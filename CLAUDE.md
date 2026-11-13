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

## jackmain (the game itself)

- Shared declarations so far: `jackmain/unk_80065CA8.h` (characters `Class_800683D4`, their
  parameters, the controller base `Class_8006BB78`, character spawn descriptors),
  `jackmain/unk_80004D5C.h` (movement controller), `jackmain/unk_8003F26C.h` (the enemies' AI
  controller `Class_80044144` and its behaviour tasks), `jackmain/unk_80099B2C.h` (the mover),
  `elem/unk_80149624.h` (sweep hits), `jackmain/vecops.h` (vector operators). Fields and method
  signatures come from callers; fix them when the defining file is drafted.
- Enemy behaviours (`unk_80006514.cpp`, `unk_8000E52C.cpp`, ...) are tasks of the AI controller's
  scheduler (`Class_80184D48` via `Class_8000E4D0`, which only has `unkC` = controller and
  `unk10`). Most keep a step counter at 0x14, but it is each class's own field: some keep a path
  or a target point there. Each has a factory `(Class_80044144* ai, const char* arg)`; factories
  and message handlers are registered by name in the static initializer (`fn_8004ABA4` /
  `fn_8004AD9C`, written as static registration objects like `ELEM_RESTYPE`).
- Message structs passed to `fn_8014A464` are built through a constructor (the address stays in a
  register), e.g. the hit message (type 3) and the knockback (type 0x29).
- The movement controller's accessors are ordinary member functions defined in the `.cpp` after
  the big functions (deferred, global), not in-class inlines.
- The task base `Class_80184D48`'s other virtuals: `fn_80184D14` (started), `fn_80184D18`
  (stopped), `fn_80184D1C(int msg)` (an event: a `const char*` such as "WAKE_UP",
  "BREAK_PLATFORM", "BLOCK_L", "FALL", sent to the node's tasks with `fn_80184F74`). The DOL's
  vtables show which class overrides which (jackmain/aicombat.cpp).
- "Start a task with these parameters" helpers (`fn_8003AAAC`, `fn_8003AD98`, `fn_8003A388`, ...)
  are ordinary small functions defined after their class: deferred and emitted, and inlined into
  every later caller (callers before the definition keep a `bl`). Factories registered by name
  always take `(ai, const char* arg)`, even when they ignore the argument.
- The registrations (`JACK_BEHAVIOUR`, `jackmain/unk_8003F26C.h`) and the named level variables
  (`Class_801053E8`, e.g. "spawnMadJack") are interleaved in the static initializer: define them
  together at the end of the file, in the original's order.
- Tasks that derive from `Class_80191558` (bone watchers, projectiles) have an explicit destructor
  that unlinks them (`if (fn_80191558_inline()) fn_801913F8();`); behaviour tasks with a timer
  (`Class_800DFF98`) usually stop it in an explicit destructor. An explicit destructor stores the
  vptr first, which tells it apart from an implicit one.
- Projectile descriptions are `Struct_800C2FE0` (`jackmain/unk_800C1388.h`), static objects in
  `.data`.
- A behaviour task class whose constructor has no out-of-line copy in the original has no
  user-declared constructor: its "start" helper (`Class_80044144::fn_80047CFC` etc.) does `new T`
  and assigns the fields (an inline constructor of a class whose vtable the file emits would be
  emitted too, like `Class_80044D6C`'s at `80049AD0`). Updates start other tasks through these
  helpers: inlined if the helper comes earlier in the source, a `bl` if later. The deferred
  implicit destructors give the order of the class definitions (jackmain/unk_8003F26C.cpp).
- The turning helpers `fn_8003F3B0`/`fn_8003F4E4`/`fn_800475E0` return the `Quat` by value.
- A task class without a user constructor whose members have constructors (two
  `Struct_80149624_Hit`s) gets its synthesized constructor emitted out of line after the deferred
  functions, and its helper calls it (`__14Class_80052CB8` in jackmain/unk_8004EAC4.cpp).
- The behaviour registry (jackmain/unk_8004A994.cpp) is two function-local static
  `std::map<std::string, fn>` (factories, message handlers), looked up with `operator[]`; the
  `__tcf_N` atexit cleanups of such statics must be `scope:local` in symbols.txt (several units
  have a `__tcf_0`). A materialized 0/1 in a test is an inlined small method that returns `int`
  (`fn_8004E18C`, "paused"): such methods are defined before the large functions that use them.
- The behaviour task base `Class_8000E4D0` has an explicit inline `virtual ~Class_8000E4D0() {}`:
  every behaviour file has a copy of its vtable (`__pure_virtual` in the update slot) and of its
  destructor (`$local`, the last deferred function), and the derived destructors store the first
  copy of that vtable.
- Most jackmain files have the bone names "m_root" ... "m_waterSurface" in `.rodata` after the
  node graph's "NULL" and eight unreferenced pointers to them first in their `.sdata`: eight
  file-scope `static const char*` in a widely included header (`lbl_80065CA8_0`..`7` in
  `jackmain/unk_80065CA8.h`). The detected jackmain `.sdata` splits are shifted by that table:
  each range starts 0x20 bytes after the file's own table, which sits at the end of the previous
  unit's range (cardmenu.cpp's real `.sdata` is `803BE510`-`803BE54C`). Fix them per unit when
  matching; tableless units in between (dynmusic.cpp, unk_800034C0.cpp, ...) need their own
  boundaries, and the symbols spanning the old boundaries need splitting.
- A `strlen`/`atof` of a string literal inside an update is a factory inlined into it (the
  spiderbot factory with "" and the chicken's with "-1" in jackmain/unk_8005AC14.cpp): factories
  are ordinary functions, deferred, and defined before the updates that restart a behaviour.
- Giving a first copy (of an inline virtual or destructor, e.g. `_._14Class_8010AC9C` in
  jackmain/unk_80062640.cpp) its real name breaks the DOL if later units' copies already have that
  name as `scope:local`: their references to the first copy then bind to their own copy. Rename
  the later copies to `name$local` at the same time.
- The debug menu (jackmain/unk_80062640.cpp): submenu classes have an out-of-class destructor (a
  key method), which is what emits their inline members (constructors and unused helpers); their
  fill functions are inline, so even the big ones sit in the deferred block.
- An uninlinable inline function (the varargs `fn_8004E8B8`) sits in the deferred block at its
  definition only if a non-deferred function calls it; called only from deferred functions, it is
  emitted after them (jackmain/unk_80059FAC.cpp, whose "play_anim" factory comes out deferred).
- The character (jackmain/unk_80065CA8.cpp) is `Class_8014A6C8` (the drawn sim object of
  `elem/unk_8014928C.h`: `Class_80149CAC` + the renderable `Class_80133938` at 0x90) plus the
  transform node `Class_800FDA70` at 0x128, the parent of its effects (`static_cast` to it is the
  null-checked `c + 0x128`). GCC 2.95 can't resolve an ambiguous data member, not even with a
  using-declaration, so the renderable's fields that the sim object also has are `unk74_r`,
  `unk78_r`, `unk7C_r` (offsets within `Class_80133938`), and `Class_800FDA70` has its child list
  as a member (`unk0`) rather than as a second `Class_801960B8` base. Its guns are
  `std::auto_ptr`s (`fn_8006BBD4` is `reset`); all characters are in a
  `hash_map<int, Class_800683D4*>` by id, whose `vector<void*>` `reserve`/`_M_fill_insert` are
  the first copies other hash map users call (the later copies are `$local`).
- The unit after the character (unk_8006C170.cpp, the spawn descriptor) starts at `8006BE88`
  with a `__node_alloc` pair, then its static initializer (its `_GLOBAL_.I` is at `8006C340`).
  The function after that stub is a file of its own without `<new>` (unk_8006C36C.cpp, its
  `.rodata` is just its strings). The three units' `.sdata` ranges were split out of the
  character's detected one (each starts with its bone-name table). Likewise the version string's
  function after unk_8006C418.cpp's stub is a file without `<new>` (unk_8006CA04.cpp), and the
  next file starts with its static initializer (unk_8006CA10.cpp: only small functions, so they
  are all deferred after it).
- jackmain/dynmusic.cpp's assert `!streaming::queueLength()` names elem/unk_80145348.cpp's
  queue length function: a namespace function, which GCC 2.95 mangles `queueLength__9streamingv`.
- The front end (jackmain/frontend.cpp) is a static array of 41 pages (`Class_800710F4`, 0x134:
  back page, an optional "please wait" callback, title, two `vector`s of items) whose ids come
  from a counter at init. Its items derive from the menu item base of `jackmain/unk_8009247C.h`,
  whose constructor is defined in jackmain/pausemenu.cpp and called by the other menu files;
  frontend.cpp alone inlines it (its own `inline` definition, with an uncalled copy and its own
  base vtable). Item sizes
  and title positions are a two-float struct passed by reference (copied as words). Its `.sdata`
  starts at its own bone-name table (`803BE6A0`), and game.cpp's starts at `803BE710`.
- The game (jackmain/game.cpp, `Class_8007B584`) has an interface base whose only virtual returns
  the player (vtable at 0) and the timer task at 4. The values that persist between levels are
  three `hash_map<const char*, T, hash<const char*>, eq>` named by their asserts
  (`persistantFloatValues`, `...Byte...`, `...Bool...`); the level resource's first member is a
  self-relative `collisionSection` (1: none), from the assert `level->collisionSection ||
  asCutScene`. Its `.text` ends at `80085230`: the `__node_alloc` pair after its `_GLOBAL_` stubs
  starts the next file (`unk_80085230.cpp`, only headers: the pair, then its static initializer).
  Shared declarations moved to headers for it: `elem/mud/resourcemanager.h` (the file name set),
  `jackmain/dynmusic.h`, `game/unk_800F5AE0.h` (the camera).
- Every jackmain file's `.sdata` also ends with three unreferenced zero words (cardmenu.cpp,
  frontend.cpp, game.cpp, unk_80085230.cpp): probably statics from a header, emitted at the end of
  the file. The drafts declare them as file globals for now. From `803BE7CC` to `803BE89C`,
  `.sdata` is only such table + three-word groups, one per file: unk_80086B44.cpp (`7CC`), then
  JackArmor.cpp, unk_80089A78.cpp, unk_8008A768.cpp, unk_8008B878.cpp (`87C`); unk_80087C70.cpp
  has none. The splits have these ranges.
- The weapon hit detection (jackmain/unk_80086B44.cpp, `Class_80086B44` in
  `jackmain/unk_80065CA8.h`) has 21 bone slots, named through `unk2A8[i]`; its hit callbacks
  get the slot index (`int`), which they pass back to slot 0 of its vtable for the bone's
  position. Its string setter (143 instructions) is in the deferred block: GCC 2.95 applies the
  inlining size limit only to functions not declared `inline`, so an explicitly `inline` function
  of any size is deferred (and emitted when its class's vtable is). Its per-slot `vector`s keep
  STLport's empty element-destroy loops in `clear()` and the destructor, so the element is a class
  (`Struct_80086B44_Hit`), not a bare pointer: pointer elements have no loop.
- `jackmain/JackArmor.h` (the armor, named from JackArmor.cpp's asserts `armorType`/`typeInfo`;
  its type table is `.data`) and `jackmain/unk_800DFF98.h` (the timer, formerly declared in
  game.cpp, aicombat.cpp and unk_8003F26C.cpp). Armor hides Jack's lower arms, hair and ponytail by
  scaling their bone overrides by 0.
- Many jackmain files (game.cpp, JackArmor.cpp, missiontracker.cpp, unk_80065CA8.cpp,
  unk_8008B878.cpp, unk_800A0344.cpp, unk_800A4E94.cpp, ...) have a copy of an `_Rb_tree::_M_erase`
  whose first copy is at `8004C604` (unk_8004A994.cpp, next to the behaviour registry's two). It
  is `map<std::string, Class_800D63C0*>`'s (now named that way in symbols.txt): the overlay
  manager's map in `jackmain/unk_800D46E4.h`, instantiated by that class's inline destructor in
  every file that includes the header (directly or through a header still to be found). The
  drafts other than game.cpp don't include it yet, so they lack the copy (and the `__node_alloc`
  pair that comes with it).
- jackmain/unk_8008B878.cpp is the game's platform types (`Class_80126214` subclasses made by
  surface name through `fn_801260E4`): shrines, essence locks, locks, switches, ladders, relics,
  traps, respawn points, water. Each class has its message handler in the .cpp (the key method),
  so its inline members (destructor, constructor, accessors) are emitted at the class definition in
  the deferred block; water's virtuals are all inline, so its vtable and virtuals come with the
  template that constructs it, at the end. The allocation template `fn_8008D688<T, A>` is in
  `elem/mud/platform.h` (first copy here). A varargs template member (`Class_8008D2AC<64>`'s format
  function) is emitted in the deferred block where its first caller is defined: here that put the
  shrine's question function after the deferred answer callbacks in the source.
- More shared headers: `jackmain/unk_800034C0.h` (the player's interaction task and its button and
  stick messages, type 0 and 1; its pointer `lbl_803BFCD0` is defined in unk_8008B878.cpp per the
  split) and `jackmain/missiontracker.h` (`Class_80093A94`: essence, the health/power/zen levels
  and their prices at 0xF4/0x104/0x114).
- The `.sdata` table + three-word groups continue to `803BE938` (unk_8008DA04.cpp,
  unk_8008F984.cpp, unk_80090AA4.cpp; unk_8008F984.cpp has one more word), and unk_8009166C.cpp's
  starts at its table, `803BE938`.
- jackmain/unk_8008DA04.cpp is the lock-on reticle (`Class_8008DA04`, a transform node + task
  like the bow and sword). Its "forget the targets" helper only inlines (and is deferred) when the
  references are cleared with a plain unlink-and-null (`Class_801960B8_Ref::fn_801960B8_inline4`);
  the relinking `fn_801960B8_inline3(0)` puts it over the size limit. A task constructor that reads
  its character's scheduler reads `c + 0x60` directly: write `c->Class_80191558::unk8` (a cast to
  the base pointer adds a null check).
- jackmain/unk_8008F984.cpp is the enemies' rescue-call board (`jackmain/unk_8008F984.h`, a
  task cleared every 30 frames; its global instance `lbl_802CAC84` is in unk_8003F26C.cpp). Its
  `.sdata` has an unreferenced `0xB1BA` word after the three zero words, and its `.rodata` (like
  unk_8008DA04.cpp's) an unreferenced `"basic_string"` after the 48 zero bytes.
- jackmain/unk_8009166C.cpp is `main()`: the command line (`-player`, `-loc`, video modes, debug
  settings such as "slow motion"), startup, and the frame loop (`fn_8009166C` gives one or two
  60 Hz steps per frame, carrying the remainder). What it sets up is one struct,
  `lbl_802D06FC` in game.cpp (`jackmain/game.h`: data root, player species, level, start locator):
  it is written through one base pointer, which is also why other files read the species with
  `lis`/`lwz`. `main` passes `&argc, &argv` to the platform startup `fn_80197828` (which ignores
  them), declares `lbl_803BF24C` as a scalar (small-data store; unk_8015DA50.cpp defines five), and
  sets particlething.cpp's "no particles" setting, so that one isn't `static`.
- jackmain/unk_8009247C.cpp is the menus (`jackmain/unk_8009247C.h`: a menu of 20 pages, each
  with a per-frame callback, a back page, a title from the "frontend" string table and a
  `vector` of items) and an animated picture item. Its `.rodata` has no "NULL" or bone names: it
  doesn't include the node graph or character headers. The item base's inline defaults are
  emitted here in vtable order wherever the derived vtable needs them (this file's copies of
  four of them are the first ones other files' vtables use; frontend.cpp's vtables use frontend's
  own, now `$local`). The text template `fn_80078F5C<char*>` has a copy here too.
- `.sdata` after `main`'s (`803BE938`-`803BE980`): unk_8009247C.cpp has no bone-name table, only the
  three zero words (`980`-`98C`); missiontracker.cpp has `98C`-`9B8` (table and zero words);
  unk_8009627C.cpp `9B8`-`9C4` (zero words only); options.cpp `9C4`-`9C8` (its save file name
  pointer, no zero words); pausemenu.cpp's table is `9C8`-`9E8`.
- A whole number read from a config table (`"numMovies"`, `"defaultMusic"`) goes through
  `Class_800FBE84::fn_800FBE84_inline(key, int def)`: the original converts the default at run
  time from a register (`li r0, 2` + `xoris`, the table's address in a saved register), which
  neither a literal (folded to a float constant) nor a variable gives.
- jackmain/unk_8009627C.cpp (the movie names, a `vector` of 1 KB strings with a copy constructor
  and an empty destructor) is linked as Matching. jackmain/options.cpp (`jackmain/options.h`: the
  sound/music/rumble volumes and three bus volume controls, `game/unk_800F0344.h`) matches
  except for its resource-type registrations; its `.bss` object is `802D0F00`-`802D0F30`, so
  pausemenu.cpp's `.bss` starts at `802D0F30`. Its setters are defined before the settings
  reader, which inlines them; their float constants still come with the deferred copies.
- jackmain/unk_80099B2C.cpp is the mover (`Struct_80099B2C::fn_80099B2C`: up to 7 sweeps per
  move, keeping the highest, flattest and lowest hits, sliding with friction 10, or 0.2 on a
  material with flag 1, and a bounce per hit from `lbl_8026D898`) and the surface tests by
  material name (`Struct_80149624_Mat::unk10`: "grass", "sand", "water", "lethal"). A hit's
  `unk1C` is a float (how deep it is in). The scheduler frame time it divides by is the hit
  object's `Class_80191558::unk8->unk18`. Its `.sdata` is `803BEA14`-`A28` (no bone-name
  table); pickup.cpp's starts at `A28`.
- jackmain/pickup.cpp (`jackmain/pickup.h`): the 30 pickup kinds (`lbl_802D0F3C`, built by the
  static initializer: kind, name, effect, mission tracker type; no destructor, so no exit code),
  a `std::list<char*>` of their names (`fn_8009B7AC` looks one up by name; its callers pass the
  species' drop name `Struct_800683D4_Params::unk210`), the pickup sim object `Class_8009B8BC`
  and its spawner task `Class_8009D984` (transform node + task, an explicitly `inline`
  constructor: deferred although it's big, and inlined into the pickup's). Its asserts name the
  mission tracker pointer `g_pMissionTracker` (was `lbl_803BFCB4`). Its matrix helper scales an
  uninitialized `Mat` (the original never sets it to the identity).
- jackmain/pignodes.cpp is the "critterGenerator" node (`Class_8009FC28`: the locator node, a
  task, the character owner `Class_800FCE04` at 0x3C and a point set `Class_800ECB38` at 0x44).
  Its asserts name `nPoints` (0x5C) and `index`. The owner class has three placeholder
  declarations so far: `Class_800FCE04` (elem/mud/unk_800FCC7C.cpp, whose virtuals take a
  `const Vec&` where pignodes.cpp's overrides take a point index), `Class_800683D4_Owner`
  (jackmain/unk_80065CA8.h, slot 0 is really the destructor) and `Class_8009B8BC_Owner`
  (jackmain/pickup.h); unify them when matching. The node type's data after the common part is
  the critter name, the spot name, the point count and the points (self-relative). The node
  registry's allocate/create functions are templates here (the create copy comes after the
  other templates at the end).
- jackmain/unk_800A0344.cpp is the follow camera (`Class_800A0484`, a `game/unk_800F5AE0.h`
  camera; game.cpp makes it with `fn_800A495C`). Its mode functions are virtuals (slots 34-44)
  taking `(dt, const Struct_8014A904& state, pad)`: the target's state, whose position is what the
  camera follows, and whose float at 0x1C allows turning it. The mode word at 0x124 selects them
  in the update (0x80: turn behind the target). Its sweep radius `lbl_803BFE2C` and the near plane
  width come from one inline of the field of view (folded for the global). The camera base's
  `fn_800F5A34` takes a `const Quat&`. The unit's `.sdata` is `803BEA84`-`803BEAE0` (two groups
  of three zero words, around the float `lbl_803BEAD0`), and the next file's starts at its bone
  table (`803BEAE0`). The 16 unreferenced `.sbss` bytes at `803BFE1C` are where the draft's 13
  resource-type registrars land.
- jackmain/unk_800A4E94.cpp is the player's controller (`Class_800A5794`, 0x208 bytes, a
  movement controller; its factory is `fn_800BEA0C`), about 100 KB of code, drafted in address
  order over several rounds (the file says how far). Its `.text` ends at `800BF41C`: the
  `__node_alloc` pair after its `_GLOBAL_` stubs starts the next file (renamed
  `unk_800BF41C.cpp`, which has a static initializer and a few small functions). Its `.sdata`
  ends at `803BEC6C` and its `.sbss` at `803BFEE0`. The detected `.sdata` splits after it were one
  word late, cutting each bone table into a 4-byte symbol and a 0x1C one: the real starts are
  `unk_800BF41C.cpp` `C6C`, `unk_800BF880.cpp` `C98`, `unk_800C1388.cpp` `CC4`, savegame.cpp
  `CF0` (table + three zero words, 0x2C each). The player's detected `.sbss` also took the next
  units' variables: `unk_800BF880.cpp` `EE0`-`EF4` (its static's guard and 16 unreferenced
  bytes, placed there for now), savegame.cpp `EF4`-`F1C`, savegamemenu.cpp `F1C`-`F40`,
  `unk_800C9BB4.cpp` from `F40` (the pad `lbl_803BFF44` is its).
  - Each frame it fills a struct of what the pad and the character say (`Struct_800A4FAC`: a
    rotation matrix first, the sticks, the camera heading, the ground under it). Its buttons at
    0x80 are 1-bit bitfields (held/pressed pairs; masked stores in the original are bitfield
    assignments), and so are the flags at 0x88 and 0x90.
  - The combos are the Lua table `combatScripts.combatNodes`: nodes (`Struct_800A6868`, four
    `std::string`s, the animation and sound, and a `vector` of links of a condition, a call-up
    sequence of inputs and the "then_goto" names) in a `std::list` at 0xBC.
  - The tunables are `.sdata` globals read from "controlSettings" (difficulty-suffixed `_E`/`_H`
    keys by `g_pMissionTracker->unk4CF0`). `lbl_803BEB9C` is its lock-on reticle (the class moved
    to `jackmain/unk_8008DA04.h`; the camera reads the locked target and the reticle's position),
    `lbl_803BEB98` the armor (`JackArmor.h`), `lbl_803BEB94`/`lbl_803BEB90` the sword and bow.
  - The original inlines the movement controller's destructor here, so in the original it is an
    inline function. `fn_800A4E94` (find a ladder along a sweep) returns the sweep's result.
  - The deferred block's order places its small members in the source: the punch/kick/swing
    sounds (`fn_800BDF0C`/`DFD0`/`E018`, whose strings sit between `fn_800AAFA4`'s floats and the
    hit sparks') come before `fn_800AB654`; the already-hit check `fn_800BE288` comes between
    `fn_800ADEE0` (a `bl`) and `fn_800AF188` (inlined). The kick's lone `rand()` is
    `switch (rand() % 1)`.
  - `fn_800AD574` is three instructions with a 0x260-byte frame: an early `return;` before an
    effect body (its "fx_monster_hit" string survives in `.rodata`) reproduces it.
  - `unkAC` is a `vector` of what the limbs and the sword (limb 9) have hit, with the frame;
    `lbl_8026D9B4` (the start of the big `.data` blob) is the limbs' bone names. The unit's `.data`
    split is 272 KB (`8026D9B4`-`802B0100`, surely not all its own): any `.data` in the draft makes
    objdiff diff it against that whole range, which took the progress report from 4 s to over two
    minutes. Keep the draft's `.data` empty (`extern` declarations) until the split is narrowed.
  - The state dispatch `fn_800B40AC` is a `for (;;) switch (unk12C)`: unhandled states and the
    hat weaving's unknown steps loop back to the switch. Its reticle setters
    (`fn_8008F3DC`/`F64C`/`F514`, which forget the targets when a value changes) are inlined in
    the original, so they are inline in the reticle's header there (the draft calls them).
  - `lbl_803BFE9C`..`lbl_803BFEB0` are setting handles (`Class_80183234`). `lbl_802D3A24` is a
    task (`Class_800BF2B8`, vtable `802328B8`) that freezes the game for a few frames when a hit
    lands, through jackmain/game.cpp's speed setters `fn_80084FCC`/`fn_80084FDC` (not rumble).
  - The input struct has a constructor (`fn_800BDD68`) and a `vector<int>` at 0x134; 0xB8/0xC4 are
    what it stands on: how far it moved and its velocity (the jump and ground code clamp to its
    vertical speed).
  - `fn_800B81E4` is a virtual the player class adds (the slot after `fn_80006208`), returning
    `int`. The sound helpers `fn_800BE598`/`BE6BC`/`BE7A8` (random pitch, plain, the looped sound
    at 0x1DC) are defined between `fn_800B9DF8` (which calls `fn_800BE598` out of line) and
    `fn_800BB51C` (which inlines the other two); code before them that plays sounds is its own.
  - The shuriken and arrow throws keep a function-local static array of five projectile
    descriptions each (one per sword element, `802D3820`/`802D38FC`, guards `803BFE74`/`78`).
  - The static initializer's globals (setting handles, the `sword_handle`/`sakai_mode`/`Pad*`
    level variables, the fall height `sqrt(250)`, an effect and the freeze task) come after the
    13 resource-type registrations, all defined before `fn_800B3628`. The freeze task's members are
    the last deferred functions in the original (`800BF2B8`), so they are defined at the end
    there; the draft defines them in the class, which queues them too early. `fn_800BCDA4`
    (non-deferred in the original) comes out deferred in the draft.
  - The head look-at (`fn_800BC6A4`) turns towards the bone's own direction: the target's
    direction is computed into a copy that is never read.
  - The deferred block's order places its members (from which functions call each one out of
    line): the input constructor and the small helpers up to the button checks before the punch
    sound; `fn_800BE350`-`BE458` after the slide; `fn_800BE4D4` between the update and the dispatch
    (whose two static objects' `__tcf_1`/`__tcf_2` follow); the vengeance and shirt helpers after
    `fn_800BE7A8`; slow motion (`fn_800BEF6C`/`BF00C`, the music's volume control
    `Class_800F05D8`) after the Sakai functions. The `'wave'`/`'body'` lookups (`fn_8000E4A4`,
    `fn_800BF22C`) are inline functions defined at the end (earlier calls stay `bl`, as in
    jackmain/pickup.cpp), and so are the freeze task's virtuals: with an out-of-line virtual the
    class gets a key method and its inline constructor an out-of-line copy the original lacks.
  - A by-value `Vec` parameter that the original copies again before passing it on
    (`fn_800BEBC4`) is an explicit local copy in the source.
- jackmain/pausemenu.cpp (`jackmain/pausemenu.h`, `Class_800996E4`: the menu of
  `jackmain/unk_8009247C.h` plus `m_bAlreadyInitted` (assert) and its three pages) has its own
  item classes like frontend.cpp's (a button with an argument for its callback, a text button,
  a four-level slider and an on/off switch), its own `static` `g_font`, and the pad helpers the
  menu header declares. In the deferred block the items' trivial in-class virtuals come first
  (after three copies of the base's defaults), then the base constructor, the `sprintf` helper
  and the out-of-class members (constructor, reload, chosen/left/right/default); four more
  copies of the base's defaults end the file (not reproduced yet). Its `.sdata` starts at its
  bone-name table (`803BE9C8`).
- jackmain/missiontracker.cpp (`jackmain/missiontracker.h`): 75 levels' villagers and relics
  (from the Lua tables `maxvillagers`/`maxrelics`), the shrines' levels and prices
  (`relicPowerups`), the swords (`swordPowerups`; each realm's sword in `lbl_8026D7A8`), the
  pickups seen, the missions' names, and the copy in a save slot (`Struct_800C6E18`, 0x10680
  bytes). Field `0x50` is `m_whichRealm` (assert); `PD_MAX_PICKUP_TYPES` is 23. Movies stand for
  levels through a local table of 7 pairs. Its map `_M_erase` copy is `80095550`.
- `Class_80107BB0_Vec`'s assignment is an uninitialized copy of the source's elements into its own
  storage, with the end pointer stored once at the end (no element-by-element overwrite, no
  destroy loop). That is what every `fn_v02` cell override assigns with; the change raised all of
  them (effectGraph's `fn_8015710C` now gets inlined into `fn_801574F0`, which the original
  doesn't). When a local cell list dies, the original's erase in its destructor is an
  element-copy loop (`srawi.` count, `lhz`/`sth`) rather than the header's `memmove` (the reticle's
  override, unk_80090AA4.cpp's locator lookups); unexplained so far.
- jackmain/unk_80090AA4.cpp is the scripts' character functions (`find_critter`, `make_critter`,
  `warp_critter`, ...; static `lua_CFunction`s, `scope:local`), registered by `fn_80090F64`. A
  locator is `node->fn_801109D4()` (a `Class_800FD498`); its position is its attributes 1-3
  through `fn_800FD588()`'s matrix, its rotation `fn_80107F2C`.
- jackmain/unk_800BF41C.cpp only implements `jackmain/unk_800BF41C.h` (`#pragma implementation`):
  a task with a value and a character reference whose members nothing in the DOL calls (they are
  emitted in header order with its vtable), and a static member that runs a powerup type's
  behaviour by name.
- jackmain/unk_800BF880.cpp is the powerup types (`jackmain/unk_800BF880.h`, the Lua table
  `powerup.type`: icon, icon3d, duration, effect, behavior): a `vector` of the types (each
  constructor adds itself) and a function-local static `map<string, fn>` of behaviours, as in the
  behaviour registry. Its `duration` default is `fn_800FBE84_inline(key, 0)`: the int `0`
  through the inline's parameter becomes a hoisted double `0.0` (`lfd` + `frsp`), which also
  makes the loop hoist its other invariants.
- jackmain/unk_800C1388.cpp is the projectile (`Class_800C1388` in `jackmain/unk_800C1388.h`,
  formerly the callers' `Class_800C1644`): a transform node and a task (like pickup.cpp's
  spawner) with a copy of its `Struct_800C2FE0` description at 0x20, its owner and homing target as
  references, and its position as a point with its cell (`Struct_800C1388_At`, which aicombat.cpp
  and the player now use; unk_8000E52C.cpp's callers cast). Its own virtuals after the destructor
  are the hit handler (slot 11, nonzero: it is gone) and the timeout (slot 12). The accessors are
  in-class inlines, emitted first in the deferred block, then the destructor (declared after them),
  the fire function `fn_800C2FE0`, and the members defined before the constructor; the target
  setter `fn_800C308C`'s body also appears written out in the target search. The homing turn
  rotates the direction by a `Quat` copied from the direction vector's own 16 bytes (the fourth
  float is whatever follows it on the stack).
- jackmain/savegame.cpp (`jackmain/savegame.h`): the save slot `Struct_800C6E18` (0x10680 bytes:
  the checkpoint's level, spot and start position, the player's values, the missions, 75 levels'
  names, their node graphs' state in a 60000-byte area with an offset table at 0x10384, the
  persistant values at 0x104B4, villagers/relics, percent complete, movies). frontend.cpp, game.cpp
  and missiontracker.cpp now use the header instead of their own partial copies (game.cpp's had
  the fields after 0x48 at wrong offsets). What is written to the card ("SAMJACK", 0x41A10 bytes) is
  `lbl_802D4118`: a 16-byte header and four slots; `lbl_80315B28` is the same again for reading,
  and `lbl_802D40A4`/`lbl_80357538` the save's identity (an MD5 of the time; 2 bytes of it are
  written as the second file part). The card lists are STLport `vector`s of `mc::Slot` (the memcard
  declarations are copied from elem/mud/gamecube/memcard.cpp). The function-local statics come
  first in `.bss`: two go-to requests (game.cpp's `Struct_802CF974`) and a start position
  (`Struct_802D3D78`, whose constructor sets the cell to -1). The asserts' line numbers place the
  deferred save functions (`fn_800C6A54` at 316, `fn_800C6BAC` at 386) between the checkpoint
  (273) and the graph load (500); the rest of the deferred block comes after the load check. The
  texture lookup at `800C6FB4` is this file's copy of cardmenu.cpp's `fn_800625BC` (a `'surf'`
  lookup, defined inline at the end). Data: `.sdata` is `803BECF0`-`803BED24` (table, two flags,
  three zero words; savegamemenu.cpp's starts at its table, `803BED24`); `.sdata2` is
  `803C1860`-`803C18C0`. A `static const char[8]` ("SAMJACK") goes to `.sdata2` at `-G8`
  (reached with `sda21`). The 0x58 bytes after it (`{1,8},{7,8},{15,16},{31,32},{31,32},{63,64}`
  and zeros) repeat 39 times up to `803C25D0`, probably once per later game file: likely eleven
  8-byte `static const` objects from a shared header (the rest is an `auto_` unit for now).
- jackmain/savegamemenu.cpp (`jackmain/savegamemenu.h`): the save menu `Class_800C9990` (a
  `jackmain/unk_8009247C.h` menu with its fields from 0x1724, `m_bAlreadyInitted` at 0x1734; the
  global instance `lbl_80357554`, which jackmain/unk_800C9BB4.cpp opens, updates and closes),
  19 pages of questions and card problems built in one function. It has its own copy of
  cardmenu.cpp's picture item (`Class_800C95BC`, the menu as the callback's argument), so the
  deferred block starts like cardmenu's: unreferenced copies of the base's three defaults, the
  item's `{}` overrides, the varargs sprintf, the inline constructor, reload, chosen. The stick
  flags are a function-local static (first in `.bss`); an unused array of 20 pages
  (`lbl_80358C90`) follows the menu. Its `g_font` is `static` (cardmenu.cpp's is global). The
  base menu's implicit destructor comes out of line in the draft (the original inlines its page
  loop into the static destruction). `.sdata` is `803BED24`-`803BED5C` (table, frames, period,
  font, three zero words); unk_800C9BB4.cpp's starts at its table, `803BED5C`.
- jackmain/unk_800C9BB4.cpp is the game's outer flow (`fn_800C9D00`, a `for (;;) switch` on
  `lbl_803BED7C` with ~40 states: startup, legal and Sega logos, the intro movies, title screen,
  attract movie, the game, the save menu of jackmain/savegamemenu.cpp, the adventure tally,
  credits, the "no controller/memory card" screens), its draw (`fn_800CB620`) and two message
  screens (centred lines from the "frontend" string table, `gc_`-prefixed keys first). The movie
  starts share one tail in the original (cross-jumped). It has its own copies of frontend.cpp's
  text template `fn_80078F5C<char*>` (emitted with the first template copies, before the static
  initializer; the draft emits it last), cardmenu.cpp's sprintf and font lookup. The pad
  `lbl_803BFF44` is defined here. `.sdata` boundaries from here on were also one bone table late:
  `unk_800C9BB4.cpp` `803BED5C`-`ED94`, `unk_800CC354.cpp` `ED94`-`EDC0` (it had no `.sdata`
  split), spawnManager.cpp `EDC0`-`EDF0` (`lbl_803BEDE0` is its variable), species.cpp from
  `EDF0`.
- jackmain/unk_800CC354.cpp is the sim's character spawner (`lbl_803C020C->unkFC`,
  `Class_80066F58_Spawner` in `jackmain/unk_80065CA8.h`, an interface base at 0x18 of the task
  `Class_800CC4F4`): characters far from the camera sleep as records (`Class_800CD280`, a box tree
  leaf with a list node at 0x58, the species, owner and parent references, the position also
  relative to the parent, rotation, cell) and every five frames the ones within a species'
  0x108/0x10C distances (or in view) are taken out of the tree. The wake code builds a spawn
  descriptor and destroys it without spawning anything. Slot 1 of the interface takes the
  character (whether it can sleep: species field 0x10C nonzero). The record's box update is
  inlined into its users and also has a copy in the original (the draft's `inline` loses it); the
  record's synthesized constructor is out of line in the original.
- jackmain/spawnManager.cpp is the spawn manager (`jackmain/spawnManager.h`, `Class_800CD5D4`, the
  global `lbl_803BEDE0`, which game.cpp makes and pignodes.cpp queues characters with): a task
  with a `vector` of the characters it made (`Class_800CD5D4_Ref`, a copyable reference whose
  assignment goes through the `Class_800683D4*`) and a `vector<Struct_8006C170>` queue, both
  `std::sort`ed by distance to `playerCritter` with two comparator functions. Each frame it makes
  the nearest queued character while fewer than `maxSurroundingCritter` (`lbl_803BFA3C`) are around
  or the queued one (+0.5, +1.0 in the loop) is nearer than the farthest, which then removes
  itself (`fn_80066E68`). The distance is written on plain floats: a `Vec` object always lives in
  memory (its user-written copy constructor makes it addressable), so `fn_vecops_inline3` spills
  the difference to the stack. The original's first comparator is not deferred (the draft's is),
  and its `Struct_8006C170` assignment is memberwise (words up to 0x1C, floats for the `Quat` at
  0x20: the `Quat` seems to have a user-written `operator=`), where the draft's is a block copy
  loop; that also changes which of the descriptor sort's helpers are inlined.
- jackmain/species.cpp is the species (`Struct_800683D4_Params` in `jackmain/unk_80065CA8.h`, now
  with every field named by its Lua key in a comment): `fn_800D13C8` reads the table "species"
  (hit points and damage scaled per difficulty by the "difficulty" table's `default_*_perc`; the
  `damage_Hard` value overwrites the base damage at 0x1A8, which is where the damage getter reads
  Hard from) and the `species.<name>.attackInfo<n>` tables (`Struct_800D4398`, 0x18 bytes, a
  `vector` at 0x230; aicombat.cpp's copy of the struct is gone and `fn_800D4398` takes a
  `const char*`). The species are in a global `std::list` (`lbl_803BFF74`, which the constructor
  appends to); the destructor asserts `s_cleaningUpSpecies` (the `.sdata` flag at `803BEE10`, which
  has to keep that name for the assert text), set by the cleanup `fn_800D3F48`. Each species has a
  `hash_multimap<int, sound>` of its animations' sounds (`fn_800D2588` picks one at random through
  `equal_range`). Float settings with a whole-number default go through
  `Class_800FBE84::fn_800FBE84_inline2` (the converted default is hoisted, like the int ones).
  The file has its own copies of the `'banm'`/`'wave'`/`'body'`/`'surf'` lookups and of the two
  `vsnprintf` helpers (`$local`; calls go to the first copies); its list loops differ
  (`for (it = begin(); ...)` in the lookup, `for (iterator it = begin(); ...)` in the cleanup), and a
  name buffer used twice goes through a `char*` local (the original keeps it in a saved register).
  Unmatched in the draft: `fn_800D2498` is deferred and inlined into `fn_800D2678` (not in the
  original), the hash map's constructor (`fn_800D3E00`) is inlined into the species constructor,
  and the loader's frame is 8 bytes smaller. The `.sdata` boundaries were one bone table late again:
  species.cpp `803BEDF0`-`EE20`, unk_800D46E4.cpp `EE20`-`EE2C` (three zero words, no table),
  unk_800D63C0.cpp from `EE2C`. The 0x3C `.sbss` bytes after the list are unreferenced.
- jackmain/unk_800D46E4.cpp is the sim's overlays (`jackmain/unk_800D46E4.h`, `Class_800D46E4`,
  in `lbl_803C020C->unkE4`, made by `fn_800D61F4` and returned by `fn_800D622C`): the interface
  `Class_80142760_E4` of `elem/mud/sim.h` (a virtual destructor, start/stop by name and two that
  return 0, all inline: its vtable and copies are emitted here; unk_80116DBC.cpp's
  `Class_8011E3A0_Help` is the same interface, declared there separately) plus a task at 4 (second
  scheduler, `fn_80084FC4`). Its `map<string, Class_800D63C0*>` holds jackmain/unk_800D63C0.cpp's
  objects (0xC0 bytes: load by name, update until `unk28`, draw), and a done callback at 0x2C
  gets the object's `unk2C`; slot 5 draws them all (game.cpp calls it). The start function
  `new`s the object before checking the busy flag (a leak when busy). Unmatched: the start
  function's frame (the original reuses the lookup string's slot), the update's next-frame link
  (written through a task pointer in the original), and a small function at `800D6238` that frees a
  string's buffer and returns 1 (nothing calls it; not reproduced). Its `.rodata` has a
  referenced `"basic_string"`: this file's copies of the two string constructors use it for the
  length error. The `string(const char*)` constructor's first copy (`8004C790`) now has the plain
  name, and its later plain-named copies are `$local` (unk_8004A994.cpp and unk_800A4E94.cpp
  scored higher with that).
- jackmain/unk_800D63C0.cpp is the help text overlay (`jackmain/unk_800D63C0.h`, `Class_800D63C0`,
  0xC0 bytes, made by jackmain/unk_800D46E4.cpp's manager): an entry of the Lua table
  `helptext.english` (`lbl_803BEE50`; `canDisable`, `blocking`, `hideGui`, `allowClickThrough`,
  `endOfPagePause`, `sequenceStart`/`Length`, `image` (`%s%02d.tif` frames), `audio` (`%s%03d`
  clips, or a stream), `gamecube_text` or `text`, `font`, `teletypeRate`, `tabStop`,
  `textPos`/`imagePos`/`textColor`). The text is split at `<page>`, and the parser `fn_800D879C`
  (23 KB, almost all inlined STLport string code) turns each page into lines
  (`Struct_800D63C0_Line`, 0x3C: a string, font, color, rate, indent, line breaks, pause, characters
  shown, icon height) and icons, word-wrapping at spaces and handling `<pause n>`, `<br>`,
  `<settab n>`, `<tab>`, `<font name>`, `<color name>` (table `TextColors`), `<rate n>` and
  `<icon name>` (table `Icons`: `w`, `h`, `texturename`); the code that ends a line at a tag is
  identical for each tag (the draft uses one inline for it). The update teletypes the page with
  the `fx/sounds/interface/typing` sound (`lbl_803BEE4C`), A (and B when a callback is set)
  skips or goes on, and the player gets message 14 when a blocking one starts and 13 when it stops
  (a two-int message built through a constructor). The draft's template set (string `find`/`rfind`/
  `search`, the vector and line assignments, the page copy and destructor, a range overload of the
  text template `fn_80078F5C`) is the original's one for one, in the same order. The
  `_M_allocate_block` first copy (`8003F168`) now has the plain name and its later copies are
  `$local`, like the string constructor's (rebuild the objects of the units with copies after such a
  rename, or their scores drop). `.sdata`: this unit `803BEE2C`-`EE60`, the next three zero words
  given to unk_800E0204.cpp for now (it could also be unk_800DFEC0.cpp's), ui.cpp from its bone
  table at `803BEE6C`.
- jackmain/unk_800DFEC0.cpp is the timer (`jackmain/unk_800DFF98.h`, `Class_800DFF98`: a task with
  duration, time passed and state at 0x18-0x20; stop/run/pause/done, start, pause, resume), linked
  as Matching. Its `.text` runs to `800E0204`: the three functions after the detected end are its
  resume, pause and stop, so the next unit is `unk_800E0204.cpp`. The constructor's stores need a
  member-initializer list. No node graph or character headers (no "NULL", no bone names), but the
  48 zero bytes.
- jackmain/unk_800E0204.cpp is the full-screen picture of jackmain/unk_800C9BB4.cpp's logo and
  title states (`jackmain/unk_800E0204.h`, `Class_800E0204`: loads "front/logos.res", a picture
  of `game/unk_800E7480.h`, the start screen music, and a glowing "press start" when asked). That
  picture class (`Class_800E7D00`, 0x28 bytes) has its vtable pointer at 0x24 after its own fields,
  not a task base as game.cpp's copy had it. No 48 zero bytes in its `.rodata`.
- jackmain/ui.cpp is the HUD (`jackmain/ui.h`, `Class_800E0E98`, 0x3C8 bytes, a task; the game
  keeps it in `lbl_803BEE8C`): the health/honor meters (`Class_80088214`, moved to
  `jackmain/unk_80087C70.h`), the star/arrow/relic/villager counters (`Struct_800E0E98_Count`:
  value, previous value, the frame it changed; they fade in for `lbl_803BEE94` frames, stay
  `lbl_803BEE90`, fade out `lbl_803BEE98`), keys, armor and sword icons, the letterbox (two
  `game/unk_800E7480.h` pictures), two boss meters (asserts name `bossNum`), the totals screen, the
  adventure tally, the TV-safe overlays (debug settings `lbl_803BFFB4`-`C4`) and the movie player
  `fn_800E5238`. Its font field is `mStarFont` (assert). The accessors at the start of the deferred
  block are inline members of `ui.h` (emitted because the file emits the vtable; other files inline
  them), and the three varargs `sprintf` helpers (20-, 12- and 6-byte buffers) are separate inline
  functions defined before their first callers. Other files now call the HUD's functions as members
  through `ui.h` (game.cpp, pausemenu.cpp, the player, the outer flow, the camera). Unmatched: the
  draft defers `fn_800E2980` and `fn_800E3ACC` (the original keeps them out of line, so
  `fn_800E2AD0` inlines the first), and the text template copies come out deferred (the original
  emits them before the static initializer). Writing `fn_800E3C30`'s store expression once per
  field (CSE merges them, but the inliner counts each) keeps it out of line as in the original.
  `.sdata`: `803BEE6C`-`EEC0` (its own variables and three zero words); the rest up to `EF4C` is an
  `auto_` unit for now (table + zero-word groups of the next `game/` units).
- game/unk_800E7480.cpp is the screen pictures (`game/unk_800E7480.h`, `Class_800E7D00`, 0x28
  bytes, its vtable pointer at 0x24): a texture in a rectangle placed relative to a screen edge
  (`unk20`: 1/2 left/right in the low nibble, 0x10/0x20 in the next; `fn_800E7840`/`fn_800E7908` move
  a coordinate by 0.49 of the screen size, rounded), kept in a global `std::list` (`lbl_803BFFD0`,
  built and destroyed by the static initializer, so the unit has both `_GLOBAL_.I` and `.D`) through
  an iterator member at 4. Its small members are ordinary functions defined in the .cpp before the
  big ones (deferred in that order; the draw-one member is inlined into the draw-all loop): with
  them inline in the header, ui.cpp, game.cpp and unk_800E0204.cpp inline the constructor and
  setters, which the original calls out of line. Unmatched: the hide and the two position
  functions come out deferred (the original keeps them out of line).
- game/unk_800E7FA8.cpp is the characters' gun (`game/unk_800E7FA8.h`, `Class_800E8328`, 0x70 bytes,
  the character's `unk26C[5]`): a task with its type (`Struct_800E8328_Params`, looked up by name
  through `fn_800EB4BC`; its factory at 0x58 makes the gun, and the "default" factory is registered
  with `fn_800E9940` in the static initializer), a `Class_801960B8_Ref<Class_800683D4>` to its owner,
  the model attached at `m_gun`/`m_gun_<n>` and the charge and muzzle effects as
  `std::auto_ptr<Class_801089B0>` (the effect class moved to `elem/mud/unk_80107F98.h`), the lob/homing
  flags and a timer between shots. The update deletes the effects once they have finished. The
  effects are made with a named local: `std::auto_ptr<T> e(new T); unk6C = e;` matches, `.reset(new
  T)` and assigning a temporary don't. Its small members are in-class inlines (emitted here, the
  destructor is the key method), so the two fire virtuals are declared before them to keep the
  vtable order (fire, fire straight, an empty one). The callers (unk_8000E52C.cpp, unk_8003F26C.cpp,
  unk_8004EAC4.cpp, unk_80065CA8.cpp) still have their own partial declarations of the class.
- game/unk_800E9838.cpp is the gun types: the Lua table `weapon.type` read into
  `Struct_800E8328_Params` (`game/unk_800E7FA8.h`; the keys are in its comments, and a type adds
  itself to the global `std::vector` `lbl_8035A3DC` in its constructor), looked up by name with
  `strcasecmp`, and the gun behaviours by name (a function-local static
  `std::map<std::string, factory>` like the behaviour registry's, its `__tcf_0` `scope:local`). The
  map's tree functions are unique to its type, so they keep their plain names. Its `_M_erase`
  comes out deferred in the draft (the original emits it with the other templates).
- game/unk_800EB5EC.cpp is the AI cookies (`game/unk_800EB5EC.h`): critter generator points named
  `AICookie/<flags>` (flags "boss", "spawn", "escape", "path00"-"path15" joined by ';', parsed into
  a bit mask through a local table of the 19 names) become box tree leaves (`Class_800EC8B4`, a
  `Class_8017DEF8` plus the mask and the point's index) in a `std::set` of pointers that the sim
  keeps at `unk100` (game.cpp makes and deletes it, pignodes.cpp adds, moves and removes them), and
  are found by mask into a scratch vector. The prefix length is a static int initialized with
  `strlen("AICookie/")` (the static initializer stores 9). The unit also has an unreferenced copy of
  `Class_80039DD0::fn_80039DD0` (`$local`). Unmatched: the draft inlines the set's constructor into
  `fn_800EC88C` (the original calls its out-of-line copy at `800ECAA4`).
- game/unk_800ECB38.cpp (linked as Matching) is the point sets by name (`game/unk_800ECB38.h`,
  `Class_800ECB38`: two pure virtuals, the count and a point with its cell, then the destructor,
  which unregisters it): a global `std::map<const char*, Class_800ECB38*>` with a `strcmp`
  comparator, `fn_800ECCE8` finds one by name (the enemies' paths; the behaviour files still call
  their own declaration `Class_800ECCE8` in `jackmain/unk_8000E4D0.h`, whose slot 1 returns a `Vec`
  where the real one returns `Struct_8009F438`). Forms that matched: the lookup uses a
  `const_iterator` with an early `return 0`, the unregister loop a default-constructed iterator
  assigned in the `for` (`it; for (it = begin(); ...)`).
- game/unk_800EE050.cpp is the debug menu's "Character preview..." (`Class_800EE768`, which
  jackmain/unk_80062640.cpp adds): an animated model (`Class_8012FCD0`, declared locally) placed
  2.5 units in front of the camera's target, a submenu per 'body' entry of the "animlist" 'minf'
  resource (`Class_800EFF2C`) listing its 'banm' animations (`Class_800EFCE4`), `vector`s of
  references to the models shown and animations playing (numbered in their labels), and the
  "Super-Deluxe Character Preview Tool" of elem/unk_80147104.cpp (its state struct is in
  `elem/unk_80147104.h` now; the first copies of its three tree `_M_erase`s are here, and that
  unit's set copy is `$local`). An item's name and label are `Class_8008D2AC<100>`, which got a
  `const char*` constructor (`strlcpy`, or 0 for null: the item constructor has no zero store
  before it); the name is copied into the menu item's text by struct assignment.
  `Class_80107B24_Ref` got an `operator=(T*)` (one count up, no temporary). Its `.text` ends at
  `800F0344`: after its `_GLOBAL_.I` stub come the sound buses, a file without `<new>`
  (game/unk_800F0344.cpp, which also has the three getters/setters the detected next unit
  started with; that unit is game/unk_800F0768.cpp now). Unmatched: the label function is deferred
  and inlined (the original calls it), the item constructors have out-of-line copies in the
  original that the draft doesn't emit, and the deferred order differs.
- game/unk_800F0344.cpp is the sound buses (`game/unk_800F0344.h`, formerly
  `game/unk_800EE050.h`): `Class_800F04A4` (parent, volume in dB, pitch, sounds playing, counted up
  the chain; other files called it `Class_800F0518`, renamed everywhere, symbols included), a
  master and four under it in `lbl_8035A3FC[5]`, made on first use (both getters inline the
  creation), and the volume controls `Class_800F05D8`, which add their offsets to a bus. The
  sound files, audioducking.cpp, the audio shader, options.cpp and the player use the header.
- game/unk_800F0768.cpp is the animation player (`game/unk_800F0768.h`, `Class_800F0F28`, the
  character's `unk138`; the class and its joint and attachment structs moved there from
  `jackmain/unk_80065CA8.h`). A skeleton ('body', `Struct_8016C984`: joints of 0xA0 with a parent,
  rest pose and inverse bind matrix, attachment points of 0x34, detail levels of meshes, all
  self-relative offsets) gets a state per joint (`Struct_800F5360`, 0xC0: local and world
  matrices, a 12-float pose of rotation, scale, position and radius, flags at 0xB8-0xBC) and per
  attachment point. Four channels (`Struct_800F0768_Channel`, 0x44) each play an animation ('banm')
  with fade in/out weights, a speed, a marker and two `vector`s mapping its tracks to joints and
  attachment points by name (the two name lookups cache their last index in `.sdata` statics). The
  pose blends the channels per joint (slerp unless the joint's flag 0xA is set), and the world
  matrices are recomputed only for joints whose pose changed or whose parent's scale changed. Draws
  go through a material (`Class_801049C8`) per mesh, with a two-pass depth-then-colour path when
  faded (flag 0x40000000); the sign bit of 0x1B0 mirrors it (negated x). Code ids: 0x4000 | joint,
  0x8000 | attachment point. Its `bad_alloc` is typed as three floats by dtk. Unmatched: the
  draft defers six functions the original keeps out of line (`fn_800F08D4`, `0F28`, `0FEC`,
  `1A54`, `1EB0`, `3E54`), lacks the out-of-line copies of the joint and attachment constructors,
  emits an extra `Class_80039DD0::fn_80039DD0` (from `elem/bent/unk_8017E22C.h`), and inlines the
  material's small members (`fn_80104A64`, the colour setters, `fn_80104F20`): the original calls
  them, so they are probably not inline in the original `gameshader.h`. The elem callers
  (unk_8012E958.cpp, unk_80155148.cpp, unk_801592AC.cpp) still declare their own versions of the
  class.
- game/unk_800F54D0.cpp is the cameras (`game/unk_800F5AE0.h`): the base camera `Class_800F5AE0`
  (a sim object with position 0x90, rotation 0x9C, field of view 0xAC, "on the camera stack" 0xB0;
  slot 12 `fn_8014A3B4` is pure and returns what it looks at) and the camera node's camera
  `Class_800F5DFC` (elem/mud/unk_80116DBC.cpp now uses the header; it passes a `Quat`, the node's
  matrix rotation times a constant -90° turn about x). The header's in-class inlines are emitted
  here in declaration order (both vtables are this file's). A camera's bounds are a box of the
  near plane's half width (`lbl_803C000C`, `fn_800F5AE0_inline(70)`, the inline jackmain/unk_800A0344.cpp
  used for its sweep radius, now in the header) around it: written with `jackmain/vecops.h`
  operators, that function stays out of line as in the original. No `"NULL"`: the file doesn't
  include `elem/mud/sim.h` (nodegraph.h), so the sim fields it reads are a local view struct.
- The screen size `Struct_8014BD20` (`elem/unk_8014B978.h`, shared now) has a user-written copy
  constructor: callers of a function returning a plain struct get a `crclr` before the `bl` (the
  return slot is a hidden argument of an unprototyped-style call), the original's don't, and
  `fn_8014BD20` builds its result in place with a two-float constructor.
- The unreferenced `"basic_string"` after the 48 zero bytes is in many jackmain units' `.rodata`
  (unk_8008DA04.cpp, unk_8008F984.cpp, unk_800C1388.cpp, savegame.cpp, unk_800C9BB4.cpp, ...); not
  reproduced yet.
- jackmain/unk_800855A8.cpp is the player's damage table (a singleton `hash_map<const char*, int>`
  with the lookup2 hasher). It reads the player's species from `lbl_802D06FC.unk4`
  (`jackmain/game.h`).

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
