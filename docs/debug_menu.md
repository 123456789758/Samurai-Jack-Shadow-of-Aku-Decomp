# Debug menu, debug camera and cheat codes

This branch (`debugmenu`) adds three things to the release that the release can't do by itself.
None of it is on `main`, which holds only the original game.

- **Debug menu** (made up for this project): the release still has its debug menu (teleport,
  cheats, sound test, settings, mission numbers, the level's node graph, ...), but nothing opens
  it. Hold **A+B+L+R** on port 1 to open it.
- **Debug camera** (made up for this project): the free-flying camera is in the release too, but
  nothing creates it. Hold **X+Y+L+R** to fly it; **START** leaves it. It starts where the camera
  in use is.
- **Cheat codes** (the original's, with its two bugs fixed): the release watches the pad for five
  cheat codes, but they can't be entered (see below).

While the menu or the camera is up, Jack ignores the pad (the game's own "busy" message, which
also pauses the enemies, as in its scripted scenes).

## Getting it

- **A patched DOL:** `python configure.py --debug-menu`, then `ninja`. Next to the matching
  `build/GJCE8P/main.dol` it writes `build/GJCE8P/main_debugmenu.dol`: the release DOL with the
  code patched in (`tools/debug_menu.py`, which assembles `tools/debug_menu.s` and
  `tools/debug_camera.s`). Nothing else in the DOL moves.
- **Gecko codes:** the same, below (`python tools/debug_menu.py --as
  "build/compilers/ProDG/3.9.3/NgcAs.exe" --gecko` prints them).
- **C++:** the same code is in `src/jackmain/debugmenu.cpp` and `src/jackmain/debugcamera.cpp`
  behind `#ifdef DEBUG`. The DOL is patched instead of built from it because
  `jackmain/debugmenu.cpp` doesn't match yet: linking it from source moves the code after it, and
  the startup code sets the small-data bases from literal addresses, so that DOL would crash.

## The cheat codes

Each code is both sticks pushed (the C stick one way, the control stick another), then four
buttons, one after another:

| Code | Sticks | Buttons |
|---|---|---|
| Full health | C stick left, control stick right | A, X, Y, B |
| Full zen | C stick right, control stick left | X, A, B, Y |
| The fire sword | C stick down, control stick up | B, A, X, Y |
| The crystal sword | C stick up, control stick down | A, X, B, Y |
| The electric sword | C stick up, control stick up | X, A, Y, B |

The release can't take them, for two reasons:

- `Game::runFrame` (`src/jackmain/game.cpp`) passes the cheat watcher a time step of 1.0 a frame,
  but the watcher's step timeout, `g_cheatStepTime`, is 1.0 too, meant as a second. So each step
  had to come on the very next frame.
- `padMatchesStep` (`src/jackmain/debugmenu.cpp`) tests 12 buttons where the pad has 9: the last
  three read the previous frame's A, B and X, so a step fails on any frame right after one of those
  was down.

The fix is two words: `g_cheatStepTime` (`0x803BE584`) becomes 60.0, a second at the game's 60
frames per second, and the loop's `cmplwi r9, 0x800` (`0x800629C8`) becomes `cmplwi r9, 0x100`.

## Gecko codes

For GJCE8P (the North American release). They don't depend on each other.

```
$Debug menu (hold A+B+L+R)
C2064494 00000038
9421FFE0 7C0802A6
90010024 93E1001C
93C10018 93A10014
7C7F1B78 7C9E2378
801F000C 2C000000
41820020 801F0010
2C000000 40820014
3860000D 48000139
38000000 901F000C
38600000 3D808019
618C67A8 7D8903A6
4E800421 7C7D1B78
801D0018 2C000000
418200F0 801D001C
2C000000 418200E4
801D002C 2C000000
418200D8 801D0030
2C000000 418200CC
801D0064 813D0068
7C004838 813D0078
7C004838 813D007C
7C004839 408200AC
38000001 901D0064
901D0068 901D0078
901D007C 813F0014
80090000 81690004
7C005800 40820060
38600188 3D808018
618CBB4C 7D8903A6
4E800421 2C030000
41820068 7FE4FB78
7FC5F378 3D808006
618C2640 7D8903A6
4E800421 81230000
39290001 91230000
90610008 807F0014
38810008 3D808010
618CBFCC 7D8903A6
4E800421 38000002
901F0010 801F000C
2C000000 40820014
3860000E 48000029
38000001 901F000C
80010024 83E1001C
83C10018 83A10014
7C0803A6 38210020
4E800020 9421FFF0
7C0802A6 90010014
90610008 3D20803C
8129020C 806900C8
2C030000 41820018
38810008 3D808006
618CB88C 7D8903A6
4E800421 80010014
7C0803A6 38210010
4E800020 00000000

$Debug camera (hold X+Y+L+R; START leaves it)
C2062C08 00000045
3D808006 618C2C0C
7D8803A6 9421FFD0
7C0802A6 90010034
DBE10028 93E1001C
93C10018 93A10014
93810010 7C7F1B78
7C9E2378 FFE00890
801F000C 2C000000
41820020 801F0010
2C000000 40820014
3860000D 48000185
38000000 901F000C
38600000 3D808019
618C67A8 7D8903A6
4E800421 7C7D1B78
801D0020 2C000000
4182011C 801D0024
2C000000 41820110
801D002C 2C000000
41820104 801D0030
2C000000 418200F8
801D006C 813D0070
7C004838 813D0078
7C004838 813D007C
7C004839 408200D8
38000001 901D006C
901D0070 901D0078
901D007C 801F0010
2C000000 408200B8
3D20803C 8129020C
806900B4 3D80800F
618C681C 7D8903A6
4E800421 7C7C1B78
386000C8 3D808018
618CBB4C 7D8903A6
4E800421 2C030000
4182007C 3D808007
618C04C4 7D8903A6
4E800421 907F0018
7C7D1B78 2C1C0000
41820038 389C0090
38BC009C 80DC0078
3D80800F 618C5B70
7D8903A6 4E800421
7FA3EB78 C03C00AC
3D808007 618C0498
7D8903A6 4E800421
38000001 901F0010
801F000C 2C000000
40820014 3860000E
48000049 38000001
901F000C 7FE3FB78
7FC4F378 FC20F890
80010034 CBE10028
83E1001C 83C10018
83A10014 83810010
7C0803A6 38210030
3D808006 618C4494
7D8903A6 4E800420
9421FFF0 7C0802A6
90010014 90610008
3D20803C 8129020C
806900C8 2C030000
41820018 38810008
3D808006 618CB88C
7D8903A6 4E800421
80010014 7C0803A6
38210010 4E800020
60000000 00000000
C206F964 00000009
3D80803C 818CE74C
2C0C0000 41820020
818C0024 2C0C0000
41820014 818C0010
2C0C0002 40820008
4E800020 9421FF00
3D808006 618CF968
7D8903A6 4E800420
60000000 00000000

$Cheat codes can be entered (fixes the original's step timing and button check)
043BE584 42700000
040629C8 28090100
```

## How it works

- Debug menu: the empty `CheatWatcher::checkMenuButton` (`0x80064494`), which the cheat watcher
  calls every frame while the menu is closed, is replaced with code that builds the menu's root
  page (`DebugRootPage`), opens it and sets the menu state to 2.
- Debug camera: `CheatWatcher::update`'s call of that function (`0x80062C08`) goes through code
  that creates a `DebugCamera` where the camera in use is (its constructor alone leaves it at
  (0, 0, 0), in no cell, which shows a black screen) and sets the menu state to 1. Its update
  (`0x8006F964`) does nothing while the debug menu is open.
- The watcher's unused `unkC` field remembers that the player was made "busy" (message 0xE,
  undone with 0xD).
- In the patched DOL the routines sit in unreferenced data at `0x8024BC28` (`lbl_8024BC28`, in
  `jackmain/debugmenu.cpp`'s `.data`).

## Not tested

- Changing levels while the camera is flown (the release's level change tells the camera to
  leave the camera stack; whether the camera still exists then wasn't checked).
- Each use of the camera creates a new one; the old ones should be freed with the level.
