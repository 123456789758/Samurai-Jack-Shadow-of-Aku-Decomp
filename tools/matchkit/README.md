# matchkit

Learns from functions matched by hand and applies the same fixes to every other function that
gets closer to the original with them. Run it as `python tools/mk.py <command>`.

## Matching one function cheaply

These keep the output small (the point is to spend few tokens per function):

```
python tools/mk.py pick jackmain/ -n 10         # closest-to-done functions (from report.json)
python tools/mk.py notes jackmain/ui             # what is known about the unit (notes/units.md)
python tools/mk.py diff jackmain/ui fn_800E2980 # only the differing instructions + a diagnosis
python tools/mk.py diff ... --src               # ... and the function's source
python tools/mk.py solve jackmain/ui fn_800E2980  # let every rule hill-climb it (parallel builds)
```

`diff` aligns the function with objdiff, collapses equal runs and says what kind of difference it
is: register allocation only, same instructions in another order, inverted branches, frame size,
float vs word copies, missing/extra instructions. `solve` tries every rule site in the function
(unsafe ones too), keeps the best step, repeats; unsafe steps survive only if the function ends up
matching. Both replace reading `build/GJCE8P/asm` files.

## Fixes outside the code

- `mk names [--apply]`: where the original refers to an unnamed `lbl_XXXXXXXX` and our object to
  a named symbol at the same instruction (vtables, statics), the name goes into symbols.txt (only
  for symbols in the unit's own address ranges). objdiff's row pairing alone is no proof (a draft
  can load a different object there; the first version of this tool put class names on the wrong
  vtables and on strings), so a rename also needs an argument-only row difference, equal symbol
  sizes, a section that fits the name, for a vtable the original's destructor entry naming the
  same class, and one name per label both ways. Names with a compiler number (`_.tmp_0.123`,
  `m.1077`) change with every source edit; leave them out (`build/matchkit/vtcheck.py` lists
  vtables whose name disagrees with their destructor entry). Rebuild and check `main.dol: OK`
  afterwards.
- `mk sizes [--apply]`: `new T` is `li r3, sizeof(T)` + `bl __builtin_new`; where the sizes
  differ, the class (the last vtable stored before the next `new`, else the constructor called)
  is listed, and `--apply` pads the classes that are too small at their end. A site counts only
  when the original builds the same class (same vtable): a draft can construct the wrong one.
- `mk pick --diag`: one line per function (diagnosis + first differing row): a quick survey of
  what kind of problems the closest functions have.
- `mk solve-all [prefix] -n N`: `solve` on the N functions closest to matching.
- `mk greedy <regex> <replacement> <unit> [--dry]`: a one-off substitution (Python `re`, `\1`
  for groups) tried function by function: all matches in one function body are replaced
  together, and kept when the unit's total rises. For rewrites not worth a rule, e.g.
  `'(\w+)->Class_80191558::unk8' '\1->fn_80191558_inline5()'`. It keeps any improvement, so
  review what it kept; `mk undo` restores the file, and the kept functions are logged.

## Workflow

```
python tools/mk.py score jackmain/ui            # where the unit stands, worst functions first
python tools/mk.py start jackmain/ui            # snapshot before editing by hand
  ... match a function ...
python tools/mk.py done jackmain/ui             # record it, learn from it, sweep everything
```

`done` compares the source with the snapshot, function by function:

1. It replays the change with the known rules (greedily, picking whichever rewrite brings the
   function's tokens closest to the new version) and reports which rules explain it.
2. Whatever is left becomes a learned rule (`tools/matchkit/learned/Lnnn.json`): the changed
   statements before and after, with the subexpressions and blocks they share turned into
   placeholders. `mk rules` shows it as `pattern => replacement`.
3. It sweeps the rules involved over all NonMatching units (`--no-sweep` to skip).

Every hand fix and every change a sweep keeps is logged in `tools/matchkit/log.jsonl`.

## Sweeps

`mk sweep [--rules a,b] [--units all|prefix,...] [-j N] [--dry]` tries rules everywhere. For
each unit, a round takes one untried site per function that isn't at 100% yet, compiles all of
them together for each variant, and keeps a site when objdiff says its function improved. The
kept set is compiled once more and must not lower any function (otherwise they are re-checked one
at a time). A unit is compiled from a temporary copy (`build/matchkit/tmp`), so the build tree is
untouched until the result is written back. `mk undo` restores the files the last sweep changed
(copies in `build/matchkit/undo`).

Speed: a round costs a few builds however many functions it covers, so a unit's time is set by
its function with the most sites. The planner gives such functions shards of their own (swept on
separate copies, spliced back together and checked with one more build) and lanes (parallel
builds in one round, each trying a different site of that function); tasks start longest first,
on the core count minus 2. Builds take one of the sweep's slots (one per job, shared by every
worker), and a heavy shard has a lane per job: while other tasks run it gets its share of the
cores, and once they are done (the tail of a sweep, one or two big units) it has all of them.
A batch that doesn't compile is halved until the bad site is found.
Builds skip the Python start of the fixup (it runs in-process, with its symbols.txt lookup
remembered while symbols.txt and splits.txt are unchanged), objects identical to an earlier
build reuse its scores, and only the per-function numbers are read from objdiff's JSON.
Tried and dropped: building several sites of one function together and rejecting them all
when its code comes out unchanged (the sites the rules' filters let through usually change the
code, so the batches split down to single sites and cost more builds), and emptying the
functions after the one being swept (the heaviest functions sit late in their files). Sites a
sweep rejected are remembered in `build/matchkit/cache` (keyed by the function's text, so editing
the function forgets them, and by a hash of the rule's code, the shared helpers, the C++ reader
and `build.SCORING`, so editing a rule retries only its sites), so later sweeps only try new
sites; `--fresh` retries everything. Workers append their rejections every round
(`cache/parts/`, folded into the unit's file when it finishes), so a stopped sweep keeps them.
The planner's time per site is each unit's measured seconds per round from earlier sweeps
(`build/matchkit/cache/timing/`, written by each worker every few rounds, so a stopped sweep keeps them), or an
estimate from the object size; a shard that hits the 20-minute limit is listed in the summary
(its untried sites are left for the next sweep). The
first full sweep of the built-in rules is about 16,000 sites (estimated 3-6 minutes); a sweep for
one newly learned rule takes seconds.

Safe rules keep the meaning of the code, so any improvement is kept. Unsafe ones (statement
swaps, and learned rules until marked otherwise) are kept only when the function then matches
completely, which proves the rewrite. `mk rule L001 --safe` marks a learned rule whose rewrite
keeps the meaning; `--disable` turns one off. Without `--rules`, a sweep runs every rule except
the unsafe built-ins.

## Rules

Built in (`rules.py`): `if-swap`, `cond-form` (`x` / `x != 0`, `a < b` / `b > a`), `for-decl`,
`ternary-if`, `compound-assign`, `init-list`, `const-local`, `early-return`, `return-flip`
(`if (c) { A; return x; } B; return y;` with the two paths swapped: GCC lays out the then-block
first), `loop-form`, and the
decompiler mistakes `float-suffix` (`0.5` / `0.5f`), `drop-cast` (`(int)x` / `x`), `signedness`
(`int` / `unsigned int` locals), `index-form` (`p[i]` / `*(p + i)`, `&a[i]` / `a + i`) and
`shift-mul` (`x * 4` / `x << 2`, `x / 2` / `x >> 1`); the unsafe `swap-stmts`. Others come
from GCC's source; `mk rules` lists them all with a line each, e.g. `loop-bound` (a `for` bound
read from memory held in a local, so loop.c can make a counted `bdnz` loop), `bool-return`
(`return a < b;` as early returns of 0 and 1) and `member-ref` (field stores into a member
struct through a reference; it writes `__typeof__(unkXX)&`, which
`build/matchkit/typeof_fix.py --apply` replaces with the real type). A new kind of
rewrite that a learned pattern can't express (it needs to negate a condition, or look at types)
is a new `Rule` subclass in `rules.py`. A rule can also look at the original function's
instructions before a site costs a build (`Rule.wants`): `float-suffix` only drops an `f` where
the original does double-precision arithmetic.

## Pieces

- `ccode.py`: tokens, statements and function definitions of a source (no external parser).
- `cexpr.py`: subexpression spans, so placeholders only ever cover whole expressions.
- `build.py`: units from `build.ninja`, trial compiles (ProDG + `mw_object_fixup.py`, which takes
  the unit from `MW_FIXUP_AS`), scores per function from `objdiff report generate` on a one-unit
  project (the progress report's numbers; `objdiff diff` scores differently, by up to a few
  points per function).
- `learn.py`: explaining a change with known rules, learning pattern rules.
- `sweep.py`: the parallel sweep.
- `focus.py`: `diff`, `solve` and `pick`.
