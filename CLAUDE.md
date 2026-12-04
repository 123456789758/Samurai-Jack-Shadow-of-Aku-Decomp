# Samurai Jack: The Shadow of Aku (GJCE8P) decomp â€” notes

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
  - ProDG 3.5 objects contain an empty `.sbss2`, which mwld rejects: it is removed (as are the
    `.dtors` tables the fixup drops; an unnamed leftover section makes mwld warn).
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
| lua | Lua 5.0 | ProDG 3.9.3 `-O3 -G8 -mps-float` | floats, `LUA_OPNAMES` and the allocator via `src/lua/luauser.h`; `l_realloc`/`l_free` are a game C++ file between lzio.c and lcode.c (`lua/luaalloc.cpp`, game flags); `math_sin`/`math_cos` and `asin`/`acos` call each other's libm function in the original |
| sn | RE4 decomp (adonis-singh/re4 `src/lib`) | ProDG 3.9.3, per-group flags | SJ's libsn is a slightly different version than RE4's (see comments in each file) |
| sn/fdlibm | newlib 1.8.2 libm | ProDG 3.9.3, **as C** | SN's copy sizes the static arrays; unused scalar consts are kept in `.sdata2`; the only double functions linked are `fmod` and `ceil` (after `mbtowc_r.c`) |
| newlib | newlib 1.8.2 libc, SN's changes via the RE4 decomp | ProDG 3.9.3 `-O2 -mstrict-align -DMB_CAPABLE -fno-common` against `include/prodg` | all files matching; SN's rewrites without `-mstrict-align` (see below) |
| bink | RAD Bink, via the n100f decomp | ProDG 3.5 `-O2 -G0` | 13 of 16 files matching, the other three mostly; see "Bink" below and `src/bink/README.md` |
| dlmalloc | Doug Lea's malloc 2.7.2 | ProDG 3.9.3 `-O3 -G8` | game-modified; changes marked "Samurai Jack" in the source |
| STLport | STLport 4.5.3 headers (`include/stlport`) | with the game code | header-only; template copies live in each game file |

The game's own engine (`c:/ad/jack/src/{jackmain,elem/mud,rancid,twig,bent}`) is in-house code, not a
library. No other middleware is linked.

## Game code (C++)

- Built with ProDG (3.9.3 assumed; 3.5â€“3.9.3 give identical code so far) and `cflags_game`:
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
- In C++ the definition order only holds for globals whose type has a constructor (an empty one
  too: `Vec`, `Mat`, `Quat`): they are emitted where they are defined, while plain arrays and PODs
  come after them, at the end of the section. A plain-looking object that the original has among
  the class objects had a class type: a struct with an empty constructor reproduces that without
  the empty construction loop an array of `Mat` adds to the static initializer (rancid.cpp's
  matrix stack and statistics). Likewise a file-scope `static const` is emitted at the end of the
  file, an `extern const` where it is defined. `build/matchkit/datalayout.py <unit>` lists each
  data object's offset and size next to the original's.
- `__FILE__` must be the original path: start the file with `#line 2 "c:/ad/jack/src/<path>"`.
  Asserts take the original's line number explicitly, `ELEM_ASSERT(73, this)` (`src/elem/bent/debug.h`;
  also `ELEM_ASSERT_MSG(line, cond, msg)` and `ELEM_SCOPE(line)`), so nothing depends on `__LINE__`
  except the names of the registration objects (`lbl_restype_N`, local, unreferenced).
- `src/elem/macros.h` (ours): `ARRAY_SIZE`, `FOURCC('n', 'o', 'd', 'e')` for the multi-character
  constants GCC warns about, and `tempPtr(T(...))` for `&T(...)` (the address of a temporary, a
  GCC extension; same code, but its template shifts the `.N` suffixes of function-local statics).
- Constant addresses like the OS bus clock (`0x800000F8`) must be read as a struct member through a
  constant pointer to get `lis 0x8000` + `lwz 0xF8`.
- A call to `strcpy`/`strlen` with a string literal is folded by the compiler; if the original calls
  them, the literal went through an inline helper's parameter.
- Debug prints are compiled out but their argument formatting code remains (e.g. timer reports).
- `tools/mw_object_fixup.py` renames a C++ object's `.ctors` to `.ctorsdtors` and gives it the
  unit's slot via splits.txt. An object that also has `.dtors` entries can't own both slots, so the
  fixup drops the `.dtors` table and makes its `_GLOBAL_.I/.D.*` functions global (they get their
  names in symbols.txt; the entry stays in the generated assembly). It keeps the `.ctors` entry if
  the unit has a `.ctorsdtors` range (staged.cpp), and drops it too otherwise (disk.cpp).
- ProDG writes dependency files (`-Wp,-MD`, rewritten by `tools/prodg_depfile.py`), so header edits
  rebuild their users; ProDG 3.5's preprocessor can't, so Bink objects get none.
- Game files were split automatically (189 units, `tools/tu_detect.py` + `tools/tu_splits.py`) using these markers: `bad_alloc` anchors and
  private string/float references for textâ†”rodata, ctor/dtor stubs and duplicated linkonce bodies for
  file ends, and a reference-maximizing monotone assignment for the data sections. Data boundaries
  follow dtk's coarse symbols and need checking when a file is matched (e.g. timer.cpp's `.sbss`
  really starts at `803C03F0`: an 8-aligned `s64` forces it). Two `bad_alloc` strings in one unit's
  `.rodata` mean two files (memdebug_common.cpp held the heap wrappers' file too; the two units
  detected at `80190F58` and `80191FEC` were four files: taskmanager.cpp, scratch.cpp,
  aramstream.cpp and strformat.cpp; printhook.cpp is one empty function, split from
  md5.cpp). dtk can type a `bad_alloc` as floats (at `80244288`, `80243B94`), so
  search the DOL bytes. A vtable entry pointing into the next unit means the boundary is too early
  (vallocator.cpp). A `.bss` gap before a unit's 32-aligned buffer needs `align:32` on the buffer's
  symbol, or the NonMatching unit's assembly places it 8-aligned (aramstream.cpp).
  A `_GLOBAL_.I.*` stub that calls the previous unit's `__static_initialization_and_destruction_0`
  means the file boundary is earlier: the static initializer and the deferred functions after it
  belong to the next file (effecthost.cpp, luasound.cpp were split off the end of the
  detected units before them). Likewise a vtable entry pointing to the next unit's first function
  (luacoroutine.cpp's `delete this` override).
- Most engine files call `registerResourceSpec` (twig/Resource.cpp, registers a resource type) from their
  static initializer, once per type header they include (`src/elem/twig/restype.h`, list there).
  The original has no `.sbss` storage for these: the registrar object has size 0, which GCC gives
  a class whose only member is a zero-length array (`.lcomm name,0`). Other forms leave storage
  or a store (a `static const` initialized from a call, a reference) or SN's init-once counter
  (a template static member, `__sn_<name>`).

## Linking matched files

`python build/matchkit/trylink.py <unit.cpp> ...` switches each unit to Matching and keeps it
only if the build ends with `main.dol: OK`; `build/matchkit/doldiff.py [<unit.cpp>]` builds with
the unit linked and lists the differing address ranges with their symbols (`DIFF_FROM=<hex>`
skips earlier ones; one-byte differences all through the code are shifted small-data offsets,
so look at the data sections). What blocked the files linked so far:

- An unreferenced `"basic_string"` after the 48 zero bytes in many jackmain files:
  `src/elem/unk_basicstring.h` (an unused inline calling `std::string::at`, which instantiates
  `_M_throw_out_of_range`).
- A file whose only code is its static initializer is dropped by mwld (the `.ctors` entry
  doesn't keep it): list one of its globals under `force_active` (headersonly.cpp).
- Data splits: the jackmain `.sdata` tables (each file's 8 bone-name pointers and 3 zero words,
  0x2C bytes) were merged into the previous unit's range (aistandin.cpp's at `803BE48C`,
  which also needed its three words declared); a `.sbss` variable defined in one file but given
  to the next unit's range (luastate.cpp's Lua state at `803C00A4`); unreferenced words
  after a file's last variable (rendersettings.cpp).
- A declaration with the wrong parameter types gives an undefined symbol at link time.
- A unit that holds first copies (a vtable, an inline or template copy that symbols.txt names
  as a global inside the unit's own range) can't link from source yet: the fixup makes such a
  copy `$local` only when its global is in another unit, so in its own unit it stays local
  and the other objects' references are left undefined (jackmain/debugmenu.cpp:
  `RefCounted`'s and `MenuPage`'s vtables and destructors, `formatText80`).
- Still unlinked: luastate.cpp. Its strings come out in source order, but the original has
  `luaDoResource`'s before `registerEngineFunctions`'s while the code keeps `registerEngineFunctions` first; no
  definition order gives both.
- Files that include the node graph header have an unreferenced `"NULL"` right after
  `bad_alloc`: an unused inline function returning a string literal emits it
  (`NodeGraph::getNodeName` in `src/elem/mud/nodegraph.h`, "NULL" for no node). Copies of `__node_alloc`'s
  `_S_chunk_alloc`/`_M_allocate` (without `_M_deallocate`) in files without containers come from
  an unused inline calling `__node_alloc::allocate` (`src/elem/unk_nodealloc.h`); it often goes
  with the 48 zero bytes of `unk_static48.h`, but adding it there breaks matched bent files.
- GCC 2.95 vtable deltas are relative to the class that introduced the function: in a class whose
  vtable pointer is shared with a base at a non-zero offset, the base's entries carry `-offset`
  and the class's own virtuals 0 (the sim object of `src/elem/thing.h`, task at 0x58).
- A vtable that points to another file's functions of a base class means those are ordinary
  (non-inline) members: inline ones would have file-local copies (effecthost.cpp's class, used by
  attachedeffect.cpp). A virtual function that is a bare `blr` and returns a pointer returns `this`.
- Matched files may call other units' functions by their unmangled names (`extern "C"` in the
  caller, e.g. disk.cpp's `roundDown`): renaming such a symbol in symbols.txt breaks the link, so
  the callee's draft needs `extern "C"` too.
- Some files were built at `-O2` (`cflags_game_O2`), e.g. the `gamecube/` ones: there all functions
  stay in source order (at `-O3` small ones are deferred to the end). Varargs functions are never
  deferred.
- The engine uses `#pragma interface`/`#pragma implementation`: a header's inline functions (e.g. a
  constructor) and its classes' vtables are emitted, non-weak and in header order, by the one `.cpp`
  that implements it. `#pragma implementation` must come before the `#line`, or it isn't accepted. It names the header
  by its basename (`#pragma implementation "nodes.h"`); with the include path
  (`"elem/mud/..."`) it silently does nothing, and the header's vtables and inlines go missing.
- Vtables are `_vt.<class>` in `.rodata` (GCC 2.95 layout: `{0,0}` entries + a `{0,0}` terminator).
  Without `-fno-weak` they'd be `.gnu.linkonce.d.*`; `tools/mw_object_fixup.py` still renames any
  linkonce section to its base section (`LINKONCE_TARGETS`).
- mwld drops an object nothing references (ProDG objects have no `.comment`); list one of its
  symbols under `force_active` in `config/GJCE8P/config.yml`. A DOL whose `.text` comes out
  exactly the unit's size short is that (jackmain/powerupbehavior.cpp).
- Files with an STLport `hashtable` have a copy of the 28-prime list at the end of their
  `.rodata` (only where it is used), and their `_M_next_size` reads the first copy. GCC 2.95 with
  `-fno-weak` never emits STLport 4.5.3's template member `_Stl_prime<bool>::_M_list` (an
  initialized static data member is left for an explicit instantiation), but a file-scope
  `static const` array is emitted at the end of each file: the vendored `stl/_hashtable.h` has
  one (`_4_STL._Stl_prime_list`, the first copy named in symbols.txt). Each later copy needs a
  `_4_STL._Stl_prime_list$local` entry (`scope:local`) at its address; the fixup's step 6 then
  redirects the file's references (also those into the array) to the first copy, as it does for
  template functions (elem/mud/collisiongroups.cpp). Hash maps keyed by C strings share their
  functor types (`elem/bent/hash.h`): such a file calls the first file's template copies.
- Every sim object the original allocates (`Thing` and its subclasses) has a size that
  is a multiple of 8, but its fields show a 4-aligned base (an 8-aligned first base would widen
  the 4-byte third base to 8 and move every later field), so the 8-aligned member is unknown.
  Subclasses that come out 4 bytes short get a trailing `char[4]` (the camera node, the pickup).
