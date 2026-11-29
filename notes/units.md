# Notes on individual units

Moved out of CLAUDE.md (which is loaded on every turn) so it stays short: what each drafted file
is, its classes and fields, split/data-boundary corrections and what is still unmatched.
`python tools/mk.py notes <unit>` prints the notes that mention a unit. General matching rules
stay in CLAUDE.md.

- elem/unk_801605F4.cpp's material setup `Class_801641F0::fn_801614FC` (11.5 KB, 70%): the
  stage-type switch's blocks come in the order 0/1, 2, 3/6, 7, 4, 8, 5, 10, 9, 11 (5 and 8 each
  have their own copy of the projection body), with an empty stage handled in an `else` at the
  end of the loop body. The "projected" stages 4 and 7 build their texture matrix into one
  function-scope `Mat` (the same one the texture-matrix helper fills) through a by-value product
  inline, matrix branch first. The colour and alpha operation switches are ordered 2, 5, 3, 4,
  9, 0x18, (0x19), 10, 11, 13, 0x16, 0x17, 6, 7, 8, (15), with empty cases that only show in the
  tree's shape (see CLAUDE.md). The lit paths come first (`if (unkC & 0x1000)`, `if (lit)`).
- elem/unk_8016F504.cpp's joint-to-camera matrix `fn_8016F7FC` (96%): cases in the order 0, 9,
  1, 2, 4, 3, 5, 7, 8, 6 (7 and 8 separate); each case computes the joint's position itself
  (`Vec p = pv + t` with `const Vec& pv = j->unk38` at the top: the original computes `j + 0x38`
  before the switch), and case 2 turns the matrix's Z axis towards the camera's with the
  half-way vector (the same idiom as elem/mud/unk_800FC630.cpp's `fn_800FC738_inline4`), written
  in the case: the conjugate is a named `c` that the axis quaternion overwrites, and the
  vectors `a`, `b`, `h` sit in an inner block (the product `q * c` reuses `a`'s slot). Matrix
  elements are `m.unk0[i][j]` (not `m[i][j]`, which keeps a row pointer); the scales are
  `sqrt(Vec(row).fn_80194800_inline2())` of row temporaries; the last row is set with
  `m.fn_80194C2C_inline2(w - o)` (float stores) and moved with a `(Mat&, const Vec&)` inline
  (`+=` per field). Case 3's conjugate is `q = Quat(...)` (its temporary's last word survives at
  0x34). Left: the rotated point's return slot in case 2 (0x88 in the original), case 3's `w`
  (0x38 there: the row temporary still holds 0x28), and scheduling in case 4.
- jackmain/unk_8005AC14.cpp's drone dive (`Class_8005E540::fn_801849B8`, 57%): case 1 falls
  through into case 2 and case 3 into case 4, whose block is the dive (the hit on the player,
  then the landing check); the draft had a `break` to it after the switch. The dive computes
  the distance before testing `unk3C`. Still different: case 1 copies the turn helper's `Quat`
  float by float into a second slot, and the frame keeps more saved registers.
- jackmain/aicombat.cpp's "run at the player" task (`Class_8001F2A8`, 82%): the blocked path
  comes first (`if (fn_800476E4(...) && hit.unk3C != p)`), and its two "is the side clear"
  tests are plain `if`/`else if` conditions (each materializes a bool and keeps its four
  temporaries). The side direction is the cross product of (player to it, z = 0) with (0, 0, 1)
  (`fn_vecops_inline4` in `jackmain/vecops.h`); the original folds the constant operand
  (`d.x*0 - d.y*0` survives), which no helper form tried (references, values, a `Vec` member,
  field-by-field construction) reproduces.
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
  The state function `fn_8006D2C4` is out of line in the original (72 RTL insns needed, the
  draft had 66): its three integer reads of the level variables go through a `static inline`
  (`fn_8006D2C4_int`), which the music update's `m_trackNum = ...` read uses too. Both switches
  (`fn_8006D3A4`, `fn_8006D9DC`) have case 11 first, and every case ends in its own copy of the
  "pick, play, reset the timer" tail, which GCC cross-jumped (a `break` to one shared tail after
  the switch gives a different layout). The track name's copy helper must come before its
  constructors in the struct, or the constructors keep a `bl` to it (in-class inline members
  are compiled in definition order).
- The front end (jackmain/frontend.cpp) is a static array of 41 pages (`Class_800710F4`, 0x134:
  back page, an optional "please wait" callback, title, two `vector`s of items) whose ids come
  from a counter at init. Its items derive from the menu item base of `jackmain/unk_8009247C.h`,
  whose constructor is defined in jackmain/pausemenu.cpp and called by the other menu files;
  frontend.cpp alone inlines it (its own `inline` definition, with an uncalled copy and its own
  base vtable). Item sizes
  and title positions are a two-float struct passed by reference (copied as words). Its `.sdata`
  starts at its own bone-name table (`803BE6A0`), and game.cpp's starts at `803BE710`.
  The big page builder `fn_80072400` (24 KB, 80.6%) calls the spreader
  `Class_800710F4::fn_800719AC` (28 times) and the button constructor `Class_800709CC` (3 times)
  out of line. The spreader stays out of line now (102 RTL insns, limit 96) because an item's
  position `Struct_8009314C` is the screen point `Struct_80078F5C` (a typedef now): its
  user-written copy constructor makes the assignments BLKmode block moves (two independent word
  registers instead of a DImode pair, which also matched the pause menu's spreaders), and those
  expand to more RTL. Its `n` is an `int`, but the step divides by `(float)(unk108.size() - 1)`
  (an unsigned conversion), and its `n == 1` case fills a default-constructed point field by
  field. The base button `Class_80079584` takes the size by value (mangled `G15Struct_80078F5C`)
  and initializes `unk21C(size)`, which gives the float copy through a stack temporary in its
  derived constructors. The builder passes every item size as a `Struct_80078F5C(w, h)`
  temporary, which the inlined constructors fill after `__builtin_new` (named `size` locals in
  blocks were filled before it). Still unmatched: `Class_800709CC`'s constructor is inlined in
  ours (88 insns after the parameter copies, limit 112; its draft matches at 99.2%), which is
  almost all of the builder's 177 extra instructions; the original's extra RTL is unknown.
- The game (jackmain/game.cpp, `Class_8007B584`) has an interface base whose only virtual returns
  the player (vtable at 0) and the timer task at 4. The values that persist between levels are
  three `hash_map<const char*, T, hash<const char*>, eq>` named by their asserts
  (`persistantFloatValues`, `...Byte...`, `...Bool...`); the level resource's first member is a
  self-relative `collisionSection` (1: none), from the assert `level->collisionSection ||
  asCutScene`. Its `.text` ends at `80085230`: the `__node_alloc` pair after its `_GLOBAL_` stubs
  starts the next file (`unk_80085230.cpp`, only headers: the pair, then its static initializer).
  Shared declarations moved to headers for it: `elem/mud/resourcemanager.h` (the file name set),
  `jackmain/dynmusic.h`, `game/unk_800F5AE0.h` (the camera).
- The weapon hit detection (jackmain/unk_80086B44.cpp, `Class_80086B44` in
  `jackmain/unk_80065CA8.h`) has 21 bone slots, named through `unk2A8[i]`; its hit callbacks
  get the slot index (`int`), which they pass back to slot 0 of its vtable for the bone's
  position. Its string setter (143 instructions) is in the deferred block: GCC 2.95 applies the
  inlining size limit only to functions not declared `inline`, so an explicitly `inline` function
  of any size is deferred (and emitted when its class's vtable is). Its per-slot `vector`s keep
  STLport's empty element-destroy loops in `clear()` and the destructor, so the element is a class
  (`Struct_80086B44_Hit`), not a bare pointer: pointer elements have no loop.
  Game bug: `fn_800876F8` (the slot's weight, which `fn_800876C0` tests against 0) reads offset
  0x10 of the 0x10-byte result of `fn_80087250`, one float past its end (`lfs f1, 0x18(r1)` with
  the result at `0x8(r1)`), so it returns stack garbage rather than the weight at 0xC.
- `jackmain/JackArmor.h` (the armor, named from JackArmor.cpp's asserts `armorType`/`typeInfo`;
  its type table is `.data`) and `jackmain/unk_800DFF98.h` (the timer, formerly declared in
  game.cpp, aicombat.cpp and unk_8003F26C.cpp). Armor hides Jack's lower arms, hair and ponytail by
  scaling their bone overrides by 0.
- jackmain/unk_8008B878.cpp is the game's platform types (`Class_80126214` subclasses made by
  surface name through `fn_801260E4`): shrines, essence locks, locks, switches, ladders, relics,
  traps, respawn points, water. Each class has its message handler in the .cpp (the key method),
  so its inline members (destructor, constructor, accessors) are emitted at the class definition in
  the deferred block; water's virtuals are all inline, so its vtable and virtuals come with the
  template that constructs it, at the end. The allocation template `fn_8008D688<T, A>` is in
  `elem/mud/platform.h` (first copy here). A varargs template member (`Class_8008D2AC<64>`'s format
  function) is emitted in the deferred block where its first caller is defined: here that put the
  shrine's question function after the deferred answer callbacks in the source. The dialog box
  is the sim's overlays (`fn_800D622C()`, `jackmain/unk_800D46E4.h`; "show"/"take away" are
  `fn_800D60F0`/`fn_800D60F4`, "busy" its `unk30`). The handlers that pass other messages to the
  base are `if (m->unk0 == 0) { ...; Base::fn_8014A464(e); } else { Base::fn_8014A464(e); }` (the
  else's call sits at the end; an early return puts it at the top). The shrine's handler reads
  `g_pMissionTracker` in every case and writes the "not enough essence" message code out in each
  case of its second switch, with the string literal in both branches (each case loads its string
  right before each call). `fn_8008C258` is the overlay map's `_M_erase` copy (named `$local`
  now); this file doesn't emit it yet, nothing references it, and neither including the header
  nor an unused inline that clears or destroys such a map instantiates it.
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
  The mover went from 51% to 93%: its height ratio is an if/else (that jump is the barrier
  loop.c moves the seventh-hit exit block to, before the loop); dead stores of `unk64 * unkC`
  and a copy of the start point come before the loop (named locals); `unk64 -=`/`+=` write
  the fields directly; the per-hit base and the projection helper are field by field (the
  original stores no temporaries there); the slope test is a materialized `int flat`.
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
  - The message handler `fn_8006A7FC` (7.5 KB, 87%): its cases are in the order 2D 2F 26 15 25
    2A 2B 29 3 23 E D F 10 11 12 13 14 20 21 22 27 2C, the pickups' inner cases 0 1 11 2 7 8 9
    10 4 5 6 3 15 12 13 14 1C (7-10 separate, cross-jumped). The "shirt off when hurt" check is
    an inline called by pickups 2 and 11 and by message 0x2C. The cheats re-read the cheat's name
    (`msg[2] + 0x20`) for every comparison and spell out the twelve combo unlocks and each
    sword's level cycle. The hat's reset copies the identity's rows through a by-value row and a
    row setter (`Mat::fn_80194CF0_inline2`/`_inline3`). Still different: the honor hit builds its
    cell list twice as a temporary (one for the effect's start, one for `fn_800FE4A0`), and that
    temporary's erase is an element loop, not the header's `memmove` (the `Class_80107BB0_Vec`
    note in CLAUDE.md); the strcmp results get `mr` + `cmpwi` where ours combine to `mr.`.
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
  - The button bits at 0x80 are `bool : 1` bitfields: the original tests `a || b` of two bits
    as two separate tests, where `unsigned` fields let fold-const merge them into one mask
    (`fn_800A84F4`, the bow's `fn_800BA1D4`). The flags at 0x88/0x90 show no difference.
    Clearing groups of bits is one assignment per field (two `rlwinm`s: a combined mask isn't
    one `rlwinm`, so combine leaves them), "pressed and not yet used" is
    `pad->fn_80199134_inline3(i) && !pad->unk64[i]` (`li 0`, test, `subfic`/`adde`), and the
    press-consuming helper returns `bool`.
  - The direction tests of the combo inputs (`fn_800A84F4`, 78% to 94%) are written out per
    direction (sweep, hit test and the debug draw, whose two end points are temporaries that
    share the call's slot), with one `int r = 0;` before them all (its register is the zero
    the first hit struct is cleared with).
  - The demo mode's `rand() % 4` is a `switch` (an `if` folds `% 4 == 0` to `andi.`).
  - The ladder's hang point is written out twice (`pb * (1 - t) + pa * t` with operators; the
    climb calls `fn_800F4FBC` after the offsets, the slide reads the global late), and its
    camera messages are constructor temporaries (also the dispatch's and the fall's).
  - `fn_800BCA40` and the ripples (`fn_800BABCC`) start with the same unused feet/knee/head
    points (`Vec(c->unk7C) - Vec(0, 0, h)`, then copies with `unk8` raised), and their sweep
    passes both end points as temporaries (45% to 94.5%).
  - Still different: the original's float max (the rumble in `fn_800A9DB8`) is the jump-over
    `bso` form that neither an early-return inline nor a plain `if` gives; the jump's
    `Vec(0, 0, 1) * up` temporaries are stored frame-relative with their constants folded into
    the products (ours goes through `this`), which suggests a by-value `Vec` operand.
- jackmain/pausemenu.cpp (`jackmain/pausemenu.h`, `Class_800996E4`: the menu of
  `jackmain/unk_8009247C.h` plus `m_bAlreadyInitted` (assert) and its three pages) has its own
  item classes like frontend.cpp's (a button with an argument for its callback, a text button,
  a four-level slider and an on/off switch), its own `static` `g_font`, and the pad helpers the
  menu header declares. In the deferred block the items' trivial in-class virtuals come first
  (after three copies of the base's defaults), then the base constructor, the `sprintf` helper
  and the out-of-class members (constructor, reload, chosen/left/right/default); four more
  copies of the base's defaults end the file (not reproduced yet). Its `.sdata` starts at its
  bone-name table (`803BE9C8`).
  - The page builder (`fn_8009786C`, 90%) passes every item size as a `Struct_80078F5C`
    temporary (named sizes in their own blocks gave other slots). The item constructors copy the
    size field by field after the other stores (`unk220.unk0 = size.unk0; ...`): float copies,
    which neither the whole-struct assignment (word copies) nor the member initializer (stored
    first) gives; frontend.cpp's settings do the same. The slider's and switch's draws read the
    position through `const Struct_80078F5C& p = unk4;` (the original keeps `&unk4` in a
    register); the other items' draws score lower that way.
- jackmain/missiontracker.cpp (`jackmain/missiontracker.h`): 75 levels' villagers and relics
  (from the Lua tables `maxvillagers`/`maxrelics`), the shrines' levels and prices
  (`relicPowerups`), the swords (`swordPowerups`; each realm's sword in `lbl_8026D7A8`), the
  pickups seen, the missions' names, and the copy in a save slot (`Struct_800C6E18`, 0x10680
  bytes). Field `0x50` is `m_whichRealm` (assert); `PD_MAX_PICKUP_TYPES` is 23. Movies stand for
  levels through a local table of 7 pairs. Its map `_M_erase` copy is `80095550`.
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
  - The homing turn (`fn_800C19DC`, 93%) computes the speed first, declares `Vec n;` before the
    `Quat`, and rotates with a `Vec`-returning inline (`n = fn_800C19DC_inline(q, d)`: the result
    goes through a return temporary as floats, then into `n` as words); `unk70 += n`.
  - The hit handler (`fn_800C1C2C`, 82%): the camera shake and the 0x2A message are temporaries,
    the reflections are single expressions (`unk70 = -unk70 + Vec(rand...)`,
    `-unk70 * 0.25f + Vec(...)`), the shake test is `unkB4 > 0.0f` (the zero stays in f31 across
    the camera call), and the distance is clamped with the game's
    `x > lo ? (x < hi ? x : hi) : lo` inline (625 is loaded once, before the branches). Still
    open: the original keeps `&unk4C` in two saved registers from the owner test on.
  - The effect start (`fn_800C1644`, 93%) takes `fn_800C2E48()` (`&unk54`) first and builds the
    cell list in its own block, so it dies before the rescheduling. Still open: the original
    loads the cell as a word (`lwz 0x6c`), has 8 more bytes of locals, and its push has no null
    test, as if the id came from an inline taking the cell as an `unsigned long` (one returning
    the id scored only 0.5 more, so it isn't used).
  - The update (`fn_801916B8`, 95%) is `unk70 += unk7C * dt`, reads the manager through
    `fn_80191558_inline5()` (the base pointer `this + 8` the original keeps in r28) and
    reschedules with `fn_80191558_inline7(this)`.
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
  (reached with `sda21`); the block after it is `elem/unk_static88.h`'s (repeated, once per later
  game file, up to `803C25D0`), with "SAMJACK" `extern const` so that it comes first.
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
  font, three zero words); unk_800C9BB4.cpp's starts at its table, `803BED5C`. The pages'
  title position (`Class_8009301C::unk120`) is a `Struct_80078F5C`, set with a whole-struct copy
  (`fn_80093524`), and every item size is a `Struct_80078F5C` temporary in the call. The pages'
  `fn_80093218`/`fn_800932B4`/`fn_800930DC(-1)` calls are written out: the original reloads the
  first and third arguments from the pool at each call, while an inline taking them as float
  parameters kept them in three more saved FPRs (81.8% to 86.5%, the frame now matches). The
  loading animations' position is assigned whole, `a->unk4 = Struct_80078F5C(-20.0f, -140.0f)`.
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
  The draw `fn_800CB620` takes `(float dt, long long now)` (its caller passes `OSGetTime()` in
  r3:r4; the time is unused) and returns a `long long` result that starts at 0 and is the game's
  draw result in state 0x17; its case list has empty cases 2, 4, 9-0xD and 0x1E (the original's
  tree also tests 0x1E, which GCC drops from ours).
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
  table at `803BEE6C`. The colors are `Vec4`s (its copy constructor gives the float copies of the
  line's color), the parser clears its fresh page's two vectors before zeroing the counters, and
  its loop is `while (!done)` (the flag stays in `cr4`, the original saves CR), with the page
  pushed after the loop. The parser (91.3%) is left with its frame: the original's tag branches
  keep their strings 8 bytes higher and its 4-byte reference temporaries start at 0xE8 (ours
  0xB4); details in its comment.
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
  a coordinate by 0.49 of the screen size, rounded), kept in a global `std::list` (`lbl_803BFFCC`;
  the split was 4 bytes late, the original reads its node pointer at `803BFFD0`,
  built and destroyed by the static initializer, so the unit has both `_GLOBAL_.I` and `.D`) through
  an iterator member at 4. Its small members are ordinary functions defined in the .cpp before the
  big ones (deferred in that order; the draw-one member is inlined into the draw-all loop): with
  them inline in the header, ui.cpp, game.cpp and unk_800E0204.cpp inline the constructor and
  setters, which the original calls out of line. Unmatched: the hide and the two position
  functions come out deferred (the original keeps them out of line), and the draw-all loop
  (`fn_800E7750`), where sched1's interblock scheduling moves the inlined draw's argument setups
  into the loop's test block.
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
  emits an extra `Class_80039DD0::fn_80039DD0` (from `elem/bent/unk_8017E22C.h`). The material's
  small members are ordinary functions now (gameshader.cpp), so they are calls as in the original.
  The bone lookup `fn_800F40F0` is a `switch` with the `default` first; its field copies (the
  quaternion and two vectors copied float by float through address registers) are still off. The
  elem callers (unk_8012E958.cpp, unk_80155148.cpp, unk_801592AC.cpp) still declare their own
  versions of the material class.
- game/unk_800F54D0.cpp is the cameras (`game/unk_800F5AE0.h`): the base camera `Class_800F5AE0`
  (a sim object with position 0x90, rotation 0x9C, field of view 0xAC, "on the camera stack" 0xB0;
  slot 12 `fn_8014A3B4` is pure and returns what it looks at) and the camera node's camera
  `Class_800F5DFC` (elem/mud/unk_80116DBC.cpp now uses the header; it passes a `Quat`, the node's
  matrix rotation times a constant -90ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã¢â‚¬Â ÃƒÂ¢Ã¢â€šÂ¬Ã¢â€žÂ¢ÃƒÆ’Ã†â€™Ãƒâ€šÃ‚Â¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡Ãƒâ€šÃ‚Â¬ÃƒÆ’Ã¢â‚¬Â¦Ãƒâ€šÃ‚Â¡ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â° turn about x). The header's in-class inlines are emitted
  here in declaration order (both vtables are this file's). A camera's bounds are a box of the
  near plane's half width (`lbl_803C000C`, `fn_800F5AE0_inline(70)`, the inline jackmain/unk_800A0344.cpp
  used for its sweep radius, now in the header) around it: written with `jackmain/vecops.h`
  operators, that function stays out of line as in the original. No `"NULL"`: the file doesn't
  include `elem/mud/sim.h` (nodegraph.h), so the sim fields it reads are a local view struct.
- jackmain/unk_800855A8.cpp is the player's damage table (a singleton `hash_map<const char*, int>`
  with the lookup2 hasher). It reads the player's species from `lbl_802D06FC.unk4`
  (`jackmain/game.h`).
- elem/mud/unk_8012D558.cpp (particle renderer) and elem/unk_8015FB00.cpp (the quad drawer)
  share `elem/unk_8015FB00.h`: the settings struct (`Struct_8015FB00`, whose constructor is
  `fn_8012E5EC` here, with a color ramp holding a `Vec[2]` and two float ramps, each with an
  inline setter for its ages that goes through the ramp's address) and the particle
  (`Struct_8012D5A8`, 0x30, all floats). The renderer holds the settings as a member at 8; its
  base has the reference count at 0 (`unk0(1)`), then the vptr. `fn_8012D5A8` (sorting by depth)
  is `static` and too big to inline: the view direction comes from an inline returning a `Vec`
  (with the direction as a `const Vec&` argument), the matrix setup from an inline taking `Mat&`,
  and the depth from a dot-product inline. Unmatched: the layout check `fn_8012D558` (the
  original folds none of its address arithmetic) and `fn_v05` (branch vs fsel).
  The quad drawer `fn_8015FB00` (47% to 79%): its material is a function-local static declared
  after the first two calls; the untextured TEV ops index with a variable (`int i = 0`, which
  CSE replaces with the zero texture register: `stwx` by `r4`), `unk104` is set in each branch;
  the camera axes are locals rotated in a block through an inline returning `Vec` (out-parameter
  call + float copy); the colour and the two ramps are members of the ramp structs (the colour a
  vector lerp with temporaries), packed from a `Vec4`; each corner is assigned to one `Vec` the
  vertex writer reads (word copy); the FIFO is a member at 0x8000 of a struct at `0xCC000000`
  (`lis 0xcc01` + `-0x8000`); the byte clamp keeps 255 in a variable (`cmpw`).
- jackmain/unk_80062640.cpp: the debug submenu base `Class_8006352C` has an inline constructor
  that sets the fill callback (`unk8C = fn_8010E3FC; unk90 = 0;`): the derived constructors
  store those before their vptr. It has no out-of-line copy in the original (nor in ours). The
  root page's base `Class_800634E0` has an ordinary constructor (deferred, inlined into the root
  page's) and an inline virtual destructor: its own constructor copy is what keeps a reference to
  its vtable (`_vt.14Class_800634E0`, otherwise only a dead store), so the vtable and the
  destructor are emitted, and the root page's destructor inlines the whole base chain.
- jackmain/unk_8000E52C.cpp: the laser factory adds the four messages with four calls of the
  controller's add-if-missing helper (`fn_80022380_inline`, now in `jackmain/unk_8003F26C.h`), not a
  loop over a table (34% to 99.9%).
- jackmain/game.cpp: the renderer needs a user-declared destructor for the game's destructor to
  inline it (see the comment there), and the three `persistant*Values` maps' static destruction
  calls their `hashtable::clear()` (`800840A8` etc., formerly misnamed `hash_map` destructors);
  `fn_80083F48_inline` reproduces the earlier instantiation that makes it so.
- jackmain/unk_80065CA8.cpp: the characters' `hash_map<int, ...>` likewise: `fn_80069B28` is its
  `_M_next_size`, `fn_8006A2E0` its `clear()` (renamed), both called from the static
  initialization; `fn_8006A2E0_inline` stands for the earlier use.
- jackmain/unk_8009247C.h: the page set `Class_80092EF0` has a user-declared inline destructor
  (savegamemenu.cpp's static destruction inlines it).
- jackmain/game.cpp: the disc error messages (`fn_80081D70`) have an unused 0x180-byte text buffer
  (`Class_8008D2AC<0x180>`) after the config table; with it the function is 65 insns and stays
  out of line, as in the original (`fn_80084DF4` calls it: 0% to 99.6%).
- jackmain/game.cpp: `lua_tonumber` returns a float (`lua_Number`, src/lua/luauser.h); the old
  `double` declaration added an `frsp` and moved each value's conversion after the map lookup in
  the persistent-value reader `fn_8007BDA0` (15% to 99.5%: the values are read into locals
  first). The frame draw `fn_8007F538` (57% to 85%): the screen size is a `Struct_8014BD20`
  copy; the shake rotation helper takes radians, tests `fabsf(...) < FLT_MIN` first and fills a
  local `Quat` it returns (the copy through 0x40 is the return); the shake offsets are two
  address-taken floats (slots at the top of the frame); the view quaternion and the box are built
  from statement temporaries (their slots are reused); the frustum is copied plane by plane
  (`Struct_803886CC`, `Vec4` planes); each object under the camera fills a `Struct_80149A1C_Hit`
  (its contact built with flags 0x8000) and then a 0x30-byte record through the sim object's
  virtual `fn_8014A3D4(void*)` (renamed), copied into a white-initialized `best` that is never
  read. Three unused `Vec4` constants (0,1,1,1), (0,0.5,0,1) and (0,1,0,1) sit in the frame at
  0x10/0x18, probably arguments of compiled-out calls; the scoped `(0,0.5,0,1)` gives the
  original's slots but scores 1% lower than function scope. `fn_80169670` (rancid.cpp, empty)
  takes the screenshot's file name.
- jackmain/game.cpp's small functions from `fn_8008481C` to `fn_80084B74` ("whether a name is
  set") are defined right after `fn_8007C308`: that function calls `fn_80084B74`, while the level
  change `fn_8007D730` and the update `fn_80080304` inline it (also on a literal,
  `"levels/water/w1"`). Most string copies there go through a "copy or clear" helper
  (`fn_8007F538_inline2`, the null test survives even for literals), the world test calls
  `strlen` on its prefixes (`fn_8007D730_inline`), the button helper materializes `> 0.0f`, the
  cell list of the level graph's `init` lives in its own block (its erase comes before the assert),
  the three empty hash-map loops initialize their iterator (`Iterator it = m.begin()`), and the
  start spot is a guarded static whose constructor sets its short to -1 and which is refilled on
  every use. `fn_80080304` (78% to 90%) and `fn_8007D730` (74% to 88%); game.cpp 78.8% to 89.6%.
- jackmain/frontend.cpp: the unlockable item's constructor `Class_800709CC::Class_800709CC`
  (99%) is out of line in the original (at its source position, called three times from the page
  builder `fn_80072400`), so it was over the 112-insn limit (six arguments); ours is 88 insns
  after the parameter copies and gets inlined, which costs the page builder most of its 20%.
  Taking the size by value doesn't change the count; where the missing RTL came from is unknown.
- jackmain/unk_800A4E94.cpp: `fn_800BE458` (what the character stands on after a move) has two
  leftover tests in the original before its last call (`m->unk11C.unk3C`, then
  `m->unk84.unk3C`, the second without a branch): branches merged after flow. Neither two
  identical calls (not cross-jumped by ours), a ternary nor a selected pointer reproduces them.
  The carry helper `fn_800B3C94` that inlines it is 79 insns, one under its limit, so ours
  inlines it into `fn_800B40AC` where the original calls it. The two missing insns are the
  `no_return_label` jumps (CLAUDE.md): a `case` label anywhere after the update `fn_801916B8`
  makes it 81. The update is what leaves the return value set, by synthesizing
  `Struct_800A4FAC`'s constructor at its `Struct_800A4FAC in;`. In the original that
  constructor comes later in the deferred block (after `_._15Struct_800BDAAC`, its copy and
  `_._15Struct_800A6868`, before `__tcf_0`), so it was synthesized or defined elsewhere.
- jackmain/pickup.cpp: the kinds table's names are fixed strings with their own constructors
  (`Class_8008D2AC<0x50>`, `<0x100>`), which load both string arguments first (static
  initialization 54% to 97%). The kinds' name list `lbl_803BFE00` is an 8-byte STLport list (its
  node at +4), so the unit's `.sbss` starts at `803BFE00` (pausemenu.cpp's dummy word is gone).
  The trajectory task `Class_8009D984` takes its three vectors by value (renamed) and reads the
  player critter (`unkC8`); the add/remove calls are `Class_8014AA04` members (also in
  elem/mud/unk_80109E6C.cpp). pickup.cpp 70% to 81.5%.
- `fn_801969F4` (elem/bent/debug.h, the fatal error) is `noreturn`: code after a call to it
  keeps using registers from before the call (six units improved, memdebug_common.cpp to 100% and
  linked). resourcemanager.h's file name tests `if (s)` first, like the other fixed strings. The
  armor (`Class_80088784`, jackmain/JackArmor.h) initializes its four ints as member initializers
  and reads the player's scheduler through the inherited accessor (no null check).
- `fn_8014BA38` (elem/unk_8014B978.cpp, 2D setup) takes its scale as `const Struct_8014BD20&`:
  every caller builds a `Struct_8014BD20(1.0f, 1.0f)` temporary (through the constructor's `this`,
  and the slot is reused right after the call). Declared in elem/unk_8014B978.h now.
- jackmain/unk_80065CA8.cpp: the respawn helper `fn_80066F58` reads its owner through the
  reference's accessor and picks the platform with a ternary; that makes it 74 insns, so the
  character update calls it (69% to 88%).
- Header inlines that other files inline but one file emits (deferred, with its class's vtable):
  `Class_8018C4F8`'s destructor (elem/bent/unk_8018BE6C.h), the movement controller's
  (jackmain/unk_80004D5C.h). The particle thing, the model (unk_8012E958.cpp) and
  unk_80155148.cpp's class derive from the drawn sim object `Class_8014A6C8` (elem/unk_8014928C.h),
  not from its two bases.
- jackmain/unk_8006EC50.h (new): the damage zone `Class_8006F59C`; callers make one with the static
  `Class_8006F59C::fn_8006F780(fx, where, from, flat, m, kind, amount, height, inner)` and start it
  with `->fn_8006EC50()` (the drafts called free functions with the floats first, a link error
  later). Their local position structs are cast to `Struct_8006F56C`; unk_8003F26C.cpp passes a
  plain `Vec` there, still to check.
- elem/unk_801592AC.cpp uses the real animation player (`game/unk_800F0768.h`) now; its colours
  `unk5C`/`unk6C` are `Vec4`s (the set's colour setter copies them field by field through an
  address register). elem/mud/unk_80129D5C.cpp's trail derives from `Class_8014A6C8` (the draft's
  `Class_8014A768` was named after its destructor's address).
- elem/unk_801605F4.cpp: the texture object `Class_8016445C`'s constructor and destructor are
  ordinary functions defined before their users (the release callback and `fn_80160A64` inline
  them; the copies stay in the deferred block).
- jackmain/unk_800A4E94.cpp: `fn_800A7BC4` iterates with `it = begin()` (a stored temporary); it
  is 58 insns and still inlined into the destructor, which the original calls it from. The list
  `clear` copy at `800BF1C0` is the only one, so it has the plain name now.
- elem/bent/unk_8017CF2C_inl.h: the tree's leaf removal `fn_8017E354` and refit `fn_8017E484` are
  inline only in the tree's two files; every other caller calls unk_8017E22C.cpp's copy (five
  units improved). The original's arrangement is unknown; a second `#pragma interface` header
  that only those two files include gives it.
- The transform node `Class_8011BA24` (elem/mud/unk_80116DBC.h) derives directly from
  `Class_800FD498`, `Class_800FD1E0` (at 0x24, its vptr at 0x6C) and `Class_8011BA24_Base` (0x70):
  the original has no vtable for a class combining the first two (the draft's `Class_801109DC`),
  and the transform's destructor keeps its own vtable stores. The node virtual `fn_801109DC`
  returns `Class_8011BA24*`, and its users call the transform's methods as members
  (`fn_8011BB8C`, `fn_8011BBA8`, `fn_80116EF4`, `fn_80117044`); they include the header. The
  transform's saved state is `Struct_800FDADC` (elem/mud/unk_800FD99C.h; unk_80116DBC.cpp still
  defines its own copy).
- elem/mud/gamecube/memcard.cpp: the buffered card writer `Struct_8014F164` and reader
  `Struct_8014F3F8` are ordinary members (the original emits them all, in the deferred block):
  the writer's constructor, `fn_8014F1BC`, `fn_8014F1D4`, `fn_8014F27C`, `fn_8014F30C` and
  `fn_8014F330` are defined before `fn_8014D208` (which inlines them), then the flush
  `fn_8014F354` (the earlier helpers call it, `Class_8014D6AC::fn_v03` inlines its own direct
  call), then the reader's constructor, `fn_8014F454` and `fn_8014F488`. The constructors
  initialize the end pointers from the members (`unkC(unk8 + bufSize), unk10(unkC)`): out of
  line that folds away, inlined into a function with the object on the stack it reloads `unk8`.
  Every CARD result is a `switch` (`case 0: break;`, one `unk70 = N; break;` per error, cross-jumped
  to one store); in the file finder the match-and-push is the body of `case 0`, which puts the
  `return 12` default near the loop's end. The buffered read/write compute the available count
  and clamp a copy of it (`avail`, then `k = avail`). The save header's two names are an array
  (`unk10[2]`, a constructor loop of 2), and the save writer declares the writer object before
  the header. `fn_8014CCFC` (the file-name generator) hashes `n` and the time in an inline helper
  with its own MD5 context (the context's address is rematerialized as `addi r3, r1, 0x18`
  before every call, the inline frame's constant equivalence, while the digest's address sits in
  a register); its code matches, but the original calls it from `Class_8014CE30::fn_v03`, which
  ours inlines (72 insns, the limit is 88; nothing natural found that adds 16, and inlines with
  read-only parameters add none). The reader's `fn_8014DD54` is 91 insns only with a `void*`
  copy of its destination (`dst`); that keeps it out of line as in the original. Still
  materialized: the banner/icon texture test (`fn_8014D0E8_inline`), whose last comparison
  becomes a store-flag in ours (also with `if`/`return 1`) but is a branch in the original.
- elem/mud/platform.h: the collision surface `Struct_8012883C` has a `Vec` speed at 4 and a
  constructor from the flags that zeroes the rest (`unk198(0x8000)` in the platform's constructor,
  `unk198 = Struct_8012883C(0x8100)` in water's setter: a temporary and a word copy); its
  getter `fn_801282C4` matched with it.
- elem/mud/resourcemanager.cpp: the file set's `fn_8013EF8C`/`fn_8013EF94` (begin/end) are
  ordinary members defined after `fn_8013EF20` (the original calls them).
- elem/mud/unk_80116DBC.cpp: `fn_8011B99C` (a point through a matrix) is called, not inlined, by
  every caller, so it's an ordinary function defined after them; the original emits it among
  the header's inlines (after the puppet master's destructor), which this doesn't reproduce.
- elem/unk_8015AE30.cpp (debug drawing): the line vertices are built from initializer lists
  through a `Vec` constructor (`Struct_8015AED4_Vertex v[2] = {a, b};`). `fn_80166620` takes
  `const unsigned short*` indices and `const void*` vertices. Unmatched: `fn_8015AED4` is small
  enough for ours to inline into `fn_8015D568`.
- jackmain/unk_80004D5C.cpp defines the mover's constructor `Struct_80099B2C::Struct_80099B2C()`
  (first in its deferred block; other files call it). The mover's three hits are separate members
  (`unk84`, `unkD0`, `unk11C`, constructed one by one), not an array.
- elem/mud/gameshader.cpp is the material (`Class_801049C8`, `elem/mud/gameshader.h`): one TEV
  setup per description type (the `switch` in `fn_80103724`, case blocks in the original's
  order 1, 8, 9, 0/4, 6, 3, 24, 10/11, 18, 12-17, 23/25, 19-22). Its small members are ordinary
  functions defined first in the file (other files call them; its own setups inline them). The
  setups index their TEV operations with a stage variable (`int i = 0; ... i++`), test flag 0x10
  through an `int` inline of the description (except in `fn_80101684` and `fn_801024E4`, which
  test it directly), and the translucency helper `fn_80104A9C` sets the opaque bit in a nested
  `if`. Unmatched: `fn_80101D94` (its stage loop), `fn_801041B8`, the shadow functions.
- elem/mud/effectGraph.cpp: `Class_80156C58` has 4 unknown bytes after its cell list (`unk64`): the
  original's fields from `unk68` on are 4 bytes later than the draft had them (its constructor
  zeroes 0x68-0x70), and its size is 0xD8 (`new` in the original). Padding the node graph base or
  making the in-place vector hold 6 elements also moved them but broke other units.
- elem/mud/unk_80129D5C.cpp is the poly trail (`Class_80129D5C`, a renderable with a ring of
  segments `unk1E8`). Its constructor's defaults are width 0.5, `unk200` 0, `unk204` 1, both colors
  (1, 1, 1) and `unk220` 0.001 (the draft had other values: objdiff doesn't see constants). Its square
  roots are the math header's `frsqrte` inlines, its draw packs the colour as `floor(c * 256)` with a
  clamp (`Vec4` through a packing inline) and builds the vectors with `+`/`-` temporaries (local
  operators here), and `fn_801916B8` is defined after `fn_8012D414`, which it inlines (that is what
  emits the box helper `fn_80039DD0` first in the deferred block). The cell update `fn_8012B8D0` calls
  the cell graph's members (`Class_800FB764::fn_800FB868`/`fn_800FB7C0`) through the renderer
  pointer kept in a local; it is still deferred in ours (62 RTL insns, limit 80). Still far off:
  the draw (19%) and the segment interpolation `fn_8012A80C` (33%: the original calls the plane
  intersection twice and has 280 more instructions).
- elem/mud/unk_8010A5D0.cpp's page pad handler `fn_8010B454` hands a page's own handler a
  `Struct_8010B454_Pad` (time, stick x and y, choose, back, up, down: ints for the buttons), now
  the parameter of `Func_8010E56C`; elem/unk_80147104.cpp's float slider callback `fn_801486D8`
  reads it (0% to 99.8%), and it and `fn_801487A4` are in-class statics defined before the setter
  `fn_80148924`, which they therefore call (the slider's members are emitted in class order).
- elem/mud/platformnode.cpp's `Class_80129BB0::fn_v01`: cases 2 and 3 each end with their own
  `fn_80191558_inline2(this)` (68% to 99%).

- elem/mud/unk_8012E958.cpp is the animated model (`Class_8012FCD0`, its channels
  `Struct_8012EB44`). A channel's flags at 4 are a `std::bitset<128>` (the original's range check
  prints "bitset" and aborts): bit 0 draws the model, bit 1 the joints' links to their parents, then
  one bit per attachment point and one per joint (`fn_801338EC`, the debug draw, 96%). Its
  alpha and LOD (1 and 0) are function-scope variables: the original keeps them in saved FPRs for
  the whole loop (`fmr f1, f25`). The cell lookup `fn_8014A850` returns one cell id by value; the
  bounds update is `fn_80039DD0()` + `fn_8017EA60` + `-=`/`+=` of a `Vec(2, 2, 2)`, and the
  second placement calls the first (`fn_8012FDFC(pos, q, unk78)`). The new id is a `switch`
  on the last one (the default re-reads it). Still off: `.rodata` has the node graph's "NULL"
  after `bad_alloc` (sim.h and unk_800FDB24.h include nodegraph.h; the original file doesn't),
  and `fn_8012EC6C`'s cell list push keeps placement new's null test, which the original folds.
- Angle wraps (`fmodf(x - lo, hi - lo)`, `+= hi - lo` when negative, `+ lo`) go through
  `fn_80194800_inline7(x, -PI, PI)` (elem/bent/unk_80194800.h): every original computes `PI - -PI`
  at run time (two `fsubs` before each `fmodf`), which literals in the caller would fold. Used in
  aicombat.cpp, unk_8003F26C.cpp, unk_80065CA8.cpp, unk_8008DA04.cpp and soundchan.cpp. The
  turning helper `fn_8003F3B0` (unk_8003F26C.cpp) now matches 99%, but its RTL is 81 insns
  against a limit of 104, so it is still inlined into its later callers in that file, which the
  original calls out of line (nine calls); `fn_8003F4E4` (112) is over the limit as it should be.
  Most of those calls went through the AI controller's inlines `fn_80044144_inline`/`_inline2`
  (`unk28->unk134->unk120` as the rate; `_inline3` scales it): the original loads the rate after
  the rotation call and the direction, and a call inside a header inline stays a `bl` because
  `fn_8003F3B0`'s body isn't compiled yet. That took `Class_80043C38` from 32% to 78%,
  `Class_800453EC` from 27% to 80% and `Class_8004556C` from 34% to 64%, and helped behaviours in
  five more files. Calls with a constant rate or a field of the task (`unk30`), and the
  `fn_8003F4E4` calls of `Class_8004139C`/`Class_800418D8`/`Class_80044000`, are direct.
- jackmain/unk_8000E52C.cpp: the "turn towards the player" code in the updates was written out at
  each place, with the player in a local: the original loads the rate right before
  `fn_8003F3B0` and the time step right before `fn_800683D4`, which a helper with those as
  parameters doesn't give (they get evaluated first and kept in saved FPRs), and a helper reading
  the player global adds two loads per turn. `Class_8000F420`'s update went from 85% to 91%.
- `fn_vecops_inline3` (distance, jackmain/vecops.h) takes the differences into float locals: the
  originals never store an `a - b` vector, and the field differences are interleaved with the
  loads (58 functions in eight behaviour files improved, up to 8 points). unk_80006514.cpp's
  squared distance `fn_80006514_inline4` is the same without the square root.
  `Class_8000B5C0`'s update (unk_80006514.cpp) has a copy of `unk14++; return 0;` in each
  case (caseret), and case 2 tests `!= 5` first; 81% to 87%.
- jackmain/unk_8005AC14.cpp, the drone's update (`Class_8005E540`, 58% to 73%): one
  function-scope `Quat q` (at 0x8) that the turning cases assign (`q = fn_8003F4E4(...)`, a
  return temporary and a field copy), and case 2 passes it to `fn_800683D4` without ever
  setting it: the original reads the uninitialized local (no `fn_8014A354` call there). The
  velocity steps are `unk24 += unk30 * dt` and `Vec to = c->unk7C + unk24 * dt` (dt read
  again each time; `operator+=` is in jackmain/vecops.h now), and the landing message is
  `{2, c, hit.unk0, &hit.unk20}`, sent when `fn_80047740` hits. Later 73% to 81.8%: case 1's
  turn is `ai->fn_80044144_inline3(0.5f, ...)`, the landing message is a temporary built by its
  own constructor (`unk8(p)`, float copies; the movement controller's type 2 message with the
  same layout copies by assignment, which scores better in unk_80004D5C.cpp), and the knockback
  is `(p - c).fn_80194800_inline3() * 16.0f + Vec(0, 0, sqrt(800))`. The knockback message
  (`Struct_8000E52C_Push`, jackmain/unk_8000E4D0.h) copies its vector with initializers: it
  raised every unit that sends it.
- jackmain/unk_8005AC14.cpp, the slave driver guard (`Class_8005B3F0`, 68% to 92%): the
  original's tests are the other way round (the early exits first, written with `<`/`>`), case 4
  copies both positions into locals like case 3, its flattened direction is
  `Vec dir = r->fn_v01(0) - c->unk7C; dir.unk8 = 0.0f;`, the character's time step is
  `c->Class_80191558::unk8->unk18`, and every `break` had its own `unk14++; return 0;`.
- jackmain/unk_8005AC14.cpp, the drone's guard update (`Class_8005D1B4`, 79% to 88.6%): case 3
  reuses `dir` for the second vector (`dir = c->fn_8014A8DC(...) - c->unk7C;`, a word copy from
  the return temporary) and reads the speeds through `unkC`; case 4 tests `d < 2.5` first and
  then `d > 9.0f && fn_801941C0(0xFA) == 1`; case 9 assigns the two fist positions to earlier
  declared `Vec`s (word copies out of a reused temporary), compares the transformed points with
  `Vec::operator!=` (a materialized bool, elem/bent/unk_80194800.h), and tests
  `fn_800476E4(...) || distance < radius` without the flag.
- More of jackmain/unk_8005AC14.cpp (unit 86.6% to 92.5%): the gas plant's blink
  (`Class_8005D07C`, 67% to 99.4%, the rest are `.rodata` references) keeps its colours in `Vec4`s
  set through `Vec4::fn_80194800_inline8` (a field setter; a temporary gives a field copy) and
  assigns them whole to the animation's `unk5C`/`unk6C`, with `c1` set before `unk1C--`. The
  shockwave guard (`Class_8005C648`, 78% to 97%) computes `Vec d = p - c` at the top, never uses
  it, and later assigns `d = -(player - unkC->unk28->unk7C)` before normalizing it. The slave
  driver's blast (`Class_8005AFE8`, 84% to 93%) uses `unkC` throughout (no `ai` local) and builds
  its position as `Struct_80054FE8_At(c->fn_8014A8DC(...), fn_8014A850(c))`, the layout of
  `Struct_8006F56C` (the effect spawner's) and aicombat.cpp's `Struct_80037168_At`. The coin
  drop (`Class_8005AC14`) is a `switch`, and reads "coinHonor" with
  `fn_800FBE84_inline(key, 2)` into an `int`. `Class_8005F970` (80% to 94%) writes its flattened
  direction's z as `d[2] = 0.0f` and `d[2] = 0.2f` (`operator[]` stores through the vector's
  address register; three more sites in unk_8003F26C.cpp and unk_800A4E94.cpp improved, most
  others were the same). `Class_8005FE98` matches with `unkC` in place of the `ai` local.
- jackmain/unk_800A4E94.cpp (78.9% to 80.4%): the three-word messages `Struct_800A60B8_Cam`
  have a constructor and were sent as temporaries (`&Struct_800A60B8_Cam(0x1A, 0, 0)`; the
  landing one at `fn_800AD27C` stays a named local): `fn_800BEE6C` matches, `fn_800BED8C` 69% to
  96%, `fn_800ACB44`/`fn_800ACC48` 71% to 93%. The bow (`fn_800BA1D4`, 9% to 97%) tests
  `in->unk80_13 || in->unk80_14` around the whole body, handles `unk130 != 18 ||
  in->unk80_23` (the pad code) first, and its animation tests are an if/else chain that
  checks 0xC4 where the drawing state 0xC0 belongs, so the last branch (0xC4, the shot) can
  never run: a bug in the game, reproduced.
  Then to 82.6%: rotating the animation's move by `in->unkE0` goes through a `Vec`-returning
  inline (`move = fn_800A4E94_inline3(in->unkE0, move)`: the result is float-copied into a return
  temporary and word-copied back). `fn_800B8924` (36% to 93%) declares `move` before `turn`, keeps
  `to`/`below` as function-scope `Vec`s that both branches assign, handles `!a` first, writes
  `Vec foot = m.unk58; Vec bottom = foot - Vec(0, 0, 0.1f);`, and calls `fn_800BE458` in the
  `if (m.unk3C)` arm. The shuriken and arrow shots (`fn_800B8E58`/`fn_800B9650`, 55% to 90-92%)
  write the aiming code out in each (as an inline with the speed as a parameter, the speed sat in
  a saved FPR), copy the target point (`Vec(lbl_803BEB9C->unk88) - ...`), take the table entry
  as a pointer once, assign the bone position as `Vec(fn_800AD160(...).unk0)`, add the back-off
  with `+=`, and pass the gravity as a temporary `&Vec(...)`. The sword blade (`fn_800AF188`, 74%
  to 86%) returns early with its own copy of the last-frame stores, and its five sweeps keep 0.0
  and 0.125 in saved FPRs and reload the world tree each time: they went through an inline with
  the radii as parameters (`fn_800AF188_inline`; the class's own `fn_800BDE64` is defined later,
  so it can't be what was called). The bone record `Struct_800AD160` has a field-by-field
  `operator=` (the punches and kicks, `fn_800ADEE0`, 81% to 89%).
- The pickup constructor is `Class_8009B8BC(const Struct_8009DE14&, int*)`: unk_8000E52C.cpp,
  unk_8003F26C.cpp and unk_8005AC14.cpp declared it with an `int` (no score change, but a wrong
  symbol for linking). `build/matchkit/structscan.txt` lists 191 such callee mismatches.
- The sim object's first 0x58 bytes (`Struct_80149CAC`, elem/unk_80149CAC.h) have the layout of a
  bounding box tree leaf (`Class_8017DEF8`: two nodes, each a box built by an out-of-line
  `fn_80039DD0` and two cleared pointers at 0x20/0x24), which is what its constructor builds
  (66% to 99.7%). Deriving from `Class_8017DEF8` itself breaks the DOL: its `long long` key makes
  it 8-aligned, the sim object grows to 0x98 and every later field moves, so the header has a
  4-aligned stand-in with the same layout. How the original avoided the alignment is unknown.
- jackmain/aicombat.cpp, the splash task's update (`Class_8001C964`, 52% to 89.5%): the character
  is re-read from its reference `unk18` at every use (15 null-checked downcasts; a static helper
  `fn_8001C964_inline(this)`), the vectors built from its position before `fn_8001C858(c, "root")`
  are unused, `at` is a function-scope local assigned from the hit, the ray ends are call
  arguments (`p + Vec(0, 0, 2)`, `p - Vec(0, 0, 1)`), the matrix product goes through an inline
  returning `Mat` by value (`t = fn_8001C964_inline2(r, t)`: two block copies), and each cell list
  sits in its own block. Still off: each cell push keeps placement new's null test (the
  original's list constructor stores through the frame address, ours through a register; also in
  elem/mud/unk_8012E958.cpp's `fn_8012EC6C`).
- jackmain/unk_8000E52C.cpp's cop whip `fn_8000EBC8` (37% to 86%): the bone's position is fetched
  into an unused local first, the direction is `(p - c).fn_80194800_inline3()`, and each branch
  sends its own knockback (no shared tail); the messages are temporaries.
- elem/unk_8015AE30.cpp (the debug draws): a corner goes through `fn_8015C718_inline(m, v)` (a
  transform returning `Vec` by value: an out vector, then a copy) and the boxes read their
  corners through `const Vec&`s; the timed box (`fn_8015C718`, 29% to 92%) passes both
  transformed ends of each edge as temporaries, the plain one (`fn_8015AFBC`, 43% to 77%) builds
  its vertices with `Vertex(const Vec&)` in the array's initializer. The ellipsoid (`fn_8015B408`,
  47% to 58%) assigns each ring vertex a whole `Vertex(c + d * r, normal)` temporary
  (component-wise vector operators; the normal helper takes `d` by value).
  The line draw `fn_8015AED4` matches 99.7% but has 80 RTL insns against a limit of 88, so it is
  inlined into `fn_8015D568`'s loop (0%), which the original calls; same problem as
  `fn_8003F3B0` in jackmain/unk_8003F26C.cpp.
- jackmain/unk_800D63C0.cpp's text layout `fn_800D879C`: the width test measures inside the
  condition (`x + font->fn_801003C8(s.substr(0, lt).c_str()) < (float)width`: the comparison is
  materialized before the substring dies), and the tab stop is two statements (`x =
  ceilf(x / tab) * tab` or with `x + 1.0f`, tails cross-jumped) followed by `cur.unk28 +=
  (int)x`. Both match the original's code there but cost 0.3 points elsewhere for now; the icon
  handler's two erases still share more of their tails than in the original.
- Compiler flags of the gamecube/ files: elem/mud/gamecube/soundchan.cpp and
  elem/rancid/gamecube/rancid.cpp are `-O2` (only gains; rancid's small `fn_801696CC` sits in
  the middle of the file, not in a deferred block). memcard.cpp is `-O3` (at `-O2` it drops 11
  points), as are elem/unk_80145348.cpp (its STLport copies only match at `-O3`) and
  jackmain/ui.cpp; unk_8014FA34.cpp and streaming-lowlevel.cpp score the same either way.
- elem/mud/Renderer.cpp's draw list `fn_80133D28` is unrolled four times by hand (`n % 4` items
  first, then four per pass; `prev` is updated after the mask test): 29% to 98%, and it is no
  longer inlined into the frame draw `fn_80134530` (0% to 99.8%; the clear and fog calls take
  `const Vec4&`, the fog `(start, end, color)` when the end is positive). Unit 74% to 89%.
- jackmain/ui.cpp: the shadowed text draw `fn_800E2980` uses a screen-point `operator+` (`at +
  shadow + off`, the shadow a `(2, -2)` local, the black a temporary), 69% to 92%, which keeps it
  out of the stats draw `fn_800E2AD0` (0% to 99%): there each position is a named local declared
  right before its call (copied into the by-value argument), and the "name only" draw is shared
  by the not-done case and `villagers == -1`.
- jackmain/aicombat.cpp: the sound helpers `fn_80032958`/`fn_80032E4C` and the two after them
  write the "play unless the timer runs" body out (the name and the wait global are read where
  they are used, not as inline parameters): 0% to 90%. jackmain/unk_800A4E94.cpp's guard
  `fn_800ACEB0` tests "already guarding" first (0% to 86%).
- jackmain/unk_800A4E94.cpp's ray walk `fn_800A4E94` is a `do { if (!h || ...) break; ... }
  while (n <= 15);` (0% to 86%). elem/unk_80174594.cpp's bounds `fn_80174D4C` (0% to 82%) tests
  the node count first, takes min/max as ternaries (no reference temporaries) and sets the
  corners through a `(box, const Vec&, const Vec&)` helper (word copies, no box temporary).
- elem/mud/pcomponents.cpp's branching line emitter `Class_8012518C::fn_80121594` (48% to 92%):
  the smoothing section has three `Vec[3]` locals (points, out- and in-tangents: three empty
  3-element construct loops at the block start), all arithmetic is vector temporaries with word
  copies, the midpoint is a local of the loop body and of the tail (best-fit slot reuse puts it
  at 0x40 and 0xb8), the jitter range is a reference taken at the block start, the target
  transforms go through an inline returning `Vec` (out-parameter call + float copy), and `n > 1`
  is written twice (its compare stays in cr4, saved with `mfcr`).
- elem/mud/pcomponents.cpp's other components (the unit from 72% to 88%) were written the same
  way, with vector operators. The force fields and collisions `fn_v02` (45-62% to 95-97%):
  - `Vec c = fn_80121594_inline(m, pos)` transforms through an inline returning `Vec`;
  - `p->unk10 += ...` uses whole-vector `+=`;
  - a dot product inline; length squared is `Vec::fn_80194800_inline2`;
  - the plane is `Vec4(n, -dot(n, c))`, and the bounce is
    `p->unk10 = (p->unk10 - vn) * a + -vn * b` (one word copy).

  The vortex rotates the axis and the offsets through `fn_80195E54`, using a `Vec`-returning
  inline and the cross product of `fn_80120838`.

  Other changes:
  - The emitters' matrix lerp scales each row as a `Vec4`.
  - The emitters' per-axis jitter loops index `Vec::operator[]` (now in
    elem/bent/unk_80194800.h), which gives the counted loop with separate base registers.
  - The emitter tail is `Vec d = (p1 - p0) * k; b[i].unk10 += d`.
  - The concat is a `(Mat&, a, b)` helper: the matrix's address lives in a register.
  - The direction matrix `fn_80120838` (100%) builds its four `Vec4` rows in one call of a
    four-row helper.
  - The predicates are built as temporaries in the `remove_if` call.
  - The sphere test is `(p.unk0 - unk8).fn_80194800_inline2()`.
  - The Hermite emitter has `Vec A = -d + -d + t0 + t1; Vec B = d * 3.0f - (t0 + t0) - t1`.
  - The branch point is `Vec p = a + (b - a) * f` before `Vec d = b - a`, with an axis-angle
    `Quat` inline.
- elem/bent/unk_80187000.cpp's interpreter: the value stack is `float stack[32]` (the frame).
- More vector-operator rewrites (the scan in CLAUDE.md, "Runs of `stfs`..."):
  - elem/bent/unk_8017E22C.cpp:
    - The OBB/box test `fn_8017FBE4` (45% to 70%): each row is read as a
      `unk0.fn_80194CF0_inline2(i)` `Vec4` by value, once per use. The 3x3 |R| is a local `Mat`.
    - Each cross-axis test computes its `fabs(...)` into a float before the `if`. With the
      `Vec4` temporaries in the condition, its cleanup point materializes the compare.
    - Its bounds are written `(e terms) + (x terms)`.
    - `d = (const Vec&)row(3) - (e + b.unk0)` makes the centre a temporary.
    - The corner `fn_80180468` is vector arithmetic on `Vec4` row copies. The box transform
      `fn_8017EBC0` passes `Class_80039DD0(lo + e, hi + e)` temporaries.
  - elem/mud/platform.cpp's velocity and collision virtuals (9-63% to 65-96%) use
    `Vec`-returning transform and rotate inlines, defined before `fn_8014A8A4`.
  - elem/mud/cellportalgraph.cpp's portal test `fn_800F8FC0` (85%): the side test is
    `!(da < 0.0f) != (db < 0.0f)` (both materialized), the cell is `da < 0.0f ? unk16C :
    unk170`, the edge loop indexes one `const Vec* pts = unk98.unk4` and computes
    `Vec c = cross(v - pts[j], n)` before `dot(p - v, c)`. Open: the original frees the crossing
    point's temporaries before the loop (its `c` and edge reuse them). It also uses the by-value plane
    distance, `a + (b - a) * s`, and per edge `dot(p - v, cross(v - u, n))`.
  - game/unk_800F0768.cpp (several functions to 76-99.9%): the joint box helpers use
    `Vec(*(const Vec*)&unk4.unk0[4]) * s`. The sphere hit `fn_800F3BB4` writes into a
    `{Vec, Vec, float, float}` result.
  - elem/mud/gamecube/soundchan.cpp's sound list display `fn_80151240` (41% to 72%): the names
    go through the text cursor (`Struct_801564CC`, `fn_801564CC`/`fn_801568EC`), and the list is
    walked with an iterator that has a user copy constructor and an int `!=`
    (`Class_80182020_It`, local for now: circular.h has none). `fn_8015DA50` takes a
    `const Vec4&`.
- elem/mud/unk_80156398.cpp (the text cursor, 87% to 95%):
  - the newline is `c.unk4 -= c.unk1C * h; c.unk10 = c.unk4;`;
  - the advance is `c.unk10 = c.unk4 + c.unk28 * x`;
  - the glyph loops are `p += right * w`.

  `fn_80156398`, `fn_801568EC`, `fn_801569D8` and `fn_80156B04` match 100%.
- elem/mud/Renderer.cpp's constructor (20% to 99.6%) initializes every scalar in the member
  initializer list (so the four `vector`s, declared last, are constructed last), with only the fog
  end assigned in the body. The clear colour `unk20` is a `Vec4`.
- elem/unk_801435C8.h: the envelope `Struct_801452DC` has a field-by-field copy constructor (its
  getter returns float copies).
- The debug boxes' colour argument is `const Vec4&` (`fn_8015AFBC`): the white is a
  `Vec4(1, 1, 1, 1)` temporary in the call (two pcomponents `fn_v01`s to 99.8%), and
  elem/mud/unk_8011FDF4.cpp's marker draws `unk80 -/+ Vec(0.05f, ...)` and `unk80 + Vec(...)`.
- jackmain/JackArmor.cpp's `fn_800893AC` (75% to 97%) resets the hair's rows with
  `fn_80194CF0_inline3(i, lbl_8038AE7C.fn_80194CF0_inline2(i))`. Its opposite `fn_80088D94`
  (50% to 92%) scales the rows through `Mat::operator[]` (row pointers), assigns the last row
  `*(Vec4*)b->unk0[3] = Vec4(0, 0, 0, 1)`, and has the 0.0 inside the inline (as a parameter it
  sat in a saved FPR across the bone lookups).
- jackmain/pickup.cpp: the pickup's flight (`Class_8009D984::fn_801916B8`, 66% to 78%) reads the
  player as `lbl_803C020C->playerCritter` at every use (no local; `playerThing` was wrong) and
  accelerates with `unk30 += unk4C * dt`. aicombat.cpp's Mad Jack projectile (`Class_80030A2C`)
  is the same homing code. `x = a + x` on a vector was `x += a` in two more places.
- jackmain/ui.cpp's HUD draw `fn_800E2D44` (79% to 91%): each element's slide-in offset comes
  from a `Struct_80078F5C`-returning inline (`fn_800E2D44_inline`: built in place for the first
  `off`, a temporary plus word copy for the later assignments), the position is a block-scoped
  `Struct_80078F5C at(base + off)`, the alpha is a plain if/else (`lbl_803BEE9C ? a : 1`), and the
  FPS colour is set with `Vec4::fn_80194800_inline8` in each arm of `if (fps < 59.0f)`. The fades'
  maximum is a `cror`/`bso` in the original that no form gives (ours makes `fsel` or `bns`).
- jackmain/unk_800D63C0.cpp: the image loader `fn_800D6688` (33% to 94%) loops as
  `while (1) { ...; if (tex) { push; i++; } else { break; } }` (a `for (;;)` with an early
  `break` lays the loop out differently), and its rectangle `unk44`/`unk4C` is two
  `Struct_80078F5C`s assigned from temporaries. The file's own plain `Struct_80078F5C` is gone; it
  uses jackmain/unk_80078F5C.h's (with the copy constructor), which also raised its text template
  copies and `fn_800D838C`.
- jackmain/pignodes.cpp: the spawn point getters use a `Vec`-returning transform inline (`-=`
  from jackmain/vecops.h), and `Struct_8009F438` (game/unk_800ECB38.h) has a `(Vec, int)`
  constructor.
- jackmain/ui.cpp: the HUD layout fields `unk218`-`unk29C` are twenty `Struct_80078F5C` pairs,
  assigned from `Struct_80078F5C(x, y)` temporaries and moved with `+=` (now in
  jackmain/unk_80078F5C.h). The setup's computed positions go through float locals
  (`x + 117.0f`, `cy - 2.0f * dy`). That took `fn_800E1240` from 40% to 75% and `fn_800E57E8`
  from 51% to 89%.
- The hit message `Struct_80006514_Msg` (jackmain/unk_8000E4D0.h) initializes its members in
  the initializer list: its position is a float copy. This raised 8 units. The aicombat,
  unk_80006514 and unk_8004EAC4 hit handlers keep `Vec pos = c->unk288->fn_80087250(a).unk0;`,
  which is unused but in the original. Their one-use messages are temporaries
  (`o->fn_8014A464(&Struct_80006514_Msg(...))`): the original loads the vtable before the
  arguments. unk_8000E52C.cpp's one stays named.
- The rez/derez settings init (`Struct_8000CF3C::fn_8000CF3C` and its copies in unk_8000E52C.cpp
  and unk_8003F26C.cpp, 39% to 61%) assigns the texture through a self-relative pointer class:
  - a constructor from `const char*` stores the offset, or 1 for null;
  - its `operator=` goes through the source's absolute pointer.

  The two float pairs at 0x8C/0x94 are a chained assignment of one temporary. The vectors'
  temporaries are still filled through a pointer where the original stores them directly.
  The struct's layout from 0x14 is the shader description `Struct_8013F730`
  (jackmain/unk_80065CA8.cpp), with its first texture layer `Struct_8013FFBC` at 0x6C and the
  pointer class `Struct_8013FFBC_Ptr`. The four inits (these three and
  `Class_800683D4::fn_80069340`'s, 43%) are probably one shared default initializer of that type.
  Not done yet.
- elem/unk_801697F4.cpp's orthographic setup `fn_80169BA0` (38% to 64%): two planes are set,
  the count is set to 2, and four are appended. The original's literals differ from the draft's
  (a `(1, 0, 0, -l)` normal, not `(-1, ...)`; objdiff doesn't compare constant values). The
  original reloads the count after the first plane store, which ours folds.
- jackmain/unk_8003F26C.cpp: `fn_8003F3B0` forced out of line (dead locals as an experiment)
  takes the unit from 80.4% to 83.6%, so the original's version is over the RTL limit. A clamp
  helper, `Quat q; q = from;`, an if/else `*done` and a shared turning inline all fall short.
- jackmain/unk_800034C0.cpp (the player's interaction task): the six small members
  (`fn_80004BB4`..`fn_80004CCC`, the message senders and the point setter) are ordinary
  functions defined in the .cpp before the update `fn_801916B8`, which inlines them (as in-class
  inlines they are compiled at the end of the file and stay calls); no other unit uses them. The
  update's cases are in order 0-5, the stick and button are zeroed with a chained assignment, and
  the button's `0 < pad->unk18[0]` is materialized first. Each failure path of cases 2-4 is
  written out with its own `unk28 = 0` (the `operator=(T*)` form: every unlink keeps its
  `li rN, 0` + `cmpwi` test) and `unk18 = ...; break;`, the success path last; case 4 tests
  `button != 0.0f` first. The original cross-jumps only the shared `unk18 = 0`/`unk18 = 1`
  tails (62.8% to 83%).
- elem/mud/unk_80153C68.cpp's `Class_80154CFC::fn_80153D40` (plays the current line): the line
  index is clamped with `std::max(0, i)` then `std::min(7, i)`. Every function of the unit
  matches; the node's stream read is a file-local copy of nodegraph.cpp's reader that returns
  the count. It doesn't link yet: it holds the first copies of STLport's `rfind` and `search`,
  which the fixup leaves file-local, so unk_80155148.cpp's references are undefined.
- elem/mud/unk_80129D5C.cpp's ribbon interpolation `fn_8012A80C` (33% to 88%): the lerp is an inline
  written with vector operators (its temporaries are part of its frame, so each call takes new
  slots), the projected ends are two `Vec[2]` locals, each bisector plane is built by an inline
  that computes the midpoint first, normalizes with `Vec::fn_80194800_inline3` and writes the
  normal field by field (like `fn_8018D3E4`). When `fn_8018D4F8` finds no line it nudges the
  second points sideways and calls it again with the same, unchanged planes (a bug in the game,
  reproduced). Both ends are written out with named locals (`s = u * len - r` through an inline
  whose `u` argument is a temporary, then `lin`, then `out = lin + s`). `fn_8018D4F8` takes
  `unk_8018D264.cpp`'s own vector class, so the call casts to a forward-declared
  `Class_8018D264_Vec`.
- The rest of elem/mud/unk_80129D5C.cpp (unit 72.9% to 92.6%; `fn_801916B8` and `fn_8012D414` match):
  - A trail point's two ends are `Vec unk0[2]`. Its implicit constructor and copy are the empty
    and float-copy loops over `li 1` in the add-point code. The two-point values of the
    subdivision (`cur`, `last`, `p`) are `Vec[2]` arrays as well. `cur` and `last` are
    aggregate-initialized, so they get no construction loop. `fn_8012A80C` therefore takes
    `const Vec*` (symbol renamed).
  - The ring has methods that the original's code shows through a pointer register:
    - count, `back()` (`(unk4 + unk8 - 1) & mask`), an unmasked `front()` (`unk0[unk4]`) and a
      pop;
    - a grow-and-push-front. The grow test is an early `return 1`. It copies with two
      `std::uninitialized_copy` segments when the ring wraps, then runs an empty destroy loop and
      frees the old storage.
    - The trim's first loop decrements `unk8` directly; the age loop uses the pop.
  - Add-point's distance is `fn_80194800_inline6(x*x + y*y + z*z)` (the `frsqrte`/`fsel` root), not
    `sqrtf`.
  - The draw `fn_80133920` (19.5% to 81%):
    - A separate vertex index `j = count*2 - 2` steps by 2. With `&verts[i*2]`, GCSE turns `i--`
      into a copy of the previous point's `i - 1`, and `i` stops being an induction variable.
    - The index clamps are `if` statements.
    - The colour is computed in its own `{}` block with `Vec4(const Vec&, float)`. The byte clamp
      compares from a register (`r = 0xFF; if (r > i) r = i;`).
    - The camera-facing branch takes the half width from the old `across` before replacing it.
    - The normal is normalized in place.
    - The draw descriptor's `unk2` is 5, and the flag is the renderable's `fn_80133748()`.
  - Subdivision `fn_8012B4C8` (61% to 97.5%):
    - `now` is computed before the box copy, so the timer pointer is read again after it.
    - The count is clamped by an inline that returns the value (`n = fn(n, unk239)`), so the
      original copies the result back into `n`.
    - `t0` is read before `last`.
  - The constructor (69% to 94%) initializes everything up to the shader member in its
    member-initializer list. Both it and the update reschedule without the "already linked" test
    (a file-local copy of platformnode.cpp's helper). The index vector is set up with `resize(0xF0)`.
  - The cell lists' end is `Class_80107BB0_Vec::fn_80107BB0_inline5()`. The vector's
    `operator=` reads the source's end once. No function in the 83 units that use the header got
    worse; many cell overrides went up, and effectnode.cpp's `fn_v02` reached 100%.
- elem/unk_8016CF20.cpp (terrain collision, 58.9% to 92.3%):
  - Each chunk's vertices and triangles are self-relative `{count, offset}` tables (at 0x14 and
    0x1c), read through a method of the table (`addi rN, chunk, 0x1c; lwz 4(rN)`). The origin is
    `short unkE[3]`.
  - `fn_8016CF20` (the triangle range along x) is `static`: the static initializer is keyed to
    `fn_8016D080`. It is out of line in the original, so it is not inlinable. Ours reaches that
    through a quantizing inline that indexes the point and the origin through accessors with an
    `int` axis argument (the original indexes with a register holding 0). Without those layers it
    is inlined into the three queries and each loses about 100 instructions.
  - The box and sweep queries build their triangle in place from the three transforms, with no
    construction loop: `Vec w[3] = {...}`, through a vertex-to-`Vec` inline. The sweep query passes
    it to `fn_80189508` as a `Struct_80187B8C`. The vertical ray default-constructs its
    triangle and assigns the vertices (the `mtctr 3` loop).
  - The triangle-box tests are `!(w0 < min && w1 < min && w2 < min)` per axis (plain `bge`/`ble`,
    no `cror`).
  - The normal is one expression, `cross(w[1] - w[0], w[2] - w[0]).fn_80194800_inline3()`. The
    slots come out as result, cross product, then the two edges.
  - The sweep query:
    - starts with `from == to` (`Vec::operator==`, materialized);
    - sets the box from two named corner `Vec`s;
    - its float min/max are by value. They are still unmatched: the original branches with
      `cror`/`bso`, ours with `bns`, and `if (!(r <= b))` becomes `fsel`.
- elem/bent/unk_80187B50.cpp (intersection tests, 53.6% to 88.4%, then 91%):
  - The moving-sphere tests `fn_80189358` (99.6%) and `fn_80188E88` (91%) declare
    `Vec m = a0 - b0` after `a = dot(v, v)`: the original's `a1 - a0` temporary keeps its stores
    because `m` reuses its slot only after the loads of `v`. In `fn_80188E88` the contact normal
    goes straight into `out->unkC` (no named `n`, its slot is reused), and the touching branch
    stores `out->unk0` before the distance. Open there: the second branch's `a1 - a0` slot
    (0x48 in the original, where the outer-first rule would put the product).
  - `fn_8018A1D8` and `fn_8018A250` (sphere and unit-cylinder first hit) are small deferred
    functions defined before the capsule test, in that order: the capsule `fn_80188AC8` (62% to
    94%) inlines `fn_8018A250` (the materialized 0/1, with `tt = t[0]` set inside). The cylinder
    hit keeps its times and heights in one `float t[4]` (`t`, `t + 2`): two 8-byte `float[2]`
    arrays are DImode, get their slots only after optimization (above everything, 0x88), while
    the 16-byte array gets the expansion-time slot at 0x48 that the original shows. The capsule
    starts with `if (h <= 0.0f) return fn_80188E88(...)`, passes the axis as a temporary
    `Vec(0.0f, 0.0f, h + h)`, builds the hit's normal as `Vec n = b0 - p; n.unk8 = 0.0f;` (the
    original folds `n.z * n.z`), and its fallbacks are `if (!fn_80188E88(..., a0 + rel, base,
    base, out)) { Vec top(...); return fn_80188E88(..., a0 + rel, top, top, out) != 0; } return
    1;` (the `return 1` block comes last). Still open: our second fallback's `a0 + rel` lands at
    0x48, not 0x38 (the axis temporary's slot).
  - `fn_80189508` (80%): the original's slots point to a named `w = o - v[0]` (0x18, reused by
    the "already touching" test), a plain nested test there with `st` in the inner block (0x28),
    and the `t` clamp as an inline's early return (`bso` select reusing the `t >= 0` compare).
    Each of those alone lowered the score, so the draft is unchanged.
  - The tests are written as early returns (`if (det <= eps) return 0;`, `if (u < 0.0f || u > 1.0f)
    return 0;`), and the out-parameter pairs are stored `[0]` then `[1]` (they come out reversed).
  - `x * 2.0f` is folded to `x + x` (fold-const.c), so `a = 2.0f * dot` gives the original's
    separate `fadds` register, which `a = dot; a = a + a;` doesn't. Square roots use the header's
    `fn_80194800_inline6`; the file's own copy (with the `0.5f` product after the Newton step) is gone.
  - Point-triangle distance `fn_80187F40` (100%): the region is the sign bits of `s + t - det`,
    `s - 0` and `t - 0`, each taken through a 2-argument inline that stores the difference to the
    stack and shifts the word (three slots, `srwi`/`rlwinm`). The cases are 7, 3, 5, 1, `2/6`, 4, 0.
    Each leaf assigns `s` and `t`, stores them through a `void` inline, and returns its own
    `fabs(...)` (the stores come before the distance). `tmp0`, `tmp1`, `numer` and `denom` are
    function-scope variables shared by the cases (one register each across them). The three edge
    vectors are declared first, then assigned through a temporary (`diff` gets the first slot).
  - The box against a plane (`fn_80188878`, `fn_80188960`) takes a `const Class_80039DD0&` (now
    in symbols.txt and in jackmain/unk_800034C0.cpp's declaration). The corners are copied with
    the box's accessors (`Vec lo(box.fn_80039DD0_inline2())`), which is what lets the original load
    all six floats before storing any; the signed distance is an inline that builds the normal as
    a temporary (rebuilt for each test). Still open: the original stores the last component of
    the chosen corner through `&p` after copying `&p` into a second register (`mr r11, r9`).
  - Two moving spheres `fn_80188E88` (19% to 78%): the overlap case comes first
    (`c < rr * rr && b <= 0.0f`), and `v` is declared before `m` (`m` reuses `v`'s temporary
    slot). The fallback normal is set with `fn_80194800_inline4` (the stores go through
    `out + 0xC`). The frame is still bigger (0xE0 against 0xC8). The original's slots say the
    contact normal is a statement temporary (`out->unkC = (pa - pb).fn_80194800_inline3();`),
    but that scores 0.4 lower, so the draft keeps a named `n`.
- elem/rancid/gamecube/rancid.cpp's CPU environment mapping `fn_80167B30` (52% to 66%; the unit
  66% to 70%):
  - It is written with vector operators. A two-float `Class_80167B30_Vec2` with a user copy
    constructor (word copies) holds the texture coordinates.
  - The water parameters are two matrices: `lbl_8037F4B4` and `lbl_8037F4F4`, 0x40 each. They
    are merged in symbols.txt, as elem/unk_801605F4.cpp writes them. Their rows are read as
    `Vec2`s.
  - The format is a `switch` with cases 0, 1 and an empty 2 (the tree tests 1 first).
  - `mvp = model * F0 * B0` uses an inline `Mat` product (a local `r`, then a copy).
  - `fn_80195D10` writes the model matrix's own row 3.
  - The camera rows are `Vec` copies.
  - The per-vertex inline does these in place:
    - the slope through a `Vec2&` into the normal (each `*=` goes through memory), normalized
      as `g *= s; n.z = s`;
    - `c.w = 1 / c.w`;
    - `(Vec&)col = delta * a + white`.
  - The reflection is `-(n * (2 * dot) - d)`.
  - The original's slot reuse fits a class hierarchy (a `Vec2` base of `Vec`, `Vec` of
    `Vec4`): `dir * k` is a 16-byte temporary that `d` reuses, though only its x and y are
    computed.
  - `delta` is assigned, not initialized. A declaration's initializer keeps the temporaries
    whose address it takes (`preserve_temp_slots (NULL_RTX)` in `expand_decl_init`); an
    assignment frees them (+1).
  - The colour byte is `if (i > 0) { int r = 0xFF; if (i < r) r = i; return r; } return 0;`.
  - Still open: the first expanded case's locals sit 0x60 higher than the original's. The
    product's inline frame (0x40) and 0x20 from `delta`'s operator stay allocated until the
    first loop is done. Probably RTL_EXPR slots, which neither `free_temp_slots` nor a block
    end frees.
- game/unk_800F0768.cpp's pose reset `fn_800F1EB0` matches with the joint and mesh counts read through
  the class's own accessors (`fn_800F5360`, `fn_800F536C`, loaded once into locals), which also
  raised its callers `fn_800F1F80`/`fn_800F2A58`. The original calls it out of line, so it had at
  least 72 RTL insns; ours has 69 and is still inlined. A pose `operator=` or a copy inline gets
  there but changes the copy loops' code.
- game/unk_800F0768.cpp's channel blend in `fn_800F1F80` (50% to 68%): a 12-float pose holds a
  `Quat` (0x0), a scale `Vec` (0x10), the weight (0x1C) and a position `Vec4` (0x20). The blend
  copies them into `Vec4`/`Vec`/`Quat` locals, lerps with operators (`p = ap + (p - ap) * f`),
  slerps the rotation, and assigns the three back whole. The weight is clamped through an
  early-return max inline (the `cror`/`bso` select).
- jackmain/unk_800A4E94.cpp, more structure:
  - `fn_800B40AC`: cases 0x14 and 0x15 swapped back. The shrine case's inner test is a `switch`
    on 0xDF, 0xE0, 0xE1. The Mad Jack fader colours are `Vec4(scaled)` copies passed per call.
    `fn_800B3C94` passes its zero vector as a temporary, which keeps it out of line as in the
    original.
  - `fn_800A84F4`: each direction's sweep test is one inline (it returns the raw hit too), and
    the debug draw is a second inline the caller runs after acting on the result. The stick
    comes in as a `Class_801991F8` copy.
  - `fn_800B1BE4`: the updraft is the `if` branch. `want` is built once before the test and
    reassigned in the updraft.
- jackmain/unk_800C9BB4.cpp: cases 0x25 and 0x26 were separate cases with identical bodies.
  `fn_8014FE60`/`fn_8014FEA8` (elem/mud/gamecube/unk_8014FA34.cpp) take the movie
  (`const Struct_8014FBB8*`); ui.cpp passes its local. The original's success path loads the
  next state into `r10` and jumps to a tail shared by all movie cases (the scale stored as one
  two-float struct). A `next` parameter on the start inline merges too much, so the draft
  keeps the caller's store.
- elem/unk_801697F4.cpp's lights (`fn_8016A194`, 47% to 82%): the channel colours and control
  go through the same GX shadow-cache inlines as elem/unk_801605F4.cpp (copied into the file
  for now; in the original they were in a shared header). The light colour is a byte conversion
  of a by-value `Vec4` built from a product temporary. The light position is a transform inline
  returning `Vec` by value, assigned to a named local. The ambient total is scaled in all four
  components, then x, y and z are offset and w is set to 1.
- elem/mud/unk_80116DBC.cpp's particle nodes: parameter triples are copied as whole `Vec`s
  (`= *(const Vec*)&unk8[6]`, word copies) and ranges as `Struct_80124E80_Range`. The emitter's
  last parameter is the float `unk110`, not `unk10C`. Its `find` copy at `8011ADC4` is reproduced
  by an unused inline over a `vector<Class_80139D7C*>`; the element type is a guess, since any
  4-byte element gives the same code.
- elem/mud/cellportalgraph.cpp: the zone's destructor is out of line (`800FB40C`), which makes
  the graph's destructor match. The portals (`Class_800FB5C8`) are 0x1B0 bytes (`delete[]`
  steps by it); the last 4 bytes are an unknown `unk1AC`.
  The plane `Struct_8018D264` (`elem/mud/unk_800F9224.h`) has a field-by-field `operator=`: the
  polygon's implicit assignment then copies its points as words in a counted loop and the plane
  as floats (the clip `fn_800F85D0` 62% to 91%, `fn_800F8230` 48% to 91%). The clip keeps the
  point count in the result (`r.unk4[r.unk0++] = ...`). The zone walks its entries with the list
  iterator `Class_80182020_It` (now in `elem/bent/circular.h`) and re-reads `it.unk0` for each
  use (`fn_800F945C` 100%). The zone name is a `Class_8008D2AC<0x50>` assigned from a
  `const char*` (the template's `operator=`; `fn_800FB70C` 100%). The polygon distance's square
  root is `x * fn_80194800_inline(x)` + `fsel`, and its loop leaves with `d = e; break;`.
- The TEV setup's flags word (`Class_801641F0::unkC`, `elem/unk_801641F0.h`) is a union with
  1-bit fields (`unkC_f.bN`, N the bit number). The original writes it bit by bit: the depth
  compare (b4-b7), cull (b16-b19) and top byte (b24-b31) groups are cleared one bit at a time and
  then one bit is set, which combine turns into `rlwinm` clears and `ori`/`oris` (a multi-bit
  field set to a constant gives `rlwimi` instead). The constructor still stores the whole word.
  Converted: gameshader.cpp, cellportalgraph.cpp's portal fog, unk_8015DA50.cpp,
  unk_800F0768.cpp, unk_8015AE30.cpp, unk_8015FB00.cpp. unk_8013864C.cpp has its own copy of the
  struct and still uses masks.
- jackmain/game.cpp: the save screen `fn_8007D13C` builds both names as `Class_8008D2AC<0x104>`
  (the base name from its `const char*` constructor), uses boxes (-128, -64, 256, 128) and
  (-32, 70, 64, 64), and is `while (!flag) { n++; r = ...; if (!flag) switch (r) {...} }` with
  `int r` (case 14 draws, 3-8, 10-13 and 15 set the flag); its `n % 4 == 0` is not folded to an
  `andi.` in the original (unexplained). `fn_8008165C` starts with an unused
  `Class_8008D2AC<0x104>` (only its constructor's store is left). The save writer's
  questions (0x11, 0x13) are five words `{type, 0, 0, &a, &b}` and the second pair of answers
  starts at 0; its hash map loops initialize the iterator in the `for`. The loader's messages
  (0x12, 0x14, 0x2C) go through constructors.
- jackmain/unk_8008DA04.cpp: the reticle's target search keeps its heading quaternion in a named
  local, skips with `continue` on plain `>` tests, updates the best value before the target and
  computes the pitch's bone angle first (`r = fn_800FCCB4(d); r = wrap(fn_800FCD0C(unk78) - r)`).
  The reticle update transforms through a `Vec`-returning inline, sums the bone rows as
  `sum += Vec((const Vec&)row)`, clamps the size with a `(x, lo, hi)` inline and builds the
  offset from the bounds' size vector (`off *= height`).
- jackmain/unk_80086B44.cpp's bone sweep passes copies of both endpoints made after the hit
  record (`Vec a = last; Vec b = cur;`); jackmain/unk_800A4E94.cpp's two sword effects assign
  the final matrix (`Mat m; m = r * s * t;`, an extra block copy) and build the cell list after
  `fn_8014A850`. That declaration order also holds in unk_8008A768.cpp, unk_8003F26C.cpp and
  unk_80065CA8.cpp's `fn_800696B0`; most other sites keep the list first.
- jackmain/unk_80065CA8.cpp: the character's sphere test against a box (`fn_8014A8AC`) writes a
  `Struct_80149624_Hit` (point, normal, `unk20 = Struct_80149624_Mat(0x8011)`, a temporary
  copied as words; the material got a flags constructor next to the default one, which a
  default argument would have changed elsewhere). Its points go through a `Vec`-returning
  transform inline, the retry offset is `Vec(row 2) * ((height - 1) * r)`, the two retries are
  one `if (!a && !b) return 0;` (materialized: the condition has temporaries) and the normal is
  `((min + max) * 0.5f - pos).fn_80194800_inline3()`. Its bounds update `fn_v21` grows the box
  through an inline taking the box by reference (`unk0 -= e; unkC += e;`) and builds the
  sphere-free bounds as `Class_80039DD0(p - e, p + e)` and `unk164.unk0 = p - ge`.
- elem/mud/unk_8011FDF4.cpp's `fn_801202C0` is `p.unk0 = transform(m, p.unk0); p.unk10 =
  rotate(m, p.unk10);` through `Vec`-returning inlines (100%).
- elem/mud/unk_800FC630.cpp (95%): the half-way inline declares its result `Quat d;` first
  (set with the setter) and copies `b = up` before normalizing `a`; the look-at passes its roll
  0.0f through an inline `(dir, roll)` wrapper around `fn_800FC630`, which keeps the constant in
  a saved FPR for the later normalize compares (97.7%). `fn_800FC630` is called, not inlined,
  in the original: writing the half angles in each `sinf`/`cosf` argument
  (`Quat qh(0, 0, sinf(heading * 0.5f), cosf(heading * 0.5f))`) is enough RTL to keep it out of
  line (`fn_800FCBB8` 0% to 100%). Its quaternions are still filled through `this` registers
  (frame-relative stores in the original).
- elem/unk_8016F504.cpp: the scale/rotate pivot transform is vector operators (`sp = -pivot`,
  `a = pivot + translation - rotatePivot`, then the row-3 `+=` inline with `a` and later
  `b + t`; 100%) with an
  argument copy `Vec(r)` for the Euler rotation; the quaternion joint (`fn_8016F6C4`) also takes
  `Vec(r)`, divides `Vec(1, 1, 1) / parentScale` and sets the row with the setter. The original
  `fn_8016F6C4` is too big to inline (98 RTL insns here against 112), so `fn_80170504` calls it;
  ours inlines it (0%). Its division reads the `Vec(1, 1, 1)` temporary back from memory, as a
  member through `this` would; unresolved.
- jackmain/unk_8003F26C.cpp's `Class_8004139C` (follow the player) keeps `Vec p = player->unk7C;
  Vec t = unk14; t += p;`, scopes the hit record inside the animation test, subtracts 1.75 as a
  double for the sweep start, tests `!(l > unk24)` and fetches the current orientation before the
  turn rate.
- jackmain/unk_8000E52C.cpp: the projectile launchers' muzzle helpers index with `const int&`
  (the original reloads `unk24` at every access), copy the velocity by value into the fire
  helper, and build flattened copies of the muzzle and player positions plus an unused
  `(0, horizontal distance, height difference)` vector whose stores are left (in `Class_80017BF0`
  the same slot is the aim offset passed to `fn_8014A8DC`). The circling task's center is a `Vec`
  at 0x1C (`off = pos - center`, `d += center`, velocity z cleared), copied whole by its creator,
  which also zeroes `unk28`.
- jackmain/aicombat.cpp: the minion projectile's constructor is `inline` (over the size limit,
  but emitted out of line since the file emits the class's vtable, and inlined into the
  spawner); its position and cell are one member struct `Struct_80037168_At(p, cell)` at 0x40,
  which is why `fn_8014A850` runs between the velocity and position stores. The spawner passes
  `Vec(at), Vec(v), Vec(g)` copies (filled after the allocation) and switches on its step.
  The Mad Jack machine's force field update scales the saved rows as `Vec4` products
  (`row(0) * k * unk20`, `row(i) * k`) through the row setter; its show/hide helpers
  `fn_8003F208`/`fn_8003F224` are ordinary members defined at the end of the file (the last
  deferred functions in the original, so the update calls them).
- jackmain/unk_8004EAC4.cpp's turret (`Class_80052CB8`) has separate cases 2 (turn, then step
  3) and 5 (turn, then fire), in source order 0-7; its vectors are `p->unk7C - m` and the
  flattened `p->unk7C - c->unk7C`. Still short of a 0x1C-byte block of locals.
- game/unk_800EE050.cpp: the item constructors and `fn_800EFE54` are ordinary functions
  defined right after their classes (deferred, global, inlined into the menu builders).
- jackmain/unk_800A0344.cpp includes `elem/unk_nodealloc.h` (its `__node_alloc` pair).
- Still unexplained: what instantiates `map<std::string, Class_800D63C0*>::_M_erase` in
  jackmain/unk_8008B878.cpp, unk_800A4E94.cpp, unk_80065CA8.cpp and unk_8004A994.cpp. All of
  them have the copy in the original; including jackmain/unk_800D46E4.h isn't enough, and no
  draft emits it, game.cpp included. jackmain/JackArmor.cpp has one too (`800897C8`, renamed to
  the `$local` copy name). A real function calling `unk1C.clear()` does instantiate it, but after
  the static initializer (deferred or not); the original's sits before it, next to the
  `__node_alloc` pair, which is where parse-time instantiations land. Deleting a
  `Class_800D46E4` or calling its destructor from an unused inline doesn't instantiate it.
- jackmain/unk_8006F964.cpp (the free-flying debug camera, `fn_8006F964` 68.6% to 84.8%): the
  axis-angle rotation is game.cpp's `fn_8007F538_inline` shape (a named `Quat` written through
  `Quat& r = q` with the two setters, `fabsf(l * a) < 1.1754944e-38f`, `sinf` before the inverse
  square root, `axis * s` as a temporary). The pad's move vector is scaled with `move *= 8.0f` and
  `move *= s` (`turn *= k`), tested with `fn_80194800_inline2() != 0.0f`, and shift sets
  `move.unk8 = a; move.unk8 += b;`. The toggle is a local copy of the menus' "went down this
  frame" inline (`fn_8006F964_inline4(pad, 0)`; the original stores through `unk64 + index`).
  Still open: the original reaches `move` through `r31 = &move` (the frame base) for `unk0` and
  `unk8`, and its third rotation's `Vec(0, 0, 1)` is stored at constant addresses, so the length
  folds to 1 (ours fills it through a register; a named or by-value axis changes nothing).
- `fn_80191558_inline7(Class_80191558* task)` (elem/bent/unk_80190F58.h) is the reschedule
  without `fn_80191558_inline2`'s "already linked" test. Through the base pointer it gives the
  original's `this + 8` addressing (the `unkC` store and one manager load); game.cpp has its own
  copy (`fn_8007B584_inline`). A per-site sweep kept it at 13 of 44 tails (unk_80089A78.cpp 93.0%
  to 93.7%, elem/mud/unk_800FE754.cpp 83.2% to 84.0%, unk_8008A768.cpp, unk_800D46E4.cpp, ...); the
  others are unchanged or lower.
- The menu item base `Class_80098D7C` (jackmain/unk_8009247C.h) has its position as one
  `Struct_80078F5C unk4` (the old `unk4`/`unk8` floats): the save menu assigns it whole, and the
  spreading functions no longer need casts. frontend.cpp went from 84.9% to 85.3%.
- jackmain/unk_8003F26C.cpp, the facing helper `Class_80044144::fn_80044144` (0x80044144, among
  the large functions): `Vec at; at = p->unk7C + p->fn_8014A37C() * ahead; t->unk14 = at;`. The
  plain `t->unk14 = p->unk7C + ...` scores 92.8% alone but is small enough to inline into
  `Class_80044D6C`'s update, which the original calls (56.6% to 66.9% there); the named copy keeps
  it out of line (85.6%). The strafing shooter `Class_80044D6C` (95%): its aim `unk34` is a
  `Struct_80078F5C` (the rotation assigns it whole through a temporary), the muzzle-to-player
  vector is `Vec(p->unk7C) - m` (case 0's copy) or `p->unk7C - m` (case 4) with `d[2]` clamped by
  the game's clamp inline (`fn_8003F3B0_inline`, now also in `fn_8003F3B0`, 99.4%), the shot
  direction is normalized and scaled in place and stored as `g->unk30 = Vec(v)`, and the sweep
  rate is `unk24 > 0.0f ? x * k : -x * k` as if/else (the multiply is cross-jumped).
  `Class_8004299C` (70.5%) declares `Vec b; Vec a; Quat q;` at function scope and assigns them
  in the cases (the `fn_v01` results as word copies, `b` then edited in place); the rest of the
  gap is our inlined `fn_8003F3B0` (45 RTL insns before optimization, far under the limit).
- jackmain/unk_8004EAC4.cpp: its copy of the varargs name formatter (`80058A18`) is
  `fn_8004E8B8__FPcPCce$local`, the first copy being unk_8004A994.cpp's; the source calls
  `fn_8004E8B8`, so its calls go to the first copy as in the original (they went to its own
  `fn_80058A18`). elem/mud/unk_800FDB24.cpp's unreferenced `fn_800FE61C` is another copy of it
  (same 0x104-byte buffer), still under its own name. The spawner `Class_80051768` (64.8% to
  82.6%): a function-scope `Quat q` (cases 2 and 3 assign it), and the landing search is
  `do { ... } while (i <= 2)` on an `int` with `unk1C = unk1C + d;` and `unk1C.unk8 += 0.5f;`.
- jackmain/aicombat.cpp's Mad Jack projectile `Class_80030A2C::fn_801916B8` (58% to 65%): the
  new position is a ternary of two vector expressions (`p = d2 < 1.0f ? unk48 + (gun - unk48) *
  dt * 32.0f : unk48 + unk3C * dt; unk48 = p;`), then `if (d2 < 0.25f)` with the muzzle effect
  (`Mat`, then the effect object, then the id and the list in an inner block, so the list dies
  before `unk34 = 1`) and the reschedule in the `else`. Still open: our two reschedule copies are
  cross-jumped into one (the original's use different base registers), and the list pushes keep
  their null test. The original constructs the list after `fn_8014A850` and stores its end
  pointer frame-relative from an address held in a saved register since the function's start;
  a constructor written `{ unk8 = unk0; }` changes nothing in any of the 83 dependent units.
- jackmain/unk_80006514.cpp's driller `Class_8000A758` (75% to 94.6%): its cases are in the order
  0, 1, 2, 4, 5, 7, 3, 8, 9, 10, 12, and case 12's search starts from a random offset
  `pos(rand, rand, 0)` plus `Vec mid = (p + c) / 2.0f` (`pos = mid + pos`), with two separate hit
  records and the retries resetting `pos` through its setter. `/ 2.0f` is vecops.h's new
  `operator/(const Vec&, float)` (a multiply by `1.0f / s`, which the original divides at run
  time).
- The guns' aim direction (`Class_800E8328::unk30`) is stored as `gun->unk30 = Vec(v)` (a float
  copy into a temporary, then a word copy) at every site so far: unk_8000E52C.cpp (two),
  unk_8003F26C.cpp, unk_8004EAC4.cpp (four, with the gun pointer re-read from `c->unk26C[i]`).
- jackmain/unk_8004EAC4.cpp, more updates:
  - The flamethrower `Class_8005487C` (63% to 88%): its two effect starts are separate blocks
    that reuse one list slot, each with the id fetched before its list is constructed. The
    original's push has no null test here and its constructor store is frame-relative; ours
    still has the test. Both muzzle lookups are unused, the second assigned over the first with a
    four-word copy (a 16-byte return type, but `Vec4`'s `operator=` would copy floats; this file
    declares it returning `Vec`).
  - The charger's knockback `Class_800553FC` (71% to 91%): one `Vec v` reused for each step
    (`v = p - c; v = c->fn_8014A8BC(v); v.unk4 = fabsf(v.unk4); v = c->fn_8014A8DC(v) - c->unk7C;
    v[2] = 0.0f;` normalized in place), `push = v * 16.0f` with `push.unk8 = sqrt(1000)`. The
    knockback's sender is the player itself (a game bug, kept).
  - The grove boss's shot `Class_800558C8` (74% to 81%): `aim = p->unk7C + v * 2.0f`, the speed
    `sqrt(fabsf(r) * 50.0f / 0.95f)` in single precision, and the straight shot re-reads the
    target reference (`unk14.fn_801960B8_inline2()->unk7C - m`).
  - `Class_800524C0`'s two lists stay list-first (the id-first order scores lower there).
  - The path patroller `Class_8004EC18` (79% to 83%): case 5's `top` is only a temporary
    (`Vec d = pt - c->fn_8014A8DC(Vec(0.0f, 0.0f, 0.0f))`), and its knockback reuses the
    normalized direction (`v = v * 10.0f + Vec(0, 0, sqrt(600))`). The other knockbacks
    (aicombat.cpp, unk_8000E52C.cpp, unk_8005AC14.cpp) score lower that way: they build a new `Vec`.
- Two adjacent float fields set from two calls, with the first value kept in a saved FPR across
  the second call and both stored afterwards (`stfs f31` after the second `bl`), were a 2D vector
  `Class_801991F8` (elem/bent/unk_801960B8.h) set with its two-float setter
  `fn_80199134_inline2(a, b)`. Row-wise access through it also gives the original's single base
  pointer for two arrays of them. Seen in:
  - the cop laser's beam rates (unk_8000E52C.cpp `Class_800125F0`, `unk1C[3]`/`unk34[3]`);
  - the leaf kami's drift (unk_8004EAC4.cpp `Class_80053DBC`, `unk2C`);
  - the drifter `Class_80050BBC` (`unk24`).
- jackmain/unk_8000E52C.cpp, the cop laser `Class_800125F0` (72% to 82%):
  - The beam loop reads the time step through `ai->fn_80191558_inline5()` on each use, and holds
    `Class_801991F8& rate = unk1C[i]; Class_801991F8& step = unk34[i];`.
  - Its probe passes `unk4C + d` as a temporary into a `stop` hit declared before it. The second
    probe writes into the same `stop`. `len` starts at 15.0f, and the beam's rotation comes from
    `d` (`fn_800FCBB8(d, 0.0f)`).
  - Case 3 turns through `ai->fn_80044144_inline`.
  - Case 4 is still off: the original's matrix sits after the cell list in the frame although it
    is initialized first.
- jackmain/unk_8004EAC4.cpp:
  - The swim `Class_80053DBC` (64% to 89%):
    - Its function scope has a 16-byte local that nothing uses (0x8).
    - `d` and `v` are declared before the hit record. Both probes share that record, and
      their endpoints are argument temporaries.
    - `d` is normalized in place with `fn_vecops_inline2(d, 1.0f)`: the multiply by 1 folds away.
    - `v = ai->unk0; v = v + (unk34 ? d : -d);`, and the else branch is `v = -ai->unk0; v = v + d;`.
    - Both ±12 clamps are `fn_80053DBC_inline`.
    - Still off: the first `return 1` jumps into case 1's copy in the original.
  - The drifter `Class_80050BBC` (81% to 91%):
    - The same unused 16 bytes at 0x8.
    - The function's `zero` vector is reused as the new velocity.
    - Every `return 3` in the switch is a `break`, so the original's shared `li r3, 3` after the
      switch comes out the same.
  - Several of this file's updates have unused space at the bottom of the original's frame: 16
    bytes at 0x8 in `Class_80053DBC`, `Class_80050BBC`, `Class_80052CB8`, `Class_80053604` and
    `Class_800524C0`, and 64 bytes in `Class_80052950`. The drafts declare a function-scope
    `Vec unused` (or `Mat unused`) first. Neither the size nor the scope tells what it was.
  - The leaf kami's shot `Class_80052CB8` (79% to 88%):
    - Its turns pass `c->unk7C` itself.
    - The aim is `d.unk8 = 0.0f; gun->unk30 = Vec(d);`, then `m.unk8 = unk1C.unk0.unk8;`.
    - The gun fires from `(const Struct_800C1388_At*)&m`: the call's real signature, which the
      local declaration had as `const Vec&`.
    - Case 5's turn is cross-jumped into case 2's.
  - The sink `Class_80052950` (71% to 89%) and the emerge `Class_800524C0` (74% to 84%) are
    `switch`es on `unk14`, and their probes pass the endpoints as argument temporaries. The
    emerge's `Quat q` is declared before `d`.
- The cell id `Struct_800FB90C` (elem/mud/unk_800FB90C.h) set from a wider field: the original
  loads the word (`lwz`), tests its low half (`clrlwi rN, rM, 16`) and stores the register with
  `sth`. That is `id.fn_800FB868_inline2(x)`, a setter taking `unsigned long`, declared and set
  before the list it goes into. Results:
  - the projectile cell lists `fn_v02` (aicombat.cpp `Class_80037168`, unk_8006EC50.cpp): 84%
    to 99.6%;
  - unk_800C1388.cpp's four sites;
  - pickup.cpp.
  A constructor from `unsigned long` gives the same load, but the default constructor it
  requires adds a construction loop over the lists' in-place storage and a null test to their
  pushes.
- The "surface too steep to stand on" test `hit.unkC.unk8 <= 0.6f` is materialized at all three
  of its uses (aicombat.cpp twice, unk_800A0344.cpp): it is an inline
  `Struct_80149624_Hit::fn_80149624_inline()` returning `int`.
- aicombat.cpp's blob minion projectile hit `Class_80037168::fn_80037364` (36% to 86%): its cell
  list is in its own block, which ends before `at` takes the list's slot.
- unk_8000E52C.cpp's cop message handler `fn_8000E868` (46% to 91%): `case 4` falls into
  `case 0: case 3:` (the hit reaction). The default case has its own copy of the reaction (for
  stars and arrows); its tail is cross-jumped with the first copy's.
- The shader's texture layer `Struct_8013FFBC` (jackmain/unk_80065CA8.cpp, elem/mud/unk_8013F730.cpp):
  - Its implicit assignment and copy constructor are out of line in the original. The first
    copies are at `8006A5E0`/`8006BD50` in unk_80065CA8, now named
    `__as__15Struct_8013FFBCRC15Struct_8013FFBC` and `__15Struct_8013FFBCRC15Struct_8013FFBC`.
    unk_8013F730's own assignment copy at `8013FFBC` is `...$local`.
  - They are too large to inline only because the self-relative pointer's accessor is defined
    first in its class, which lets its copy constructor and assignment inline it. It is written
    as an early return.
  - The layout:
    - two 2-float fields at 0x20/0x28 with a user copy constructor: block moves in the
      assignment, float copies in the copy constructor;
    - a raw `float unk38[4][4]` matrix, which the assignment copies element by element in a
      nested loop. `fn_v06` assigns it a `Mat` through a cast (a block move).
  - The shader's `unk8` is a `Vec`: its copy constructor copies four vectors.
  - unk_80065CA8's flash shader setup `fn_80069340` (46% to 68%):
    - It writes the function-local static by name (symbol-plus-offset addresses), not through
      a reference.
    - Its defaults include `unk8 = Vec(...)` from `lbl_80389154` and a chained copy of
      `Vec(lbl_80389164)`.
    - The second layer is reset through an inline (`fn_8013FFBC_inline2`, base address in a
      register).
    - The pointer's constructor has a null test.
    - The loop count reads a byte offset: the skeleton pointer is cast to `const char*`.
    - The new shader is built into a variable before the call.
    - unk_80065CA8 went from 84.7% to 88.5%, unk_8013F730 from 72% to 81%.
- Growing a box by a vector on each side, with the constants used straight from registers and
  the temporary stored after the arithmetic: one temporary passed to one inline,
  `Class_80039DD0::fn_80039DD0_inline4(const Vec&)` (elem/bent/unk_8017E22C.h).
  - aicombat.cpp's blob slam `Class_80037A1C` (61% to 84%): `Vec d = p->fn_8014A2F0() -
    c->fn_8014A2F0();` at function scope, and the list is declared before the box.
    - It returns early when nothing was found.
    - The segment's ends are set with `fn_80194800_inline4` from its own `unk1C`/`unk28`.
    - The knockback normalizes `d`, zeroes the copy's z, and normalizes again.
  - unk_800A4E94.cpp's shock wave `fn_800B8304` (78% to 82%).
  - unk_80065CA8.cpp keeps its free helper `fn_v21_inline(box, e)`: the member scores lower
    there. elem/mud/unk_8012E958.cpp keeps its named `Vec d`.
- jackmain/missiontracker.cpp:
  - The mission name array `lbl_802D0710` is constructed after the resource-type registrations,
    so it is defined among the static-initialized globals at the end, with an `extern` before
    its uses. Its static initializer went from 5% to 99%.
  - The dialog calls go through the overlay manager (`jackmain/unk_800D46E4.h`, slot
    `fn_800D60F0`), now included. The map's `_M_erase` copy at `80095550` has the `$local`
    name but is still not emitted.
- jackmain/unk_80087C70.cpp's HUD bar constructor `Class_80088214` (28% to 77%, unit 71% to 79%):
  - It is a member-initializer list: four layouts, the origin, and two lengths.
  - Each config sub-table has its own frame slot, never reused, and is destroyed right after its
    use. The draft gets that from two inline helpers with a local sub-table.
  - The original keeps the slot addresses in saved registers, which would fit temporaries of
    the initializers instead. But `fn_80087C70` takes a non-const reference (its mangling), and
    ProDG refuses to bind a temporary to one, even through a cast.
- aicombat.cpp's Mad Jack projectile start `fn_80031484` (40% to 55%):
  - The original inlines `Class_8003D1E0`'s constructor and the projectile constructor inside
    it, and copies the three vectors twice: argument temporaries, then copies made after the
    task base is constructed.
  - The outer constructor taking `Vec` by value gives the first level. The projectile
    constructor's out-of-line copy takes `const Vec&` (its mangling).
  - Explicit `Vec(p)` copies in the member initializer score lower, so the second level is
    still missing.
- The behaviours' path class `Class_800ECCE8` (jackmain/unk_8000E4D0.h, and the copies in
  unk_80006514.cpp/unk_8000E52C.cpp):
  - Its `fn_v01(i)` returns the point-and-cell struct `Struct_8009F438` by value, as the real
    interface does (game/unk_800ECB38.h). The struct is in its own header now,
    `game/unk_8009F438.h`; including the whole game header would conflict with the behaviours'
    `fn_800ECCE8` declaration.
  - Callers take `.unk0`: a member copy through `Vec`'s copy constructor (float copies out of
    a 16-byte return slot), which a `Vec` return elided.
  - Gains in four units:
    - unk_8000E52C's boss path `Class_80016818` (58% to 64%: also a `case 50:` that shares
      the default);
    - unk_8005AC14's `Class_8005F630` (91% to 95%, the distance taking the point directly).
  - Still open: `Class_80016818` and three other updates inline the "bosspath" factory
    `fn_8001509C`. The original keeps it out of line: it sits among the large functions,
    the same open problem as `fn_8003F3B0`.
- The in-place vector's constructor (`elem/mud/unk_80107BB0.h`) is `unk8(begin())`: see CLAUDE.md's
  cell list paragraph for why that removes the push's reload and null test. 12 units improved
  (aicombat's Mad Jack projectile `Class_80030A2C::fn_801916B8` from 65% to 76%; the copy
  constructor takes `begin()` too). unk_8006EC50.cpp's `Class_8006F59C::fn_8006EC50` still had an
  `unsigned short` placement-new push: rewritten with the id setter, the list in its own block
  (40% to 95%).
- aicombat.cpp's Mad Jack projectile update (`Class_80030A2C::fn_801916B8`, 90%): the frame time is
  read through the scheduler base (`fn_80191558_inline5()->unk18`, the base is at `this + 8`),
  which also keeps the early return's reschedule from being cross-jumped with the last one; the
  capped acceleration is normalized in place behind a `!= 0` test; the position update is an
  `if`/`else` (the arms share their temporaries' slots), with `Vec p` declared before `d2`.
- jackmain/pignodes.cpp (83% to 89%):
  - `fn_8009FE8C(i)` (a point in world space) is `def` read first, then
    `Vec p = fn_8009F438_inline(fn_800FD588(), def->unk30.fn_8009E0B0_inline3(i)); return p;`.
    It is inlined into `fn_8009E330`, `fn_8009F438`, `fn_800FCE70` and `fn_v01`
    (`return fn_8009FE8C(i);`), so the ctor, dtor, `fn_8009FDD0` and it are defined before
    `fn_80110F74` (their deferred order is unchanged). `fn_800FCE70`, `fn_v01` and
    `fn_8009FE8C` match.
  - The def's point count and offset at 0x30 are a struct of their own
    (`Struct_8009E0B0_Points`): the original computes `def + 0x30` and then the offset at +4.
  - The start spot `lbl_802D070C` is a fifth field of `lbl_802D06FC` (`unk10`, jackmain/game.h):
    it is in `.bss`, which a lone 4-byte pointer wouldn't be at `-G8`, and pignodes reads it as
    `0x10(base)`. game.cpp's `fn_8007D730` schedules the store's `lis` earlier now (-0.2).
  - `fn_8009E330`: the spawn position is `d.unk14 = fn_8009FE8C(i); d.unk14 -= Vec(0, 0, h);
    d.unk14 += Vec(x, y, z);`, both `strlen`s come before their tests, and the pickup's cell
    is picked in a block that ends before `fn_80143410` gets a copy of `d.unk18`.
  - `fn_8009F438` (79%): the wrap-around index needs `int j = i + 1` (or `n - (i + 1)` folds),
    and the cell is an `if`/`else`. The original still builds the result in a temporary at
    0x8 and copies it after the list's destruction.
- jackmain/pickup.cpp's flying pickup (`Class_8009D984::fn_801916B8`, 78% to 87%) has the Mad Jack
  projectile's homing code: the same fixes (frame time through the scheduler base,
  `(a + 1.0f) * inline(l)` with a float `0.0f` test, `if (d < 1.0f)` with `step = unk3C + ...`
  in each arm).
- jackmain/unk_800034C0.cpp's target test `fn_80003578` (71% to 85%): each side plane is
  `Vec4(n, -fn_vecops_inline(n, pos +/- axis * 0.33f))` with `n` assigned from a temporary, and the
  distance test is one expression. The original still has one more 16-byte slot alive at 0x18.
- jackmain/unk_800A0344.cpp `fn_800A267C`: `target = lbl_803BEAD0` is set before the sweep and
  only the not-steep arm (`!hit.fn_80149624_inline()`) changes it. The cross products' constant is
  an inline returning `Vec(0, 0, 1)` by value (see CLAUDE.md, "Stack temporaries in inlined code").
- aicombat.cpp:
  - `Class_800202C0::fn_801849B8` (60% to 91%): a `switch` with a `default`. `fn_8015BC74` takes
    two fresh `fn_8014A2F0()` results, the hit is declared after it, then `from` and `ahead`
    (`v.fn_80194800_inline3()`), and the turn takes a named `Quat r = c->fn_8014A354()`.
  - `Class_8002F114::fn_801849B8` (81% to 90%): an `if`/`else if` chain on `unk10`, not a
    `switch`. The matrix takes the position as a temporary, the hit message is a temporary, the
    id comes before the list, and the turn takes a named `Quat r`. The crossing test
    (`fn_8002F114_inline2`) keeps `crossed` as an `int` and tests `t < last` first; the
    original's `!crossed` is still a compare where ours is an `xori`.
- game/unk_800EE050.cpp's preview placement (`Class_800EE768::fn_800EE3B4`, 48% to 89%) uses the
  vector operators (jackmain/vecops.h, now included): `fn_vecops_inline2(dir, 2.5f)`,
  `pos = target->unk7C + dir`, `from = pos + Vec(0, 0, 2)`, `to = from - Vec(0, 0, 10)`,
  `pos = from + (to - from) * hit.unk18`.
- elem/unk_8014928C.cpp (83% to 91%):
  - `fn_80149EE0` (whether to query with a capsule) is a real function that returns 0, called
    out of line: defined after `fn_80149D58` (its place in the original, among the large
    functions; ours is deferred), with an unused `Vec` for its 0x10-byte frame. Renamed in
    symbols.txt to its mangled name. As a static stub it was inlined and took the capsule branch
    with it.
  - The sweep `fn_80149624` (51% to 92.5%) uses the shared hit (`elem/unk_80149624.h`, with its
    constructor; the unit's own copy of the layout is gone). Order of locals: list, box, capsule
    (`Class_8017FBE4` without a constructor, `PSMTX44Identity` on its matrix), sweep, hit. The
    hit records the query's shape (`unk34` 0 or 1, `unk38` the box or capsule), the box grows by
    `fn_80039DD0_inline4(Vec(r, r, h))`, the capsule branch assigns a temporary capsule. The
    sweep's fields are stored self, t, from, to, r, h, then the ratios (`unk10` first) and the
    mask; the scaled end point field by field.
  - The contact `Struct_80149A1C` has the surface's constructor (`0x8000`, zero push, 0):
    `fn_80149A1C` starts with `*out = Struct_80149A1C();`, its loop hit is constructed
    through it, and the push is accumulated with `out->unk4 += h.unk20.unk4` (59% to 87%).
    It's the same layout as `Struct_80149624_Mat`; game.cpp and unk_800A4E94.cpp still declare
    their own.
- "First cell or none" is an `if (cells.unk0 == cells.unk8) id = none; else id = cells.unk0[0];`
  everywhere so far, not a ternary or a default-then-overwrite (pignodes.cpp's two pickers,
  elem/mud/unk_80155148.cpp, jackmain/unk_80090AA4.cpp).
- elem/unk_80145348.cpp (streamed music) is `-O3`: at `-O2` `fn_80146154` goes from 0% to 66%, but
  the STLport `_M_allocate` copy drops to 33%. Its helpers (`fn_801454F8`, `fn_8014594C`,
  `fn_80145FDC`, `fn_801460B0`) are 43-57 RTL insns in ours, under the 64 limit, so ours inlines
  them where the original calls them; the original's source must be quite different.
- elem/mud/unk_80155148.cpp (87% to 98%):
  - `fn_80155254` is the box reset `unk16C.fn_80039DD0()`, `fn_8017EA60`, and
    `fn_80039DD0_inline4(Vec(2, 2, 2))`. Written out field by field it was small enough to
    inline into its callers, which the original doesn't.
  - The model is `Class_800F0F28` (game/unk_800F0768.h's name, `fn_800F13A0(int, int)`), deleted
    with `delete`.
  - The update's reschedule is `fn_80191558_inline7(this)` (the base is at 0x58).
  - `fn_801338EC` keeps its two constants in saved FPRs (named locals reproduce it).
- The box grow `fn_80039DD0_inline4` replaced hand-written grows in cellportalgraph.cpp (2),
  unk_80130518.cpp and unk_8013864C.cpp (small gains in each).
- `fn_80191558_inline7(this)` in place of a hand-written reschedule (a sweep over all 23 copies)
  only changed elem/mud/unk_8012E958.cpp; the others give the same code.
- elem/mud/unk_801362A4.cpp (83% to 94%):
  - The cache lookup `fn_801363AC` is `unk10 = unk0.find(key); if (unk10 != end()) while (...)`
    (find, not lower_bound). The release inline (`fn_801368F4_inline`) does the same lookup itself,
    through a `Class_801362A4& c = lbl_8035AE94;` taken after the null test and before the
    reference count drops; that made the destructor match.
  - The mesh key's copy constructor is `memset`, `memcpy(this, &o, sizeof(*this))` (expanded inline
    as a block move), then `unk0 = o.unk0`.
  - The sector setup `fn_801366E4` reads its data through a struct with self-relative
    `{count, offset}` arrays at 0x1C (zone ids) and 0x3C (detail levels); the box is one struct
    copy. Its two pushes compute the slot as `begin() + size()`: a second push method,
    `fn_80107BB0_inline6`, in the vector header. As the general push it lowers 12 units, so the
    other files really use `new (unk8) T(x)`. The zone graph's `fn_800FB8C4` and the zone's
    `fn_800F9224` are members (the original's manglings).
  - `fn_801338E8`'s detail-level search is a `goto` loop. The original's isn't a loop to loop.c
    (`n - 1` recomputed inside, no strength reduction), and every `for`/`while` form gets both.
    The levels are indexed through `unk138.begin()`.
- elem/unk_801697F4.cpp (73% to 90%):
  - The clip planes are all pushed from an empty list (`c.unk100 = 0;` then six pushes): with
    `unk100 = 2` and two direct stores, CSE folds the first push's index, which the original
    reloads. The push takes `const Vec4&`; the view-space copy (`fn_8016A0B0`) assigns the
    transformed plane to a local first (`Vec4 v; v = fn_8016A0B0_inline(...)`).
  - The perspective setup normalizes each plane through `Vec::fn_80194800_inline3` and loads
    the projection through `fn_801697F4_inline4` (a transposed copy in the inline's frame).
    `fn_8016AAC4` writes the same copy as `Mat p; Mat& q = p; q = lbl_8037F0B0 = m;` (the copy's
    address stays in a saved register, unlike the inline's).
  - The camera setters (`fn_80169DC8`, `fn_80169F34`) use the quaternion inverse inline and `-p`;
    both end with a block move of the view matrix onto itself, reproduced as
    `lbl_8037F0F0 = lbl_8037F0F0` (what the original wrote there is unknown).
  - `fn_8016AC20` is `if (tx > x) tx = x; else ty = tx / aspect;`.
  - Lights: the colour clamp is `if (i > 0) { r = 0xFF; if (r > i) r = i; } else r = 0;` with
    an `int r`; the light position is transformed back into `p` itself.
- elem/unk_801605F4.cpp:
  - The model-view loader `fn_80160FD0` (38% to 84%) uses the `Mat`/`Vec` helpers
    (`fn_80195D10(const Mat&, const Vec&, Vec4&)`, `fn_80196058(const Mat&, const Mat&)`; the
    draft's float-array declarations called differently mangled names). The products go through
    a `Mat`-returning concat inline, the texture kinds are a `switch` with case 7 first, and the
    projected kind copies column 3 into column 2. Still unmatched: the cached position/normal
    matrices are compared and copied float by float with both pointers pre-incremented and no
    materialized result.
  - The material constructor (22% to 82%): the texture stage has a constructor (its own
    construction loop), and the three colours are separate `Vec4` members `unk10`/`unk20`/`unk30`
    (an array of `Vec4` would get an empty construction loop, which the original only has for
    `unk24C[8]`).
- elem/mud/shared.cpp (71% to 96%):
  - A variable's listeners are a `std::list<Class_80140F24*>` (12-byte nodes, the list's
    `clear` out of line at `80142658`), so the variable is `{ float; list }` with an inline
    constructor in shared.cpp.
  - The registry is `Class_80142540`, a `hash_map` subclass whose destructor calls
    `fn_80141728` (the atexit cleanup runs it before the map's own destruction). Its implicit
    constructor is over the inline limit, so it is out of line (`80142540`).
  - The key has a user-written copy constructor (the same null-tested string copy as the
    `const char*` one), and `fn_80141108` builds the key as a temporary after fetching the map.
  - `fn_80141880` fills a `Class_80191A44_Vec<const char*>` with its clear and push inlines.
  - Still unmatched: the notify function `fn_80140FD8` matches but is inlinable in ours (it
    is out of line in the original), so `fn_8014144C` inlines it.
- elem/unk_801605F4.cpp, the GX state setters: the blend mode, alpha compare, z compare location,
  z mode and cull mode are each an inline that compares the shadows and sets them
  (`fn_801605F4_inline`..`inline3`, `fn_80160DB0_inline`/`inline2`), called with constants in each
  branch; `fn_801605F4` and `fn_80160DB0` now match. The z-mode shadows are stored update,
  compare, func (as in rancid.cpp's init). The "lit" flag is an `if`/`else` store. The colour
  clamp `fn_801614FC_inline10` is the `int r` form (`fn_801614FC` 75% to 76%).
- jackmain/game.cpp `fn_8007F348` (41% to 100%): the screen's `fn_801691D4` takes the clear
  colour and flags (an empty function in rancid.cpp; our draft had named it `__Fv`), and each
  viewport is converted from floats at the call (`float w = (int)floor(...)`).
- game/unk_800F0768.cpp `fn_800F40F0` (48% to 96%): the pose's rotation is copied with the
  `Quat` assignment, its vectors field by field through references (`fn_800F40F0_inline`; a
  `Vec` assignment would be a word copy). The switch has `case 0:` with the default (the
  original's tree tests below 0x4000), and the attachment case keeps its rotation as a named
  local.
- elem/mud/unk_80116DBC.cpp:
  - The fader (`unkD4`) has fade-in at slot 0 and fade-out at slot 1 (elem/mud/unk_800FE754.cpp's
    order); the draft's local declaration called slots 1 and 2.
  - The nodes' `dt` is the graph's scheduler's (`unk0->fn_80191558_inline5()->unk18`), not a
    field at 0x40.
  - The fade nodes set their timer before `fn_80110D58`, and `Class_80119CA0::fn_v06` rereads
    the fade time through a local pointer to the definition (100%). The level-switch names are
    three buffers with an inline setter (`Struct_80119DF0_Name`, 100%).
  - `Class_80119924::fn_v23` (37% to 94%): the transform returns a `Vec`, and the cell list sits
    in its own block (with the list dying at the end of the function, its erase folds away).
  - The line emitter's setup copies its six ranges as `Struct_80124E80_Range`s (65% to 98%).
  - Still unmatched: three `max`es with 0 that the original branches over in jump.c's `bso`
    form (`fn_8011D124_inline` and two hand-written ones); no spelling of the inline found yet.
- jackmain/game.cpp:
  - The reset check `fn_8007B4C0` (58% to 100%) is `if (pressed && !down && !busy) { reset }
    else { pressed = (pressed != 0) | (down != 0); }`. It matches but is inlinable in ours: the
    original keeps it out of line (at its place, not deferred), so its callers (the loading
    screen `fn_8007CF1C`, 49% to 68%) still inline it.
  - The loading screen's sprites are at (-128, -64, 256, 128) and (-32, 70, 64, 64), and the
    frame base name is a `Class_8013E05C_Name` (the null-tested copy).
- jackmain/savegame.cpp `fn_800C3BB0` (42% to 82%): the level lookup is an inline returning the
  index (`fn_800C3BB0_inline`; the result is a separate value from the loop counter), and the
  cell list and the graph `init` call are in their own block (the list is destroyed before the
  assert). Still unmatched: the original's `strlen` address is its own induction variable
  (`i * 0x50`, added to `s` each time) instead of sharing the `strcasecmp` pointer.
- elem/unk_8015DA50.cpp (the 2D/3D batch, 66% to 99.6%, 17 of 18 functions):
  - The texture coordinates are `Struct_8015DA50_UV`, with a two-float constructor and a
    user-written copy constructor (BLKmode: its temporaries get their slots before an inlined
    callee's frame). The vertex holds one at 0x1C, assigned whole (a block move of two words).
    The vertex index is an `int` stored as a short (`srawi`).
  - The variants are layered: `fn_8015E4B4` inlines `fn_8015E450`, `fn_8015E614` inlines
    `fn_8015E58C`, and `fn_8015E19C` inlines `fn_8015E7D8`, so it is defined after it (both
    keep their output order: everything from `fn_8015E3B8` on is deferred). Points are `Vec`
    temporaries built from `p[0], p[1]` and the depth.
  - `fn_8015E858`'s texture bounds are `(u0, u1, v0, v1)`.
  - The batch setup `fn_8015DA50` writes the stage operations in both arms of `if (tex)`, with
    an `int i = 0` declared in each arm (in the no-texture arm CSE replaces the index with
    `tex`, which is 0 there). Still unmatched: the copies of `color` and `tex` come after `a`'s
    in our prologue.
- elem/unk_80147104.cpp (the character preview tool, 70% to 93%):
  - The submenu base `Class_801485BC` has an out-of-class destructor and `fn_80148420`, defined
    after the "Targets..." and "Transform..." classes: the destructor is called (not inlined)
    by theirs, and the key method makes the file emit every inline member (both constructors,
    `fn_v07`, `fn_8010DAC8`).
  - The slider `Class_801487F0` has an out-of-class destructor, and its setters are ordinary
    members defined after the class (the six-argument constructor calls `fn_80148924`). The
    clamp is a file-static helper that stores `unkA4` in both arms (merged into one store), with
    the wrap through `fn_80194800_inline7`.
  - The two submenus' constructors are defined after the page constructor, which calls them.
    `fn_80148484` (the change callback) is global. The attachment point `unk30` is a
    `Class_8008D2AC<0x40>`, initialized before the set (with `unk2C(-1)`).
  - Still unmatched: the model data constructor calls the two maps' constructors out of line
    (`fn_80148264`, `fn_801482CC`; the set's is inlined) and ours inlines them; the "Transform..."
    handler calls `fn_80147390`, which is under the inlining limit in ours (61 of 72 insns); the
    "Targets..." handler's `it == end()` keeps both iterators on the stack.
- lua/lbaselib.c is linked: `luaB_print` is stock Lua 5.0 with each `fputs(s, stdout)` replaced by
  a call to elem/bent/unk_8018A2F4.cpp's empty function (`fn_8018A2F4__Fv`, a C++ function
  without parameters that the C file calls with the string; the call has no `crclr`, so it was
  prototyped).
- jackmain/frontend.cpp: the page title (`Class_800710F4::unk8`) is a `Class_8008D2AC<0x100>`:
  its constructor clears it before the item vectors are built, and the key loaders' `if (s)
  strlcpy else clear` is its assignment (85% to 87% for the file). The card callbacks
  `fn_8007AE28` (preloads the page and the result, one store at the end, `return done;`) and
  `fn_8007AEDC` (`if (!fn_800C6CD4(&done)) { ...; return 0; } return done;`) match, and
  `fn_800C6ED8` takes the card status (every caller passes it). With them the pad handler
  `fn_80078834` inlines `fn_8007865C` (the original calls it), 89% to 68%: their top-level
  `return done;` leaves cp/decl.c's `current_function_return_value` set (see CLAUDE.md), so
  `fn_8007865C` is two RTL insns short of the limit. Before, the old `fn_8007AE28`'s case labels
  cleared the value the six difficulty functions (with their local `static Struct_80119DF0`) had
  set. Moving the callbacks after `fn_80078740` (allowed by both output orders) isn't enough:
  something between the difficulty functions and `fn_8007865C` must clear it in the original.
- elem/unk_80145348.cpp: the streamer state `lbl_8035C7E0` is one 0x120-byte object; dtk had split
  it into 14 symbols, so every field reference past the first had another name (merged in
  symbols.txt: 11 to 19 functions at 100%). `fn_8013B0B0`'s stores follow the store-rotate rule
  and its `-=` uses the value already loaded.
- elem/rancid/gamecube/rancid.cpp's static data (static init 32% to 98%):
  - The globals are four static objects with constructors, initialized in declaration order
    (each one gets its own base address in the static initializer):
    - the display `lbl_8037F3CC` (0x80 bytes: the mode struct, four flags in its initializer
      list, the render mode; its constructor calls `fn_8015D6A8`, whose parameter is
      `Struct_8015D6A8*`);
    - the viewport `lbl_8037F44C`;
    - the display size `lbl_803C033C` (`.sbss`, a two-float constructor called with 0, 0);
    - the frame buffers and FIFO `lbl_8037F45C`, whose destructor frees them (hence a
      `_GLOBAL_.D` stub).
  - The clear colours are `Vec4`s copy-initialized from the background colour.
  - symbols.txt had the two stubs swapped and unnamed, and the objects split into dtk's pieces
    (merged). The render target's image is a self-relative pointer (`Struct_80166F34_Ptr`).
  - Still unmatched: `fn_801691D8` keeps four float compares whose branches all return (the
    original's branches were removed late, so its source had something there).
- The mover's struct `Struct_80099B2C` (jackmain/unk_80099B2C.h) has no user constructor: every
  file that makes one emits a copy of the implicit one, and calls go to
  jackmain/unk_80004D5C.cpp's (the first). jackmain/unk_800A4E94.cpp's unreferenced copy at
  `800BD8E8` is `__15Struct_80099B2C$local`; its `_M_erase` copy at `800BD2E0` (the overlay map's) is
  named too, but the draft doesn't emit it yet (including `jackmain/unk_800D46E4.h` isn't enough,
  as in missiontracker.cpp).
- jackmain/game.cpp calls the mission tracker's members, not free functions: `fn_80084BB8` takes
  the level name and passes it on to `fn_80094B7C` (r4 straight through); elem/unk_8014928C.cpp's
  empty `fn_8014A99C` takes the things (game.cpp passes them).
- `build/matchkit/structscan.txt`'s CALLEE lines list 139 calls whose declaration in the caller
  mangles differently from the callee's definition (free functions with `void*` for members,
  missing or extra parameters); each one is an undefined symbol at link time. Only game.cpp's
  are fixed.
- elem/unk_8015DA50.cpp is linked. `fn_8015DA50`'s parameters are `(color, tex, a, b, alpha)` (the
  prologue copies `color` and `tex` before `a`); all 104 calls were reordered. `lbl_803BF24C` is
  the first of five `int`s in `.sdata` (60, then four zeros), not an array.
- elem/unk_801592AC.cpp (the attached models, 91% to 96%):
  - An entry is `new Struct_801596AC(res, mgr)` (no null test before the constructor) and is
    removed with `delete e` (its implicit destructor unlinks it).
  - The entry has no mirrored bitfield of its own: the mirrored flag is the model's `unk1B0` sign
    bit (`Class_800F0F28::unk1B0_f.b31`), set through a reference to the model.
  - The accessors are `if (e) return ...; return 0;`. `fn_80159F58`'s parameters are
    `(x, y, z, a, b)` (renamed).
  - The bone name is copied by a helper taking the destination (its address is computed before
    the test).
- elem/unk_8016CECC.cpp (the no-cell id) is linked. Its global is declared before the struct is
  complete (as `elem/mud/unk_800FB90C.h` does), and the constructor takes the value as a
  parameter with a default (`0xFFFF`), so its store isn't CSE'd with the static initializer's
  `0xFFFF` test. Its `.sbss` range ends at `803C0368`: the 0x14 unreferenced bytes up to
  `unk_801708C0.cpp`'s range are an `auto_` unit (whose they are is unknown).
- elem/unk_8015A394.cpp (the "options" Lua global) is linked (`if (s) {...; return 1;} return 0;`).
  elem/unk_8015A22C.cpp's `fn_8015A2F8` still keeps the shared-variable handle's address in a
  saved register where the original recomputes it for both calls.
- elem/unk_8014AA04.cpp is linked: the insert assigns its result to an unused
  `pair<iterator, bool>` local, and `fn_8014B7DC` is defined before `fn_8014AA04` (its set
  templates come before the erase's).
- elem/unk_801647CC.cpp (linked): the static initializer ends with an empty loop of 10, an array
  of ten size-0 objects (zero-length array member) with an empty constructor. `fn_80164894` keeps
  a `cmpwi r3, 3` with no branch: its returns only became equal after CSE (`case 3: return fmt +
  6;` stands in for the unknown value) and merged after reload. A literal `return 9` in the case
  drops the test; `int r = 9; ... return r;` keeps it only without the array in the file.
- jackmain/unk_800BF41C.cpp is linked: `lbl_803BEC8C` is `force_active` (nothing references the
  file), and its task's constructor matches once the weak reference takes a `T*`.
- elem/unk_80158FAC.cpp (the expression node) is linked: `fn_80187000` takes a seventh, unused
  `int numVars` (the node passes it in r9), the program is a self-relative offset read through
  a struct at 0x1C of the node type, and the file includes `elem/unk_static48.h` (its 48 zero
  bytes come between `"NULL"` and the vtable).
- elem/mud/unk_80107440.cpp (the "Change level..." menu, 99.6%): the menu item's destructor is
  an in-class inline (`fn_v07` is the key method), the `'minf'` lookup it calls is
  `game/unk_800EE050.cpp`'s inline `fn_800F01D8` (this file's copy, `$local`, is defined after
  its use), and the chosen level is one function-local static (`lbl_8035A738.330`, 0x30C, guard
  `_.tmp_0.331`; the 0x20 unreferenced `.sbss` bytes after the guard are an `auto_` unit). It
  doesn't link: `_M_deallocate` comes out after `Class_80107B24`'s destructor and the lookup,
  one round of finish_file's loop later than in the original.
- elem/twig/Resource.cpp: `fn_80172468` loads the looked-up value into r3 in the original (see
  the later entry for its data and template order).
- elem/bent/unk_8017E22C.cpp: the interval min/max are `if (a <= b) b = a; return b;` (CLAUDE.md);
  `fn_8017F4C8` reads the rows through one reassigned `Vec4` and a `const Vec&` to it (43% to
  88%; `d` is at the frame base in the original).
  - The box-box test `fn_8017F5A8` (54% to 65%): the three rotation rows are loops written in
    the function with a local `parallel` flag (a `bool&` helper parameter puts it in memory),
    b's three axis tests are written out (the original has three loops, not four), and the
    projections are a `float T[3]` that reuses the slot of the translation's row temporaries
    (`Vec t; t = ...;` before `R` and `AR`). Still different: the original builds `t` straight
    into its slot from two 4-float row copies, which neither `Vec t = ...` with the casted
    rows nor the assignment gives.
- elem/bent/unk_80187000.cpp: FUNC_MIN/MAX in the same form, OP_LT as a `<` ternary (94% to 97%).
- elem/mud/unk_800FEB80.cpp (linked): the name list's copy clamps with the buffer size in a
  variable and computes the next position first, and copies through a pointer `p` to the buffer
  but looks up `name`; the hash map `lbl_8035A41C` is one 0x1C symbol. It is a
  `hash_map<const char*, int>` with jackmain/unk_800855A8.cpp's functors
  (`elem/bent/unk_80193B24.h`): the original's calls go to that file's copies, so this file's
  `resize`/`_M_insert`/`clear` are `$local` in symbols.txt (its `hash_map` destructor has no
  earlier copy and keeps its name), and its prime list is `_4_STL._Stl_prime_list$local`.
- elem/twig/Resource.cpp (99.9%): the registered types are two file statics, and the object
  whose destructor frees them at exit has no storage (a zero-length array member, like the
  resource registrar): GCC emits an object with a destructor before the plain statics, and the
  original's pointers are the first `.sbss` words. Its `.sbss` range ends at `803C0394` (8
  unreferenced bytes up to the next unit are an `auto_` unit). The cleanup object is defined
  before the functions (its iterator's `_M_skip_to_next` comes before the sort's templates).
  Still unlinked: the map's `clear()` is instantiated late (CLAUDE.md).
- jackmain/unk_800BF880.cpp (the powerup types): every function matches (the behaviour name is
  read before `fn_800BF8FC()` is called); it doesn't link because the behaviour map's `_M_erase`
  is instantiated late (CLAUDE.md).
- elem/unk_8015E9EC.cpp (the matrix palette, 67% to 92%): the plain setter reads the third column
  through the matrix's by-value row (`fn_80194CF0_inline2(r)[2]`, a stack copy of the row), and
  the concatenating setters copy through a pointer to the product taken before the call; the
  mirrored one negates through the destination pointer. In the original `fn_8015E9EC` (static)
  and `fn_8015EA58` are too big to be inlinable; here they are deferred.
- elem/unk_8015D6A8.cpp (video modes, 92% to 99.5%): the default mode is a `switch` on
  `VIGetTvFormat()` (cases 0, 1, 5, 2), the line heights are ternaries, and the mode's sizes go
  through locals.
- elem/mud/unk_800FD5E0.cpp (the 3D labels, 97%): the inverse view matrix is used through a
  reference to the local; the font is `Class_800FFE88`.
- elem/mud/gamecube/memcard.cpp: the bus clock is `((Struct_80000000*)0x80000000)->unkF8`
  (the draft's struct put it at offset 0). The save's picture and save constructors
  (`Struct_8014F944`, `Struct_8014F978`) are ordinary functions defined after `fn_8014F8D0`
  (savegame.cpp and `fn_8014E744` call them); the save's is `: unk40(0), unk44(0), unk48(0),
  unk4C(0) {}` (the names clear themselves). `fn_8014D0E8` returns `int` (the block count divides
  signed). More CARD results are switches (`CARDFreeBlocks`'s two callers, with `case 0` holding
  the work), and the worker waits in `while (!s_operation) OSWaitCond(...)`.
- elem/mud/unk_801099C4.cpp (100%, not linked): the coroutine scheduling inline has
  `Class_80191558::fn_80191498`'s branch order, the delay is `delay < 1 ? 1 : delay`, and the
  creators return early. The original emits both creators before `fn_801916B8`, ours defers
  them (about 70 RTL insns against the limit of 88). Its `.rodata` has the 48 zero bytes.
- jackmain/unk_800D46E4.cpp: `fn_800D6238` (unreferenced, between `fn_800D622C` and
  `fn_800D6288`) is a `std::string`'s destructor called through a pointer, returning 1 (renamed
  in symbols.txt); what it was for is unknown.
- elem/mud/audioducking.cpp: the task's destructor is implicit (no vtable store), its time stamp
  is a `Class_80193504` (`fn_80193504__14Class_80193504`), and the ramp clamps a separate `n`; the
  original jumps over one shared `n = target` (a goto form gives it, not natural code).
- elem/mud/resourcemanager.cpp: its `.sbss` starts at `803C01D4`: the two `std::list`s are at
  `803C01D4`/`803C01DC` (their node pointers, at +4, are what dtk saw as `lbl_803C01D8`/`E0`).
- jackmain/unk_80065CA8.cpp: the shader's four colours and the float after them are one member
  struct (`Struct_8013F730_Colors`), which is what the implicit copy constructor copies through.
- elem/mud/unk_800FCC7C.cpp (linked): the pitch reads `v.unk8` into a local first, and the
  reciprocal square root is `h = e * k; e = -(e * e * x - k2) * h`.
- jackmain/unk_800A4E94.cpp: `Class_800A5794::fn_80006220` reschedules itself through
  `fn_80191558_inline7(this)` (its task base is at 0x10).
- elem/unk_8014BEAC.cpp (ARAM blocks, linked): the allocator walks the free list with a
  `Class_80182020_It` and reads the block through `it.unk0` at every use (the iterator lives in
  memory); the new block is written to `r` directly. The synchronous copy `fn_8014C614` calls
  the asynchronous `fn_8014C4F0` (inlined) with `fn_8014C7A4` and `&done`. `fn_8014C750` is an
  unreferenced copy of ResourceFile.cpp's round-up. Data: an unreferenced `.sdata` word after
  `lbl_803BF1A8`, the list `lbl_803C0238` is one 8-byte symbol, and `.bss` ends at `8036C9D8`.
- elem/mud/unk_80156398.cpp (text cursor): `fn_80156398` is `static`; the formatted print uses
  one `va_start` for both `vsnprintf` calls. The newline's scaled vector is stored twice in the
  original (two temporaries; unresolved).
- game/unk_800F54D0.cpp: the camera's `fn_8014A3B4` is `if (unkBC) return ...; return 0;`; its
  bounds grow a box of `(p, p)` with a half-width vector (see the note in the function).
- jackmain/unk_800CC354.cpp: the record's box update `fn_800CD2F4` and its constructor are
  ordinary functions defined before `fn_800CC354` (deferred); the update builds
  `Class_80039DD0 box(unk78, unk78)` and grows it with `-=`/`+=`.
- game/unk_800F0768.cpp: the bone and attachment constructors (`Struct_800F5360`,
  `Struct_800F4A60`) are ordinary, defined after `fn_800F4AFC`, and zero the pose with
  `std::fill_n`.
- elem/mud/gamecube/streaming-lowlevel.cpp: the volume ramp's members are ordinary functions
  after the class (emitted first in the deferred block); its step is `if (n != 0) {...}`. The
  channels' voice pointers are volatile; `AXVPB` has `sync` at 0x1C (as in the SDK) and
  `AXPBSRC` is seven halfwords (its ratio written as one word). The music setup copies both
  coefficient sets with one `memcpy` and frees the buffers with `while (i-- > 0)`; the voice
  setup keeps format/loop/current/end in locals and picks the channel's side with a `switch`;
  the position query's format `switch` has an empty `case 0x19` (PCM8: it sets the tree's root).
  The position query reads the voice pointer once more, unused, before the format test (an
  expression statement), and the volume's clamp is an inline with the bounds as parameters.
  Linked: its `.bss`, `.sdata` and `.sbss` splits end at its last variable (dtk's coarse
  `lbl_803BF200`/`lbl_803C02B4` covered unreferenced words, now `auto_` units).
- elem/bent/unk_801821CC.cpp (circular list links, frustum tests): built at `-O2` (the four
  small list functions come first, in source order; at `-O3` they would be deferred). The box
  test reads the max corner through a reference declared in the loop, which lets loop.c hoist
  all six corner loads.
- elem/mud/unk_80108FD0.cpp (Lua node handles): the graph accessor copies the list pointer into
  a local before the downcast; `fn_80109288` returns early (the `key` test on its own, which also
  keeps it over the inlining limit: 75 RTL insns); the handle metamethods are defined before the
  script node (their strings come first in `.rodata`). Linked: its `.sdata` split ends after the
  metatable reference, and the unreferenced `.sbss` words after it are `auto_` units.
- elem/unk_8015A5F0.cpp: the stereo pair's inline members are emitted in declaration order with
  `fn_8015AB80` (an ordinary function, the `_GLOBAL_` key) between `fn_80150C58` and
  `fn_80152068`, and the constructor has an out-of-line copy; no arrangement found gives both.
- elem/mud/sim.cpp: the request constructor `Struct_801431E0` is inlined into the sim's
  constructor (the first function) but also emitted between `fn_8014316C` and `fn_80143204`;
  as an ordinary function there the sim's constructor calls it instead (unresolved).
- elem/mud/unk_801055C0.cpp (node registry, linked): the projector `Class_8011A4F0` has the
  members of elem/mud/unk_80116DBC.cpp's copy (a `std::vector<unsigned short>` at 0x30) and no
  user constructor; the vector constructor's default `allocator_type()` temporary is the 8 bytes
  of frame its `fn_80106344` copy has.
- elem/bent/unk_8017CF2C.cpp: the Morton key `fn_8017D084` builds each axis's spread bits in its
  own `unsigned long long` local, then ORs them with the top bit. Still unlinked: the tree's
  constructor `__14Class_8017D3F8` is emitted in source order in the original (after
  `fn_8017D268`) but deferred in ours (62 RTL insns, 72 needed); that also moves the file's
  `static const` table before `fn_80039DD0$local`'s constants in `.rodata`.
- elem/mud/unk_800FD5E0.cpp (3D labels): the quad is a named `Struct_801564CC` local (the callee
  takes a non-const reference) built from `up * s` and `right * s` temporaries; its square root
  is the shared `fn_80194800_inline6` (matched). Not linked: the split gives it 0x1C bytes of
  `.sdata` and 0x28 of `.sbss`, but only the first word of each is referenced (the font and its
  "created" flag), and the units up to gameshader.cpp have no small data of their own.
- elem/bent/unk_8018D6C8.cpp: the 4x4 inverse `fn_8018F144` (matched) is Intel's Cramer's rule
  reading `m` directly (no `src` copy) into a local `dst[16]` declared after `tmp[12]`, then
  `out[i] = dst[i] * det` (so `out` may be `m`; the callers pass `(m, m)`); three `tmp`
  products have the other operand order. The affine inverse `fn_8018F5CC` (66% to 93%) computes
  each translation component as two sums of three triple products and the determinant as
  `m00 * c00 + m10 * c01 + m20 * c02`.
- elem/unk_80171F9C.cpp (curve sampler, 56% to 95%): `int` key index, `c->unk8[...]` read
  directly (no `times` local), the next-key case as one `&&` test, a three-way binary search
  that `goto`s out on an exact hit, the key pointer computed before the `*hint` store from a
  `stride` local, the channel count after it, and the four weights precomputed (`-0.5`/`4.5`
  are double constants).
- elem/bent/unk_80184DD0.cpp: the logic gate `fn_80186864` (63% to 89%) has its cases in the
  original's order (1, 2, 3, 4, 5, 22, 6, 13, 7, 12, 8, 14, 9, 10, 11, 15, 16-21) and a
  `case 0:` on the default; each loop has its own counter (a shared `int k` keeps the counted
  loops out of `ctr`). The Euler quaternion `fn_80185EF4` (63% to 97.5%) returns
  `Vec4(...)` in each case (stored straight into the return slot), cases in the order
  3, 5, 4, 0, 2, 1. The angle comparison `fn_801854B4` (68% to 92%) tests through an `int`
  inline (`fabs(a - b) <= tol`), and its "past pi/2" branches drop the wrapped angles: only
  `fmodf`'s calls remain, the sums are compared unwrapped (a bug in the game).
  `fn_80185370` (62% to 97%) computes the three wrap inputs before the first wrap.
- elem/mud/unk_80155148.cpp, elem/mud/unk_8013864C.cpp: the bounds grow through
  `Vec v(...); box.unk0 -= v; box.unkC += v;` (jackmain/vecops.h's operators).
- jackmain/unk_8003F26C.cpp (85.0% to 88.4%): the path walkers (`Class_800438E0`, `Class_800439EC`,
  `Class_80043AF8`) move in `case 1` and take the point as a named `Struct_8009F438 p =
  path->fn_v01(i);` (the rate `unkC->unk28->unk134->unk110` is then loaded after the virtual
  call); `Class_80041E28`, `Class_80041C68`, `Class_80041FD4`, `Class_8003F754` and
  `Class_80040C0C` are if/else-if chains on the step, most with an own `unk14++; return N;` per
  arm (66% to 99.8%). The circler `Class_80041150` (55% to 96%) builds its offset as
  `Vec(cos, sin, 0) * r` with the operators and adds `rate * dt` through a conditional
  expression; the flyer `Class_8004556C` returns 1 in the `else` of its distance test; the
  pouncer `Class_800418D8` compares its distance with a double `1.65`, and its bite message
  holds an `int`.
- Functions the original keeps out of line although our drafts of them are inlinable (by our
  RTL count, each is 6-18 insns under GCC 2.95's `8 * (8 + args)` limit, and the original has
  them among the non-deferred functions): `fn_8003F3B0` (83 insns, 4 args), `fn_80046098` (56,
  1) and three task updates of jackmain/unk_8003F26C.cpp, `fn_8001509C` (unk_8000E52C.cpp,
  four callers lose ~45 instructions each), `fn_800D2498` (species.cpp, 76, 3),
  `fn_800EE050` (game/unk_800EE050.cpp, 74, 2), `fn_8012653C` (platform.cpp, 78, 2),
  `fn_800FDDC8` (unk_800FDB24.cpp) and `fn_8015AED4` (unk_8015AE30.cpp). In
  unk_8003F26C.cpp the deferred/out-of-line boundary for one-argument functions is between 53
  and 55 insns; every bound fits `8 * (8 + args) - 18`. Not the ProDG version (3.5-3.9.3 all
  agree), `-g`, `-fno-omit-frame-pointer` or `-finline-limit`; the cause is unknown, so these
  stay NON-MATCHING (padding them is ruled out).
- jackmain/unk_8004A994.cpp: `fn_8004E1B4` (clear + `push_back(-1)` on the ignored messages) is
  in the deferred block although it has 197 RTL insns: it was declared `inline` (the limit is
  then 10000), which lets `fn_8004BC68` inline it (73% to 100%).
- elem/mud/gamecube/soundchan.cpp (an `-O2` file): everything after its static initializer
  (destructors, accessors, `fn_80151ACC`, `fn_80151B08`..`fn_8015229C`) was `inline` (at `-O2`
  only inline functions are deferred and inlined); the voice helpers are defined before the
  functions that inline them.
- elem/mud/ResourceFile.cpp: the resource file's constructor is defined before `fn_8013A698`,
  which inlines it (with `fn_8013B720`/`B728`, keeping the deferred order).
- elem/unk_8016EB18.cpp (61% to 74%): a curve's keys are a `Struct_8016EB18_Keys` at 4 (count,
  self-relative offset) with the accessor; its destructor is an ordinary function after
  `fn_8016F2EC` (called out of line there); the search tests `t >= k[mid]` first and the
  segment returns the value first when its tangent is infinite.
- elem/mud/unk_8013F730.cpp (81% to 91%): the shader copy is `*unk1C = *src` (colours are
  `Struct_8013F730_Colors`, four `Vec`s and a float, block-copied; `unk44`/`unk4C`/`unk50` are
  ints), and the update writes the 13 colour floats out one by one.
- elem/mud/gameshader.cpp: `fn_801050BC` and `fn_8010517C` are the last deferred functions,
  defined after `fn_801041B8` (which calls the first out of line).
- jackmain/pignodes.cpp: the spawner reschedules through `fn_80191558_inline8` (unlink, then
  `fn_80191498`'s body), a non-member inline in elem/bent/unk_80190F58.h (89.9% to 91.9%).
- elem/mud/unk_80116DBC.cpp: the projector's cells are a `std::vector<Struct_800FB90C>` (the
  insert path copies element by element), as is the context's cell list.
- game/unk_800F5AE0.h: the near plane's half width takes the length of a
  `Struct_8014BD20(1.0f, 0.75f)` (the original stores it to the stack and computes the length at
  run time; ours still folds `0.75 * 0.75`).
- jackmain/unk_800A4E94.cpp `fn_800AB654` (idle animation, 54% to 100%): the 1/9/10 block comes
  before the 0xC-0x24 range, each sound choice is its own `return fn_80005A98(K, 0)`.
- elem/unk_80145348.cpp (streamed music, 78% to 97%): the functions read the streamer state
  `lbl_8035C7E0` directly, not through a `Class_80146B78& s = ...` local. Each direct access
  expands to its own address pair before CSE merges them, and that RTL is what keeps
  `fn_8014594C`, `fn_80145FDC` and `fn_801460B0` out of line. `fn_801454F8` also needs its two
  early returns (65 insns; one combined test gives 63, under the limit of 64). The main update
  `fn_80146154` (0% to 100%) declares `a` before `b`, tests `if (a)` first, and stores
  `unkE4, unkE8, unk40, unkE0`.
  - The free-list moves pass the front node straight to `fn_801821CC`, which relinks it
    (`unk8.fn_80182020_inline3(t)`, no pop inline). `fn_80145848`'s loop is
    `if (!empty) do {...} while (!empty)`.
  - The ring test returns `bool`.
  - The negative modulo keeps `x + 1` in its own variable (`unsigned long y = x + 1`), so
    `n - (x + 1)` isn't folded to `(n - 1) - x`.
  - The volume and fade clamps go through `fn_80145FDC_inline(x, lo, hi)`, whose bounds are
    reloaded at each use.
  - The volume's base dB is its own variable (`base`) next to the result.
  - `fn_80145EA4` names the read size before the call.
  - `fn_80145348` stores `unk28` first and tests the "same format" case first.
  - A track's name is a `Class_8008D2AC<0x104>`, assigned from the `const char*`.
  - `fn_8016F43C` is declared as unk_8016EB18.cpp defines it: `(const Struct_8016F43C*, const char*)`.
  - `Class_80146E8C`'s constructor is defined right after its class, before the streamer's
    in-class constructor, which inlines it into the static initializer.
- elem/mud/platform.cpp: the zone reference `unk1C4` is a
  `Class_801960B8_Ref<Class_8012653C_Zone>` (elem/unk_801960B8_list.h). `fn_8012653C` relinks
  it with `fn_801960B8_inline3(list)` and calls the old zone through its `operator->`. That
  makes it 80 insns (limit 80), so the destructor calls it out of line, as the original does
  (0% to 100%).
- elem/mud/unk_800FDB24.cpp (92% to 97%): the effect handle `Class_800FE1A0` derives from
  `Class_801960B8_Ref<Class_8011127C>`. Its relinks are the Ref's `operator=` (`= 0` keeps the
  null test), and its destructor is just `fn_800FDDC8()`.
- jackmain/species.cpp: the animation sounds' map is a `Class_800D3E00`, a class derived from
  the `hash_multimap` with no constructor of its own. Its synthesized constructor is out of line
  (the first deferred function, renamed in symbols.txt), as in the original.
  `fn_800D2498` passes the path to the lookup through `char* b = buf` (97.5%), but it is still
  inlinable here (77 of 88).
- elem/mud/unk_8013864C.cpp's static initializer (59% to 99%):
  - The two texture-space matrices are `Struct_8035AEA8`s built by a 16-value constructor
    (that also gives the original's constant order).
  - The fixed shadow direction defaults to (1, 1, 5).
  - The unit box is two `Vec` globals, `lbl_8035AFE4`/`lbl_8035AFF0`.
  - The four `.sbss` settings come before them in the source.
- jackmain/savegame.cpp: a save slot's level, start spot and level list are
  `Class_8008D2AC<0x50>`s; the slot constructor's array construction then keeps it out of
  line in the static initializer, as in the original (87% to 89%). missiontracker.cpp reads
  them with `.unk0`.
- elem/mud/unk_801362A4.cpp: the shader registry has a user constructor, defined `inline` in the
  `.cpp`, before the global. With an in-class constructor in the header, elem/unk_8015A568.cpp
  (linked) instantiates the multimap's constructor at parse time and gains a `__node_alloc`
  pair, which breaks the DOL. The `renderer/reuse shaders` setting is defined before the
  registry.
- elem/unk_801605F4.cpp's static initializer (75% to 99.9%): the projections are a `Mat[8]`
  (an empty constructor loop), and the texture list head `lbl_803C0320` is defined before
  `lbl_8037EDE8`.
- game/unk_800F5AE0.h: `fn_800F5AE0_inline(const Struct_8014BD20& s, float a)` takes the screen
  size and the half angle in radians; its callers pass `Struct_8014BD20(1.0f, 0.75f)` and write
  `fov * 0.017453292f * 0.5f`. The static initializers' arguments are then one folded constant,
  as in the original; a multiplication inside the inline is never folded. With the struct as an
  argument its constants come before the angle's in the pool, and its first field is read back
  from memory (the camera constructor, 60% to 98%).
- game/unk_800EE050.cpp: the label function goes through a `Class_8008D2AC<100>&` to `unkFC`
  (86% to 95%). The fill tests `*p != 1` first in its self-relative inline and counts with an
  `int`. The preview placement zeroes the direction's z through `dir[2]`; its address is in a
  register, so CSE folds `z * z` in the length, as the original does (89% to 97%).
- Inlinability also has a size check on UIDs: GCC 2.95's `function_cannot_inline_p` rejects a
  function whose `get_max_uid()` exceeds 3 × the insn limit. Skipped line notes count too
  (`emit_note` bumps `cur_insn_uid` without emitting the note), about two per statement line.
  Forty `(void)0;` lines in `fn_800EE050` (UID 176 to 256, limit 240) took it out of line.
  None of the open cases is near the UID limit, so this isn't their cause.
- elem/rancid/gamecube/rancid.cpp (72.7% to 88.2%):
  - The scratch allocator `fn_80169464` is one `inline` function. It is defined right after
    `fn_80165AD8`, which calls its out-of-line copy (at the deferred position, `-O2`); every later
    function inlines it. It rounds `size` up after the assert, and the inlined copies keep that as a
    parameter copy (`mr r28, r25`).
  - The eye and view setup (`fn_80167674`, `fn_80168BD0`): `Mat inv = view;` then an inline
    `Vec fn_80167674_inline(Mat& m)` that inverts in place, transforms the eye and returns
    `Vec(r.x, r.y, r.z)`. The reference parameter becomes a constant frame address, so the target
    recomputes `addi r3, r1, 0x48` for each call; at the frame base it stays a register. The asm
    routines `fn_8016C46C`/`fn_8016C600`/`fn_8016C76C` are `extern "C"`.
  - The format and array switches of `fn_80165E7C`/`fn_80167674` are real `switch`es; `fn_80165E7C`'s
    first one has an empty `case 0: break;` (its tree tests `> 2` first).
  - The vertex format table `lbl_8023E960` is an array (`[0]`, the skin's `[1]`, `[kind]`), not
    small data; the attribute cache is `lbl_803BD8B0[fmt][attr]` (from attribute 0). The format
    lists are `GXVtxAttrFmtList` (`frac` is a byte).
  - The FIFO is `((volatile Struct_CC000000*)0xCC000000)->unk8000` (as in elem/unk_8015FB00.cpp),
    which gives `lis 0xcc01` and `-0x8000`; the direct vertex writes go through the SDK's
    `GXPosition3f32` etc., one field per argument.
  - The skin's three group lists are `{count, offset}` pairs whose `operator[]` recomputes
    `(const char*)&unk4 + unk4` for every field; the loops are counted (`bdnz`).
  - The colour bytes: `floor(c * 256.0f)` clamped as `int v; if (i > 0) { v = 0xFF; if (v > i)
    v = i; } else v = 0;` (the 255 stays in a register as the compare's first operand), returning
    `int`. The environment map uses the same inline. The fog's near value is 0.1f.
  - Each video mode centres a smaller display with its own literal `if (w < 0x280) ... >> 1`
    copy; cross-jumping merges the identical ones.
  - `fn_801691D8` keeps four float compares and two flag tests with nothing after them; neither an
    empty `if` nor a dead assignment reproduces it.
- elem/unk_8015AE30.cpp: the TEV setup's per-stage words at 0x20C and 0x22C are two `int[8]`
  arrays (`elem/unk_801641F0.h`); `fn_8015AE30` indexes them with a local `int stage = 0` (the
  original's `stwx` with a zero register), the operation arrays with literal `[0]`. The point
  cross `fn_8015CE80` is `fn_8015BC74(p - d, p + d, c, frames)` three times (54% to 71%); the
  original also copies `d` into a fresh 16-byte slot for each `+`, and its `p - d` result sits
  below `d` in the frame, which neither a by-value `operator+` nor a temporary-initialized `d`
  gives.
  - The ellipsoid's rings (`fn_8015B408`, 58% to 88%): the vertex array is declared before the
    index array, the counter is an `int`, each vertex builds its direction twice as a
    temporary (`c + Vec(co, s, 0) * r` and `(Vec(co, s, 0) / r).fn_80194800_inline3()`, whose
    division result sits below its argument), and `j = (i + 1) % 16` comes after the vertices,
    just before the six index stores.
  - The point marker `fn_8015BA64` takes its colour as a second parameter (the original passes
    its incoming `r4` to the colour setter; renamed in symbols.txt, it has no callers). Its
    vertices still copy the temporaries through frame offsets where the original keeps each
    temporary's address in a register.
- jackmain/unk_800CC354.cpp: the spawner's constructor `Class_800CC4F4::Class_800CC4F4` matches
  100%, but the original keeps it out of line (non-deferred, and `fn_800CD3C0` calls it after
  `__builtin_new`), while ours has 45 RTL insns (max UID 109) against a limit of 72, so ours
  inlines it into `fn_800CD3C0` (0%). In the same file `fn_800CD2F4` (60 insns, UID 137) and
  `fn_800CD3C0` (56 insns, 0 arguments) are deferred in the original, so a UID-based limit
  doesn't explain it either; nothing else in 2.95.3's `function_cannot_inline_p` applies (no
  static locals, varargs, alloca or EH notes).
- elem/mud/unk_80130518.cpp (the particle pool; 91.6% to 95.7%):
  - The ranges are walked with `Class_80182020_It` (`elem/bent/circular.h`, which now also has
    `--` and a `bool ==`).
  - The compaction `fn_80130ADC` (54% to 95%) is `It last(&unk8); --last; if (last != It(&unk8))
    { ... }`; every field access goes through the iterator again
    (`static_cast<Class_80131D94*>(it.unk0)->unk8`), so the original reloads it from the stack
    each time.
  - The resize `fn_801306A4` (58% to 95%) grows first and shrinks in a trailing `else if (n < cap)`.
    Its neighbour tests use `==` (tested directly, while `!=` is materialized); `where` is an
    iterator (`It where(0)`); the scan backwards `for (It it(unk8.prev); ...; --it)` handles the
    start of the storage after the loop.
  - The shrink `fn_80130A00` passes `unk18 + (unk18 >> 1)` (the draft passed `unk18`).
  - `fn_80132228` copies `begin` into a local pointer and stores `unk20` before `unk24` (100%).
  - `fn_80132380` loads `unk98.unkC`/`unk8` before the call `fn_80132484()` in the argument list,
    as inline accessors would (calls are expanded first, right to left). The header is
    `#pragma interface` and the unit has no accessor copies; a pair of file-scope `const&`
    accessors only gives 85.7%, so it is left as is.
- elem/bent/unk_8018A2F8.cpp (vector operator node and MD5) is an `-O2` file: the operator name
  lookup `fn_8018AC2C` sits in source order and the MD5 digest `fn_8018B9E4` calls MD5Init
  (100% with a `Struct_8018AC40* c = &ctx` pointer, the address in a saved register). The
  operator node `fn_8018A2F8` (93%) takes `&in[1]` per case: cases 0-2 are `*out = in[0] op
  in[1]` through reference operators, the loops index `in[0][i]`, `in[1][i]`, `(*out)[i]`, the
  cross product and the distances are reference inlines, `(*out)[0]` is written before the
  zeroed components, and the final NaN/infinity sweep tests each component through an inline
  taking the float by value (its own stack slot). Cases 13 and 14 come in that order. MD5Update
  copies the leading bytes to `ctx->unk18 + 64 - t` with `t = 64 - (t & 0x3F)`, and MD5Final pads
  with `count + 8`.
- elem/bent/unk_8017E22C.cpp: a row of a `Vec4` by-value temporary read as a `Vec` goes through
  `fn_8017E22C_inline10(const Vec4&)` (returns `*(const Vec*)&v`): its reference parameter keeps
  the temporary's address in a register, which the original shows for every row copy and
  partial sum of the box corner `fn_80180468` (53% to 86%; plain `(const Vec&)` casts fold the
  addresses). The capsule box `fn_8017F14C` (49% to 62%) builds its centre and axis in one
  `Vec d` (assigned, not initialized) and normalizes it in place. The original also reuses `d`
  for `cross(up, d)` with `up` built in each arm of a conditional argument; that form is closer
  by instruction sequence, but objdiff aligns it at 14% because of the branch our draft can't
  produce: `if (r2 == -1.0f) r2 = r;` stays a branch in the original, ours becomes two `fsel`
  (a double literal still converts, in double precision).
- elem/mud/unk_80114CD4.cpp (the node pages of the debug menu, 92% to 95%): the node-list
  vector `Class_80114CD4_Vec` has its own member `unk10` (the longest name, `0x10` past the
  in-place vector), widened by a member inline with an always-store maximum, and no
  destructor of its own (the base's loop is the only one). The submenu inline takes its colour
  as a parameter (the `1` is loaded before the `new`). The relative pointer is
  `*p == 1 ? 0 : p + *p`, the digit count `n < 10 ? 1 : (n < 100 ? 2 : 3)`. The levelSwitch and
  pSystem accessors are members (`Class_80119CA0`, a local `Class_8011C9D8` declaration). The
  MEL dump `fn_8011551C` (86%): opcodes are `int` from the byte, branch offsets
  `(signed char)` (the draft's unsigned offsets were wrong), and the two `pc` loops have their
  own counters (the second is in memory for `labels.find`). The particle component loop
  recomputes its end `rel(t + 0x38) + count` every iteration.
- elem/mud/platform.cpp (91.7% to 98.9%, 45 of 47 functions at 100%):
  - **Collision virtual `fn_8014A8A4`** (70% to 93%):
    - Both scale matrices go through `fn_8014A8A4_inline(m, x, y, z)`. Its float parameters copy the constant 1.0f into a saved FPR, which the original shows; elem/mud/unk_80109E6C.cpp has the same.
    - They are adjacent in the frame, so they are probably one two-matrix struct (the terrain passes only its address).
    - The concatenated pair comes from the inline `fn_8014A8A4_inline2(pair, a, b)`, returned by value into an initializer (`fn_8014A8AC` uses it too, to 100%).
    - The frame test is computed before the speed test.
    - All three transforms of the hit point go into one `p`.
    - Rows are read through a by-value position accessor `fn_8014A37C_inline(const Mat&)` written `Vec(m.unk0[3][0], m.unk0[3][1], m.unk0[3][2])`; `*(const Vec*)m[3]` folds the row address.
    - Open: `moving` sits in cr4 in the original.
  - **Small fixes:** the transform getters return `fn_8014A398_inline2(...)` directly. The map's comparator derives from `std::binary_function`. The creator is `if (f) return f(p); if (!g) return create; return g(p);`, and the name is clamped by a by-value min. The constructor uses member initializers. The array templates hoist `T* e = p + n`.
  - **Header:** `fn_8008D688` (platform.h) is `if (p) return new (p) T(arg); return 0;`, which takes every copy in jackmain/unk_8008B878.cpp to 100%.
- elem/unk_8016CF20.cpp:
  - `fn_8016D1B0` takes `(mesh, float r, ...)` and an `unsigned long` mask. The mesh-first order also raised the function itself, and the terrain passes `seg->unk18` without zero-extending.
  - Its hit `Struct_8016D1B0` is 0x40 bytes: the platform's local hit ends at 0x68. platform.h now defines it, with `Struct_80126684_Hit` deriving from it and adding the velocity.
- elem/mud/unk_80109E6C.cpp (terrain, 12 of 13 functions at 100%):
  - The outside-the-box path assigns `Vec(0, 0, 1)` and a surface temporary, `Struct_80109E6C_Surface(flags | 0x8000)` (platform's `Struct_8012883C`).
  - The velocity is zeroed with `fn_80194800_inline4`.
  - The draft's 3-argument `fn_8016E138` call was missing the mask, which is the caller's `c` (already in r6).
- jackmain/unk_80065CA8.cpp (89.2% to 90.5%):
  - **Collision virtual `fn_8014A8A4`** (66% to 94%): z-scaling and componentwise-product inlines, with `Vec(1, 1, k)` as a temporary. The surface is a `Struct_8012883C(0x8011)` temporary. A failed hit is an early return.
  - **Transform getters:** `fn_8014A8DC` (100%) is `inline(this, p) + unk158`, with the scale inside the inline. `fn_8014A8BC` (99.9%) passes a named `d = p - unk158` to an inline that conjugates the rotation; the named local puts the argument before the return slot.
  - **Placement `fn_800683D4`/`fn_800684C4`** (67% to 97%): `p` with the height added is built before the call, then `unk148 = rot` and `unk158 = p - o`, with `o = fn_800683D4_inline()` returning `Vec(0, 0, 0)`. A `Vec(0, 0, 0)` temporary or local is built through a `this` register and its constants aren't forwarded; the by-value return is.
  - **`fn_80068728`:** the 2-byte cell id is declared before the cell list (its slot comes after optimization, so it still sits above the list).
  - **Open:** in `fn_80066E68`, `unk17C = 0` folds the null test, which the original keeps. The owner's list base may not be at offset 0.
- jackmain/unk_80065CA8.cpp, continued (90.5% to 93.4%):
  - **Bone offsets** (`fn_8006B0C8`/`fn_8006B21C`, 78-79% to 99.2%): they go through `fn_8006B0C8_inline(model, bone, unk190, time)`. The time is the last argument, so `unk190` is read with the condition and stays in a saved register, while the time's calls (`fn_800F4F54()` first, then `t * unk138->fn_800F4EC4()` with `unk138` reloaded) come after it. The zero offset uses the setter, and the results are `unk148 = rot; unk158 = to - o`.
  - **Weak reference:** `unk17C = 0` in `fn_80066E68`/`fn_v22` (both to 100%) needed `Class_801960B8_Ref::operator=(T*)` to convert into a local first (`Class_801960B8* list = p; fn_801960B8_inline3(list);`). The 0 is then set before the unlink loop and still tested after it.
  - **Mission tracker:** the file now includes jackmain/missiontracker.h. Its scale functions are members, and `fn_800685B8` (99.8%) returns `a * g_pMissionTracker->fn()` from each case, with case 0's block last in the first switch.
  - **Effect timer `fn_80068070`** (78.5% to 99.8%): the timer's local static is initialized through an inline call, `fn_80068070_inline(90.0f)` (1/x). That makes its initialization dynamic (guard `lbl_803BFB10`) while the value still folds to the pool constant. The dead-effect branch comes first (`if (v <= 0.0f || !alive)`).
  - **Visibility `fn_80068980`** (86% to 93.6%): `float l = (m - c).len2();` is a statement of its own, and the other side is a scalar squared distance (`fn_80068980_inline`), so the condition has no class temporaries.
  - **Smaller fixes:** `fn_8014A904` uses the by-value transform inline. In `fn_800FDADC` the case order is default, 0x10001, 0x10002, 0, the setters are used, and case 0x10002 sets `out->unk40 = Quat(0, 0, 0, 1)` (its 0x10001 copies are word copies inside a placement-new null check: open). `fn_80068834` has an `int` count, and `fn_8006BC90` returns early.
- game/unk_800F0768.cpp (82.2% to 82.7%):
  - **Bone getters:** `fn_800F0F28`/`fn_800F0FEC` call the deferred samplers `fn_800F4CA0`/`fn_800F4DA4` with `(&v.unk0, 8, 11)`; they are inlined there.
  - **Clamp forms:** `fn_800F4DA4`'s clamp has the lower bound in an else (`fn_800F0768_inline6`); `fn_800F4CA0` and the other two users keep `fn_800F0768_inline5`.
  - **Declaration:** `fn_8016CA48` takes `unsigned int` bounds.
  - **Channel accessors:** both return 0 early, and `fn_800F4FF4` reads through a `const Channel&`.
- jackmain/unk_800A0344.cpp (the follow camera, 82.1% to 93.7%):
  - **Constant directions:** the sweeps' `Vec(0, 0, -1)` and the cross products' `Vec(0, 0, 1)` are inlines returning them by value (`fn_800A0344_inline5`/`inline6`). Their values are then forwarded (and the multiplications by 1 folded), which a `Vec(...)` temporary, filled through a `this` register, doesn't give.
  - **Sweep loops** (`fn_800A3C1C`/`fn_800A3F04`, 73% to 95%): `for (;;) { Struct_80149624_Hit hit; if (!sweep) break; if (4 < i) return 0; ... }` with the success code after the loop, `if (!(0.0f < t && t <= 1.0f)) return 0;`, and the new end point through a lerp inline `fn_800A0344_inline7(at, to, t)`. That inline's product temporary is freed when it returns, so the next temporary reuses its slot and its stores die, which leaves the original's `fmadds`. A copy `Vec a = at;` before the call puts `at`'s copy below `unk7C`'s.
  - **Assignments:** `fn_800A267C`'s `a` and `p` are word copies, so they are `Vec a; a = at.unk0;` (`Vec`'s copy constructor copies floats). Its rotation goes through the usual rotated-vector inline (`d = fn_800A0344_inline9(q, d)`).
  - **Argument copies:** `fn_800A3254`'s callers pass `Vec(unk90)`/`Vec(unk100)` copies, and `fn_800A0D10` also passes `Vec(look)`. `fn_800A24EC` subtracts from `Vec(lbl_803BEB9C->unk88)`. In `fn_800A2148` the offset is one expression, `-fn_800FCD74(unkC8, unkC0) * unkC4`, and `dist` is declared after it.
  - **Message handler** (`fn_8014A464`, 85% to 98%): the mode message is an if/else-if chain, the heading limit tests `!m[3]` first, and the shake clamp sets the lower bound in an else (`fn_800A0344_inline3`, also used in `fn_800A3254`).
  - **Update** (`fn_8006F964`, 88% to 99%): globals are read directly (no `hud`/`s` locals), `k` starts at 0 with an else-if, and the new position is a named `n` assigned after `unk10C = unk90`.
  - **Smaller fixes:**
    - `fn_800A0344` tests `zz >= 36.0f` first and scales the 2D part through `fn_800A0344_inline10(p, 4.0f)`.
    - `fn_800A160C`'s stick loop uses a reference and `0.0f < len` (100%).
    - `fn_800A16CC` computes `bool busy = anim - 0xC6 <= 3;` early and sets `unk124 = 2` last.
    - `fn_800A33F0` uses `look += Vec(a, b, c)` and updates `unkE8` first.
    - The state's `unk1C` is an `int`, as in the other two definitions.
  - **Open:**
    - the constructor's 80.0f pool slot (98.1%);
    - `fn_800A4BA0`'s screen-size read-back (74%);
    - the `this` copy in `fn_800A4DE8`;
    - `fn_800A0D10`'s frame (90%);
    - the overlay map's `_M_erase`, which comes after the `__node_alloc` pair in the original (the unsolved early-instantiation case in CLAUDE.md).
- game/unk_800E7FA8.cpp (the gun, 86.2% to 99.0%):
  - **Barrel name:** `std::string name = "m_gun_";` is copy-initialization. GCC elides the copy but still instantiates the string copy constructor, which is the original's unreferenced copy next to `basic_string(const char*)`. A negative barrel is an early `return`, and the character is passed as a plain `fn_800E933C()` (the implicit conversion's null test).
  - **Fire functions** (68-72% to 96%):
    - `fn_800E9674` reads the timer through `Class_800DFF98& t = unk48` and returns 0 early;
    - the offset is `cond ? Vec(0, 0, -50) : Vec(0, 0, 0)`;
    - the direction is the usual rotate-and-return inline (`fn_800E7FA8_inline`).
  - **Others:**
    - `fn_800E85FC` copies `*at` over `from` as a `Struct_800C1388_At`, and converts the damage in each arm;
    - `fn_800E94A4` uses `if (p && p->unk58) {...} return 0;`;
    - the constructor initializes `unk3C` and `unk40` in its member list.
- elem/unk_8015EC1C.cpp (lights, 79.7% to 96.8%) now has a header, `elem/unk_8015EC1C.h`, with the class `Class_8015EC1C` and every prototype. Its callers used other placeholder types and argument orders, so their calls named functions that don't exist:
  - elem/mud/unk_80116DBC.cpp's `Struct_8015EF9C`;
  - unk_80132524.h's `Struct_80132764_Light`, which is also used in cellportalgraph.cpp, gameshader.cpp, unk_800F9224.h, unk_801362A4.h and unk_801641F0.h.
  - **Fields:** `Vec4` colour at 4, `Vec` position at 0x14, `Vec` attenuation at 0x20 (constant, linear, quadratic), and `Vec4` position plus reach at 0x38. Whole-vector setters copy words.
  - **Constructor:** an ordinary out-of-line function at the top of the file (over the inlining limit, so `fn_8015EF9C` calls it), with a member initializer list. Our build then keys the static initializer stubs to it, so symbols.txt now names them `_GLOBAL_.I/D.__14Class_8015EC1C`.
  - **Signature fix:** `fn_8015F7D0` takes `(light, const Quat& q)` and stores `q.fn_8018EF6C()`; the caller passes the rotation in r4. Its symbol was renamed.
  - **Setters and copies:**
    - `fn_8015F904` sets the sphere with `Vec4::fn_80194800_inline9(const Vec&, float)` (new);
    - `fn_8015EE88` tests equality through an inline returning `int`;
    - `fn_8015F9F8` is `return fn_8015F9A0(lbl_8037EAD8[i]);`;
    - the sphere test in unk_80132524.cpp copies the whole `Vec4` (`Vec4 s(l->unk38)`).
  - **Template copy:** the `find` copy here is `$local`; unk_80132524.cpp has the first copy.
  - **Open:** `fn_8015ECBC`'s 3.0f comes before 0.001f in the original's pool.
- elem/mud/unk_80132524.cpp (85.6% to 90.0%):
  - **Adding a light** (`fn_80132764`, 66% to 93%): the "on" flag is tested first, then `fn_80133928() ? f & 8 : f & 4`. The original returns when `std::find` doesn't find the light, so it only adds a light that is already in the list (reproduced as written). The push is the size-based push (`fn_80107BB0_inline6`), and the box centre is `(min + max) * 0.5f` through a file-local `operator+`.
  - **Removing a light** (`fn_801339AC`, 72% to 94%): through a reference to the list, it is `std::copy(p + 1, end, p + 1)`. The original copies onto itself and never shrinks the list (a bug, kept).
  - **`fn_80132914`:** `n` is an `int`, and a local `self = this` is what `push_back` takes by reference. The original reloads it from the stack for the call.
  - **Open:** `fn_80132764` compares the count with an unfolded 5 (`cmplwi 5` + `bge`).
- elem/mud/unk_80107BB0.h: the in-place vector's copy constructor fills through a local pointer and stores the end once, like its assignment (no `unk8(begin())`). That raised unk_80107BB0.cpp (80.6% to 88.5%), effectGraph.cpp, unk_80132524.cpp, nodegraph.cpp and nodemenu.cpp.

- jackmain/aicombat.cpp (90.8% to 92.5%):
  - **Message handlers:**
    - `fn_80020DD0` and `fn_80025978` (64%/73% to 99%) test `fabs(r) < PI/2` with the block/stagger branch first, then `unk1B8 == 0` first, and scale by a float `0.25f`. `fn_80020DD0` is a `switch` with `case 0x1D: case 0x1E: case 0x1F: break;`.
    - `fn_8002706C` (78% to 93%): when blocking, a random counter-attack (`c->fn_8006B858(0)`) falls through to the hit code after the `if`, and the block and not-blocking cases `break`.
    - `fn_80033128` and `fn_80036BFC` (74%/71% to 95%/97%): `Mat m;` is declared first and set by `m = fn_8001C964_inline2(s, t)` (the concat inline returning a `Mat`), which gives the original's two 0x40 copies.
  - **Hit handlers** (`fn_8001E2D0`, `fn_8002ADE8`, `fn_8002D850`, 70-77% to 86-93%): the push is `if (atk->unk8 && !player->fn_8006B860()) {push} else {plain hit}`, not an early return.
  - **`fn_8002550C`** (79% to 91%): the camera distance comes from a temporary difference, and the clamp is `if (0 < d2) { t = 625; if (d2 < 625) t = d2; } else t = 0;`. The shake message is a temporary built after the camera call.
  - **Top camera:** the call is `cameraStack->fn_800F681C()` (camerastack.h), not a free function (eight calls).
  - **Piranha charge** (`Class_80038B34`): `switch (unk10)` with case 1 returning 3 and `return 1;` after the switch.
  - **Open:** the unused bone copy at the start of the hit handlers (`Vec pos = ...fn_80087250(a).unk0`) reads the returned struct through a register and stores to the frame; none of the reference or inline forms tried gives that.
- Cell lists built for one effect (aicombat, unk_80006514, unk_8000E52C, unk_8004EAC4, unk_8005AC14, unk_80065CA8, unk_800A4E94; 23 places): `Struct_800FB90C id = fn_8014A850(c);` comes before `Class_80107BB0_Vec4 cells;`. Constructing the list after the call lets the push fold its null test. JackArmor, pickup and unk_8008DA04 keep the old order (no gain there).
- jackmain/unk_8000E52C.cpp (87.8% to 88.9%):
  - **Hit message:** its local copy of `Struct_80006514_Msg` uses member initializers (the position is copied as floats), like the shared one in unk_8000E4D0.h.
  - **`Class_80017300`** (71% to 98%): every branch of case 4 computes the player's local position itself, and the first branch has its own `unk14 = 2; return 0;`.
  - **`Class_800197E8`** (72% to 89%): `switch (state) { case 0x48: case 0x49: break; default: ... }` (separate compares), and the push direction is `(a - b).fn_80194800_inline3()`.
  - **`Class_800163D0`:** the direction is the local position modified in place, with z through `v[2]`.
  - **Open:** `fn_8001509C` (the `Class_80015168` factory) is inlined into its four callers in ours and called in the original; it is one of the "under the limit" functions.
- jackmain/unk_80006514.cpp (88.6% to 91.2%): this file reuses vector locals: `d = mid + d`, `d = player - d`, `d = c->fn_8014A8DC(l)`, written back into the existing `Vec` (word copies) rather than into new locals.
  - **Midpoint:** `(a + b) / 2.0f` through vecops' `operator/`, which also explains the `fdivs` of two constants.
  - **Height clamp** (`Class_80009C40`): written in place through `d[2]`.
  - **Attack-and-remove:** the old shared inline `fn_80006514_inline3` was two written-out cases (7 and 15). Each ends with `unk14++; return 3;` after the hit message and falls into the next case's `fn_v22(1)`. The inline is gone.
  - **Bat robot spawn** (`Class_8000B5C0`, 88.5% to 91%): the descriptor is in its own block, so it is destroyed before the count test.
  - **Changes elsewhere:** scoping the descriptors the same way in unk_8004EAC4.cpp and unk_8000E52C.cpp scores lower.
- jackmain/unk_8004EAC4.cpp (90.6% to 91.9%):
  - **Treads boss** (`Class_8005630C`, 83% to 92.5%): the "dead" path is inside case 0x16 (`if (3 < ++unkFC) { dead: ... }`), and the test at the top jumps to it. Case 4 writes both turn branches out, each rotating `d` with the rotate-and-return inline (`fn_8004EAC4_inline4`, the same as other files' file-local copies) and calling `fn_80049644`.
  - **`Class_8005117C`** (84% to 90%): `pos = c->unk7C; pos = pos + d;` in the loop, with a float `2.0f`.
  - **Open:** `Class_800558C8`'s step test is unsigned (`cmplwi`). The unsigned forms move its return-1 block to the end of the function (81.7% to 81.1%).
- Callee declarations fixed (one or two calls each): the resource lookups `fn_8000E418`/`fn_8006CAE0` take a `Class_8013EA5C*` in effectnode.cpp, unk_800FDB24.cpp, unk_80116DBC.cpp and unk_80153C68.cpp.
- jackmain/unk_800A4E94.cpp (88.1% to 88.3%):
  - **Slope slide** (`fn_800B2654`, 61% to 81%):
    - an unused `d = velocity - in->unkC4` at the frame base;
    - `up`, `push` and the rotation are declared first and assigned later;
    - `push` is one expression, `velocity + in->unk108 * s + down * fall`;
    - the support point is passed directly, and the "below" point as a temporary argument.
  - **Up and down vectors:** they come from by-value inlines (`fn_800A4E94_inline4`/`_inline5`, like unk_800A0344.cpp's pair). Their stores are folded and the values forwarded. Kept in four places.
  - **Pole grab** (`fn_800B3DA8`, 72% to 95%): the two ends are `Vec(unk28->unk7C) ± dir * 0.5f`, with a float copy of the position into a temporary. The grab point is built straight from three position calls.
  - **Open:**
    - the head turn `fn_800BC6A4` reuses slots for its rows and matrix in a way not reconstructed yet;
    - `fn_800A7BC4` (the destructor's list clear) is inlined in ours and called in the original (the "under the limit" case).
- jackmain/aicombat.cpp (92.5% to 92.6%):
  - **Turn back** (`Class_80021150`, 69% to 90%): the turn-on-the-spot path comes first in its inline; cases 0 and 1 each end with `unk10++; return 0;`, and `return 1` comes after the switch.
  - **Root-motion turn** (`Class_8001F074`, 73% to 82.5%): the test is an early return.
  - **Sideways step** (`Class_800206A8`, 73.5% to 84%): it starts with a dropped `player - c` vector, a statement temporary. Its slot at the frame base is then reused by `d`, so it isn't a named local. Perhaps it was a compiled-out debug print's argument.
  - **If/else chains** instead of switches: `Class_8002D558` (83% to 88%) and `Class_800251C0` (76% to 93%). The latter returns from each step, and its random number is compared signed (`(int)fn_801941C0(100)`).
  - **Open:** the original keeps two inlined copies of a task start in an if/else (`Class_8002D558`'s case 0, `Class_80035730`'s case 0) where ours cross-jumps them into one.
- jackmain/unk_80006514.cpp: `fn_8000DBAC` (the factory of `Class_80008FE4`) is defined right after that class's update, so it is inlined into `Class_800093D0`'s update (80% to 92%). The original's deferred block interleaves each class's destructor with its factory, which shows where every factory was defined; the other factories don't change any inlining.
- jackmain/unk_8000E52C.cpp (88.6% to 89.0%):
  - **Aku's form changes** (`Class_80019104`, `Class_800192B4`, 69% to 87%): the spawn is written out in each update. The descriptor is in a block that ends after the new form's setup calls, and the step is a small `switch`. The shared spawn inline is gone.
  - **Fire wave** (`Class_800181FC`, 79% to 89%): case 11 and cases 0x19/0x26 each end with `fn_80049D84(); return 1;` (0x19 isn't in the 0x15-0x18 group). Case 0x28 tests the random value as nonzero first, 0x32 comes after it, and the default is the `return 3` after the switch.
- jackmain/frontend.cpp (87.3% to 87.9%):
  - **"Please wait" animation:** its constructor is an out-of-class definition. The original emits it but never calls it.
  - **Message box text** (`fn_800713EC`, 62% to 85%): two screen points (`(-w/2, y)` and the `(2, -2)` shadow offset), drawn at `off + unk12C + shadow` and `off + unk12C`.
  - **Header change:** the screen point's `operator+` moved from ui.cpp to `jackmain/unk_80078F5C.h`.
- game/unk_800F0768.cpp (82.9% to 84.6%):
  - **Root motion** (`fn_800F109C`, 58% to 64%): two position vectors and two rotations; the move is `*move = rotate(inv, b - a)` through a rotate-and-return inline (`fn_800F0768_inline7`).
  - **Blend** (`fn_800F1F80`, 68% to 78%): the joint flag test has its copy branch first, and the weight clamp is `if (!(w >= 0)) w = 0;` (the max inline is gone).
  - **Draws** (`fn_800F32A0`, `fn_800F36FC`):
    - they call the material setup once per branch of "has a description";
    - the fade tests are two flat `if`s on `alpha < 1.0f`;
    - the matrix helpers take `const float (*)[4]`, and the joint's inverse bind pose is `float[3][4]` (a 3x4 matrix, which their `PA3_` mangling shows).
  - **Offset inline:** `if (*p != 1) return p + *p; return 0;`, also in elem/unk_8016C46C.cpp (87.6% to 87.8%).
- elem/unk_8016AD5C.cpp (85.6% to 96.7%):
  - **Skinning** (`fn_8016B020`, 70% to 95%):
    - Each `if (blend)` arm calls its own "transform, then store back" inline (`fn_8016B020_inline`..`inline4`). Those inlines take the store's target and size as parameters: the original reads them before the transform call, in both arms.
    - The inlines take the buffer index as an `unsigned char`, which gives the zero-extend before `b + 1`. The loads index with a plain `int b = ((i + 1) & 1) * 2`.
    - The three-buffer loads of the summed groups are an inline with the source pointers as parameters (`fn_8016B020_inline5`).
    - `blend` is an `if` store.
    - The block counts are unsigned (`+ 0x1FU`).
    - The post-loop arms are in `blend`-first order, and the next two-matrix group is `g + 1`.
    - Open: the original uses one more saved register.
  - **Buffer table setup** (`fn_8016B9C0`, 86% to 98.5%): one pointer is stepped through the three buffers of each half.
  - **GX state reset** (`fn_8016AD5C`, 88% to 93%):
    - The 8-entry table is unk_801605F4.cpp's texture coordinate state (`lbl_803B96D0`, 0x14 bytes each). The reset writes its first field; the draft had the field at 8.
    - The 9-entry loop goes through a pointer to the entry.
    - The 8x26 loop goes through a row pointer.
    - The globals' store order was hill-climbed.
    - Open: the 256x16 loop's outer `i * 64` isn't reduced in the original, and its inner loop steps with `stwu`.
- elem/mud/cellportalgraph.cpp (90.2% to 93.9%):
  - **Zone update** (`fn_800F99D4`, 76% to 95%):
    - **Frustum per portal:**
      - The plane distance is read straight from the portal's plane.
      - An edge-on portal is a `continue`, so the planes' destruction has its own path.
      - `bool flip = true; if (d < 0.0f) flip = false;`.
      - The plane count is reset through a method, `fn_800F8230_inline2` (its store goes through `this`, and the add re-reads it from the frame).
      - The flipped plane is a `Struct_8018D264(-n, -d)` temporary (new constructor in `elem/mud/unk_800F9224.h`).
      - The eye is `unk10->unk0` at each use.
    - **Entry loop:** walked with the list iterator.
    - **Per shadow:** the visible path comes first, and "take it off" is the `else`.
    - **What a shadow falls on** (`fn_800F99D4_inline`): the original converts its `Vec<Entry*>` to the tree's leaf vector type before the query and back after it, through a reference.
    - Open: the original merges the two edge-plane calls' identical tails, and ours doesn't.
  - **Caster test** (`fn_800FA500`, 80% to 90%):
    - **Query wrapper:** `fn_8014928C` is declared with its real signature (`Class_8017D3F8*`, `Class_8017D3F8_Vec&`). The draft's declaration named a function that doesn't exist.
    - **Hit:** it is the shared `Struct_80149624_Hit`, whose material is a sub-object.
    - **Segment:** its first two ends are word-copied `Class_8018D264_Vec`s.
    - **Flags:** the struct has a copy constructor, so the call has no `crclr`. The flag test is an inline, which keeps the returned temporary out of the `&&` chain.
    - **Vector maths:** `to` and the hit point use a subtraction, an addition and a lerp inline.
- jackmain/unk_800C9BB4.cpp (88.7% to 96.3%):
  - **Outer flow** (`fn_800C9D00`, 85.7% to 97.4%):
    - **Case order:** cases 0x18-0x20 are in the order 1A, 1B, 1C, 18, 1F, 20, 1D, 19, 1E. Case 0x19's `return 0` is merged into case 0x1D's tail.
    - **Inner switch** of case 0x17: blocks in the order 9, 2/5, 6, 1, 8, 10, and `case 0: default:`.
    - **Movie:** it has an empty destructor, which gives the null test before each `delete`.
    - **Movie starts (the big one):** they are written out per case, with no inline returning `int`. The inline's materialized result split the success path into its own block. Written out, each case's state constant is set early and the identical tails merge into `li r10, K; b tail`.
    - **Scale:** a two-float struct with a copy constructor (`Struct_8014FBB8_Scale`), assigned whole as a block move.
    - **Movie setup:** goes through a local pointer, stored to the global last.
    - **Adventure tally:** its text buffer starts with `buf[0] = 0`.
  - **Message screens** (`fn_800CB1C0` 80% to 93%, `fn_800CB450` 75% to 89%):
    - The colour is a `Vec4` temporary.
    - The line position is a `Struct_80078F5C at(x, y)`.
    - The config table reuses the screen-size temporary's slot (see configtable.h below).
- elem/mud/configtable.h: `Class_800FBE84` has a declared-only private copy constructor. That makes it BLKmode, so a table local reuses a freed temporary's slot as in the original. Eight units improved (unk_8005AC14.cpp's `Class_8005AC14` update to 99.2%); jackmain/unk_800D63C0.cpp lost 0.1.
- jackmain/savegame.cpp (89.0% to 92.7%):
  - **Card checks** (`fn_800C3FA0` 80% to 91.5%, `fn_800C4E6C` 92% to 95%):
    - The names switch has `case 11: default:`.
    - Its case 3 ends with `continue`: that exit gets its own copy of the `names` destructor.
    - "Saves found" is the `then` block, with the save loop after it.
    - The second switch has an explicit `case 11: break;`.
  - **Save** (`fn_800C5AC0`, 87% to 90%): the two names are set through memcard.cpp's null-testing setter, now in savegame.cpp's copy of the name struct too.
- elem/mud/pcomponents.cpp (88.8% to 90.6%):
  - **Box predicate** `Struct_80124A80` (its `find_if` 80% to 95%): returns `int`, the box test's result as is. Returning `bool` materialized each unrolled step.
  - **Sphere predicate** `Struct_8012471C` (89% to 100%): the distance test is a nested `if` with the squared distance in its own statement. The `Vec` temporary in an `&&` condition materialized it.
  - **Age predicate** `Struct_801245DC` (91% to 100%): `if (p.unk20 > unk0) return 1; return 0;`.
  - **Emitter constructors** (63-72% to 68-77%): the ranges are initialized in the member list through a new two-float constructor of `Struct_80124E80_Range`.
  - **Line emitter** `Class_8012518C::fn_v03` (79% to 98.6%): the first new particle `end - made` is computed before the matrix concat.
  - **Line spread** `fn_80121F50` (82.5% to 87.9%): the axis rotation inline uses `fabsf` and calls `sinf` into a local before the reciprocal square root, and its result is assigned to a declared `Quat`.
- elem/mud/resourcemanager.cpp (94.8% to 97.0%):
  - **Unload predicate** `Struct_8013D6E8` (its `find_if` 85% to 100%): written as `if (e.unk108 != 0 || find != end) return false;`, then the release.
  - **Name accessor** `fn_8013EE94`: an ordinary out-of-class function between `fn_8013ED70` and `fn_8013EECC`. The original emits it, and nothing in the file calls it.
  - **File entry:** takes the name as a `const Class_8013E05C_Name&`, so `fn_8013C620` (83% to 97.7%) builds a name temporary first.
  - **`resourcemanager.h`:**
    - The name's copy constructor null-tests its source (resourcemanager, game, savegame, unk_800C9BB4, species and unk_800E0204 all improved).
    - The set's comparator derives from `std::binary_function` (unk_800E0204.cpp to 100%; savegame's `fn_800C5AC0` lost 0.4).
  - **Open:** `fn_8013F118` calls the range accessors `fn_8013EF8C`/`fn_8013EF94` out of line although it comes after them in the deferred block, like every caller in the original. The name `find` keeps the name in a register across `strcmp` in the original, while ours reloads it.
- jackmain/unk_800E0204.cpp: 100% but not linkable. The original emits its `'surf'` lookup copy (`fn_800625BC$local`) after the `_M_erase` template copy, which fits the lead that the lookups are templates.
- game/unk_800F0768.cpp (84.6% to 85.7%), animation start `fn_800F13A0` (69% to 91%):
  - The channel search is one plain `for` loop whose first statement is the "same animation" test with `break`. GCC copies that test before the loop, which was the draft's separate first test.
  - `start`, `frac` and the restart flag are `if`/`else` stores.
  - The three clamps are min/max inlines with an early return. In place, ours gives `fsel`; the original's `bso` form is still unmatched.
- elem/mud/Renderer.cpp (91.4% to 92.5%), floor partition `fn_801341B4` (62% to 75%):
  - The bounds centre is `(lo + hi) * 0.5f` through file-local `operator+`/`operator-`.
  - The box top is a `const Vec&` held across the function.
  - The partition scans from the front while the test differs from `above` and from the back while it matches, then `std::swap(*lo++, *--hi)`. Each scan's test is inside its loop body, not in the loop condition.
- elem/unk_8015AE30.cpp: `mk solve` small gains (`fn_8015CE80` 71% to 74%).
- jackmain/unk_80087C70.cpp (82% to 88%):
  - **Bar layout read** `fn_80087C70` (64% to 100%): written with the GNU named return value (`Struct_80087C70 fn_80087C70(Class_800FBE84& t) return p { ... }`); each field is stored straight into the caller's result after its config read, and the reads are `fn_800FBE84_inline(key, 0)` (int default converted at run time).
  - **Bar draw** `fn_80087E38` (43% to 67%): the first two UVs are constructed (`Struct_8015DA50_UV(u, 0)`, `(1, 1)`; the struct got the two-float and copy constructors of elem/unk_8015DA50.cpp), the other two corners and UVs are built in argument order right before the call.
- jackmain/unk_80086B44.cpp: `fn_80087250` (72.5% to 82.5%) also uses the named return value. A sweep tried it on every function that fills a local and returns it: only these two and the text template `fn_80078F5C<T>` (frontend, pausemenu, ui, unk_8009247C, unk_800C9BB4, unk_800D63C0) improved; ten others got worse.
- jackmain/ui.cpp (90.35% to 92.45%):
  - **Counters** (`fn_800E168C`, 80.5% to 99.2%): each counter update is `fn_800E168C_inline(counter, value, now)` through a reference (old value reloaded after the store). The three messages are function-scope named locals, and the player is read from `lbl_803C020C` at each send.
  - **Safe-area frame** `fn_800E4F10` (58% to 86%): the three tinted frames are written out, each with its screen size first and its colour `Vec4` built at the call (a float-parameter inline copies the constants before the first call).
  - **Icon** `fn_800E6B1C` (56% to 99.7%): `new Struct_800E7D00_Icon(0, 0, size, size, name, 0x12)`; the icon holds its picture as a member (no vtable store) and sets its fields in declaration order (`game/unk_800E7480.h`).
  - **Stick directions** `fn_800E5CA8` (80% to 93%): the dead zone is a local (`-dead` is an `fneg`), `pad->unk0[i]` is indexed at every use, and the final test is `!(fabsf(...) < 0.08f)`.
  - **Star meters** `fn_800E5E3C`/`fn_800E5FFC` (78/74% to 92/90%) and `fn_800E2304` (76% to 78.5%): the label shadow offsets are `Struct_80078F5C` sums (`pos + Struct_80078F5C(2 - w, -2)`); `fn_800E2304` takes its position as `const Struct_80078F5C&` (symbol renamed).
  - **Movie** `fn_800E5238` (74% to 90%): the movie context's position and scale are `Struct_80078F5C`s assigned whole; the screen size, the movie size and the position are screen points too. The wait loop calls `streaming::queueLength()` (also unk_8009166C.cpp).
- jackmain/game.cpp: the time-of-day task (45% to 58%) assigns the player's position into an unused `Vec(0, 0, 0)` and keeps `unk368` in a local; the rest is `fn_8007B4C0` (the reset check), which ours inlines into its three callers (47 RTL insns, limit 64). The level switch's movie test goes through `fn_8007D730_inline`.
- jackmain/missiontracker.cpp: `fn_8009472C` (74% to 87%) keeps `"levels/"` in a local, so its three `strlen`s stay calls.
- jackmain/unk_8006EC50.cpp: `Class_8006F59C::fn_801916B8` (70% to 84%): the bounds tests continue on `<` (the kill path is shared at the end), and the push direction is `(player - pos).fn_80194800_inline3()` then `dir = dir * 10 + Vec(0, 0, 25)`.
- elem/mud/unk_8013864C.h is `#pragma interface` now: the shadow constructor is an inline there (the character constructor of jackmain/unk_80065CA8.cpp and unk_80116DBC.cpp's allocation template inline it, with its `memset` of the texture pointer); unk_8013864C.cpp implements it. `fn_80138A6C` (53% to 89%) builds its plane in a `Vec4` local first, with the vector operators and the normalize-by-value inline.
- elem/unk_8016C46C.cpp (90.5% to 95.8%): every self-relative array is a `{count, offset}` `Struct_8016C984` with start accessors (`fn_8016C984_inline2`, and `inline3` for 1 = none); a joint holds two of them at 0xC and 0x14 (the draft read the second one's offset from 0x14). `fn_8016CA48` (52% to 90%) has the rest path first.
- elem/mud/unk_800FFE88.cpp (76% to 90%): the font's ranges and each range's glyphs are the same kind of array (`Struct_800FFE88_Array`; the draft added a stray 4 to both offsets); the glyph quad uses the vector operators and `Struct_8015DA50_UV` (the call's mangled name has it).
- elem/mud/unk_80116DBC.cpp (90.6% to 92.1%): the LOD node's update `Class_8011C298::fn_v06` (71% to 92%) calls the double `floor`, transforms into the `Class_800FD1E0` matrix through a by-value inline, and writes its level weights with `fn_80110D9C(11 + n, w)`; `Class_8011C298::fn_80110F74` (49% to 99%) calls `Class_8011BA24::fn_80110F74`, which is now early returns (100%).
- elem/mud/gameshader.cpp (85.9% to 87.1%): `fn_80103CE0` (67% to 96%) and five others go through `Class_801641F0& tev = unk158;`, placed after the early return (the reference moves the `a != 0` test into a saved CR field).
- elem/mud/unk_80132524.cpp (89% to 93.5%): the light gather `fn_80132DD8` (77% to 94%) copies the old lights with `std::copy`, tests each light's flags in the `if` (no int-returning inline) and computes the centre as `(min + max) * 0.5f`.
- game/unk_800F0768.cpp: the blend buffer of `fn_800F2A58` (83% to 87%) holds `Struct_800F2A58_Sample`s whose constructor `memset`s them; the buffer constructor clamps into a local count with the start pointer read once.
- Position-and-cell members: a cell id stored through the member's base right after its position
  (`stw rN, 0xc(rM)`, rM = `this + off`), with the cell lookup called before the position's
  stores, is a `{Vec, cell}` struct member built by a constructor whose argument is the lookup:
  jackmain/aicombat.cpp's Mad Jack projectile `Class_80030A2C` (`Struct_80030A2C_Where`, its
  constructor 51% to 99.7%) and jackmain/pickup.cpp's flying pickup `Class_8009D984`
  (`Struct_8009D984_Where`, initializers in declaration order; 61% to 78%, the pickup
  constructor that inlines it 81.5% to 83%).
- jackmain/aicombat.cpp: the Aku blob morph `Class_800388F8::fn_801849B8` (to 99.9%) and the
  piranha `Class_80035730` (92% to 96.5%) end every case with `unk10++; return 0;` (cross-jumped
  into the last copy; caseret.py, which writes CRLF); `Class_800376E4` (84% to 87.5%) too, with the
  tail after its default-less switch kept.
- jackmain/unk_80006514.cpp: `Class_80006F20` (88.5% to 93.4%) has separate case 3 and case 9
  blocks (case 9 between 8 and 10); `Class_8000C060` (76% to 99.6%) is a two-case `switch` whose
  step-0 branches each call `fn_8006AEFC(anim, 4)` (five of the six calls cross-jumped).
- Per-branch calls instead of a chosen `anim`: jackmain/unk_800A4E94.cpp's `fn_800A60B8` turn
  (85% to 87%, the `fabsf(rel) < pi/2` test first) and jackmain/unk_8003F26C.cpp's `Class_80045C94`
  (79% to 83%). The player's hat sequence (`fn_800B40AC` area) has separate cases 1 and 4.
- jackmain/unk_800CC354.cpp (76% to 79%): the record constructor `Class_800CD280()` is defined
  after `fn_v00` (which calls it out of line; it stays in the deferred block), and `fn_v01`,
  `fn_v02` and the box helper copy then match.
- game/unk_800F0768.h: the skeleton's joints, detail levels and attachment points are
  `Struct_8016C984_Array`s (`{count, offset}` with a start accessor), read through it by the
  helper inlines (`fn_800F2F94` 68% to 72%).
- elem/unk_8016EB18.cpp (74% to 90%): the curve keys are reached through `operator[](int)` on the
  self-relative key array (the index is computed, then scaled), the start accessor at each use;
  the Hermite and search helpers take the array and an index. A `const Keys&` local is worse.
- elem/mud/gamecube/soundchan.cpp (85.4% to 89.4%): the channel derives from
  `Class_80182020_Node<Class_80151A6C>` (unchecked downcasts); the debug display `fn_80151240`
  (73% to 83.5%) calls the font's member `fn_801003C8`, builds its text cursor with a
  `(font, pos)` constructor whose up and right vectors are member initializers, and reads the AX
  voice's current address as one word; the memory checks `fn_8018C664`/`fn_8018C66C` (56% to 96%)
  walk the list with the in-memory iterator and reach the channel through it at each use;
  `Class_8015253C::fn_801916B8` (to 100%) reschedules with `fn_80191558_inline7` (no "linked" test).
- elem/mud/unk_8010A5D0.cpp (92.9% to 94.0%): the debug menu frame `fn_8010AEF4` (79% to 85.6%)
  keeps the box size, position and margins in `Struct_8014BD20` locals; the style's colors are
  `Vec4`s (`fn_8015DA50` takes `const Vec4&`); `fn_8010E170` is an early return (100%).
- elem/mud/unk_80107F98.cpp (88.9% to 97%): a bone's position `fn_801084EC` returns
  `Struct_801084EC_At` (default `(0, 0, 0)`, cell -1; 39% to 99.8%); the parent link is the
  link class's `fn_801089B0_inline2(Class_800FDA70*)`, whose `p ? &p->unk0 : 0` keeps the null
  test that `fn_80107F98` shows for a 0 argument; the cell `unk20` is a `Struct_800FB90C`, set
  from the place's `unsigned long` cell through `fn_800FB868_inline2` (a word load).
- The menu item draws `fn_800616B8` of jackmain/frontend.cpp's `Class_800796B8` and
  pausemenu.cpp's `Class_80098F88` (76% to 99%): the text offset is a `Struct_80078F5C` local,
  reassigned for the second line, and the position is `at = unk4 + off; at.unk0 += size.x`.
- jackmain/pausemenu.cpp: the item base `Class_80098E4C` takes its size by value (renamed to
  `__14Class_80098E4CPCcG15Struct_80078F5CPFPv_vPv`), like frontend's `Class_80079584`: the
  derived constructor `Class_80098F88` went from 64% to 93%.
- jackmain/cardmenu.cpp (91.7% to 95.8%): the item constructor takes `const Struct_80078F5C&`
  (renamed to `__14Class_800621D0PCcRC15Struct_80078F5CPFi_vi`), and `fn_800617D4` passes
  `Struct_80078F5C(192, 96)` temporaries to `new`.
- jackmain/unk_8009247C.cpp (91.8% to 95.2%): the page title is a `Class_8008D2AC<0x100>`
  (its constructor and `operator=` give the title setters' code: three more functions at 100%);
  the title draw `fn_8009263C` (74% to 85%) uses `Struct_80078F5C` locals and `operator+`.
  `Class_8009301C::fn_8009247C` is still inlinable (64 RTL insns, limit 72).
- elem/mud/ResourceFile.cpp: the data, resource and meta data places are `Struct_8013A414_Pos`
  (a block and an offset, with a user copy constructor and an accessor); `fn_8013A978` 75% to 79%.
  The file's queue node is its second base (`Class_8013A414 : Class_8013B6EC, Class_80182020`),
  its name a `Class_8008D2AC<0x104>` built in the member list, and the positions are cleared
  with `fn_8013A414_inline4()` (constructor 77% to 100%). The meta data is `{count, offset}`
  (`Struct_8013A414_Meta`, start and end accessors), and each resource's fixups are another
  (`Struct_8013A414_Fixups` at `+0xC`); `fn_8013AEF0` 85% to 96%, `fn_8013B500` 79% to 91%.
  `fn_8013BD38` takes no argument (its callback is a `Class_8013B730`; the symbol is now
  `fn_8013BD38__14Class_8013A414`), and the release switch has an empty `case 1`. Still open: the `li r0, 0`
  of `fn_8013A414_inline3` lands before the compare (sched1, as with the `bso` clamps) in ours;
  the load loops of `fn_8013A50C`/`fn_8013AD54` share their block's null test with the loop
  condition's (jump threading after reload), where the original tests again; `fn_8013B500`
  keeps `data`/`audio` in saved registers across the fixup errors (`fn_801969F4` is
  `noreturn` for the rest of the game); `fn_8013B86C`'s state test is a materialized
  `unk0 != 3` that neither the block's `bool` accessor nor an `int` one gives.
- jackmain/savegamemenu.cpp: the save and format callbacks reach the menu through
  `Class_800C9990& menu = lbl_80357554;`; the save one keeps the state in a local
  (`int next = menu.unk172C;`, one store at the end) and its result starts at 0.
- jackmain/species.cpp: `fn_800D2498` still inlines into the model loader (79 of 88 insns);
  the loader inserts the `.res` name through a temporary `Class_8013E05C_Name(res.unk0)`. The
  constructor stores the two name members before the vector at 0x230, so they are fixed
  strings built in the member list (`: unk0(name), unk50(name)`): a change to
  `Struct_800683D4_Params` that every user of `unk0`/`unk50` would need.
- jackmain/pickup.cpp and four other `fn_v02` cell overrides (unk_80089A78.cpp,
  unk_8008A768.cpp, aicombat.cpp's `Class_80030A2C`, unk_8012E958.cpp): the original allocates
  the cell list before the id, keeps its address in a saved register from before
  `fn_8014A850`, and constructs it after the call. A local class whose constructor does the
  lookup gets the register and the slots (86% to 89%) but runs the base constructor first.
- jackmain/game.cpp's saving screen `fn_8007D13C` tests `n % 4 == 0` as `n / 4 * 4 == n`
  (`srawi`/`addze`/`slwi`/`cmpw`), which no written form gives (ours folds to `andi.` or a
  branchy round-down); perhaps an inline with the divisor as a parameter.
- jackmain/unk_8000E52C.cpp (89% to 90.1%): the piranha factory `fn_8001509C` is out of line
  (100%) with `Class_80015168* const t` and `ai->unk28->` written twice.
- Still inlinable with no natural source form found: elem/unk_8015AE30.cpp's `fn_8015AED4`
  (80 insns, limit 88), jackmain/unk_8003F26C.cpp's `fn_8003F3B0` (88 of 96),
  elem/mud/gamecube/memcard.cpp's `fn_8014CCFC` (76 of 88), jackmain/species.cpp's `fn_800D2498`
  (80 of 88), frontend.cpp's `Class_800709CC` constructor (96 of 112).
- elem/mud/gameshader.cpp (87.05% to 89.5%): the layer's scrolling speed is a
  `Struct_801049C8_UV` (`fn_801050BC` 61% to 99.8%); the `0x10` flag tests go through
  `fn_801049C8_inline()`; `fn_80104A9C`'s depth-update bit is set per arm through a
  `Class_801641F0& s = unk158;` declared in each arm (one reference outside the `if` keeps the
  address in a saved register; an inline setter is worse), `fn_80101684` 78% to 87%.
- jackmain/unk_80062640.cpp (89.8% to 94%): the cheat items' labels are `Class_8008D2AC<0x20>`
  strings (`buf += on ? "on" : "off"`), and the toggles send `Struct_80064D1C_Msg` temporaries
  built by a constructor.
- Message constructors with temporaries: pickup.cpp's taken message (`Struct_8009C488_Msg`; its
  ask `Struct_8009C488_Ask` stays a named object built by its constructor), unk_800A4E94.cpp's
  sword hit (`Struct_800AD27C_Msg`), unk_800C1388.cpp's element and touch messages (90.8% to
  91.6%), elem/unk_8014928C.cpp's contact event (91.0% to 91.9%).
- jackmain/game.cpp: `fn_80080304` (90.6% to 91.8%) clamps with `if (w <= 0.0f)` and stores the
  menu flag in an if/else.
- The level request `Struct_802CF974` (jackmain/game.cpp, savegame.cpp) and the debug menu's
  `Struct_80065054_Load` (unk_80062640.cpp) hold three `Class_8008D2AC<0x104>` strings set with
  `=` (their constructors give the static's guarded initialization, stores in member order);
  unk_80062640.cpp's `fn_80065054`/`fn_80065154` 73-82% to 98%, `fn_80064474` is a two-label
  `switch` (100%). savegame.cpp's name copies are `operator=` on its `Class_8008D2AC<0x50>`s.
- jackmain/unk_800D63C0.cpp's text parser `fn_800D879C` (92.4% to 96.2%): the tag arguments
  and the text before a tag are `std::string(cur.unk0, pos, n)` substrings (the base cleared
  before the range check), not `substr`; `fn_800D6A98`'s `text = std::string(text, p + 6)` too.
  `fn_800D838C` still converts an unsigned zero to float at run time (the colour's four fields,
  the same register as the font's null), source unknown.
- jackmain/game.cpp's level loader `fn_8007D730`: the level's `.res` name and the player's file
  name are `Class_8013E05C_Name`s (resourcemanager.h, now with a default constructor and a
  null-tested `operator+=`), inserted into the file set as they are (no temporary name).
- The rez/derez settings (`Struct_8000CF3C` in jackmain/unk_80006514.cpp and unk_8000E52C.cpp,
  `Struct_8004663C` in unk_8003F26C.cpp, 61% to 74.5%): from `0x6c` the fields are a struct of
  their own (`Struct_8000CF3C_Noise`), set through a reference; the noise pointer's accessor is
  a ternary. Still unmatched: the original folds the frame-base temporaries' addresses (ours keep
  them in a register).
- jackmain/unk_8003F26C.cpp's ground probe `fn_80046F14` (49% to 99.6%): `from`/`to` are copies
  of the point adjusted through `operator[]` (`from[2] += 3.0f`), the hit declared after them.
- jackmain/aicombat.cpp's piranha charge `Class_80038B34::fn_801849B8` (78% to 82%): the frame
  time through `fn_80191558_inline5()`, the collision set in a local before `to`, the first
  camera shake a temporary. The original's `to` slot is free inside the hit test's `if` (its
  messages reuse it), as if `to` and the test were in a block of their own.
- The move setups `Class_80004D5C::fn_8000593C` and `Class_800A5794::fn_800AAE34` (51-55%):
  the original keeps four temporaries alive at once (velocity at the frame base, its
  `Vec(0, 0, t*g)` operand, two zero vectors), as one call with all the fields as arguments
  would; such an inline gets the frame right but the stores' order wrong (45%). Unsolved.
- elem/mud/Renderer.cpp: the frustum planes `Struct_8016ACEC_Plane` derive from `Vec4` (their
  copy is a float copy loop; `fn_80134678` 56% to 99.9%), and an unused inline over
  `Class_80133938*` gives the original's unreferenced `find` copy at `80134CA0` (renamed in
  symbols.txt; the element type is a guess, every pointer `find` compiles the same).
- elem/mud/gamecube/soundchan.cpp: the channel allocator `fn_80150DA0` tests the free list for
  empty before taking one (`s = 0; if (!free.empty()) {...}`, so the later upcasts keep their
  null tests; 71% to 97%); the init `fn_80150EC8` stores the mono flag in an if/else and starts
  the manager task with the bucket code written out (this frame's bucket or the priority's,
  no "linked" test; 63% to 98%); `fn_801504C8`'s offset is `unk4C - lbl_80378F10` and its
  distance the inline square root (`operator-` moved above it).
- jackmain/aicombat.cpp: `Class_80039EB4`'s character is a `Class_801960B8_Ref<Class_800683D4>`
  read through `operator->` at each use (the original repeats the null-checked downcast);
  `Class_80037168::fn_801916B8`'s velocity update is `unk34 += unk50 * dt` (71% to 94%).
- elem/unk_8015E9EC.cpp's `_GLOBAL_.I` stub is renamed to our key (`fn_8015E9EC`), and
  elem/mud/unk_80153C68.cpp's `fn_80155100` is its `_M_throw_out_of_range` `$local` copy.
- game/unk_800F0768.cpp (86.2% to 87.7%): the animation player's constructor builds its colours
  `unk5C`/`unk6C` as `Vec4(0, 0, 0, 0)` member initializers and reads the model through a local
  (`Struct_8016C984* m = (Struct_8016C984*)model`), not `unk40` (78% to 94%); `fn_800F1D78`'s
  first two loops share one counter; the attachment lookup `fn_800F50DC` returns the cached
  index re-read from `lbl_803BEF50` and loads `unk40` once for the search (76% to 95%).
- jackmain/ui.cpp's constructor: `unk20`/`unk12C` are member initializers and the counters are
  set with their setter `fn_800E690C_inline` (79% to 84%).
- The bounding box tree's typed queries (`fn_8017D8E0_inline`/`fn_8017D9C0_inline<T>` in
  elem/bent/unk_8017CF2C.h): clear the caller's `Class_80191A44_Vec<T*>`, copy it into the leaf
  vector it is cast to, query, copy the leaves back with `static_cast<T*>`, return the size. With
  the leaf base at offset 0 the copies are loops of a vector onto itself, and the box argument is
  built before the clear. elem/unk_8014928C.cpp's `fn_8014928C`/`fn_80149394` are just such a
  call (100%), and jackmain/unk_800CC354.cpp's spawner update uses it with its records (63% to
  97.5%, which also needed the squared distance written per component through `const Vec& p`).
  cellportalgraph.cpp's `fn_800F99D4_inline` scores 0.45 lower for the unit with the helper than
  with the same code written out, so it keeps the written-out copy.
- elem/mud/unk_80116DBC.cpp's maths node `Class_80117588::fn_v06` (59% to 96%): the expression
  evaluator `fn_8018A2F8` takes `(const int* ops, const Vec* in, int, Vec* out, int)` (its real
  mangling); the operation is a scalar `int op` passed as `&op` (its slot comes after the
  vectors'), the inputs a `Vec in[2]` (an empty counted loop: the array's construction) assigned
  from the attribute floats as words.
- elem/unk_801605F4.cpp: the TEV order cache `fn_801614FC_inline` stores coord, map, color in
  that order (the scheduler puts color's store first).
- jackmain/unk_800CC354.cpp: the record's follow `fn_800CC354` compares with `p != unk78`
  (`Vec::operator!=`) on `const Vec& p = unk70->fn_8014A8DC(unk84)`; the box updates use the
  box's grow inline (see CLAUDE.md on `Vec`'s member `+=`/`-=`). `Vec p = f()` as
  `const Vec& p = f()` for by-value returns was also kept by `mk greedy` in aicombat (6
  functions), unk_8017E22C, pcomponents, unk_80130518, unk_8013864C and unk_8005AC14.
- jackmain/frontend.cpp's `Class_800709CC` constructor (inlined in ours, called in the original):
  making its four 0x100-byte name buffers (two from `Class_80079584`) `Class_8008D2AC<0x100>`
  members, whose constructor clears them, takes it from 96 to 104 RTL insns of the 112 limit,
  but it stays inlined and the unit scores 0.05 lower, so it was left as `char` arrays.
- jackmain/species.cpp: the model and sound paths are `Class_8013E05C_Name`s (the 0x104-byte
  resource name, cleared by its constructor, formatted through `.unk0`), as in game.cpp: the
  loader `fn_800D2678` 49% to 53%. The sound lookup `fn_800D2498` is then 82 RTL insns (limit
  88), still inlined into the loader.
- Out-of-line synthesized container constructors (see CLAUDE.md): elem/mud/nodegraph.cpp's
  `Class_801119A4` (91.7% to 93.0%), elem/unk_80147104.cpp's `Class_80148264`/`Class_801482CC`
  (93% to 96.5%), game/unk_800EB5EC.cpp's `Class_800ECAA4` (`new` of it in `fn_800EC88C`).
- Small constructors and setters the original emits out of line: elem/unk_8014928C.cpp's tree
  `Class_8014A46C` (constructor and `fn_8014A9A0`, out of class; game.cpp calls the
  constructor), elem/unk_8015FB00.cpp's `Class_80160590`, elem/unk_8015A5F0.cpp's
  `Class_8015A680` (defined after `fn_8015AB80`, which keys the `_GLOBAL_.I.*`; it calls
  through its parameters: 93% to 99.7% for the unit), elem/mud/sim.cpp's `Struct_801431E0`
  and elem/mud/ResourceFile.cpp's `Struct_8013BE60` (both with functions moved, see CLAUDE.md).
