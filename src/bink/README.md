# Bink (RAD Game Tools)

Samurai Jack links RAD Game Tools' Bink video library for the GameCube, compiled with ProDG 3.5
(`cflags_bink` in `configure.py`). None of this code comes from RAD's SDK sources or headers.

## Where the code comes from

- `radcb.c`/`radcb.h` and the sound backend `ngcsnd.c` were reconstructed in this project from
  the Samurai Jack DOL (`ngcsnd.c` with n100f's file as the guide, see below).
- Everything else is taken from the Scooby-Doo! Night of 100 Frights decompilation,
  [mitsevox/n100f](https://github.com/mitsevox/n100f), at revision
  `feb2cc608fcc29cd4eee314a8ddc911c81e74155` (`src/bink/` and `include/bink/`). That project reconstructs Bink from its own game's executable and
  documents where each name and body comes from (its `docs/libraries.md` and `CREDITS.md`). It
  copies no RAD code or header text.
- The function names, and n100f's data names, come from the BFBB decomp's symbol list
  ([bfbbdecomp/bfbb](https://github.com/bfbbdecomp/bfbb), CC0), whose Bink build is the one
  n100f's game has.

Samurai Jack's Bink is a slightly newer build than n100f's, so the files were adapted to this
DOL:

- **Whole build:** compiled with `-G0`, which puts every global (and RAD's 8-byte alignment
  objects such as `huff4decode00align`) in `.data`/`.rodata` instead of the small-data sections.
  Includes are flattened (`"bink/x.h"` to `"x.h"`). The SDK declarations the units need are in
  `ngcsdk.h`, since `include/dolphin` is MWCC-only. n100f's `types.h` (`S32`, `U8`, ...) is
  replaced by Dolphin's lowercase names (`s32`, `u8`, ...), defined in `ngcsdk.h`.
- **`binkngc.c`** keeps only the 64-bit math and timer functions. The memory hooks
  (`RADSetMemory`, `radmalloc`, `radfree`) are a separate unit in this build, after `ngcfile.c`,
  and there are no audio memory hooks: `unk_801C7EB8.c`, an address name because the file name
  isn't known.
- **`ngcfile.c`** polls `DVDGetDriveStatus()` where n100f's build calls
  `DVDGetCommandBlockStatus`.
- **`binkacd.c`**: `Unquant` calls `powf` instead of `pow`.
- **`binkread.c`**:
  - The `Bink` struct has 8 more bytes after `last_decomp`, so `snd_cb` is at `0x34C`.
  - `BinkClose` calls the new zoom-buffer release in `yuv.cpp`.
  - `RADCB_unregister_2_callbacks` returns a signed value.
  - The logo movie is 0x3A00 bytes. Like n100f, the build extracts it from `main.dol`
    (`config.yml`), so its bytes are not in the repository.
  - Going back to the first frame doesn't restart the sound in `GotoFrame`: it records the time
    (`0x2F0`) and, when more than 300000 ticks have passed since the last time, sets a flag
    (`0x2F4`) that makes the next `BinkDoFrame` restart it and reset the sync.
  - `BinkSetSoundOnOff` doesn't play silence when the sound is switched off on the first frame
    before it has been decompressed (`frame_num` 1, `last_decomp` not 1).
  - `BinkOpen` still differs (`NON-MATCHING`).
- **`yuv.cpp`**:
  - The colour offsets are locals instead of members of the YUV state `S`. `S` has the tile pitch
    and base right after the plane pointers (`yuvstate.h`).
  - There is one extra function, `fn_801C8064`, which frees the zoom buffers.
  - The 32-bit colour converters, `setevenodd` and `YUV_blit_mask` still differ (`NON-MATCHING`).
- **`expand.c`, `dct.c`, `varbits.c`:** the `-G0` layout shows the tables' declaration order and
  alignment. `huff4decodes` follows `huff4decode15`, `rlelens` follows `huff4reads`, the
  quantisation tables, `zigzag` and `patterns` are 32-byte aligned, and `VarBitsLens` is 64-byte
  aligned.
- **`ngcrgb.c`, `ngcyuy2.c`, `fft.c`, `bitplane.c`, `popmal.c`:** unchanged apart from the
  includes.
- **`ngcsnd.c`**, the sound backend, is a different design in this build, so it was written anew
  rather than adapted.
  - The decoded sound goes into a ring buffer in main memory, which is streamed to ARAM in whole
    chunks with ARQ. The first transfer's callback starts the voices.
  - `Lock` hands out a staging buffer. One of three `Unlock` variants (mono, 16-bit stereo, 8-bit
    stereo) copies it into the ring or splits it into two.
  - The voices are set up with `AXSetVoiceAdpcm` (gain only) and a sample rate ratio against
    32028.67 Hz.
  - `Ready` detects starvation from the play position.
  - ARAM comes from an allocator/free pair that the game passes to `BinkOpenNGCSound`, through
    `BinkSetSoundSystem`.

  The BinkSnd callbacks, and the helpers with the same bodies as n100f's, have n100f's names. The
  rest keep their addresses, and the private state's field names are this project's own. 21 of 27
  functions match. `NGC_SoundInit`, `Ready`, `Open`, `SetOnOff` and one transfer helper don't
  match yet (`NON-MATCHING`); `MyAXSetVoiceState` differs only by `prodg_cmp.py`'s false
  positive.

## Third-party code inside Bink

### Takuya Ooura's FFT package (`fft.c`)

`fft.c` is Takuya Ooura's general purpose FFT package (`fftsg.c`, with `bitrv2` and
`bitrv2conj` from `fft4g.c`), as Bink builds it. n100f's credits describe the local changes
(`float` instead of `double`, the older twiddle-table layout, only the functions Bink links). It is
used under the licence on Ooura's FFT page, https://www.kurims.kyoto-u.ac.jp/~ooura/fft.html:

> Copyright Takuya OOURA, 1996-2001
>
> You may use, copy, modify and distribute this code for any purpose
> (include commercial use) and without fee. Please refer to this
> package when you modify this code.

### The Independent JPEG Group's software (`dct.c`)

`dct.c`'s 8x8 transforms are based on `jpeg_fdct_ifast` (`jfdctfst.c`) and `jpeg_idct_ifast`
(`jidctfst.c`) from IJG release 6b, as RAD adapted them for Bink. This software is based in part on
the work of the Independent JPEG Group. The release's README is included unaltered as
[`IJG-README`](IJG-README), as IJG's condition (1) requires. The changes to the original files:
- Only the two transforms are kept, rewritten as Bink's functions with Bink's argument lists.
- The constants are 11-bit fixed point.
- The inverse transforms dequantise with Bink's tables.
- `fastidct8x8d` doubles each pixel.
- `FastmIDCT8x8WithMotion` adds a motion block.

n100f's `CREDITS.md` ("Bink DCT") has the full list.