- objdiff marks an instruction `!` with identical text on both sides when dtk put a relocation
  on the target's `addi rX, rY, off` (an `R_PPC_NONE` against the symbol in rY): not a real
  difference (aram.cpp's request ring).
- With `-G8` an object of 8 bytes or less goes to `.sbss`/`.sdata`, so 8 unreferenced bytes at
  the end of a unit's `.bss` can't be one of its variables: end the split before them (an
  `auto_` unit). Unreferenced words in `.sdata` can be (aram.cpp's `lbl_803BF1AC`).
- `va_start` copies the register save area through a temporary of its own, so a function
  that passes one `va_list` to two `vsnprintf` calls (retrying with a bigger buffer) has
  exactly one list in the frame; a second `va_start` or `__va_copy` adds slots
  (elem/mud/text3d.cpp).
- A loop that zeroes a float array with the value read back from a stack slot (`stfs f0, 8(r1)`
  once, then `lfs` and a counted loop) is `std::fill_n(p, n, 0.0f)` (its `const T&` value lives
  in memory; game/animplayer.cpp's pose constructors).
- Small constructors and members that the original emits out of line in the deferred block but
  never calls (inlined everywhere) are ordinary out-of-class definitions at that point in the
  `.cpp`, not in-class inlines (game/animplayer.cpp, streaming-lowlevel.cpp's volume ramp,
  memcard.cpp, jackmain/critterspawner.cpp). A `_GLOBAL_.I.*` named after the second function
  means the first is `static` (elem/mud/text3d.cpp).
- Lead: the per-file copies of the resource lookups (`findNodeResource` 'node', `findSoundResource`
  'wave', `findTexture`/`findFont` 'surf', 0x2C each, at 0% in several units) sit among the
  STLport template copies at the end of each file, in first-use order (first copies in
  jackmain/aimonsters.cpp). That is where a non-inline template function used in a function
  body is emitted, so they are probably a template over the resource type; reproducing them
  means renaming every copy in symbols.txt.
- Some task destructors test "linked" twice before unlinking (`li r0, 1; bne cr7` twice on one
  compare): nested `if (isScheduled()) { if (isScheduled()) unlink(); }`
  gives it. Out of class it then needs `inline` to stay deferred (jackmain/pickup.cpp).
- A container destroyed by a function compiled early (a function-local static's `__tcf_0`, or a
  static cleanup object's inline destructor) gets its `_Rb_tree::_M_erase` / `hashtable::clear`
  instantiated in the first round of finish_file's template loop in the original (right after
  `__node_alloc`'s pair), but in ours only after the deferred functions. A ten-line test (a
  function returning a static `map<string, fn>`, a setter using `operator[]`) shows the same, so
  it isn't the drafts. Explicit `~map() {}`/`~hash_map() {}` in STLport break
  elem/mud/nodegraph.cpp (its implicit map destructor is out of line). Unsolved; it keeps
  jackmain/poweruptype.cpp and elem/twig/Resource.cpp (both otherwise matched) from linking.
- An unreferenced copy of a class's copy constructor (e.g. `basic_string(const basic_string&)` next to
  `basic_string(const char*)`, after the `__node_alloc` pair) comes from copy-initialization,
  `std::string s = "lit";`: GCC 2.95 elides the copy but instantiates the copy constructor
  (game/gun.cpp).
- The `_GLOBAL_.I/D.<name>` names in symbols.txt follow our own builds (the DOL has no symbols). When
  the original shows a function emitted first and called out of line (a constructor over the
  inlining limit), make it an ordinary function there and rename the stubs to the new key
  (elem/light.cpp).
- One class drafted under several placeholder names in different units (`Struct_8015EF9C`,
  `Struct_80132764_Light` for the light `Light`) makes the callers' manglings name
  functions that don't exist: give the class a header with its prototypes and rename the
  symbols that contain the old names. Copies that differ in a constructor are worth trying
  as one type and comparing the per-function scores: the collision surface `SurfaceInfo`
  (elem/collisionhit.h) got the hit copy's default constructor (flags 0x8000), which took
  platformnode.cpp's surface update to 100% and gave thing.cpp's contact query the
  original's frame size. The same for the position-and-cell struct `CellPosition`
  (elem/mud/cellposition.h, ten copies): with its default constructor everywhere, the drafts'
  written-out `(0, 0, 0)`/`-1` stores went away, and aicontroller.cpp's `ShootAtPlayerTask`
  got the original's frame (92% to 99%).
- Word copies of a `Vec` into an existing local right after an operator temporary
  (`stfs` x3 into a slot, `lwz`/`stw` x3 into the local) mean the original assigned the result
  back into a variable it already had (`d = player - d;`, `d = c->localToWorld(l);`), not into a
  new local (jackmain/aimonsters.cpp writes nearly all of its vector maths this way).
- Two 0x40-byte block copies after `PSMTX44Concat` (into a temporary, then into the local) are a
  concat inline returning `Mat` by value, assigned to a `Mat` declared earlier
  (`Mat m; ... m = matProduct(s, t);`, jackmain/aicombat.cpp).
- A message handler or hit callback whose plain path the original places after the special
  one was written `if (special) {...} else {...}`, not as an early return. That is GCC's block
  order, not the condition's (aicombat.cpp's hit handlers and its block/stagger tests).
- A vector computed into the frame base at the start of a function and never used, whose slot
  a later local reuses, was a statement temporary (an operator result thrown away, perhaps a
  compiled-out debug print's argument), not a named local: a named one would keep its slot
  (jackmain/aicombat.cpp's `SidestepTask`).
- A float copy of a field into a fresh temporary right before vector arithmetic on it
  (`lfs`/`stfs` of `c->unk7C` into an unused slot) is an explicit `Vec(c->unk7C) - ...`
  (jackmain/playercontroller.cpp's pole grab, 72% to 95%).
- A `continue` out of a loop body with a destroyed local (a `vector`) gives that exit its own
  copy of the destructor; a `break` out of a switch shares the one at the end of the body
  (jackmain/savegame.cpp's card checks).
- Only a user copy constructor makes a class BLKmode, not a destructor alone, and only a BLKmode
  local can reuse a freed BLKmode temporary's slot. A declared-only private copy constructor
  counts (elem/mud/configtable.h: eight units improved). A 4- or 8-byte class without one lives
  in a pseudo until its address is taken (ADDRESSOF), so a temporary's address is copied into a
  saved register for its calls; one whose address the original rematerializes before each call
  (`addi r3, r1, 0x8` twice) was BLKmode (the level variable handle in elem/mud/sharedvar.h).
- Loads for a call that the original does before an earlier call (a store's target and size read
  before the transform call that precedes it) were an inline's parameters
  (elem/skinning.cpp's skinning, 70% to 95%).
- An inline returning `int` whose result is tested (`if (!start(...)) {...}`) materializes 0/1
  and leaves the success path in a block of its own. Identical tails that the original merges
  across cases (`li r10, K; b tail`, the state constant set early) were written out in each case
  (jackmain/gameflow.cpp's movie starts, 89% to 97%).
- STLport predicates: a `bool operator()` that returns an `int` call's result materializes the
  conversion in each unrolled `find_if` step (return `int`), and a `Vec` temporary in its `&&`
  condition materializes the `&&` (a nested `if` with the value in its own statement doesn't).
  elem/mud/pcomponents.cpp's and resourcemanager.cpp's copies went to 95-100%.
- A first test with a constant index 0 before a loop that repeats the same test (`lwzx` with a
  `li rN, 0` index) is a plain `for` loop whose first statement is that test and a `break`: GCC
  copies the loop's first test above it (game/animplayer.cpp's channel search, 69% to 91%).
- A function returning a struct by value that stores each field straight into the caller's
  result as it computes it (through the return-slot pointer, no local and no block copy at the
  end) was written with the GNU named return value, `T f(args) return r { r.x = ...; }`, spelled
  with `NAMED_RETURN(r)`, `NAMED_RETURN_DECL(T, r)` and `NAMED_RETURN_END(r)` (`elem/macros.h`) so that
  clangd can parse it
  (jackmain/hudmeters.cpp's bar layout, 64% to 100%; the text template `drawText<T>`).
  Most `T r; ...; return r;` functions are not that: try it per function.
- A `memset(p, 0, sizeof(T))` behind placement new's null test in a construct loop is an element
  type whose constructor clears itself (`memset(this, 0, sizeof(*this))`): GCC 2.95 leaves a POD
  uninitialized for `new (p) T()` (game/animplayer.cpp's blend samples).
- A class's constructor inlined in one unit (its vtable store and body visible there) but
  emitted out of line in another unit's deferred block is an inline in a `#pragma interface`
  header that unit implements (the shadow in `elem/mud/shadow.h`).
- Self-relative arrays are `{count, offset}` structs read through a start accessor
  (`(const char*)&unk4 + unk4`), so a loop that rebuilds its end from the struct each iteration
  calls the accessor in its condition, and an index loop that tests the count before computing
  the start indexes `begin()[i]` in the body (elem/animchannels.cpp, elem/mud/font.cpp).
- A member-struct reference (`T& s = unk158;`) also changes where a test value lives: placed
  after an early return it moved a flag test into a saved CR field (elem/mud/gameshader.cpp's
  material setups, 67% to 96%).
- A member's field stored through the member's base address after a call that the original
  makes before the member's other stores (a cell id at `+0xC` of a position) is a struct member
  whose constructor takes that call's result: initialize it in the member list in declaration
  order (jackmain/aicombat.cpp's and pickup.cpp's position-and-cell structs).
- One call with a chosen value (`int anim; if (...) anim = A; else anim = B; f(anim);`) where
  the original has a call per branch (several cross-jumped into one tail, the last one kept) was
  written per branch (jackmain/aimonsters.cpp's `RokrakadonHitTask`, 76% to 99.6%).
- Two source forms that add RTL (for the deferral limit) without changing the code: a `const`
  pointer local initialized from `new` (`T* const t = new T;`, one insn more than `T* t`), and
  a member chain written at each use instead of through a local (`ai->unk28->f(ai->unk28->unk88
  | 0x1000)`). Together they kept jackmain/aienemies.cpp's piranha factory out of line, as
  in the original (+1 point for the unit). `const` on an array or on a scalar local adds nothing.
- An index that the original computes and then scales (`subi r0, n, 1`; `slwi r0, r0, 4`;
  `lfsx`) where ours folds `k[n - 1]` into `n*16 - 16` went through an `operator[](int)`
  parameter; with a self-relative array the start accessor is also called at each use, and the
  helpers take the array and an index rather than an element pointer (elem/curves.cpp's
  curve keys, 74% to 90% for the unit).
- objdiff doesn't score a call's target name: fixing a callee's mangling (structscan's CALLEE
  lines) changes nothing in the percentage, only what links.
- A `std::string` built from part of another whose base is cleared (`start = finish = 0`
  stores) *before* the `pos > size()` range check and `_M_throw_out_of_range` call is the
  substring constructor `std::string(s, pos, n)`; `s.substr(pos, n)` checks first, and with a
  literal `pos` of 0 ours folds the check away (jackmain/helptext.cpp's text parser, 92.8%
  to 95.5% for the unit). The only copy of `_M_throw_out_of_range` is global (helptext.cpp).
- A block that ends in a `return` and that the original places *after* the code it skips
  (`fcmpu`; `bge` forward to a "start running" block, with the other path falling through) was
  the else side of an early return: `if (d2 < r) { ...; return 0; } run(); return 3;`, not
  `if (d2 >= r) { run(); return 3; } ...`. GCC lays out the then-block first. The `return-flip`
  rule tries this at every site; flipping them one at a time raised about 25 units (aicombat's two
  "run towards the player" cases 88-93% to 97-98%). When both paths return the same value, the
  original's shared tail (`li r3, K` set once after the arms rejoin, where ours sets it in each
  arm) was `if (c) { A; } else { B; } return K;`, not `if (c) { A; return K; } B; return K;`
  (three aicombat.cpp updates to 100%; most other such sites lose).
- An array of 16 planes copied with a counted loop of float copies (`li r0, 0x10`, `mtctr`,
  four `lfs`/`stfs`) is an array of a type with a user copy constructor (`Vec4`); a plain
  `float[4]` member gives a word block copy (elem/mud/Renderer.cpp's frustum, 56% to 99.9%).
- The per-file copies of the resource lookups (`findNodeResource` 'node', `findSoundResource` 'wave',
  `findTexture` 'surf', `findFont` 'font') are reproduced as `inline` functions declared
  before their uses and defined at the end of the file: the calls before the definition stay
  `bl` (to the first copy, via `$local`) and the file emits its own copy (frontend.cpp,
  aicombat.cpp, aicontroller.cpp, airegistry.cpp, aigrove.cpp, aienemies.cpp). A copy
  that nothing in the DOL calls (a plain `fn_XXXXXXXX` among the template copies at the end) is
  the same thing: the file's calls go to the first copy, so its own is unreferenced. Name it
  `$local` (elem/mud/bodynode.cpp's `findSound`, the 'wave' lookup).
- A task's manager read through a register holding the task base's address
  (`addi rN, rAI, 0x10` kept, then `lwz 0x8(rN)` at each use) went through the base's accessor
  `getManager()` (an inlined member call gets its `this` in a register), not
  `ai->Task::unk8` (folded to one offset). Kept per function where it scores better.
- Loops that copy a scratch vector onto itself before and after a call (`lwzx`/`stwx` through
  the same object's start pointer) are a typed wrapper converting between a `Vec<T*>` and the
  base-pointer vector it is cast to, with the base at offset 0: the bounding box tree's queries
  (`findLeavesInBox<T>` in elem/bent/boxtree.h; jackmain/critterspawner.cpp 63% to 97.5%).
- `Vec`'s `+=`/`-=` are members (`elem/bent/vecmath.h`; they replaced ten identical
  file-local free copies with no change anywhere). Called from another inline they keep their
  operands' addresses in registers (`addi r10, r1, 0x14` kept, `lfs 0x4(r10)`), where direct
  calls fold to frame offsets: the box's `AABox::grow` is `mMin -= d; mMax += d;`
  (jackmain/critterspawner.cpp's box updates 85-88% to 93-94%).
- An unnamed target function among the template copies at the end of a file that only builds a
  container's empty tree (`_M_allocate` of the header node, count 0, comparator byte at 0xC),
  called by a constructor for one of its members, is the synthesized constructor of a class
  derived from that container with no constructor of its own (`class Class_X : public
  std::map<int, int> {};`, then rename the symbol `__<len>Class_X`): elem/mud/nodegraph.cpp's map,
  elem/charpreview.cpp's two maps, game/aicookie.cpp's set (renaming the 7 symbols that
  mangle it). Its destructor stays inlined.
- A small constructor emitted in the deferred block but inlined into a non-deferred function
  defined earlier in our draft: the original defined it, and every deferred function emitted
  before it, ahead of that non-deferred function. Since only each group's own order is fixed,
  move the non-deferred function after them; the string literal order confirms it
  (elem/mud/sim.cpp's request struct with its `g_inUpdate` asserts, elem/mud/ResourceFile.cpp's
  type record and `getType`). A `_GLOBAL_.I.*` keyed to a different first function then
  needs renaming.
- A two-float struct with a user copy constructor (the screen size `Size2D`, the
  screen point `ScreenPoint`) lives in memory: results stored to the stack and reloaded
  later are such locals (`Size2D box(w, h); ... box.unk4 = lines * lh;`), and an
  offset that is first a constructed local, then reassigned (`off = ScreenPoint(0, 34)`,
  word copies), with `at = unk4 + off; at.unk0 += ...` (the menu items' `drawItem` in
  frontend.cpp and pausemenu.cpp, 76% to 99%; the debug menu frame in elem/mud/menus.cpp).
- A function returning a 16-byte struct built in a local that starts as `(0, 0, 0)` and `-1`
  and gets a `u16` stored as a word at `+0xC` returns a position-and-cell struct with a default
  constructor (`CellPosition`, a bone's position, elem/mud/attachedeffect.cpp: 39% to
  99.8%). The return type isn't in the mangled name, so callers that declare another 16-byte
  type still link.
- A `strlcpy` or `strlcat` of a string literal behind a null test of the literal's own address
  (`lis`/`addi r4`, `cmpwi r4, 0`) is the fixed string `FixedString` (`elem/fixedstring.h`):
  its constructor or `operator=` (with `buf[0] = 0` for null) and its `operator+=`. The debug
  menu's toggles (jackmain/debugmenu.cpp, 90% to 94% with the message constructors), the page
  title of jackmain/gamemenu.h and game.cpp's level `.res` name are such strings. So is a
  `char[N]` member copied from a parameter behind its null test where the original computes the
  buffer's address before the test (`addi r3, rThis, off` ahead of the `beq`): the mission
  tracker's current level, the front end's animated items (`: unk1C(name)` in the initializer
  list, after the scalar members), the save slots' progress text. Probe a site with
  `*(FixedString<N>*)buf = s;` before changing the member's type. More of them: the debug
  menu item's name (`MenuItem::mName`, `<0x64>`, constructed `: mName(name)`), the
  resource file's name, the cell list text of nodemenu.cpp (`+=` for each cell name: the null
  test on the cell's `mName` is `operator+=`'s), an unused one at the top of game.cpp's level switch
  (only its `stb 0` at the frame base). A `?:` between two literals assigned to one was an
  `if`/`else` with an assignment in each branch (two null tests, cross-jumped tails). A
  buffer with no clearing store before its first copy was constructed from its source in the
  block that uses it (`FixedString<0x104> name(prefix);`, airegistry.cpp's handlers).
- A comparison against a two-float zero built on the stack (`(0, 0)` stored, one half reloaded,
  the other forwarded) is `!=` on a pair struct with a user copy constructor
  (`l.unk28 != TexCoordPair(0, 0)`, gameshader.cpp's scrolling test, 61% to 99.8%). The
  same with three or four floats stored to the stack (`stfs` of 0.0 through an `addi r11, r1, 8`
  register) and a materialized 0/1 is `v != Vec(0, 0, 0)` or `q != Quat(0, 0, 0, 1)` (the node
  transforms of elem/mud/particlebase.cpp, the projectiles' spin in projectile.cpp).
- A list walk that reloads the iterator from the stack after a call reached the element
  through the iterator at each use, not through a local (`static_cast<Node*>(it.unk0)->...`
  written each time; elem/mud/gamecube/soundchan.cpp's checks, 56% to 96%). The same file reads
  the AX voice's current address as one word at `0x1B2` (`*(const unsigned long*)&vpb->unk1B2`).
- Strings are real names: `__FUNCTION__` gives method names ("allocate"; "__nw"/"__vn" are operator
  new/new[]), stringized assert conditions give field names ("next->prev == this"). A string with no
  reference (e.g. a header path) comes from an argument that was dropped: an unused inline
  parameter, or a `file = __FILE__` default argument (memdebug.h).
- `bool` is 4 bytes with ProDG (stored with `stw`): byte flags in a struct (`stb`, `lbz`) are
  `unsigned char`. `lua_Number` is `float`: a local `double lua_tonumber` declaration adds `frsp`s.
- Byte constants: a store through a `u8*` loads 0xFF, a store to a local struct's field gets -1.
- Small-data addressing is decided when a variable's RTL is first made: an `extern` declared while
  its class is still incomplete gets absolute `lis`/`addi` addressing even if it lands in `.sbss`
  (the color constants in color.cpp). dtk can't symbolize addresses that go through
  `ctr`/`lr` (GCC uses them as spare registers), so `prodg_cmp.py` shows those as false diffs.
- A function-local static object with a constructor gets a guard named `_.tmp_0.N` in `.sbss`, and
  the object itself is `name.N`; unused file-scope statics are still emitted (after the locals). A
  local static scalar initialized at run time behind a guard while its value is a single pool
  constant had an inline call in its initializer (`static float k = fn_inline(90.0f);`), which
  folds the value but keeps the initialization dynamic (jackmain/critter.cpp's effect timer).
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
  The reverse also holds: two units that each call their own copy of a template function had
  different template arguments (nodegraph.cpp's pointer remap is `std::map<const void*, void*>`,
  not the `map<int, int>` of nodeinspector.cpp, whose erase copy its calls don't reach).
- objdiff pairs functions by name, so a NonMatching unit with a source still needs the mangled
  names in symbols.txt. Its template copies get the fixup's name, `name$local` with `scope:local`:
  with the plain name, the unit's assembly would call its own copy instead of the first one. A
  `_GLOBAL_.I.*` listed in another unit's ctor table must stay global (dtk renames a local one).
  dtk appends `_<address>` to any `scope:local` symbol that another unit references, so a target
  name like `name_80171CFC` means the symbol is really global (or a template's first copy, whose
  later copies then need `$local`, e.g. `talkingmodel.cpp`'s `search`/`rfind`). Static
  initializer stubs are `_GLOBAL_.I/D.<first global>` as the draft names them, not `fn_XXXXXXXX`.
  Functions that C code calls (dlmalloc's MORECORE, the `extern "C"` heap wrappers) are
  `extern "C"` in their own file. Rebuild the `build/GJCE8P/src` objects after renaming.
- STLport's string error paths are `puts(msg); abort()` (`__stl_throw_length_error` with
  exceptions off). A `bl abort` ends dtk's function, so the next routine needs its own symbol
  (`_M_deallocate` after `_M_throw_length_error`).
- STLport algorithm inlining depends on the comparator's size: in settings.cpp the comparator
  needs reference parameters and an inline `strcmp` helper so that `__insertion_sort` stays out of
  line and `__final_insertion_sort` is inlined into `sort`. A `map` whose constructor stores a constant 0
  into the comparator byte (no stack temporary) had a comparator derived from
  `std::binary_function`; a plain empty struct copies an uninitialized `_Compare()` temporary
  (elem/mud/platform.cpp's creator map). A `memmove` guarded by `last != first`
  is STLport's `copy` (`__copy_trivial`), whose inline layers count towards deferral.
- Float/double constants are emitted with each function (the pool is per function), in the order
  the functions are output: two functions using the same constant each get a copy
  (utils.cpp).
- PPC assigns int and float argument registers independently, so the registers don't show where a
  float parameter was declared, but the prologue's parameter copies usually do: they come in
  declaration order (`setImmediateMaterial` is `(color, tex, a, ...)`, modelset.cpp's `draw` is
  `(x, y, z, a, b)`). Not always: followcamera.cpp's handlers didn't change when reordered.
- A 64-bit argument takes an odd/even register pair, so after `this` it goes in r5:r6 and r4 is
  left unset (`R250::setIndex(long long)`).
- An object's alignment comes from its type: a `.bss` gap before a unit's first object can mean
  8-aligned storage (settings.cpp's in-place array has a `double` in a union, which also explains
  the padding word after it). A gap after a unit's last object can be the next unit's alignment
  (sn/ppcdown.c's `.bss` is 32-aligned, 8 bytes after the R250 generator's static instance).
- `build/matchkit/strdiff.py [unit ...]` lists, per NonMatching unit, the strings in the original's
  data that our object lacks and the reverse. It found wrong literals (a word in a message, a
  placeholder name rewritten inside a format string, `0.001f` for `1e-4`), `__FUNCTION__` names
  that are real method names (`initializeRenderer`, `load`: the methods are named after them),
  and unreferenced strings of compiled-out code. Those are reproduced by an empty inline taking
  the string (or an unused inline returning it) at the place the original's `.rodata` puts it
  (game.cpp's scheduler names and timer labels, main.cpp, debugmenu.cpp); what
  really used them is unknown.
- `elem/mud/sim.h` forward-declares the node graph classes instead of including
  `elem/mud/nodegraph.h`: six of its users have no `"NULL"` in the original. The others include
  `nodegraph.h` (with the headers `sim.h` included before it) in front of their first include that
  reaches `sim.h`. `elem/mud/effecthandle.h` (the effect graph handle) does the same for
  animatedmodel.cpp (its users include `nodegraph.h`, `effecthost.h` and `effectGraph.h` in
  front; the handle's cast to the effect graph is defined in effecthandle.cpp), and the mover's
  header `jackmain/mover.h` no longer includes the character header (its field is the
  sim object `Thing*`; the mover's file has neither the bone names nor `"NULL"`).
- `src/elem/unk_bittables.h`: unreferenced 256-byte bit-count and lowest-set-bit tables in
  `.data` (unused non-const statics are emitted, at the end of the file: include it last), in
  gameshader.cpp, shadow.cpp, soundchan.cpp (and the file after it) and the font file. The
  zero runs around them are unexplained. `src/elem/nocode.cpp` is a file with no code whose
  only output is a second `"bad_alloc"` between curves.cpp's and jointtransform.cpp's.
- About 110 game files have an unreferenced 0x54-byte block in `.sdata2` after their own small
  constants (`{1, 8}, {7, 8}, {15, 16}, {31, 32}, {31, 32}, {63, 64}` and nine zero words); the
  linker pads each file's `.sdata2` to 8 bytes. `src/elem/unk_static88.h` reproduces it (21
  scalar `static const int` locals of an unused inline, returned by reference: brace-initialized
  ones leave initializer copies in `.rodata`), included last, with the file's own `.sdata2` objects
  `extern const` so they come first. All 109 copies are placed: the owners within each stretch of
  link order are chosen by a rule (see the header), and two Matching units with the block can't be
  adjacent (mwld doesn't pad ProDG's 4-aligned `.sdata2` to 8). Several elem/mud files also have a 256-byte bit-count and a 256-byte lowest-set-bit table
  in `.data` (five copies, unreferenced), not reproduced yet.
- About 50 game files have an unreferenced, 8-aligned, 48-byte block of zeros in `.rodata`: a
  zero-initialized `static const` local of an inline function in a widely included header. GCC 2.95
  emits such statics where it parses the inline function, even if it's never used (a `static const`
  at namespace scope or an unused `static const` member is not emitted). Its real type is unknown
  (8-aligned: doubles or s64s); `src/elem/unk_static48.h` reproduces it. In the original it comes
  after the file's own constants, so files include that header last.
- A function-local `static std::auto_ptr<T> p(new T(...))` gives a guard in `.sbss` and an
  `atexit(__tcf_0)` cleanup that deletes the object (the timer/event manager in globaltasks.cpp).
- `prodg_cmp.py` shows `bne <next function>` for some branches: ProDG leaves them as relocations
  against the section, so dtk names the nearest symbol. Not a real difference.
- `tools/prodg_cmp.py` makes brute-forcing statement/operand orders cheap; register-allocation
  differences usually come from how many inline-parameter copies a value goes through.
  `build/matchkit/try_snip.py <unit> <src> <function> <variants>` scores replacements of one
  snippet (the file's first part is the snippet, `----` separates the replacements) and
  restores the source.
- A large function at 0% with a full draft is usually a structural mismatch that objdiff scores
  as nothing (inverted top-level `if`, a different case order, an inlined callee the original
  calls): `build/matchkit/calls.py` shows inlining differences, `asm.py` prints either side.
- More codegen tells: a `memcpy` whose two pointer arguments are both `char*` gets a `crclr` (like a
  varargs call), so the original passed a `void*`. A switch's decision tree depends on its case list,
  including cases that share the `default` body (`case 9: default:` in disk.cpp); separate `return`s
  for equal values stay separate tree nodes. A field written by callbacks may be `volatile` (it
  changes how the loop optimizer addresses it). Member-initializer vs. constructor-body assignments
  change the store order.
- In a run of independent stores the scheduler moves the *last* one to the top: the original's
  `a = 0; b = 0; c = 0;` comes out as c, a, b, so a draft written in output order needs its first
  store moved to the end (the `store-rotate` rule; `ParticleRange` in particlesystem.h). The
  reason is haifa-sched.c's `rank_for_schedule`: after priority, register pressure and
  dependence on the last scheduled insn, it prefers the insn with more dependents, and only then
  source order; the last store before the block's branch, call or return has that extra
  dependent. What follows a run (an inlined body or a call) therefore changes the order. A switch
  that tests 0, 1, 5 and 6 one by one (no ranges) with one shared block had separate `case`s with
  identical bodies that GCC cross-jumped; grouped labels give range tests (`case-split`).
- A base class with data members before its first virtual puts the vptr after them (the particle
  renderer's base in particlerenderer.cpp: a reference count at 0, vptr at 4). An empty counted loop
  (`li rN, 1`, `cmpwi`, `subi`, `bne` back) in a constructor is the construction of a member array
  of two objects with an empty constructor (`Vec[2]`).
- `_GLOBAL_.I.<name>` is keyed to the first *public* function or object assembled: if the original
  is keyed to a vtable while ours is keyed to an earlier function, that function is `static`.
- Whether an earlier function is inlinable (deferred) changed the store order the scheduler picks
  in unrelated later functions of particlerenderer.cpp (the setters matched only after
  `sortParticles` stopped being inlinable): fix the functions earlier in the file first.
- Stack temporaries in inlined code: GCC 2.95's inliner keeps an argument's address as a constant only
  when the parameter is read-only (`integrate.c`), so the temporary's fields are read back from
  registers (`stfs f1,0x8(r1)` ...). References and `this` get a pointer register instead
  (`addi r9,r1,8`; `lfs 0x4(r9)`). The vector helpers in plane.cpp take `const Vec` by value
  for that reason; assigning a whole vector is a word copy (`lwz`/`stw`). Scalar (pointer)
  parameters are substituted with a constant address too, except when the argument is the frame
  base itself (a local at offset 0 is a bare register), so the same inline can give different
  registers in two functions (filepath.cpp). A by-value temporary read through a pointer register
  in the original (`addi rN, r1, 0x58` kept, then `lfs 0x4(rN)` after the stores) went through
  an inline's reference parameter; a cast such as `(const Vec&)row` folds the address and
  forwards the stored values (`xyzOf(const Vec4&)` in elem/bent/box.cpp,
  the box corner from 53% to 86%). A constant vector whose stores are folded and whose values are
  forwarded into the arithmetic that follows (`fsubs f11, f11, f12` with `f12` the stored 0.0f)
  came from an inline returning `Vec(0, 0, 0)` by value: a `Vec(...)` temporary or a
  `Vec o(...)` local is filled through a `this` register and read back
  (jackmain/critter.cpp's placement, 67% to 97%). Passed to a `const Vec&` parameter, such
  an inline's result keeps its frame-relative stores but its values are still forwarded, and
  multiplications by 1 fold (the follow camera's up and down directions in
  jackmain/followcamera.cpp). When brute-forcing such code, also check the
  function order: an extra inline layer is what keeps a small function from being deferred.
- `Vec`'s user copy constructor copies floats (`lfs`/`stfs`), while its implicit assignment copies
  words: a local filled by word copies was assigned (`Vec a; a = at.unk0;`). A product the
  original fuses into `fmadds` without storing it (`at + (to - at) * t`) was computed inside an
  inline (a lerp): its temporary is freed when the inline returns, the next temporary reuses
  the slot, and the product's stores die (jackmain/followcamera.cpp's sweep loops, 73% to 95%).
- `-ds`/`-dG`/`-dL` etc. work with ProDG's `cc1plus.exe` (run it on `ngccc -E` output) and write
  RTL dumps next to the input; GCSE (`.gcse`) moves address computations after a test.
- Deferral threshold (GCC 2.95 `integrate.c`): a function is inlinable, and so deferred at -O3, if
  its RTL right after expansion (with inlined callees, before any optimization) has fewer than
  `8 * (8 + number of arguments)` insn/jump_insn/call_insn entries after the parameter copies
  (`this` counts as an argument). Count them in the `-dr` dump. A function that comes out
  deferred but isn't in the original needs that many more insns from inline layers that optimize
  away (accessors, small helpers; an inline whose parameters are all read-only adds nothing, its
  arguments are substituted, only parameter copies and locals count); staged.cpp and packablepool.cpp needed 2-17 more. A helper
  that returns `bool` usually changes the code (the value gets materialized), accessors don't.
  The limit only applies to functions not declared `inline`: in-class definitions are always
  inlinable. Before adding RTL, check the struct copies: a struct copied through two word
  registers that aren't a pair (`lwz r0` + `lwz r9`) is a BLKmode block move (a user-written copy
  constructor), a pair (`r9`/`r10`) is DImode, and the block move expands to more RTL. That alone
  kept frontend.cpp's 28-times-called spreader out of line (the item position is the screen point
  `ScreenPoint`), and took the 24 KB page builder from 46% to 80%.
- A class passed by value mangles as `G<len><name>` (`__14Class_80079584PCcG15Struct_80078F5CPFv_v`).
  A base constructor that takes a struct by value and initializes a member from it
  (`unk21C(size)`) shows as a float copy through a stack temporary in the derived constructors.
- A flag tested in a saved CR field (`mfcr r12` in the prologue, `cmpwi crN` before every jump
  back to the loop top) is a `while (!done)` loop condition (the help text parser), not a
  `for (;;)` with a `return` inside.
- An int clamp that stores its bounds and the value to 4-byte stack slots and selects an address
  (`addi r11, r1, 0x38` ... `cmpw` ... `mr r11, r10`; `lwz r0, 0x0(r11)`) is STLport's
  `std::max`/`std::min` (`const T&` arguments); the value then lives in memory. The argument
  order shows in the compare: bodynode.cpp's line index is `i = std::max(0, i); i = std::min(7, i);`
  (15% to 99.6% from that alone).
- Frame layouts of big STLport functions: the 4-byte slots of reference temporaries (`min`'s
  `const&` arguments) are ADDRESSOF pseudos that only get slots after optimization, above every
  slot allocated during expansion, so the first of them shows how far the expansion-time slots
  reach. In the `-dr` dump the frame base is a numbered pseudo (`reg:SI 78` in the help text
  parser); a frame offset is that pseudo's constant plus 8.
- Inline member functions of a class whose vtable is emitted in the file are emitted too (all of
  them, non-weak), so a polymorphic class defined in a .cpp can't have unused inline helpers, nor an
  inline constructor: its users initialize it after `new` with the implicit one
  (behaviorscheduler.cpp). The same goes for a header class whose key method is in the file: the timer
  manager (taskmanager.cpp) emits every inline member of its task and list classes in header order,
  so a helper that only other files use has to be a non-member (`scheduleNextFrameIfIdle`).
- The blocks of a `switch` come in the source order of its cases (the decision tree is sorted by
  value), and GCC cross-jumps identical tails, e.g. two `delete node` paths that end in the same
  jump (behaviorscheduler.cpp). `build/matchkit/casesizes.py` and `casediff.py` (on two
  `build/matchkit/asm.py` listings) give the original's case order and per-case differences of a
  switch anywhere in a function (they take the longest compare-and-branch run). A case block that
  runs straight into the next case's block is a fall-through (aifactory.cpp's drone). Code
  after the switch (`break`) is laid out after every case, so a shared tail inside some case's block means each case had its own copy
  (dynmusic.cpp). Fixing the case order took the player's 7.5 KB message handler from 0% to 63%,
  and the dynamic music update from 75% to 99%: try it first on any large switch.
  `build/matchkit/structscan.py` scans every NonMatching unit for case-order mismatches and
  for callees whose name differs from the original's only in the mangling (writes
  `build/matchkit/structscan.txt`; its INLINED lines and the SUMMARY at the end list callees the
  original calls more often than ours, i.e. functions our drafts inline or leave out);
  `dtorscan.py` lists destructors our functions call that the original never calls (a destructor
  the original inlines, or a wrong base class; writes `build/matchkit/dtorscan.txt`);
  `trees.py` lists every decision tree of an `asm.py` listing,
  and `callgaps.py` aligns two listings' calls and shows where instructions are missing.
- Case blocks that each end in their own `lwz rN, 0x14(this)` + `li r3, K` before a branch to a
  shared increment-and-return had their own copy of the code after the switch (`unk14++; return
  0;` instead of `break`): cross-jumping only merges the last few instructions, and a single pass
  leaves even identical case bodies apart (`case 1` and `case 8` with the same call). Identical but
  separate case blocks in the original were separate `case`s, not grouped labels.
  `build/matchkit/caseret.py <src> <function>` makes that change, `caseorder.py <src> <function>
  <labels>` reorders a switch's case blocks, and `caseblocks.py <t> <o> [tree addrs]` resolves the
  tree for every value and prints each one's block position and length on both sides. A case
  block that holds what ours runs after the switch is the case the others fall into (the
  behaviours' "turn and move" case 0 into case 1, aigrove.cpp). These gave the enemy updates
  of aimonsters/aienemies/aigrove/aifactory.cpp 5 to 30 points each. When the
  cases have their own tails, the original's default return (`li r3, K` placed last, after the
  cases' tails) had no `default:` label: it was the `return K;` after the switch. Trying caseret
  on every behaviour update, alone and with that default moved, matched 9 more (after the square
  root change below had shifted their code).
- objdiff doesn't compare the values behind float constant references, so a wrong literal in a
  draft (50.0f for 0.0f, 255.0f for 256.0f) costs nothing until the file links. Compare the
  original's `.rodata` (`build/GJCE8P/asm/<unit>.s`) with ours (`rtldump.py <src> ""` writes the
  `.s`) when a unit's constants seem to be in the wrong order; a function's constants are emitted
  where the function is, so a constant out of place can also mean a function out of place
  (polytrail.cpp's `update` inlines `updateBounds`, so it was defined after it).
- Unit-wide checks: `build/matchkit/unitcmp.py <unit>` scores the source on disk against its
  committed version with the same trial build, `hdrcmp.py <header> <old copy>` does that for every
  unit that depends on a header (ninja's deps), `compileall.py <header>` compiles those units and
  prints the errors, and `repcmp.py <old report.json>` compares the full build's report per function
  (with known renames). After renaming symbols, delete the objects (`build/GJCE8P/src/...`): the
  fixup reads symbols.txt, which isn't a compile dependency, so stale objects score 0%.
- A decision tree's shape shows cases with no code of their own. With values that aren't all
  printable characters (no cost table, stmt.c `estimate_case_costs`), `balance_case_nodes` splits
  at the median node, so a root one value lower than ours means an extra case below it: an empty
  `case 1: break;` (or one with the default's body) in materials.cpp's two TEV switches, plus
  a `case 12` and a `case 15` that only `break` (a `cmpwi`/`beq` straight to the switch's end
  is one). Subtree shapes show them too: a `bgt` straight to a range's block with the default
  last (`cmpwi 1; beq; bgt L; b default`) means a node below it, and a root case with a
  `bgt default` above it a node above it: savegame.cpp's card id check has an empty
  `case 0: case 6: case 7: case 12: break;`. A compare whose branch the jump pass turned into
  a plain `b` to the default (`cmpwi r3, 5; b L`) was a case with the default's body written
  out, `case 5: return 0;` (game.cpp's disc check); `case 5: break;` drops the compare.
- Empty counted loops with a small constant count (`li r0, 2; mtctr r0; bdnz .`), back to back
  in one case, are loops whose body was a compiled-out debug print (two ids printed byte by
  byte before a `memcmp(&a, &b, 2)`): write the empty `for` loops (savegame.cpp).
- A loop's `return i` block placed before the loop, right after a `bCC L; b exit` pair (a
  jump around a jump), was moved there by loop.c (find_and_verify_loops puts exit blocks after
  the nearest barrier before the loop): the code before the loop ended in an early return,
  `if (!name || !*name) return -1; for (...) {...}`, not an `if` around the loop
  (elem/twig/table.cpp, game/guntypes.cpp, species.cpp).
- A loop whose invariants ours doesn't hoist (`rtldump.py -dL` says "Loop ... is phony") had
  GCSE put an insn right after its `NOTE_INSN_LOOP_BEG`, ahead of the entry jump. In
  aicontroller.cpp's call-board wait that was the list's address: the original tests the board
  through a reference local (`CallBoard& b = g_callBoard;`, base-register loads) and calls
  through the symbol. Invariants the original loads in the first block, before an early-out
  test, were locals set at the top (`float r = 1.0f;`).
- Loads from one pointer parameter and stores through another keep their source order (they may
  alias): three loads before the first store were read into locals first, an alias-safe copy
  (elem/materials.cpp's texture matrix).
- A function nothing calls that loads from r4 and stores to r3 (word copies, `blr` without
  `mr r3`) is a setter `void f(const Vec& v) { unk0 = v; }`, not a getter returning by value
  (jackmain/critter.cpp's velocity).
- A fixed string's address kept in a saved register for all of its member calls
  (`addi r31, r1, 0x8` once, `mr r3, r31` before each) went through a pointer local
  (`FixedString<64>* q = &query;`, jackmain/gameplatforms.cpp).
- A key passed by `const T&` to a template call (`std::lower_bound`) that the original copies to
  a register at entry, stores to a stack slot just before the call and reloads afterwards for
  the next comparison was a local: `const char* key = name;` (elem/nodetypeinfo.cpp).
- A volatile pointer read with no use was an expression statement (`s_channels[0].unk0;`):
  streaming-lowlevel.cpp's position query.
- A self-relative texture whose test, add and argument registers come from parameter copies made
  at entry (`mr r9, r3`, `mr r0, r4`) went through an inline taking the object
  (`f->unk0 == 1 ? 0 : rel(&f->unk0)`, elem/mud/font.cpp).
- A clamp whose bounds are both loaded before the first compare and whose upper test is against
  the bound's own register right after copying it (`fmr f0, f13`, `fcmpu f1, f13`) went through
  an inline with the bounds as parameters and an `else` for each bound (streaming-lowlevel.cpp's
  volume).
- A jump back to the function's entry after loading another object into `this`'s register
  (`mr r31, r3; b top`) is a tail self-call on that object, `return unk0->f(name);`, which GCC
  turns into a loop (a type's parent chain in elem/nodetypeinfo.cpp; two functions to 100%).
- A call whose argument moves come out in another order than the callee's declared parameters
  (`mr r4` before `fmr f1` for a `(float, int)` callee) can mean the callee takes them in that
  order, even when the callee's own prologue copies the float first: jackmain/debugmenu.cpp's
  `readPad`/`checkMenuButton` are `(int, float)` (rename their symbols). Not the varargs format
  calls (`formatText`'s `mr r3` last stays unsolved).
- A `return` block that two later paths jump to (cross-jumped into the first copy, which keeps
  its own `mr r3, r29; b end` instead of being folded into a conditional branch) was one block
  in the source: `if (!strcmp(s, level)) { found: return i; } ... goto found;`
  (missiontracker.cpp's level slot lookup).
- STLport template copies at the end of a file come in the order of their first use while
  parsing, inline bodies included (a static local's destructor counts when its function is
  parsed). A copy order that differs only shows when the unit links: elem/nodetypeinfo.cpp's
  registration is a static inline taking the vector, defined before the vector's accessor, so the
  `NodeTypeInfo*` search and `_M_deallocate` come before the search by name.
- A coarse dtk symbol at the end of a unit's `.sbss`/`.sdata`/`.bss` (`size:0x10` where the
  file's variable is 4 bytes) covers unreferenced words; end the split at the last variable and
  shrink the symbol, leaving the rest to `auto_` units (streaming-lowlevel.cpp, nodetypeinfo.cpp).
- A field loaded before a call and kept in a saved register, then used with the call's result
  (`lwz r30, 0x22c(r11)` before `bl getSpeciesHealth`), was read into a local first:
  `int hp = c->unk22C; float f = (float)hp / (float)getSpeciesHealth(c->unk134);`. Written in place,
  GCC makes the call first and loads the field after it (aicombat.cpp's health ratios,
  reticle.cpp's damage meter).
- A static or global read once and used both for a store through a pointer parameter and for the
  tests after it (no reload after the store) was copied into a local (`float s = damage; v[0] =
  s; if (s > ...)`).
- A float test combined with `||` in a condition that also computes a `Vec` operator result
  materializes the whole condition (a cleanup point); the original computed the float into a
  local first (`float d2 = (a - b).lengthSquared(); if (d2 > 100.0f || ...)`).
- When every case value is a printable character (e.g. animation ids 0x28-0x31), GCC balances
  the tree by its character cost table (stmt.c `estimate_case_costs`: letters and digits 16,
  punctuation 8), which can put the root higher than the median. The table is skipped when the
  switch index has an enum type, so a median root there means the original switched on an enum
  (`switch ((Enum_8000647C)anim)`, jackmain/movement.cpp, to 100%).
- Stores indexed by a register that holds a constant (`li r30, 0` ... `stwx r28, r20, r30`, then
  `li r0, 0x10`, `li r0, 0x20` with per-field base registers) index with a variable that CSE only
  later learns is constant: the material setups write their TEV operations as `int i = 0;
  ... op[i].unk0 = ...; i++; ...` (gameshader.cpp, 76% to 81% for the file). Per-arm copies of
  an object's address (`addi r9, r31, 0x158` in both arms of a test, then `mr r30, r9`) come
  from an inline method called with a conditional argument
  (`s.setAlphaCompare(z == 500 ? 5 : z, d->unk48 * unk104)`); a test whose arm jumps to
  the other arm's `bne` is a nested `if` whose identical set/clear tails were cross-jumped, with
  the arm that comes last in the code written second (`if (m != 0) {...} else {...}`).
- Small members other files call out of line (`bl`) are ordinary functions even if a header
  defined them inline in the draft: gameshader.cpp's constructor, colour setters and accessors are
  defined first in the `.cpp` (deferred, in that order, and inlined into its later functions);
  that took game/animplayer.cpp from 57% to 68%. The reverse: a base destructor that derived
  destructors elsewhere inline is an inline in a `#pragma interface` header, and the
  implementing file emits the header's inlines before its own deferred functions, so the members
  that come before the destructor in its code are header inlines too, while one that another file
  calls with a qualified name (`Base::f()`) is an ordinary function (elem/mud/effecthost.h; 15
  units improved).
- Pointer-free global state caches: the GX state shadows of materials.cpp index the array
  again for every field (`g_tevStageStates[stage].unk48`, a `mulli` and per-field bases), not
  through a reference, and so does its per-stage loop (`unk64[i].unk8`); a value the original
  computes in every case after a call (`Vec p = ...` after `cam->fn_v01(m)`, jointtransform.cpp)
  was written in each case, not once before the switch.
- An `if` condition that creates class temporaries (a `Vec` returned by value) is wrapped in a
  cleanup point: its `&&`/`||` value is materialized (`li rN, 0` ... `li rN, 1`, `cmpwi rN, 0`)
  and its temporaries keep their stack slots until the whole `if` statement ends, so an
  `else if` gets fresh slots (aicombat.cpp's `RunToPlayerTask`). GCC 2.95 doesn't unroll loops at
  `-O3`: a run of identical calls with constants 9, 10, ... 20 was written out.
- In-class inline members are compiled in definition order, and a call to an inline that isn't
  compiled yet stays a `bl` (also inside template code that inlines the caller): a constructor
  that calls a helper defined after it in the class keeps the call (dynmusic.h's track name).
- A synthesized (implicit) member function is compiled with `DECL_INLINE` off (cp/decl.c
  `finish_function`), so the ordinary limit `8 * (8 + args)` decides whether it can be inlined:
  80 insns for a destructor, which four STLport vectors exceed. A `bl _._14Class_X` where the
  original inlines the member destruction means the class had a user-declared inline destructor
  (the renderer in jackmain/game.cpp's destructor, 64% to 97%).
- Template instantiation timing (cp/pt.c `instantiate_decl`): a non-inline template member used
  inside a function is deferred to the end of the file, an inline one is instantiated at once, and
  at the end of the file (the static initialization) everything is instantiated immediately and can
  be inlined. A global `hash_map` whose static destruction calls `clear()` out of line (and whose
  construction calls `_M_next_size`) had its destructor (constructor) instantiated earlier; with the
  inlined `clear()` the implicit destructor is over the size limit. An unused inline that deletes
  (and `new`s) such a map reproduces it (jackmain/game.cpp, jackmain/critter.cpp); which real
  use it stands for is unknown.
- An implicit virtual destructor is queued where its class is defined: define the class after
  functions that must come before it in the deferred list (staged.cpp).
- The engine's list iterators (`ListIterator`) have a user-defined copy constructor: that
  makes them BLKmode, so every `begin()`/`end()` temporary gets an 8-aligned stack slot and a store
  (`stw r31,0x10(r1)` before each comparison). `it = list.begin()` stores a temporary, but
  `Iterator it = list.begin()` doesn't. `!=` between iterators compiles to a materialized 0/1.
  The circular list's `CircularIterator` (`elem/bent/circular.h`) works the same way: an
  iterator stored to the stack and reloaded for every field access means the original went
  through it rather than a node pointer. Its `int !=` is materialized, while a test that isn't
  (but still stores both iterators) is the `bool ==` (elem/mud/particlesystem.cpp's pool, 54-58%
  to 95%).
- A downcast of a pointer to a non-first base (`static_cast<Derived*>(node)`) checks for null.
  The unchecked `node - 0x24` comes from casting `this` (a CRTP node base's
  `static_cast<T*>(this)`, `CircularLink` in circular.h); `static_cast<T&>(*p)` still checks.
- Pointer arithmetic order (`add rX, rOff, rBase` vs `rBase, rOff`) and which value stays in a
  register can depend on an extra inline layer (circular.h's free list pushes through an inline
  taking `T*`).
- The game's `atof` returns a float: none of its 43 calls has the `frsp` a double result needs
  before `stfs`. `src/elem/unk_atof.h` (included after the system headers) declares a second,
  namespace-scoped `extern "C" float atof` that GCC 2.95 accepts next to `<stdlib.h>`'s, behind
  an `atof(s)` macro; how the original declared it is unknown. With it, `if/else` stores of the
  result match where a ternary did before.
- Weak references (`WeakRef`, `elem/weakref.h`) have an `operator=(T*)`:
  `ref = 0` converts the null `T*` to the list base inside the inline, and GCC 2.95 keeps the
  `li rN, 0` + `cmpwi rN, 0` test and both arms. A literal 0 passed straight to the
  `RefList*` setter folds that test away. Fixing this in the reticle's setters raised 12
  units (jackmain/reticle.cpp from 81% to 92%). Its constructor takes a `T*` and converts
  it inside (the member's address is computed before the base-pointer null test), which raised
  11 units; a member initialized with `(0)` then keeps the null test, so those use the default
  constructor. Its `operator=(T*)` converts into a local before calling the relink inline: the 0 is then
  set before the unlink loop and tested after it, where an argument passed straight through folds
  (jackmain/critter.cpp's `unk17C = 0`).
- A float compare materialized into a value (`fcmpu cr7`, `mfcr`, `extrwi rN, rN, 1, 29`, then
  `cmpwi`) is an inline returning `int`. For pad buttons it is `PadState::isDown(i)`
  (`0.0f < unk18[i]`, elem/bent/pad.h). The stick and trigger fields of the player's
  input struct are `PadAxis`s, assigned whole (word copies) and zeroed with its setter.
- A constant passed to an inline as a float parameter is copied before the inline's first call
  and lives in a saved FPR across it, which adds a `stfd` and frame space. A literal inside the
  inline is loaded where it is used (`updateComponent` in elem/mud/nodes.cpp: 11
  functions up to 99.8%).
- A small function emitted out of line in the deferred block but never called, and inlined at
  its uses (constructors, helpers of a class defined in the `.cpp`), is an ordinary out-of-class
  definition placed before its callers, not an in-class inline (game/charpreviewitem.cpp's item
  constructors).
- A float constant stored with `li`/`lis` + `stw` (0 and Â±1.0f in the matrix code of
  vecmath.cpp) was written as its bit pattern through an integer pointer; `x = 0.0f` always
  gives a pool `lfs` + `stfs`.
- `mr r11, r3` before storing through the first argument: the function returns that argument
  (`Mat& f(Mat& m) { ...; return m; }`). A function returning a class by value gets the result
  address in r3 and its arguments from r4; identical `return Vec(...)` tails in different branches
  are not cross-jumped.
- A chained assignment `a = b = c = 0.0f` stores c, b, a in that order.
- Field stores into a member struct with its address in a register (`addi r11, r9, 0x9C`, then
  `stfs 0x4(r11)` after a first `stfs 0x9C(r9)`) went through a reference: `Quat& r = unk9C;
  r.unk0 = ...` (the `member-ref` rule). Field-by-field `unk9C.unk0 = ...` folds the offsets.
- Two pointers walking the same data (a loop over `[b, e)`, MD5's byte reversal): the
  parameter keeps its incoming register and a copy gets a new one, so which pointer is a fresh
  local (`for (T* p = b; p != e; p++)`) shows in the register numbers.
- A pointer member re-read after a store through it (`if (unk0 && --unk0->count == 0) delete
  unk0;` reloads `unk0` and null-checks it again, since the store might alias it): the original
  copies it into a local first (`CountedRef`'s destructor and assignments in
  `elem/mud/menus.h`; 75 functions improved).
- Unnamed vtables and functions in the original: `build/matchkit/vtmatch.py [--apply]` names a
  target `lbl_` vtable after ours when one of our vtables in the unit has the same entry list;
  `build/matchkit/fnpair.py [--apply]` renames an unpaired target function to our unique
  unpaired function with the same `fn_XXXXXXXX` prefix (a different mangling). Rebuild and check
  `main.dol: OK` after either.
- A stack read past the end of a returned struct is a real out-of-bounds read in the game
  (`WeaponTracker::getBoneRadius`, notes/units.md): reproduce it, with a comment.
- A `memcpy` `crclr` isn't avoided by casting the arguments to `void*`; they have to go through an
  inline function's `void*` parameters (aramstream.cpp, disk.cpp).
- An `mr rSaved, r0` right after computing a value (`srwi r0,...`) means the expression was written
  more than once and CSE'd (`n / 2` three times in the timer manager's merge sort), not stored in a
  variable. A value left in r3 before a `blrl` is the callback's argument. The reverse: a sum
  computed once right after a call (`addi r28, r3, 0x2`) where ours adds in each branch that
  uses it was a variable initialized with the sum (`int n = randomInt(1) + 2;`, two aicombat.cpp
  updates to 100%).
- An `if` around a whole block can hide behind a branch whose target `prodg_cmp.py` normalizes
  (`beq L`): when the full build fails, diff the DOL bytes (the timer manager's update skips the
  frame when its bucket is empty).
- Float branches: a false `>=`/`<=` test is `cror un,eq,gt` (`lt`) + `bns`; `bso` with the same
  `cror` is that jump inverted (an empty or cross-jumped then-arm, e.g. `if (d <= r) {X} else ...`
  with a second copy of X elsewhere). `<`/`>` give plain `blt`/`bge`/`bgt`/`ble`. A conditional
  move on `>=` becomes `fsel` (jump.c) whenever the jump condition is a plain one, which is
  context-dependent: rumble.cpp's maximum is still unmatched. jump.c (2.95.3, lines
  453-600) turns `if (c) x = a; else x = b;` into `x = b; if (c) x = a;` (the jump-if-false
  remains: `bns`), and `if (c) { x = a; goto l; } x = b;` into `x = a; if (c) goto l; x = b;`
  (jump-if-true: `bso`). Both match the same insn shape (an inline's early return is that goto)
  and the first is tried first; it is skipped when the test reads `x`, or `x = b` has REG_NOTES.
  The `bso` form of system.cpp's `rescaleStick` is still unmatched. A float min/max
  written `if (a <= b) b = a; return b;` keeps its branch: the jump around `b = a` is on the
  reversed test, which get_condition can't reverse back for floats, so no `fsel` (the interval
  min/max of box.cpp, 67% to 97%; the interpreter's FUNC_MIN/MAX). It leaves `b` as
  the result, where those originals keep `a`.
- Self-relative pointers with a null value (`*p == 1 ? 0 : (const char*)p + *p`) whose original
  keeps both arms (`cmpwi 1`; `beq`; `add`; `b`; `li 0`) went through the plain accessor:
  `*p == 1 ? 0 : rel(p)`. The arm is then two insns (the inline's result, then its copy), so
  jump.c's `x = b; if (c) x = a` rewrite doesn't apply; written in place, CSE leaves a one-insn
  arm and ours sets the 0 first. In a loop the addition is then hoisted as an invariant and the
  arm only copies it (`mr r0, r7`). Raised nodegraph.cpp (3 functions), rancid.cpp and
  nodes.cpp's node setups (86% to 99.9%).
- A 16-bit id computed from an `int` field (`id.unk0 = unk20 + n - 1`) is narrowed by GCC to an
  `lhz` of the field's low half; the original's `lwz` + `sth` passed the value through the id's
  setter (`id.set(unsigned long)`, cellportalgraph.cpp).
- An int-to-float conversion without the `xoris r0, r0, 0x8000` is of an `unsigned` value (the
  particle killers' counters in `elem/mud/pcomponents.h`).
- A member read at `+N` from a register that holds another member's address (`addi r28, r30,
  0x40`, then `lfs 0x4(r28)`) went through a reference to that member (`const Vec& e = unk40;`)
  or an inline method of a struct that holds both (the emitters' `EmissionRate`: rate and
  carried fraction, advanced by `advance(dt)`).
- Float clamps: an upper-bound test against the bound's own register right after copying it
  into the result (`fmr f0, f12`, then `fcmpu cr0, x, f12`) had an `else` for the bound
  (`if (x > lo) { if (x < hi) c = x; else c = hi; } else c = lo;`, or the ternary
  `x > lo ? (x < hi ? x : hi) : lo`); `c = hi; if (x < hi) c = x;` compares against `c`. Both
  bounds loaded before the first compare (`lfs` x2, `fmr f0, f13` after the `ble`) are an inline's
  parameters: the files define their own clamp inlines (aicontroller.cpp, sound.cpp,
  aicombat.cpp, followcamera.cpp). One that stores through a pointer to the field
  (`addi r9, rV, 0x8`, `stfs 0x0(r9)`) clamps in place through a `float&`, called with `v[2]`
  (`operator[]` keeps the vector's address in a register for every access).
- A global raised to at least a value with an unconditional store (`lwz r0`, `cmplw`/`cmplwi`,
  `bge`, `mr r0`/`li r0`, then `stw r0` on both paths) is `g = g < k ? k : g;`; an
  `if (g < k) g = k;` stores only in its arm. `cmplw` there means the variable is `unsigned`
  (the rumble timers in jackmain/playercontroller.cpp).
- A call's arguments that contain calls are computed before its other arguments, but an inline's
  arguments are expanded in order: a member read in a condition and still in a saved register after
  a later argument's calls (`unk190` in `cmpwi r27` and then `mr r6, r27` after two `bl`s) went
  through an inline whose parameter list has the call-containing argument last
  (jackmain/critter.cpp's bone offsets, 78% to 99%).
- An inline call inside an expression is expanded before the expression's other operands, so a
  clamp the original evaluates after the products around it (`hp * scale * clamp(t) * 0.125f`)
  was written in place as a ternary, not as an inline call (the fall damage in
  jackmain/playercontroller.cpp). Likewise a `fabs` the original applies after a later call in the
  same expression (the call's result saved with `fmr f31, f1`, the `fabs` after the second `bl`)
  is the builtin `fabsf(...)`, not the `absValue` wrapper (aicombat.cpp's turn rates);
  and a comparison against a single-precision constant (`lfs`, where ours loads a double) is
  `fabsf`, not `fabs` (ui.cpp's boss meter).
- `2.0f * x` is folded to `x + x` with `x` saved (fold-const.c), so it computes `x` into its own
  register first; `x = x + x` on a variable reuses that register (elem/bent/intersect.cpp).
  Float sign tests done on the bits (`srwi rN, rN, 31` of a stored float) went through an inline
  that stores the value to a local and reads it as a word: one stack slot per call.
- Float arithmetic on literals is folded at the tree level (`3.1415927f - -3.1415927f` is one
  constant), but not when the values reach it as inline parameters: two pool loads and an
  `fsubs` of constants mean an inline with those bounds as parameters (the angle wrap
  `wrapValue(x, lo, hi)`).
- Matrix element access (quat.cpp, an `-O2` file): `m[i][j]` through `Mat::operator[]`
  keeps row pointers in registers, the original indexes `m.unk0[i][j]`; for a variable diagonal
  `m.unk0[i][i]` folds to `mulli 20`, while the original's `i*4 + i*16` comes from an inline
  accessor `(m, r, c)` (row and column are separate parameter copies). Writing a quaternion's
  fields through a setter inline avoids the temporary + word copy of `q = Quat(...)`, and an inline
  with the bounds as parameters keeps `hi - lo` from being folded to a constant.
- `if (c) { f(a); } else { f(b); }` with an inline `f` gives one copy of `f` that the other
  branches jump to (cross-jumping), which a single `f(c ? a : b)` doesn't (`schedule`).
- Results computed into locals before the stores to an output reference avoid the input reloads
  GCC emits when the output may alias the inputs (the matrix-vector products in
  vecmath.cpp). Whether a field copy goes through an address register depends on the form:
  `Vec t(*(const Vec*)p)` and `Vec t = accessor()` give different code.
- `tools/prodg_cmp.py` writes to `build/prodg_cmp`; set `PRODG_CMP_DIR` to run several at once.
- `build/matchkit/permute.py <unit> <definition substring> [-n N]` is a small source permuter for one
  C++ function (decomp-permuter only parses C): random statement swaps, operand swaps, `const`,
  `__typeof__` temporaries and reference locals, scored by (functions matched in the unit, the
  function's score). It never writes the source; it leaves the best variant's diff in
  `build/matchkit/permute/`. On 27 stuck near-misses it found no match (its mutations don't reach
  scheduling ties or the bso form), only hints.
- `build/matchkit/reasons.py [unit ...]` proposes a NON-MATCHING reason for every function from its
  diff (inlining differences, the bso form, frame size, argument order, the first differing pair)
  into `build/matchkit/reasons.tsv`; `applyreasons.py` writes them over bare `NON-MATCHING` lines.
  Asserts carry their line numbers, so editing comments changes nothing.
- All five ProDG builds (3.5, 3.5b140, 3.7, 3.8.1, 3.9.3) give byte-identical code for the game
  files (1,500 functions compared), so the remaining mismatches aren't a compiler-version question.
- `build/matchkit/prodswap.py <unit> <function header start> <Class::fn>` tries swapping the
  operands of every two-factor product `a * b` in one function, keeping each swap that raises
  its score; it scores in memory in its own work directory (so it can run next to `mk score`)
  and writes the source only at the end. It finished the matrix inverse `invertMatrix` (3 swaps
  after the structure was right). A function that stores its result into the return slot
  (`r31`) in every case returned `T(...)` in each case, not a local `T q` filled field by field
  and returned (that adds a stack copy): the Euler quaternion in behaviorstacks.cpp.
- An if/else-if chain on one variable compiles to `cmpwi rN, K` + `bne <next test>` per value;
  a `switch` (even a small one) to `beq <case>` runs or a tree. Behaviour updates written as
  switches where the original has chains went from ~65% to 99%+ (jackmain/aicontroller.cpp).
  `build/matchkit/chainscan.py [prefix]` lists such functions; `--size` lists functions whose
  instruction counts differ most, `--calls` same-file callees ours calls out of line more often
  than the original, `--loops` functions where ours has more backward branches (a loop the
  original wrote out), `--tails` missing per-arm `lwz` + `li r3` + `b` tails. Pairs by name, so
  units with several `__static_initialization_and_destruction_0` give false hits.
- An argument computed after a call in a later argument (the rate reloaded after the virtual
  `fn_v01`) means that call's by-value result was a named local first
  (`CellPosition p = path->getPathPoint(i); ai->runTo(rate, 1.0f, p.mPosition, 0);`).
- A function in the deferred block whose RTL is far over `8 * (8 + args)` was declared `inline`
  (the limit is then 10000 + 8 per argument): jackmain/airegistry.cpp's `ignoreAllMessages`. In an
  `-O2` file everything after the static initializer was `inline` (only inline functions are
  deferred there), elem/mud/gamecube/soundchan.cpp.
- Open: about ten small functions that the original keeps among the non-deferred ones are
  inlinable in our drafts by 6-18 RTL insns (`notes/units.md` lists them); in
  jackmain/aicontroller.cpp every bound fits a limit of `8 * (8 + args) - 18`. The ProDG
  version, `-g`, `-finline-limit`, `-fforce-addr` and constructor synthesis don't explain it.
  Neither does the UID check below, and there are no orphan strings from compiled-out prints.
  We compile with SN's own `ngccc.exe`, so the threshold is the same: the original had RTL that
  optimized away. A string literal is written to `.rodata` as soon as it is expanded
  (varasm.c `output_constant_def`), so any hidden calls would have to take non-string
  arguments. The largest gap so far is jackmain/critterspawner.cpp's constructor (identical code,
  45 insns against 72).
  The cases solved so far had source-level causes that compile to the same code:
  - globals read directly rather than through a reference local (elem/streamedmusic.cpp);
  - early returns;
  - a weak reference's own inlines (`operator->`, the relink) instead of written-out code
    (platform.cpp, effecthandle.cpp);
  - a subexpression written in each argument rather than once in a local
    (`sinf(h * 0.5f), cosf(h * 0.5f)`; elem/mud/rotations.cpp's Euler quaternion).
- Inlinability has a second size test: `function_cannot_inline_p` rejects a function whose
  `get_max_uid()` exceeds 3 × the insn limit. Line notes that aren't emitted still use UIDs
  (about two per statement line). The `-dr` dump's highest insn number is a close estimate.
- A `void` function's RTL ends with two jumps (`goto no_return_label`, `goto return_label`)
  only when cp/decl.c's `current_function_return_value` is null at its `finish_function`. That
  global is set by any `return var;` outside conditions, loops and switches (typeck.c, also
  inside templates instantiated mid-function) and cleared only by a `case` or goto label
  (`define_case_label`, `define_label`), never at a function's start. So a small function can be
  two insns under the limit only because an earlier function returned a variable at its top
  level; a `case` label anywhere in between undoes it. Bisect with a throwaway
  `static void probe(int x) { switch (x) { case 0: break; } }` before each function and count
  the `-dr` insns (jackmain/frontend.cpp's `selectPrevious`, notes/units.md).
- Each access to a global outside small data expands to its own `high`/`lo_sum` address
  before CSE merges them into one base register. A local reference (`T& s = lbl_X;`) gives the
  same code with less RTL, so it can make a function inlinable that the original isn't. It
  also shows: a global's address computed into a saved register at the top of a function
  (`addi r30, r9, lbl_X@l` before the first call, then `stw r0, 0x172c(r30)`) where ours
  addresses `lbl_X+0x172c` directly was reached through `T& m = lbl_X;` (savegamemenu.cpp's
  save callbacks); a global pointer the original reloads at each use (`lwz r9, lbl_X@sda21`
  in each branch) was read directly, not through a pointer local (missiontracker.cpp).
- An in-class inline constructor in a header instantiates its members' template constructors
  in every file that includes it, when the body is parsed (an STL member brings a
  `__node_alloc` pair). If the original has those copies only in the implementing file, define
  the constructor `inline` in that `.cpp`. hdrcmp compares scores only and misses a linked
  unit's change, so always run a full build after a header change (elem/platformtests.cpp).
- A synthesized constructor is compiled without `DECL_INLINE`, just like the synthesized
  destructors described above. So a class with an STL member (or base) and no constructor of its own gets an
  out-of-line constructor, while a user-declared inline one is inlined: species.cpp's map class
  (out of line in the original) and sector.cpp's registry (inlined).
- Static initializers show what the drafts left out: globals with initializers (constant
  matrices, default vectors), arrays of a class with an empty constructor (a counted empty
  loop: `Mat x[8]`), and the definition order. Globals in different sections can be reordered
  freely; each section's layout only follows the order within that section (elem/mud/shadow.cpp,
  elem/materials.cpp).
- `x < 0x280` with a literal is folded to `x <= 0x27f` (`cmpwi 0x27f` + `bgt`); with the
  bound passed through an inline's parameter it stays `cmpwi 0x280` + `bge`. Identical
  blocks in several `case`s whose compares have the folded form were written out per case, then
  cross-jumped (elem/rancid/gamecube/rancid.cpp's video modes).
- A literal passed to an inline as a parameter never folds with the inline's own constants
  (`fov * k * 0.5f` inside stays two multiplies). A single folded constant in the original
  means the call site wrote the arithmetic (game/camera.h).
- A field store that the next inline's reads must see (`v.unk8 = 0.0f`, then
  `v.lengthSquared()` folds `z * z`) went through `operator[]` (`v[2] = 0.0f`). The address
  is then in the same register as the inline's `this`; a direct `v.unk8` store is
  frame-relative and CSE doesn't connect the two (game/charpreviewitem.cpp's preview, 89% to 97%).
- A helper that one file inlines and another only calls (`bl`), with out-of-line copies in just one
  unit, is an inline in a `#pragma interface` header that unit implements; an inline defined
  later in the header than its user stays a call there (the bounding box tree's refit in
  boxtree.h, emitted by box.cpp). An out-of-line inline copy that writes through
  r3 without copying it first is a `void` method, not a constructor (constructors return `this`).
- A 64-bit mask held in a `long long` variable stays one DImode constant until after reload, so its
  32-bit halves are loaded separately even when equal; a literal operand is split word by word at
  expansion and CSE merges equal halves (the Morton decoder in boxtree.cpp). `fold`
  reassociates `(x & C) & m` with a literal `C`.
- The operand order of `p + n` follows expansion order (an inline `begin()` is pre-expanded);
  `(T*)(n * sizeof(T) + (unsigned long)p)` gives the index-first `add` (the scratch vector).
- GCC 2.95 only turns explicit `return f(...)` self-calls into loops: a recursive walker whose
  last call is a branch to its top was written as a loop. A `for (;;)` with the test at the top
  isn't rotated, a `while (c)` loop is.
- A loop that exits from the middle (`beq` out after a test, the last statement, then `b` back
  to the top, no jump into the loop at its entry) was `do { ... } while (1);`. The same body in a
  `for (;;)` comes out with an entry `b` past its last statement (elem/mud/ResourceFile.cpp's
  load hook destructor).
- An inline's by-value parameter whose address is taken keeps its own stack slot until the end of
  the block; a `const T&` parameter bound to an rvalue (a cast) uses a temporary that the next
  statement reuses (two `push_back`s sharing `0x8(r1)`).
- An STLport `vector` is 16 bytes with GCC 2.95: start, finish, the (empty) allocator, end of
  storage. A "capacity" test against `+0xC` is a vector, not a three-pointer struct.
- `InPlaceVector` (the in-place vector) erases itself in its destructor: as a member, the
  erase's `memmove` guard and end-pointer store stay in the owner's destructor; for a dying local
  it folds down to the empty destroy loop (the renderable's destructor in renderable.cpp).
- The renderables' list of "cells" is the shadows that fall on them (shadow.cpp's shadow has
  the flag, bounds, caster and receiver vector the renderable code uses); look for a later unit's
  class before inventing a placeholder struct for a pointed-to layout.
- A base virtual that is a bare `blr` can still take arguments: give it the signature the
  overrides use (the renderable's slots 3, 4, 14, 17), then rename its symbol to the new mangling.
- A header is `#pragma interface` when its small functions sit in one unit's deferred block, no
  other file calls them out of line, and every derived vtable elsewhere points at that unit's copy
  of the base virtuals (`elem/mud/nodegraph.h`: the node accessors and default virtuals). An
  implicit destructor of a class whose vtable is in another file is an external call; declare it
  as an explicit inline (`virtual ~MenuItem() {}`) for it to be inlined into the derived
  destructors. A derived class with no members gets a destructor whose own vptr store is dead,
  so its vtable entry looks like the base's destructor (nodemenu.cpp's `DynamicGraphsItem`).
  Written as `{}`, such a destructor keeps the vptr store; the implicit one passes its arguments
  straight to the base destructor.
- A node attribute stored with its value loaded before the attribute array (`lfs f0, 0x8(r1)`,
  then `lwz r9, 0x8(r31)` and the store) went through the node's setter
  `storeAttribute(i, v)`, whose argument is evaluated first; `unk8[i] = v` loads `unk8` first
  (nodes.cpp's `fn_v06` overrides, nodegraph.cpp's attribute reader). The nodes'
  stream reads are one helper (clamp to the bytes left, copy byte by byte, return the count)
  that nodegraph.cpp, pignodes.cpp, effectnode.cpp and bodynode.cpp each have a copy of.
- A polymorphic class whose virtual functions are all inline (no key method) gets a vtable and
  virtual copies in every file that constructs it; with SN's linker the vtable reference goes to
  the first copy, so the file's own copies sit unreferenced (the locator node: first copies in
  jackmain/pignodes.cpp, unused ones and a vtable after the 48 zero bytes in
  elem/mud/noderegistry.cpp). Name them like template copies (`$local`).
- Count a base class's vtable entries before giving it virtuals: the particle components' root
  `ParticleTransform` has only its inline destructor (a 0x18 vtable), and the eight component
  virtuals start in `ParticleComponent`. A polymorphic base whose destructor is its only virtual
  gets a vtable and destructor copy in every file with a derived inline destructor (first copies
  in elem/mud/nodes.cpp); the derived destructors store that root vtable, because the
  stores of their own are dead.
- Secondary vtables are `_vt.<Derived>.<Base>`; a derived class that overrides none of a
  secondary base's virtuals reuses its parent's (the joint node stores the transform's
  `_vt.14Class_8011BA24.14Class_800FD1E0`). Thunk entries with a delta of minus the base's offset
  mean the class overrides those functions.
- A file without a static initializer emits its STLport template copies (`__node_alloc`, `find`)
  *before* its own functions, so such copies right after another file's `_GLOBAL_.I.*` stub start
  the next file (`sharedvar.cpp` begins with the pair at `801051D4`). Templates are
  instantiated when an inline function's body is parsed, even if that inline is never emitted:
  that is where the unreferenced `__node_alloc` and `find` copies come from.
- A test whose branches were merged leaves a bare `andi.` without a branch: `else if (f & 0x80)`
  with the same store as the `else` (gameshader.cpp's `setUp`).
- Template functions instantiated at the end of the file are inlined into each other; a plain
  function calling a template keeps the call (the node registry's create functions call their
  allocation template, emitted after all of them). Its `if (p) return new (p) T; return 0;` gives
  the explicit `li r3, 0` that a bare `new (p) T` merges away.
- At `-O3` small ordinary (non-`inline`) functions are deferred too, and stay global, so a
  deferred function other files call can live in the `.cpp` (its assert has the `.cpp`'s
  `__FILE__`, cellportalgraph.cpp's `addRenderable`). Its string literals are emitted when it is
  compiled, so they sit in `.rodata` at its place in the source, before later functions' floats;
  its float constants come at the end with its code.
- An assert text with a macro already expanded (`"(lua_type(L, stkid) == 5)"` for
  `lua_istable(L, stkid)`) went through one more macro layer before `ELEM_ASSERT` stringized it
  (configtable.cpp). That file also uses Lua 4's compatibility macros: `lua_ref(L, lock)` is
  the `luaL_ref`/"unlocked references are obsolete" pair.
- `const` on a local changes its register allocation (the distances in the tree's insertion), and
  `const T& r = f()` keeps the returned temporary's address in a register.
- A parameter passed by `const T&` to an out-of-line call whose address the original computes
  before the call's other arguments (`addi r30, r1, 0x8` at the top, kept in a saved register
  across the `begin()`/`end()` calls, then `mr r5, r30`) was bound to a reference local first:
  `const char* const& k = name; std::find(begin(), end(), k)`. Passing `name` directly
  rematerializes the address at the call (elem/mud/resourcemanager.cpp's five set lookups).
- Files differ in how they write list loops: `It it; for (it = begin(); ...)` and
  `for (It it = begin(); ...)` give different stack stores, so try both. A test written as an
  early return (`if (!c) return 0; ...; return 1;`) is what gives the original's block layout
  in the sim object code.
- More split corrections: `luagamestate`/`luaoptions` (two Lua binding files),
  `videomode`/`immediate` (video modes, then the 2D batch), and `nodetypeinfo`/`jointcurve`.
  The curve sampler after the node registry's `_GLOBAL_.D.*` starts a file without `<new>`
  (no `bad_alloc`), which also holds the key search at `80172418` before `twig/Resource.cpp`.
- Hand-written asm in game files (the paired-single skinning and reflection routines) is
  reproduced as top-level `asm()` blocks (`asm_regs.h` spelling, as in `sn/ppcdown.c`). GCC emits
  them in whatever section is current: after `bad_alloc` that is `.rodata`, so start with
  `asm("\t.text\n")`. NgcAs crashes silently (0xC00000FD, no object, exit code 0) on branches
  outside `.text` and on duplicate labels; `prodg_cmp.py` then compares a stale `out.s`.
- A function whose `asm()` ends in its own `blr` (the GQR setters, a `dcbz` loop in
  `skinning.cpp`) leaves the compiler's `blr` as a separate 4-byte dtk function; put a label
  for it at the end of the asm, with `.type <label>, @function` and `.size <label>, 4` so objdiff
  has an instruction to compare (skinning.cpp). At `-O3` such setters get inlined, which duplicates the labels.
  The original calls them out of line, and `skinning.cpp` is an `-O2` file.
- A static array of objects whose element type has a destructor (even `{}`) gets a destroy loop and a
  `_GLOBAL_.D.*` (the clip planes in `projection.cpp`); `ScratchVector` has an element-destroy
  destructor (an empty loop before `~ScratchBlock`).
- Interrupt-disabled sections are a scoped lock object (`InterruptLock` in
  `src/elem/unk_lock.h`: the constructor calls `OSDisableInterrupts`, the destructor restores): the
  original keeps the level on the stack (`stw r3, 0x8(r1)` right after the call), which neither a
  register local nor `volatile` gives. The `scoped-lock` rule of tools/mk.py converts
  `int level = OSDisableInterrupts(); ... OSRestoreInterrupts(level);`. Where a file declares
  the interrupt functions matters slightly (soundchan.cpp includes the header at its old spot).
- File-scope `static const` tables are emitted at the end of the file, after the string literals
  of the static initializer: the node type registry's names come before its 52 attribute tables,
  and each table's strings come right before it.

## Stack frames (from GCC 2.95.3's function.c, stmt.c and integrate.c)

ProDG is "GCC 2.95.3 SN BUILD"; the GCC 2.95.3 source (`build/gcc-src/gcc-2.95.3/gcc`, not in
the repository) explains how frames are laid out. `mk diff` splits a frame difference into saved
registers and locals.

- Locals start at `0x8(r1)` (no outgoing argument area) and are allocated upward in the order
  their declarations are expanded; the saved FPRs and GPRs sit at the top. `-fstrict-aliasing` is
  off, so a freed slot is reused by any later request of the same machine mode that fits (any
  BLKmode slot for a struct). BLKmode slots (`Vec`, `Mat`, classes with a copy constructor) are
  8-aligned with their size rounded to 8: a `Vec` takes 16 bytes.
- A local that lives in memory gets its slot when its declaration is expanded, whether or not
  it's used, and keeps it until the end of its `{}` block (every C++ scope pushes a temporary
  level); function-scope locals keep theirs for the whole function. Temporaries of one expression
  statement are freed after it. Narrower scopes give smaller frames. A declaration's initializer
  is different: `expand_decl_init` ends with `preserve_temp_slots (NULL_RTX)`, which keeps every
  temporary whose address the initializer took (operator arguments, inline frames) until the
  enclosing block ends. `T x; x = a - b;` frees them, `T x(a - b);` doesn't (rancid.cpp's
  `delta`). A temporary slot that a later 16-byte local reuses was at least 16 bytes.
- An inlined function's frame is one BLKmode block of that function's own frame size, held until
  the caller's enclosing block ends, even when optimization deletes every access to it; its
  address goes through a pseudo with a constant equivalence. GCC never shrinks a frame after
  optimizing, so bytes no instruction touches are locals or inline frames that went unused (two
  behaviour updates had 0x60 bytes of them after their `Mat`; `char unused[N]` declared after the
  used locals reproduces such space). A run of calls that all build their argument in one stack
  slot was written out in the function, with the arguments as statement temporaries: a helper
  inline with a local array keeps a new slot per call (the save menu's 19 pages built their item
  sizes and title positions as `ScreenPoint(x, y)` temporaries; its frame went from 0x278 to
  the original's size, and the function from 62% to 84%). A `new T(..., Struct(x, y))` fills the
  temporary after the allocation call.
- A local whose address is recomputed before every use (`addi r3, r1, 0x18` before each call)
  while a neighbour's address sits in a saved register lives in an inlined function's frame
  block (the block address is a constant equivalence, rematerialized after reload); a plain
  local at a non-zero offset gets CSE'd into a register (memcard.cpp's MD5 of the file name).
  The reverse: a frame-base local (at `0x8(r1)`) whose address the original keeps in a saved
  register for every call (`addi r29, r1, 0x8` once, `mr r3, r29`) went through a pointer local
  (`Mat* pm = &m;`, jackmain/damagezone.cpp, with `EffectHandle& n = unk90;` for the
  member's address: 95% to 99.4%).
- A `Vec`, `Quat` or `Vec4` at the frame base (`0x8(r1)`) that ours fills through a register
  (`addi r9, r1, 0x8`, then `stfs 0x4(r9)`) where the original stores frame-relative
  (`stfs 0xc(r1)`) was the result of an inline returning it by value: a constructor or copy
  constructor called on the frame base keeps its `this` in a register (integrate.c substitutes a
  constant address only for an offset from the frame), a return slot doesn't. Found so far: a
  character's position `positionOf(c)` (`return c->unk7C;`, the sound starts of
  playercontroller.cpp), a bone's position `bonePos(c, a)` (the hit handlers, which read
  the call's result through `r.getPosition()`, a `const Vec&` accessor), a matrix's
  translation (`positionOf`, talkingmodel.cpp, game/animplayer.cpp), the Euler
  quaternion's three axis rotations (rotations.cpp), a white `Vec4` (hudmeters.cpp) and a
  locator's world position (ailocator.cpp). `build/matchkit/fbscan.py` lists the unmatched
  functions that still show it (writes `build/matchkit/fbscan.txt`).
- A horizontal difference drafted as `Vec d(a.unk0 - b.unk0, a.unk4 - b.unk4, 0.0f)` was
  `Vec d = a - b; d[2] = 0.0f;`: the operator's stores are frame-relative and the zero goes
  through `operator[]`'s register afterwards (`stfs f31, 0x8(rN)`). Eight behaviour updates went
  up 3-9 points each. Where the same update builds its sweep target twice (`to = c->unk7C - d`
  before and after the sweep), the original's second one is built straight into the first one's
  slot: the first was declared in a nested block, the second is a new variable. The same
  updates' first case ends both arms of an `if`/`else` with a call (`c->playAnim(x, 4)`), and
  the original's first arm jumps into the second arm's `bl`: the step increment after the
  `if`/`else` was written in each arm, which gives the arms a tail long enough to cross-jump.
- A movement call whose target point (`c->unk7C + d`) the original computes and stores before
  it loads the call's earlier arguments (the speed `c->unk134->unk110`) had the point in a named
  local first: `Vec to = c->unk7C + d; ai->walkTo(speed, 0.2f, to, 0);`. The operand
  order shows in the `fadds` (two behaviours matched). A returned path point passed on with no
  copy was bound to a reference (`const CellPosition& pt = path->getPathPoint(i);`, then
  `pt.mPosition`), and an angle test with a `fabs f1, f1` after the call is `fabsf(angle) < 1.6`
  (the drafts had left the `fabs` out).
- Matrix rows copied with float stores through the destination row's address (`addi r8, r3,
  0x10`, then `stfs 0x4(r8)` ...; the first field folded to `0x10(r3)`) and read straight from
  the source matrix were `Vec4` assignments: `*(Vec4*)b->unk0[1] = *(const Vec4*)s[1] * k;`
  (`Vec4`'s `operator=` gets the row pointer as `this`). The row setter `setRow` and
  the by-value row `getRow` give per-column bases and a stored row copy (JackArmor.cpp,
  aicombat.cpp's Mad Jack scaling; not pcomponents.cpp's, which lose).
- A reference to a member that the original computes into `r3` for a first call and only then
  copies to a saved register (`addi r3, r24, 0x14`; `mr r25, r3`) was declared after that call:
  `unk14.f(10.0f); ... FrameTimer& t = unk14; if (t.unk20 == 3)` (aicombat.cpp).
- An element 0 that the original reads at `0x0(rN)` from the array's address register, where ours
  folds it to `0x2a8(rB)`, was indexed through a variable: `int i = 0; w->unk2A8[i] = "L_hand";`
  (aigrove.cpp).
- A function the original calls out of line but ours inlines into its callers can be short of
  RTL because a statement was written in each arm: the original sets the last call's arguments
  in both arms before a shared, cross-jumped tail (game/charpreviewitem.cpp's label update; writing
  the call in each arm matched both callers). Count `(insn/i` lines too when counting `-dr` insns.
- Stores into a stack copy that is never read stay (only a later store to the same address kills
  one): a result stored to the return slot and again to a local is `Vec p = inline(); return p;`
  with an inline returning `Vec` by value; a field copied into `0x8(r1)` whose address is passed
  to a `const Vec&` parameter is `f(Vec(p->unk7C))` (the `arg-copy` rule).
- An 8-byte struct of two floats is DImode unless it has a user-written copy constructor (or
  destructor): a DImode assignment loads a register pair (`lwz r9, 0(r4)`; `lwz r10, 4(r4)`),
  a BLKmode one goes through rs6000.c's `expand_block_move` (all word loads, then all stores),
  which the scheduler turns into second word first (`lwz r0, 4(r4)`; `lwz r9, 0(r4)`). The
  particle components' range (`elem/mud/pcomponents.h`) and the screen position
  (`jackmain/screenpoint.h`, which then needs a two-float constructor) have one. Copies through
  that constructor are float copies (`lfs`/`stfs`). It also moves the struct's temporaries in the
  frame: a DImode temporary is an ADDRESSOF pseudo that only gets a slot after optimization,
  above an inlined callee's frame, while a BLKmode one gets its slot when it's expanded
  (immediate.cpp's texture coordinates, 66% to 99.6% for the file).
- `Vec4` and `Quat` (`elem/bent/vecmath.h`, `quat.h`) have a user-written field-by-field
  `operator=`; `Vec` doesn't (adding one to `Vec` lowered 274 functions). A struct copied member by
  member shows it: the character spawn descriptor's sort copies its `Vec` as words and its `Quat` as
  floats (spawnManager.cpp 77% to 97%). With it, `Quat q; ... q = f();` costs a temporary and a
  field copy, so most behaviours' `Quat q = f();` was an initializer (keep whichever scores better:
  a few were assignments). `Vec4` also has a `(const Vec&, float)` constructor: the first of
  several temporaries at the frame base is filled through an address register (`this`), the
  others with folded offsets (gameshader.cpp's colours).
- Runs of `stfs` that write the three components of each intermediate result into 16-byte stack
  slots, never read back, are vector operator temporaries. An inline `Vec` operator keeps its
  result's stores. A draft that writes the same maths component by component has none of
  them, so it is tens of instructions short and scores 40-60%. Rewriting with the operators
  (`+`, `-`, `*`, `+=`, a dot inline, `Vec4(n, w)`, a `Vec`-returning transform inline) took
  elem/mud/pcomponents.cpp's force fields from about 50% to 95-97%. Look for this first when a
  vector-heavy function is short of instructions.
- A flags word written with `rlwinm` clears and `ori`/`oris` (no `lis`/`ori` mask constant)
  was a struct of 1-bit bitfields: GCC 2.95 stores a constant into a 1-bit field with and/or,
  and into a wider field with `rlwimi` (expmed.c `store_bit_field`). A group that is cleared and
  then gets one bit set was cleared bit by bit first (the TEV flags in `elem/tev.h`).
  Two bits of one word tested separately in `a || b` (two `andis.`/`bne`, where ours tests one
  combined mask) were `bool : 1` fields: fold-const merges `!= 0` tests of `unsigned` fields,
  and a `bool` field's truth value has no comparison to merge (the player's buttons,
  jackmain/playercontroller.cpp). Several 1-bit fields cleared together compile to one `rlwinm` per
  contiguous run, not to an `and` with a constant mask (combine can't make the two-run mask).
- `bdnz+` vs `bdnz-` between our asm blocks and the original: SN's assembler leaves a relocation
  on a branch to a local label, so objdiff sees a zero displacement, prints the other hint and
  counts the function as different (the linked bytes are the same). Encode such a branch as the
  original's word (`.long 0x4220FF28`, from `build/GJCE8P/asm`), with the instruction in a comment:
  that took 18 asm functions of skinning.cpp and animchannels.cpp to 100%. A function whose
  asm defines the label of the compiler's own `blr` gets a `.size` that covers it;
  `tools/mw_object_fixup.py` (`trim_overlapping_functions`) ends a function symbol where the next
  one starts.
- objdiff counts a branch as different when its destination instruction differs (the code at the
  target was scheduled differently), not only for relocations: check the instructions at both
  targets before calling a branch difference an artifact. Compare the offsets from each
  function's start too: a `beq` that skips only the `li r0, 1` before a store (so the compared
  register, 0, is stored) is `if (x) f = 1; else f = 0;`, not `if (x) f = 1;`
  (savegamemenu.cpp's back callbacks).
- More tells:
  - A null test before `__builtin_delete` with no destructor call is a class with an empty
    user destructor (`~T() {}`); with an implicit trivial one GCC deletes without the test
    (game/aicookie.h's critter).
  - A 0/1 value materialized and then tested, with a store to the compared field between
    (`li r9, 1`; `cmpw`; `bne`; `li r9, 0`; store; `cmpwi r9, 0`), is a flag computed before
    the store: `int changed = unk54 != on; unk54 = on; if (changed)` (bodynode.cpp). The
    same with a mask test (`int num = (w & 0x80000000) != ((w << 1) & 0x80000000);`, declared
    before the value it shares) matched elem/twig/table.cpp's number lookup.
  - A counted loop (`mr rN, n`; `subic.`/`bne`) where ours has `bgt`: `for (int i = 0; i < n;
    i++)`, not `for (; n > 0; n--)`. Two loops sharing one counter register (one signed compare,
    one unsigned against `size()`) used one `int` declared before both (weapontracker.cpp).
  - A `switch` on `rand() % n` whose value sits in a scratch register other than r3 was
    `int r = rand() % n; switch (r)` (playercontroller.cpp's attack sounds).
  - A caller that passes r5 through untouched to a method (its own second argument becomes the
    callee's) is a one-line forwarder: sim.cpp's `getZoneCell(sim, zone)` returns
    `sim->renderer->unk60->getCellId(zone)`, a cell id. An argument register a callee never
    reads but every caller sets (r7 for the shadow's `setFixed`) is an unused parameter.
  - `InPlaceVector`'s assignment declares its pointers end, source, destination
    (`e = o.unk8; q = o.unk0; p = unk0`): that order matched four `fn_v02` cell overrides and
    lost none.
  - Where the original copies three floats from `unk8 + 1` with `lfsu` and interleaved stores,
    the source built `Vec(*(const Vec*)(unk8 + 1))` (the copy constructor), not
    `Vec(unk8[1], unk8[2], unk8[3])` (effectnode.cpp, nodes.cpp).
  - Two values each turned into 0/1 by compare-and-branch and then `or`ed (no short circuit)
    are `x = (a != 0) | (b != 0);`, not `a || b` (missiontracker.cpp, frontend.cpp).
  - A value computed once into a register, then tested twice (one copy saved in a CR field
    with `mfcr`) was a named flag: `int other = this != t;` (critter.cpp's voice start).
  - Switch cases whose blocks all branch to one final store were `break`s to a statement after
    the switch; a case that stores something else first and then reaches that store is a dead
    store in the original (frontend.cpp's chronicles check), and a case ending in `return 1`
    where the code after the switch also returns 1 was a `break` (aicombat.cpp).
  - A string loop that sign-extends the character once (`extsb`, used for the test and the
    call) kept it in a `char` variable: `char c; for (; (c = *s) != 0; s++)`; a counted one
    walked a local copy of the pointer (elem/mud/font.cpp's text widths).
  - A float literal passed to a small file-local inline (`fn_8000D624_inline(t->unk18, arg,
    16.0f)`) shows as an extra saved FPR in ours: write the test out at each use
    (jackmain/aimonsters.cpp's factories, 6 functions).
  - Small lookups `if (p) return f(p); return 0;` against `if (!p) return 0; return f(p);` and
    the ternary/if-else forms of an assignment: each is a block-order choice; trying both at
    every site found 9 functions.
  - A call returning a class by value gets its result slot before its arguments are expanded,
    so temporaries at increasing offsets in the order result, operator temporary, inner call
    result are one expression: `Vec back = -f(...) * 6.0f;`, not `Vec d = f(...); Vec back =
    -d * 6.0f;` (jackmain/followcamera.cpp's follow camera).
  - A clamp that compares its variable against the value (`cmpw rZ, rN` with `rZ` holding the
    0, then `bge`) was `int z = 0; if (z < n) z = n;`; `if (n > 0)` compares with `cmpwi`
    (jackmain/pignodes.cpp).
  - Two equality tests of one value (`cmpwi 0x4b; beq; cmpwi 0x4c; beq`) where ours has the
    range test (`subi`; `cmplwi 1`): fold-const merges `a != K && a != K + 1` and a two-label
    `case`; an else-if chain with empty arms keeps them apart (jackmain/playercontroller.cpp's bow).
  - A member `RefLink` cleared in the constructor body and unlinked by hand in
    the destructor is a `WeakRef<T>`: its default constructor puts the stores at the
    member's place in the initialization, its destructor unlinks (elem/mud/effectGraph.h,
    effectnode.cpp; both destructors went to 100%). A member whose constructor has no store in
    the original wasn't initialized (effectnode's `unk3C`/`unk40`).
  - `char buf[0x104]; buf[0] = 0;` with the buffer's address in a saved register (and a frame
    8 bytes larger) is the name buffer `PathBuffer` (`elem/mud/levelrequest.h`).
  - A self-relative offset added to its own address computed first (`addi r9, r9, 0x28` kept)
    is `const int* p = (const int*)(t + 0x28); (const char*)p + *p` (effectnode.cpp).
  - An array index the original writes as `subi r0, i, 1` from a base 8 bytes further on
    (`unkDC[i - 1]`) where ours adds to the index (`unkD4[2 + i - 1]`) is a separate array
    member (missiontracker.h's four two-element level price arrays).
  - A path that jumps into another branch's tail (`b` to the other arm's flag clear) was a
    `goto` to that point (or the same statements in a structure GCC cross-jumps); writing the
    two clears together lets CSE merge them (elem/sound.cpp's sound update).
  - `objdiff diff` rows that differ only in a callee's mangled name (the report doesn't score
    them) are wrong prototypes, and a wrong prototype can hide a wrong call: particlething.cpp's
    `setMatrix` takes the matrix its caller passes (nodes.cpp's particle node, whose
    output point is the matrix's translation row), soundchan.cpp's stereo pair returns the
    channel (its caller then returns it on both paths).
  - The prologue copies a function's parameters in declaration order, so a float parameter
    that the original copies after the integer ones (`mr r29, r3; mr r28, r4; fmr f31, f1`
    where ours puts the `fmr` first) was declared after them: the AI's "start a task" helpers
    are `(ai, int, ..., float)` (aicombat.cpp, aicontroller.cpp, aienemies.cpp), the follow
    camera's handlers `(const ThingState&, float, PadState*)`. Moving it needs every
    declaration and call changed and the symbol renamed. A callee's wrong parameter order also
    shows in its callers, as register allocation of their argument copies and a callee-saved
    register for a value that isn't live across the call: the sweep `sweepTree` is `(tree,
    self, from, to, t, r, h, mask, hit)` (its prologue copies r3-r6, then f2/f3, r7/r8, f1), and
    its one-line wrappers in three files matched only once it was reordered (as did
    aicontroller.cpp's `sweepCritter(c, r, from, to, hit, mask)`).
  - A leaf setter that starts with `mr r9, r3` and stores through r9 returns something in r3:
    `return this` (a `T&` or `T*` result), the new value (`return unk244 += n;`) or its
    argument (`Struct* f(Struct* out) { ...; return out; }`). The return type isn't mangled.
    A looked-up value loaded into r3 and only tested, on a path that skips an error call, was
    returned with no `return` after the call: `T* t = m[k]; if (t) return t; error(...); }`
    (elem/twig/Resource.cpp's `getResourceSpec`).
  - A virtual call at a vtable offset past the base class's entries (`lwz r0, 0xbc(r9)` where
    ours calls the sim object's position at 0x44) goes to a subclass's own virtual: the
    camera stack's top is a `Camera` and its position is `getEye()`
    (nodes.cpp). Entry k sits at `8k + 0xC` (delta at `8k + 8`).
  - Field loads of a vector subtraction's second operand done in the other order
    (`lfs 0x8(r10)` before `lfs 0x7c(r30)`) went through a reference:
    `const Vec& p = c->unk7C; ... (q - p)` (aicombat.cpp's facing angles, two to 100%; the
    listener distance tests of sound.cpp also compare `d2 < r * r`).
  - A redundant second branch on flags that were just tested (`cmpw a, b; ble L; mr r30, b;
    ble L`) is a min/max inline (`if (a > b) a = b; return a;`) followed by a test of the same
    condition: the inline's parameter copies keep two compares until late (elem/streamedmusic.cpp's
    `minCount`).
  - `T* const` on a pointer local changes its register: the self-relative level names of
    nodes.cpp's `LevelSwitchNode` are `const int* const off = ...` (three to 100%).
    `constscan.py`-style trials (toggle `const` on each local) are cheap.
  - A member constructor's argument loaded after the member's earlier field stores (`stw r30,
    0x48(r28)` then `lwz r4, 0x18(r27)` for the timer inside) went through a reference
    parameter: `State(TaskManager* const& s) : unk0(0), unk4(s, 5)` (aicombat.cpp's sword
    minion state; two constructors to 100%). The same `const T&` on an inline's scalar or
    pointer parameter fixed message constructors whose two constants came out in swapped
    registers (`li r11, 0xd` / `li r0, 0` stored through the message's address register):
    `Msg(const int& type)` (helptext.cpp, gameplatforms.cpp); `inlref.py`-style trials
    over every `static inline`/in-class constructor parameter found five. A task base read through its address in a
    register in two member constructors (`addi r29, c, 0x58`, `lwz r4, 0x8(r29)` twice) is
    `c->getManager()` in both.
  - Unreferenced global functions show as 0% target functions with plain `fn_XXXXXXXX` names
    and no caller: empty ones (`blr`) and a file's own copy of a shared helper (the round-up,
    `(x + align - 1) & -align`) are `extern "C"` definitions at that point in the deferred
    order (bodynode.cpp, dynmusic.cpp, streamedmusic.cpp).
  - A list walk that keeps the next element (`next = it; ++next; ...; it = next;`) with a null
    stored to the `next` slot before the loop declared `It next(0);` before the loop, then the
    loop's iterator (sound.cpp's sound update).
  - Two range tests of one value with the compares kept (`cmpwi 7; bgt`, `cmpwi 6; blt`) are a
    `switch` with the grouped labels `case 6: case 7:`; two `beq` runs after `cmpwi 0`/`cmpwi
    1` are a two-case `switch` where ours had an if-chain (`bne` per value).
  - A switch tree that compares unsigned (`cmplwi rN, 1; blt` for value 0) switched on an
    `unsigned` expression, and per-case loads in front of a shared tail are a `return` per case
    that GCC cross-jumped (game/screenpicture.cpp's text alignment, 84% to 100% for both).
  - Free functions taking a class pointer that the original calls where a member's constructor
    or destructor runs (`addi r3, r30, 0x84; bl fn_80185008`) are that class's constructor and
    destructor (the destructor's `flags & 1` delete is GCC's): the AI scheduler's
    `BehaviorScheduler` (elem/bent/behaviorstacks.cpp).
  - A getter whose default value is set in an early-return block placed after the call path
    (`if (!t) { out = 0; return; } out = t->f();` where the original lays out the call first)
    was `if (t) { out = t->f(); } else { ...default... }` (nodes.cpp's joint accessors,
    four to 100%).
  - Two address computations in the other order (`addi r9, r29, 0x7c` before `addi r31, r30, 8`)
    can come from a pointer or reference local: `const Vec* p = &c->unk7C; unk94 = *p;`
    (projectile.cpp), or the other operand written in place (aimonsters.cpp).
  - Float clamps in the `bso` form (`cror un, eq, gt; bso`, the original's 60 functions where
    ours has `bge`/`bns`/`fsel`): GCC 2.95 emits it when jump.c's second transform (`x = a;
    if (c) goto l; x = b;`) applies and its first one and the conditional move don't. That
    happens when the else branch has another insn after `x = b` (`else { r = 0.0f; n = 0; }`),
    and for an inline `if (x >= lo) return x; x = lo; return x;`. Both still copy the input
    into a register of its own (`fmr f0, f1` before the compare) where the original's result
    stays in the input's register; unsolved. The copy is the first scheduling pass's doing:
    with `-fno-schedule-insns`, the inline form gives the original's code exactly
    (sound.cpp's `setFalloffStart` setter). No file was built without it, though: `-fno-schedule-insns` as a unit flag gains nothing
    anywhere and loses about 2200 matched functions. Sched1 puts the copy `r = x` before the
    compare because it is ready earlier (the compare waits for the bound's load) and it ends
    `x`'s life (lower register weight in `rank_for_schedule`), so `r` and `x` overlap and
    can't share a register. All four ProDG versions do it; 300 inline/call forms
    (`return`, ternary, nested min/max, references, macros) never kept the copy after the
    compare. Our sched1 runs on the same RTL, so the original's RTL differed there: perhaps
    the `r = x` copy was never hoisted into the compare's block (then-arm still separate
    when allocation ties the registers, the jumps merged after reload).
  - objdiff diff marks every load from our unnamed `.rodata` as an operand difference when the
    unit's `.rodata` layout is shifted (it compares section offsets), but the progress report
    doesn't count those: check the report before chasing them.
  - A destructor call with in-charge 0 (`li r4, 0x0` before `bl _._<class>`) where ours passes
    2 destroys a base class, not a member (GCC 2.95 init.c: bases get 0, members 2): the AI
    controller's scheduler at 0x84 is its second base (airegistry.cpp). A conversion of a
    pointer to such a base null-checks; a member function called through the derived pointer
    doesn't, so a free function taking the base (`split(&ai->unk84, t)`) was a member.
  - A string test that compares the end pointer against the start (`lwz 0x14` before `lwz
    0x10`, `cmpw`) is `s.size()` (`finish - start` folded), not `s.empty()` (start first).
  - A field the original loads again at every use (no CSE, even back to back) and addresses in
  a loop as base + index (`lwzx`/`stwx` with a stepped offset) while the struct's other fields
  get a pointer giv is `volatile`: loop.c doesn't make address givs of volatile memory. The AX
  voice pointers in elem/mud/gamecube/streaming-lowlevel.cpp (cleared by the voice's drop
  callback) are `AXVPB* volatile`; that one change raised 11 of the file's functions.
- Stores to variables shared with another thread that keep their source order against the
    scheduler's choice are `volatile` (memcard.cpp's card thread).
  - An inline that updates a member struct's field (`fn(unk2E0.unk8)` through `int&`) where the
    original keeps the struct's address in a register and reads the field at `+8` from it took
    the struct by reference (`fn(Struct& c)`, `c.unk8`); and a compound assignment whose result
    the original puts in a new register (`fsubs f0, f13, f0` where ours overwrites `f13`) was a
    new variable (`float g = f - (...)`; ui.cpp's counter fades, `counterAlpha`).
  - Store orders the adjacent-move hill climb can't reach: invert our scheduler's mapping (write
    down where each source store lands in ours, then place the target's order through the same
    mapping), then climb from there (sound.cpp's `init`: the original stores in
    field order with `unk30 = 0.0f` last).
  - Scheduler ties (haifa-sched.c `rank_for_schedule`): after priority, register weight (sched1
    only), the class relative to the last scheduled insn and the number of dependents, the
    insn that came first in the RTL wins, so two argument-register loads come out in argument
    order. Where the original loads a later argument first (the menu items' `formatText`
    buffer/name, shadow.cpp's `li r5` before `li r4`), its RTL differed before sched1;
    no source form found yet (frontend.cpp, pausemenu.cpp, cardmenu.cpp and savegamemenu.cpp's
    item constructors, species.cpp's and effecthandle.cpp's name formatting). In our sched2
    dumps (`-dR -fsched-verbose=5`) the first argument's move wins the tie by having more
    dependents; our sched1 output still has it last.
  - A constructor that stores its members before the vptr (`stw` of the fields, the vtable
    address last) is a class whose members belong to an intermediate base: the base constructor
    runs first, then the derived vptr store. The base's own vptr store is dead and it gets no
    vtable (ResourceFile.cpp's file callback `ResultCallback`: 5 functions to 100%).
  - A constructor that stores the base vtable, then initializes something at the next offset,
    then the derived vtable, has a second base there: the resource file is
    `ResourceFile : ResourceFileBase, CircularNode` (the queue node at +4, so a node pointer
    converts with `n - 4` and a null test), not a node member. A member of the first base
    would put the vptr after it and be destroyed in the base destructor.
  - Member structs zeroed through their own address (`addi r9, this, 0x12c`, `stw r0, 0x4(r9)`
    after `stw r0, 0x12c(this)`) went through an inline method of theirs that clears both
    fields; `x = T(0, 0)` gives a stack temporary and a copy (ResourceFile.cpp's positions).
  - A text loop whose pointer is a fresh local (`for (T q = s; *q; q++)`) keeps the parameter
    in its own saved register; `while (*s) { ...; s++; }` gives the other register order. The
    font text template `drawText<T>` in seven jackmain files is written that way.
  - Class-typed members (a timer, a weak reference, an in-place vector) reached through their
    address in a register (`addi rN, this, off` kept, then `lwz 0x20(rN)`) went through a
    reference local (`FrameTimer& t = unk24;`), often declared inside the block that uses it.
    Inlines whose `this` is such a member read its fields at an offset from it: an accessor that
    passes its fields to another inline as arguments loads them first, while one that reads
    them itself loads them after its test (ResourceFile.cpp's buffer position).
  - A hand-written assert (`if (!c && assertFailed(...) == 1) OSPanic(...)`) can differ from
    `ELEM_ASSERT`'s `do { ... } while (0)` in register allocation (rancid.cpp's scratch memory).
  - A static initializer that calls a setup function after constructing globals is a static
    object whose constructor calls it, with the zero-length-array member so it takes no storage
    (elem/debugdraw.cpp's material). Globals that are only a vptr (stores of `_vt.<class>`
    into 4-byte `.sbss` objects) are objects of that class (sim.cpp's two allocators).
  - Statements after a `switch` that the original repeats in each case (a constant loaded per
    case before the branch to a shared store) were written in each case before its `break`.
  - A list peek written as `if (pool->empty()) e = 0; else e = static_cast<...>(pool->next);`
    leaves the downcast in the result register and copies it (`mr r25, r3`) only when it is an
    inline's return value (cellportalgraph.cpp's `fn_800F9224_inline`).
  - The square root inline (`fastSqrt` in `elem/bent/vecmath.h`) keeps `e * e`
    in a variable of its own before the Newton step and does its `fsel` in place on the product
    (`asm("fsel %0,%0,%0,%1" : "+f"(r) : "f"(x))`): the scheduler then computes `e * 0.5` before
    the `fnmsubs`, and the result stays in the product's register (`fmuls f31, ...` then
    `fsel f31, f31, f31, x`). Each change raised about 70 functions (8 in all went
    to 100%). The reciprocal square root inline is unaffected by the same rewrite. The
    file-local square roots of elem/bent (box.cpp, expression.cpp, md5.cpp,
    quat.cpp, rumble.cpp) gained from the same form too.
  - An empty counted loop (`li rN, 4; mtctr; bdnz .`) after a task's vptr store is a member
    array of four objects with an empty constructor (`Mat unk18[4]`, the breakup tasks of
    jackmain/aimonsters.cpp and aienemies.cpp); `(0, 0, 0)` and `-1` stored into a member
    in its constructor is the position-and-cell struct `CellPosition`
    (`elem/mud/cellposition.h`).
  - A virtual call at the destructor's slot with `li r4, 3` behind a null test is a deleting
    destructor: an effect made for one call through `std::auto_ptr` (`{ std::auto_ptr<T> a(new
    T); a->f(...); }`, jackmain/aienemies.cpp; game/gun.cpp uses them too).
  - An int-to-float conversion done in both arms of a test (`xoris` before the branch to the
    join and again after the call) is an assignment per arm, `if (k > 0) d.f = k; else d.f =
    g();`, not a value chosen first and converted once (aienemies.cpp's projectile damage).
  - Two 16-byte temporaries holding the same product before a `-=` (`c.unk1C * h`, then `*
    (float)1` folded) are a callee with a count parameter inlined with 1: a deferred function
    defined before its callers (elem/mud/text3d.cpp's new line, `newLines(c, 1)`).
  - An indexed load with the base register first (`lwzx r10, r9, r29`, base, then the
    scaled index) is an element read through an inline returning a reference: the address is
    then expanded outside an address context, so the scaled index is a register before the
    add. `begin()[i]` folds into the load with the index first. The scratch vector
    `ScratchVector` has `T& operator[]` for it (aicombat.cpp's Mad Jack search).
  - A lookup whose zero path returns the null pointer it tested (`li r11, 0` from the search,
    `cmpwi r11`, then the call's result copied back into r11) kept the pointer and the result
    in one variable: `int r = (int)find(name); if (r) r = ((T*)r)->f(); return r;`
    (elem/mud/nodegraph.cpp). Where the call's result returns straight in r3, it was `if (p)
    return p->f(); return 0;` (critter.cpp's bone lookup).
  - A list search whose found path returns a register loaded before the compare (`lwz r31,
    0x8(r9)`, then `mr r3, r31` after a destructor) read the element into a local first:
    `T* e = *it; if (e->name == name) return e;` (playercontroller.cpp, pickup.cpp); `++it`
    avoids the post-increment temporary's stack slots.
  - A `return` out of a block holding a local with a destructor gives that exit its own copy
    of the destructor; where the original has one copy, the exit was a `goto` to the end of the
    function (cellportalgraph.cpp's portal walk and its frustum).
  - A placement construction with no null test of the pointer (fields stored straight through
    the argument) used a placement `operator new` without `throw()`: GCC 2.95 tests for null
    only when the operator is `throw()` (elem/bent/behaviorstacks.cpp's node, `constructStack`).
  - A global read again for the return value (`lwz r3, lbl@sda21` on the found path) where
    ours returns a local copy was read directly at each use, with the member it is compared
    to read directly too (game/animplayer.cpp's joint lookup cache `findJoint`).
  - Items added one after another to a menu, each kept in the register that `new` returned it
    in, had a variable each (`T* it2 = new T;`, typed as the item class); one reused `it`
    makes a long-lived copy (`mr r31, r30`). A saved register the original saves but never
    uses comes from the same split (jackmain/debugmenu.cpp's menus). The submenu base
    `DebugSubmenu` sets the callback and its data in its own constructor.
  - A buffer's frame slot sized to what its formatter writes: `char buf[84]` rounds to 88 and
    moves the saved registers; the formatter's `vsnprintf(buf, 0x50, ...)` gives `char
    buf[0x50]` (debugmenu.cpp's position item).
  - A copy of a list's first element into the walk pointer before the empty test
    (`mr r9, r29` ahead of `cmpw`) is `T* prev = first; if (task == first) return 0;`
    (elem/bent/behaviorstacks.cpp's split).
  - A matrix and its inverse addressed through one register (`addi r3, this, 0x128`, the
    inverse at `+0x40` from it) went through a pointer to the first (`Mat* v = &unk128;
    v[0] = m; f(v[0], v[1]);`, elem/mud/polytrail.cpp).
  - A member's address computed once for a call and again for a later store (`addi r4, r31,
    0x7c` before the test, `addi r11, r31, 0x7c` at the end) where ours keeps one in a saved
    register: the first use went through a reference local (`const Vec& p = o->unk7C;`,
    elem/thing.cpp's move).
  - The cell list of one id is a constructor of the in-place vector taking the id by value
    (`CellList cells(getThingCell(c));`, `elem/mud/inplacevector.h`): the list's
    slot comes before the id's, its address goes into a saved register before the call, and
    the end store and push run through it. Every `fn_v02` cell override is `CellList
    cells(id); out = cells;` (seven matched at once), and so are some lists built for one
    effect call (bow.cpp, critter.cpp); elsewhere both forms compile the same.
  - An outer virtual call whose vtable entry ours loads before the inner call in its
    argument (`lha`/`lwz` of the outer slot ahead of the first `blrl`) had the inner result in
    a local first: `int bone = p->findBone(name); p->getBone(bone, &b);`
    (bow.cpp).
- A loop whose body reuses the element address its test computed (no reload of the array
  pointer at the loop top, the test's registers carried round by a copy at the bottom) was a
  plain `while (k >= 0 && !a[k].f) { ... }`; an `if` with the same test around a `do`/`while`
  reloads at the top (game/animplayer.cpp's bone chain marking).
- Equality tests that end in `return false` cross-jump into the first such block, except the
  last one, which keeps its own `li r3, 0; blr`: they were separate early returns
  (`if (!same) return false; if (a != b) return false; ... return c == d;`), not one `&&`
  (sector.cpp's key comparison).
- A name buffer set behind a null test whose struct base is computed before the test and the
  field offset added only in the copy path (`addi r3, r9, lbl@l`, `beq`, `addi r3, r3, 0x208`;
  the null path stores through the base) was written out (`if (s) strlcpy(r.unk208.unk0,
  s, n); else r.unk208.unk0[0] = 0;`), not called through the buffer's setter (savegame.cpp).
- Two items' flag pairs stored through the returned item's register without a copy for the
  first and with `mr r11, r3` for the second had a variable each (`it`, `it2`), and the store
  order of a chained `a = b = 1` follows the chain: write it the way round the stores come
  (nodemenu.cpp's node info items).
- A member's address computed once before an `||` test and kept for a later product
  (`addi r11, r31, 0x144`, `lfs 0x8(r11)`) went through a reference local used only in the
  test's inline call (`const Vec& n = unk144; ... fn(n)`, with the product still on `unk144`;
  playercontroller.cpp's jump).
- A `Vec` member copied with float loads all before the stores (`lfs` x3, then `stfs` x3) in a
  message constructor was initialized with the three-float constructor
  (`unk8(p.unk0, p.unk4, p.unk8)`); `unk8(p)` interleaves loads and stores and a body
  assignment copies words. The member-list order then sets the store schedule, which differs
  per call site; a site whose loads came out in another order passed a reference local
  (`const Vec& p = c->unk7C; ...Msg(c, p)`; aicombat.cpp's blast and hit messages). The
  game's other hit messages are a full member list with `unk8(p)` (gameplatforms.cpp,
  projectile.cpp, damagezone.cpp's hit and knockback).
- A vector copied out of a struct returned by value, with the source read through an address
  register (`addi r9, r1, 0x18`, `lfs 0x8(r9)`) and the destination frame-relative, was bound
  to a reference first: `const WeaponBone& r = c->unk288->getWeaponBone(a); Vec pos =
  r.unk0;` (aicombat.cpp's hit handlers; only where it scores better).
- A box centre computed as a sum stored to a frame temporary and then scaled into the return
  slot with the sum's values forwarded was `Vec s = b.unk0 + b.unkC; return Vec(s.unk0 * 0.5f,
  ...)`: `Vec`'s member `operator*` reads its `this` back through a register
  (thing.cpp's `getCenter`).
- A global two-dimensional array element whose address the original computes as the sum of
  both scaled indices before adding the base (`mulli r0, i, 0x1f4`; `mulli r9, j, 0x64`;
  `add r0, r0, r9`; `add r3, r0, base`) is reproduced with the offset written out,
  `(const char*)a + (i * 500 + j * 100)`; `a[i][j]`, `(*(a + i))[j]` and a one-dimensional
  index all add the base earlier. How the original declared it is unknown (missiontracker.cpp's
  mission names).
- A function's string literals in another place of `.rodata` than ours (every later string
  shifted, so all the file's assert-string references differ) mean the function was defined
  elsewhere: put it where its strings fall between its neighbours' (missiontracker.cpp's movie
  table, a deferred inline moved down to just before its first caller, keeps the deferred
  order). Compare `build/GJCE8P/asm/<unit>.s`'s strings with the `.s` from `rtldump.py`.
- A caller that sets an argument register the callee never reads (`mr r5, r29` with r29 the
  caller's own parameter) passes an unused parameter: add it to the callee and rename the
  symbol (debugmenu.cpp's cheat activation).
- A flag test kept on the masked value (`and r0, r4, r0`; `cmpw r0, r4`; `andi. r9, r0, 1`)
  where ours tests the unmasked flags was `int m = flags & g; if (m == flags && (m & 1) ...)`;
  the compiled-out outcome assigns `m` in both arms, which keeps the dead float compares
  (rancid.cpp's clear colour setter).
- A switch with no code for some values shows them as range tests to the end (`cmpwi 0x1e;
  bgt; cmpwi 0x1d; bge end; cmpwi 3; beq`): `case 0x1D: case 0x1E: break;` beside the real
  cases, where the draft had an if-chain on two values (aicombat.cpp's message handler,
  playercontroller.cpp's combat node start with `size()` for the string test).
- A loop's found path that jumps into a later branch's final store (`b` to a shared `stw`
  before the epilogue) shares it by cross-jumping: that branch's statements end with the same
  store (`unk0++; unk8 = 0.0f;` comes out as stfs, then stw), and the loop exits with `break`
  (debugmenu.cpp's cheat code input, 71% to 100%).
- A literal bound that the original compares as written (`cmplwi rN, 10` + `bge`) where ours
  folds `< 10` to `<= 9`, with no inline around it, was a variable: `unsigned long max = 10;
  if (v.size() < max)` (renderable.cpp's shadow and light lists).
- Tests whose compares stay with nothing done either way (`lwz`, `cmpwi`, `beq` to the next
  statement, then a lone `cmpwi`) had a compiled-out body: dead stores to an existing variable
  in both arms keep them (`if (a && b) o = 0; else o = a;` in playercontroller.cpp's landing; the
  else value must not need a load the first test doesn't make).
- A field store that the next inline's reads must see goes through `operator[]` there too:
  the box corners of intersect.cpp (`p[0] = lo.unk0` ... then the plane distance inline).
- A destructor that calls its own virtual through the vtable (`lha`/`lwz` from `0x0(r3)`
  then `blrl`) called it through a copy of `this`: on `this` in a constructor or destructor
  GCC resolves the call statically (charpreviewitem.cpp's model viewer).
- `out.insert(out.end(), (char*)&x, (char*)(&x + 1))`, as the other node savers write it, not
  a `p` / `p + sizeof(x)` pair (the add's operands come out the other way round; nodegraph.cpp).
  A value inserted that way but kept in a register until just before the insert was copied
  into a local of its own first (`int v = total;`, pignodes.cpp).
- The player read again at each use in one expression (`lwz r9, g_sim`, `lwz 0xc8(r9)`
  twice) was `getPlayer()` written at each use, not a `p` local (the coin drops of
  aienemies.cpp and aicontroller.cpp, with `getInt("coinHonor", 2)` and a signed
  count).
- Behaviour updates on a step counter: `beq` runs (`cmpwi 0; beq; cmpwi 1; beq; b`) are a
  `switch`, `bne` per value an if/else-if chain; both occur, also for two values
  (aicombat.cpp's `NewZombie3FightTask`, `SwordMinionHitTask`, `MadJackDodgeTask`, aicontroller.cpp's
  `ShootAtPlayerTask`). A tree whose root is one value lower than ours had an extra case sharing
  the default's body (`case 2: default:`), and a compare that jumps straight to the end a case
  with the default's code written out (`case 2: return 3;`, aifactory.cpp). Updates that
  reload `unkC` from `this` at each use had no `ai` local, and a constant passed to several
  inlined calls in different branches but loaded once was a local (`int k = 4;`).
- A switch tree that compares unsigned (`cmplwi` after each `beq`) switched on an unsigned
  expression: cast the index (terrainindex.cpp, whose node is also 0x20 bytes: `slwi 5`).
- A loop-invariant constant the original loads before a counter's `li rN, K` (`lis r28, lbl@ha`
  then `li r31, 5` in front of a five-iteration call loop) where ours has the `li` first counts up:
  `for (int i = 0; i < 5; i++)`, not `for (int i = 5; i; i--)` (jackmain/gameflow.cpp, 97.5% to
  99.5%).
- A call argument the original copies from a hoisted register (`fmr f1, f30`, where `f30` holds
  1.0f for the whole loop) at some call sites and loads from the pool at others went through an
  inline's float parameter at the first kind (gameflow.cpp's timer steps).
- A float `y` whose decrement the original computes at the top of the loop body into a register
  of its own (`fsubs f30, f31, f29`, then `fmr f31, f30` at the end) was a new variable
  (`float ny = y - lh; ... y = ny;`); `y -= lh` at the end keeps the anti-dependence. A constant
  the original loads once before an earlier call and uses in both the setup and the loop was a
  local (`float lh = 48.0f;`; gameflow.cpp's two text screens, 89-93% to 99.9%).
- A 0 stored to an STLport tree iterator's slot right after the container is fetched is the
  iterator's default constructor (`_M_node = 0`): `Set::iterator it;` declared before the
  `clear()`, then `for (it = files.begin(); ...)`.
- A spawn descriptor whose position is copied as words from a returned `Vec` before the height
  adjustment (`stw` x3 into the descriptor, then `lfs`/`fmadds`/`stfs` on its `+8`) was
  `d.unk14 = p; d.unk14.unk8 = ...;`, not an adjusted `p` copied afterwards; the product's
  operands load in the order written (`unkFC * unk100`; aienemies.cpp, two to 100%).
- Small structs that are filled and then `push_back`ed, with each member copied through its own
  address register (`addi r7, r1, 0x14`, float copies), were built with a constructor
  (`QueuedEllipsoid(p, r, c) : unk0(p), unkC(r), unk18(c)`; elem/debugdraw.cpp, three to
  100%). The same goes for a position-and-cell struct passed by address
  (`CellPosition at(unk1C, id.mIndex);`).
- A hit's surface assigned from a temporary (stores of the flags, `(0, 0, 0)` and the 0 name to
  the frame, then word copies) is `hit->mSurface = SurfaceInfo(0x8011);`. A position scaled
  per component with the scale vector's stores kept (`stfs 1.0` x2 and `k` into a slot, then
  `x * 1.0` multiplies) is `v * Vec(1.0f, 1.0f, k)` with a file-local component-wise
  `operator*` (pickup.cpp's hit query, 70% to 86%).
- A case whose block runs straight into the next case's code (no return value set, the next
  case's first call follows) falls through; a draft `return 3;` there changes the register
  allocation of the whole function (aifactory.cpp's `DroneFallTask`, 89% to 99.7%).
- A local array whose slot a later temporary overlaps in the original (a call's result at
  `0x70` inside a 64-byte `name` at `0x58`) was smaller: size it to what the format writes
  (`char name[20]` for "rokrakadon_eyeball %d").
- A range test kept as two compares with the default value set before them (`li r0, 0x2a`,
  `ble`, `cmpwi`, `bgt`, `li r0, 0x2c`, one store) is jump.c's second transform: nested `if`s
  with the inner arm jumping past the default (`if (a > 0x70) { if (a < 0x74) { unk14 = 0x2C;
  goto counted; } } unk14 = 0x2A; counted:`). `a > K && a < L` folds into a range test.
- The game's vector scaling (`scaleToLength` in jackmain/vecops.h) has its own reciprocal
  square root, which computes `e * 0.5` after the Newton step and keeps the result in `e`'s
  register (`e = -(e * e * x - k) * (e * h); return e;`), and multiplies `len * rsqrt`: GCC puts
  a constant `len` second, so constant call sites show `r * len` and others `len * r`. That raised
  75 functions and lowered 4 slightly.
- The sphere query `findThingsInSphere` is `(tree, const Vec& p, float r, out)`: its callers set r4,
  then f1, then r5 (critter.cpp's message broadcast to 100%). `build/matchkit/argscan.py`
  (writes `argscan.txt`) lists the callees whose int/float argument setup comes out in another
  order than the original's at unmatched calls; only consistent mismatches across sites point
  at a parameter order (several are arguments built by inlines instead).
- A struct built at the frame base and then word-copied whose second word the original loads
  frame-relative (`lwz r9, 0xc(r1)`) where ours goes through the constructor's `this` register
  (`lwz r9, 0x4(r7)`) was passed by value to an inline that does the assignment: the menus'
  item placement is `static inline void f(GameMenuItem* it, ScreenPoint p) { it->unk4 =
  p; }` called with `ScreenPoint(x, y)` (four layout loops of frontend.cpp and
  gamemenu.cpp to 100%). The cardmenu item's constructor and the page title setter
  `setTitleAt` take the point by value too (`G15Struct_80078F5C` in the mangled names; the
  callers that inline the constructor read the temporary frame-relative). The box grow of
  talkingmodel.cpp and animatedmodel.cpp went from 97.5% to 99.2% with a by-value `Vec`. The
  characters' `ai->unk0 = v` copies with the same symptom are not that (it loses 15 points).
- Where a case arm's store jumps tells `return K` from `break`: an arm that ends in a jump to
  another case's `li r3, K; stw; b` tail was a `return K` (cross-jumped into that case), one
  that jumps to the `li r3, K` after the switch was a `break` (the final `return K`). A branch
  straight into a later arm's identical block (`bne` to the hit test's `unk14 = 0xC` store
  right after a call) was an early `if (call) { unk14 = 0xC; return 3; }` written before the
  code it skips (aimonsters.cpp's driller, case 2).
- Operands the original loads before a call in the same expression and combines after it
  (`lfs f31`/`lfs f30` of two heights, the `bl`, then `fsubs f31, f31, f30`) were read into
  locals first: `float pz = player.z; float cz = c->unk7C.unk8; float z = pz - cz +
  rand(0, 10) / 10.0f; Vec p = c->localToWorld(Vec(0.0f, 0.0f, z));` (aimonsters.cpp's
  jumping behaviours; with `z` written in the `Vec` argument, the outer virtual call's vtable
  load moves before the random call).
- An inline's first argument whose address the original computes into a saved register before
  a call in its second argument (`addi r30, r29, 0x7c` ahead of the virtual `fn_v01`) was a
  reference local: `const Vec& cp = c->unk7C; distanceBetween(cp, path->fn_v01(0).unk0)`
  (aifactory.cpp's `VillagerRunTask`, with `h[2] = h[2] + 0.75` for its height: to 100%).
- A call result's temporary whose slot the next local does not reuse (the cell list at `0x168`
  above the `Quat` at `0x158`) was a named local, `Quat q = c->getRotation(); q.toTransform(pos,
  m);`: `c->getRotation().toTransform(...)` frees the temporary at the end of the statement.
- An STLport `_M_throw_length_error` symbol of size 0x44 includes the next function (dtk stops at
  `bl abort`): split it into 0x1C plus `_M_deallocate__Q24_STLt12__node_alloc2b0i0PvUi$local`.

## Loops (from GCC 2.95.3's loop.c and combine)

`python build/matchkit/rtldump.py <src.cpp> -dL <function>` prints the loop pass's log for one
function (`-dL` can be any dump flags; dumps go to `build/matchkit/tmp/rtl`).

- `bdnz` comes from combine merging "decrement, compare with 0, branch" into rs6000.md's
  `*ctrsi_internal1`, not from loop.c's `insert_bct` (its runtime-count path is `#if 0` in 2.95.3,
  and ProDG's log says "runtime bounds with != comparison" for every runtime loop). So
  `do { ... } while (--n);` gives `mtctr n` + `bdnz`, while `while (n--)` and a `!=` loop test
  never do.
- `for (i = 0; i < n; i++)` (or `<=` when `i` only counts) gets `bdnz` when loop.c's
  `check_dbra_loop` reverses it into a count down to zero: always when `i` is only a counter (the
  usual case in the second loop pass, after strength reduction moved the address arithmetic to
  pointers), otherwise only with a single induction variable, at most one store (not to a
  loop-invariant address), one non-fixed read and no calls. A constant count gives
  `li rN, K` + `mtctr` even for K = 2.
- The bound must be invariant: `i < p->unkC` is reloaded every iteration when the body stores
  through a pointer (it might alias), which keeps the compare-and-branch; `int n = p->unkC;`
  before the loop gives the original's pre-test + `mtctr` (the `loop-bound` rule;
  terrain.cpp's `findTerrainChunks`).
- A signed `cmpw` of an address against an end address, with no counter left, is the counter
  replaced by a pointer (biv elimination, `maybe_eliminate_biv_1`). For a constant bound that
  needs the element address's base to be a plain pointer register or a symbol, not
  `reg + offset`. An explicit pointer loop `p < end` gives `cmplw` and a test before the loop.
- Two pointers walking one buffer: the parameter keeps its incoming register, so the original's
  `r3` tells which pointer is the parameter (MD5's byte reversal in md5.cpp writes
  through the parameter and reads through a copy).
- Making a loop's code smaller can make its function inlinable, which defers it and reorders
  the file (the same `+ i` form that matched `findTerrainChunks` moved `findChunks` to the deferred
  block): rescore the whole unit after a loop change.
- GCSE runs before the loop pass. If the body computes `i - 1` (a clamped previous index), GCSE
  turns the loop's `i--` into a copy of it, and loop.c no longer sees `i` as an induction
  variable, so nothing derived from `i` is strength-reduced. An offset the original steps
  (`subi rN, rN, 0x58`, starting from `count*2 - 2`) had its own counter
  (`int j = count * 2 - 2; ...; i--, j -= 2`; polytrail.cpp's ribbon draw went from 29% to 80%).
  `rtldump.py <src> -dG <function>` shows the copy.
- One counter shared by several loops (`int k;` at the top, `for (k = 0; ...)` in each case)
  keeps the reversed counted loops out of `ctr` (`mr rN, n` + `subic.`/`bne` instead of
  `mtctr`/`bdnz`): give each loop its own `for (int k = 0; ...)` (elem/bent/behaviorstacks.cpp's
  logic gate, 63% to 89% with its case order). `k < n` with `k == 0` keeps `li rN, 0` +
  `cmpw rN, n` before the loop (the constant can't be the first operand); `n > k` folds to
  `cmpwi n, 0`.
- Insns that ours moves from a loop body up into the loop's test block (a call's argument
  setups sitting before the `cmpw`/`bne` at the bottom) were moved by sched1's interblock
  scheduling: haifa-sched.c makes a loop a region when it has at most 10 blocks and 100 LUIDs,
  and LUIDs count every note (inline block notes, deleted insns) as well as insns. The original
  keeping them in the body means its loop wasn't a region, i.e. its RTL there was bigger
  (game/screenpicture.cpp's draw-all loop: 74 LUIDs in ours; still unmatched).
- `build/matchkit/loopsurvey.py` compares the loops of every unmatched function: only ~20
  differ in loop kind (counted vs compare-and-branch vs test at the top); most "extra loop"
  differences are inlined code or block layout (a jump back to a join block counts as a
  backward branch there).

## jackmain (the game itself)

- Shared declarations so far: `jackmain/critter.h` (characters `Critter`, their
  parameters, the controller base `CritterController`, character spawn descriptors),
  `jackmain/movement.h` (movement controller), `jackmain/aicontroller.h` (the enemies' AI
  controller `CritterAI` and its behaviour tasks), `jackmain/mover.h` (the mover),
  `elem/sweep.h` (sweep hits), `jackmain/vecops.h` (vector operators). Fields and method
  signatures come from callers; fix them when the defining file is drafted.
- Enemy behaviours (`aimonsters.cpp`, `aienemies.cpp`, ...) are tasks of the AI controller's
  scheduler (`BehaviorTask` via `AITask`, which only has `unkC` = controller and
  `unk10`). Most keep a step counter at 0x14, but it is each class's own field: some keep a path
  or a target point there. Each has a factory `(CritterAI* ai, const char* arg)`; factories
  and message handlers are registered by name in the static initializer (`registerBehavior` /
  `registerMessageHandler`, written as static registration objects like `ELEM_RESTYPE`).
- Message structs passed to `handleMessage` are built through a constructor (the address stays in a
  register), e.g. the hit message (type 3) and the knockback (type 0x29).
- Many messages were sent as temporaries, `o->handleMessage(&Struct_X(...))` (GCC 2.95 accepts the
  address of a temporary): its slot is free right after the call, so the next message reuses it
  (a later 0x24-byte knockback at 0x38 overlapping the previous message at 0x58 is the tell).
  Converting the named one-use messages raised 13 game units (aienemies.cpp's cop whip from
  37% to 86%, with each branch's own knockback); a few stay named where that scores better
  (`swordShrineAnswer`'s 0x20 message, `PounceTask`'s bite).
- The movement controller's accessors are ordinary member functions defined in the `.cpp` after
  the big functions (deferred, global), not in-class inlines.
- The task base `BehaviorTask`'s other virtuals: `onSuspend` (started), `onResume`
  (stopped), `onEvent(int msg)` (an event: a `const char*` such as "WAKE_UP",
  "BREAK_PLATFORM", "BLOCK_L", "FALL", sent to the node's tasks with `sendStackEvent`). The DOL's
  vtables show which class overrides which (jackmain/aicombat.cpp).
- "Start a task with these parameters" helpers (`startAnimTowardsPlayer`, `startComboAttack`, `sendNodeEvent`, ...)
  are ordinary small functions defined after their class: deferred and emitted, and inlined into
  every later caller (callers before the definition keep a `bl`). Factories registered by name
  always take `(ai, const char* arg)`, even when they ignore the argument.
- The registrations (`JACK_BEHAVIOUR`, `jackmain/aicontroller.h`) and the named level variables
  (`SharedVarHandle`, e.g. "spawnMadJack") are interleaved in the static initializer: define them
  together at the end of the file, in the original's order.
- Tasks that derive from `Task` (bone watchers, projectiles) have an explicit destructor
  that unlinks them (`if (isScheduled()) unlink();`); behaviour tasks with a timer
  (`FrameTimer`) usually stop it in an explicit destructor. An explicit destructor stores the
  vptr first, which tells it apart from an implicit one.
- Projectile descriptions are `ProjectileDesc` (`jackmain/projectile.h`), static objects in
  `.data`.
- A behaviour task class whose constructor has no out-of-line copy in the original has no
  user-declared constructor: its "start" helper (`CritterAI::wait` etc.) does `new T`
  and assigns the fields (an inline constructor of a class whose vtable the file emits would be
  emitted too, like `StrafeTask`'s at `80049AD0`). Updates start other tasks through these
  helpers: inlined if the helper comes earlier in the source, a `bl` if later. The deferred
  implicit destructors give the order of the class definitions (jackmain/aicontroller.cpp).
- The turning helpers `turnTowards`/`turnAndPitchTowards`/`turnToHeading` return the `Quat` by value.
  A turn whose rate (`ai->unk28->unk134->unk120`) is loaded after the rotation call and the
  direction went through the AI controller's inline `turnAtSpeed`/`_inline2`/`_inline3`
  (`jackmain/aicontroller.h`): the argument order alone shows it, and inside a header inline
  the call stays a `bl` in aicontroller.cpp, which defines the helper early.
- A task class without a user constructor whose members have constructors (two
  `SweepHit`s) gets its synthesized constructor emitted out of line after the deferred
  functions, and its helper calls it (`__14Class_80052CB8` in jackmain/aigrove.cpp).
- The behaviour registry (jackmain/airegistry.cpp) is two function-local static
  `std::map<std::string, fn>` (factories, message handlers), looked up with `operator[]`; the
  `__tcf_N` atexit cleanups of such statics must be `scope:local` in symbols.txt (several units
  have a `__tcf_0`). A materialized 0/1 in a test is an inlined small method that returns `int`
  (`isPaused`, "paused"): such methods are defined before the large functions that use them.
- The behaviour task base `AITask` has an explicit inline `virtual ~AITask() {}`:
  every behaviour file has a copy of its vtable (`__pure_virtual` in the update slot) and of its
  destructor (`$local`, the last deferred function), and the derived destructors store the first
  copy of that vtable.
- Most jackmain files have the bone names "m_root" ... "m_waterSurface" in `.rodata` after the
  node graph's "NULL" and eight unreferenced pointers to them first in their `.sdata`: eight
  file-scope `static const char*` in a widely included header (`s_rootBone` ... `s_waterSurfaceBone` in
  `jackmain/critter.h`). The detected jackmain `.sdata` splits are shifted by that table:
  each range starts 0x20 bytes after the file's own table, which sits at the end of the previous
  unit's range (cardmenu.cpp's real `.sdata` is `803BE510`-`803BE54C`). Fix them per unit when
  matching; tableless units in between (dynmusic.cpp, interaction.cpp, ...) need their own
  boundaries, and the symbols spanning the old boundaries need splitting.
- A `strlen`/`atof` of a string literal inside an update is a factory inlined into it (the
  spiderbot factory with "" and the chicken's with "-1" in jackmain/aifactory.cpp): factories
  are ordinary functions, deferred, and defined before the updates that restart a behaviour.
- Giving a first copy (of an inline virtual or destructor, e.g. `_._14Class_8010AC9C` in
  jackmain/debugmenu.cpp) its real name breaks the DOL if later units' copies already have that
  name as `scope:local`: their references to the first copy then bind to their own copy. Rename
  the later copies to `name$local` at the same time.
- The debug menu (jackmain/debugmenu.cpp): submenu classes have an out-of-class destructor (a
  key method), which is what emits their inline members (constructors and unused helpers); their
  fill functions are inline, so even the big ones sit in the deferred block.
- An uninlinable inline function (the varargs `formatFilePath`) sits in the deferred block at its
  definition only if a non-deferred function calls it; called only from deferred functions, it is
  emitted after them (jackmain/ailocator.cpp, whose "play_anim" factory comes out deferred).
- Every jackmain file's `.sdata` also ends with three unreferenced zero words (cardmenu.cpp,
  frontend.cpp, game.cpp, headersonly.cpp): probably statics from a header, emitted at the end of
  the file. The drafts declare them as file globals for now. From `803BE7CC` to `803BE89C`,
  `.sdata` is only such table + three-word groups, one per file: weapontracker.cpp (`7CC`), then
  JackArmor.cpp, bow.cpp, sword.cpp, gameplatforms.cpp (`87C`); hudmeters.cpp
  has none. The splits have these ranges.
- Many jackmain files (game.cpp, JackArmor.cpp, missiontracker.cpp, critter.cpp,
  gameplatforms.cpp, followcamera.cpp, playercontroller.cpp, ...) have a copy of an `_Rb_tree::_M_erase`
  whose first copy is at `8004C604` (airegistry.cpp, next to the behaviour registry's two). It
  is `map<std::string, HelpText*>`'s (now named that way in symbols.txt): the overlay
  manager's map in `jackmain/overlays.h`, instantiated by that class's inline destructor in
  every file that includes the header (directly or through a header still to be found). The
  drafts other than game.cpp don't include it yet, so they lack the copy (and the `__node_alloc`
  pair that comes with it).
- More shared headers: `jackmain/interaction.h` (the player's interaction task and its button and
  stick messages, type 0 and 1; its pointer `g_playerInteraction` is defined in gameplatforms.cpp per the
  split) and `jackmain/missiontracker.h` (`MissionTracker`: essence, the health/power/zen levels
  and their prices at 0xF4/0x104/0x114).
- A whole number read from a config table (`"numMovies"`, `"defaultMusic"`) goes through
  `ConfigTable::getInt(key, int def)`: the original converts the default at run
  time from a register (`li r0, 2` + `xoris`, the table's address in a saved register), which
  neither a literal (folded to a float constant) nor a variable gives.
- `InPlaceVector`'s assignment is an uninitialized copy of the source's elements into its own
  storage, with the end pointer stored once at the end (no element-by-element overwrite, no
  destroy loop). That is what every `fn_v02` cell override assigns with; the change raised all of
  them (effectGraph's `moveToCells` now gets inlined into `followParent`, which the original
  doesn't). Its copy loop is `new (p++) T(*q++)` in a `while` (the source pointer only advances
  past placement new's null test), and its copy constructor is the same loop with no `unk8(begin())`, and its erase is `std::copy(last, end, first)`. The cell lists
  (`CellList`) hold the cell id `CellId` (`elem/mud/cellid.h`), not
  `unsigned short`: STLport's `copy` is the element loop (`srawi.` count, `lhz`/`sth`) for a struct
  and `memmove` for pointers (the shadow and light lists), which is what every cell-list and
  pointer-list destructor in the original shows. A push is `if (id.isValid())
  cells.pushBack(id);` (a materialized bool, and no null test because the in-place
  storage's address is known: the constructor is `unk8(begin())`. With `unk8(unk0)` the store's
  value and address both come from the inlined `this`, integrate.c's `subst_constants` can't make
  `frame+N` the stored value, so it cancels the whole insn's substitution and the store stays
  register-based; CSE then can't connect it to the push's frame-based reload); a list built for one call (`fx.startNamedSim(name, &cells, ...)`) sits
  in its own block, so it dies right after the call, and is usually declared after the id
  (`CellId id = getThingCell(c); CellList cells;`): constructed before that
  call, its end pointer is reloaded and the push keeps its null test (23 places). The no-cell id `g_noCell` is declared in
  that header before the struct is complete: the original reaches it with `lis`/`addi` everywhere.
  With 24 symbols renamed (`..._Vec2Z15Struct_800FB90Ci4`), about 110 functions improved (JackArmor's
  `setLevel` from 12% to 90%). Placement new of an `unsigned short` into the struct list still
  compiles silently, so search for it after such a type change.
- The screen size `Size2D` (`elem/screen.h`, shared now) has a user-written copy
  constructor: callers of a function returning a plain struct get a `crclr` before the `bl` (the
  return slot is a hidden argument of an unprototyped-style call), the original's don't, and
  `getScreenSize` builds its result in place with a two-float constructor.
- The unreferenced `"basic_string"` after the 48 zero bytes, in most jackmain units' `.rodata`, comes
  from `src/elem/unk_basicstring.h` (every unit whose original has it includes it).
- Notes on individual files (what each drafted unit is, its quirks, corrected splits, what is
  still unmatched) are in `notes/units.md`; `python tools/mk.py notes <unit>` prints the ones
  that mention a unit. Add a unit's notes there, not here.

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
  (`elem/mud/gamecube/movieplayer.cpp`).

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
- Game files were first written as drafts (`// NON-MATCHING: first draft`). Matching them uses
  `tools/mk.py` (tools/matchkit/README.md): `mk start <unit>` before matching a function by hand,
  `mk done <unit>` afterwards (`mk pick`, `mk diff`, `mk solve` keep the output small). That records which rewrite rules explain the fix, learns a pattern
  rule for the rest, and sweeps those rules over every NonMatching unit, keeping only changes that
  objdiff confirms. Run `mk sweep` after adding a rule.
- `objdiff diff` (what `prodg_cmp.py`-style one-off comparisons and older matchkit versions
  read) and `objdiff report generate` (the progress numbers) score functions differently, by up
  to a few points and in either direction; matchkit scores trial builds with `report generate`
  on a one-unit project, so its numbers are the report's.
- box.cpp is built at `-O2` (its functions call each other instead of inlining). With
  `#pragma implementation`, all of a header's inline functions are emitted, accessors included.
- Field offsets can be checked against the compiler: ProDG's `cc1plus -g` writes DWARF 1 into the
  `.s`, where each member entry has its name and a location block `OP_CONST <offset>; OP_ADD`.
- `configure.py --debug-menu` also writes `main_debugmenu.dol`: `main.dol` with a way to open
  the debug menu and the debug camera (made up, `tools/debug_menu.py` and `.s`; the same code as the `DEBUG` block of
  `CheatWatcher::checkMenuButton`), and with the two bugs that keep the cheat codes from being
  entered fixed. It patches a copy instead of linking that file from source,
  since a size change would move everything after it and the startup code's small-data bases
  are literals. `docs/debug_menu.md` has the controls, the cheat codes and the Gecko codes.
- File names: only 49 are known (the DOL's `__FILE__` paths, listed in notes/units.md). The
  others are made up in the same style, and each says so in its first comment line.
- Names that aren't known stay as address names (`fn_XXXXXXXX`, `lbl_XXXXXXXX`); don't invent "real"
  names.
- Game code (C++) uses placeholder names for everything until it matches; real names come later in a
  separate documentation pass. Classes are `Class_XXXXXXXX` (address of the constructor, or of the
  first method if there is none), methods keep `fn_XXXXXXXX` as their name, fields are `unkXX` (hex
  offset) and globals/statics `lbl_XXXXXXXX`. symbols.txt then holds the mangled placeholder names.
  Names that are established facts are fine (e.g. GCC's `__builtin_new`, which the STL calls).
- When copying a transcribed asm unit from another decomp, convert every literal `b .+0xNNN` that leaves
  the unit into a symbol â€” those are only valid at that game's addresses.
- dtk with `symbols_known: true` only analyzes code from declared function starts: hand-written asm
  blocks with several entry points need a symbol per routine (both in the source and symbols.txt).
