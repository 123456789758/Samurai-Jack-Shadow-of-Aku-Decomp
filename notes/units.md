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
- elem/unk_8016F504.cpp's joint-to-camera matrix `fn_8016F7FC` (70%): cases in the order 0, 9,
  1, 2, 4, 3, 5, 7, 8, 6 (7 and 8 separate); each case computes the joint's position itself, and
  case 2 turns the matrix's Z axis towards the camera's with the half-way vector (the same idiom
  as elem/mud/unk_800FC630.cpp's `fn_800FC738_inline4`).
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
  font, three zero words); unk_800C9BB4.cpp's starts at its table, `803BED5C`. The pages'
  title position (`Class_8009301C::unk120`) is a `Struct_80078F5C`, set with a whole-struct copy
  (`fn_80093524`), and every item size is a `Struct_80078F5C` temporary in the call.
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
  inlines it into `fn_800B40AC` where the original calls it.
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
  `{2, c, hit.unk0, &hit.unk20}`, sent when `fn_80047740` hits. Case 4 (the knockback) still
  differs.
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
- jackmain/unk_800034C0.cpp (the player's interaction task): the six small members
  (`fn_80004BB4`..`fn_80004CCC`, the message senders and the point setter) are ordinary
  functions defined in the .cpp before the update `fn_801916B8`, which inlines them (as in-class
  inlines they are compiled at the end of the file and stay calls); no other unit uses them. The
  update's cases are in order 0-5, the stick and button are zeroed with a chained assignment, and
  the button's `0 < pad->unk18[0]` is materialized first.
- elem/mud/unk_80153C68.cpp's `Class_80154CFC::fn_80153D40` (plays the current line): the line
  index is clamped with `std::max(0, i)` then `std::min(7, i)` (15% to 99.6%); objdiff still
  flags the moves of the "body" literal's address.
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
- elem/bent/unk_80187B50.cpp (intersection tests, 53.6% to 88.4%):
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
- game/unk_800EE050.cpp: the item constructors and `fn_800EFE54` are ordinary functions
  defined right after their classes (deferred, global, inlined into the menu builders).
- jackmain/unk_800A0344.cpp includes `elem/unk_nodealloc.h` (its `__node_alloc` pair).
- Still unexplained: what instantiates `map<std::string, Class_800D63C0*>::_M_erase` in
  jackmain/unk_8008B878.cpp, unk_800A4E94.cpp, unk_80065CA8.cpp and unk_8004A994.cpp. All of
  them have the copy in the original; including jackmain/unk_800D46E4.h isn't enough, and no
  draft emits it, game.cpp included.
