#ifndef ELEM_UNK_STATIC48_H
#define ELEM_UNK_STATIC48_H
// The file name is made up (the original's isn't known).
// About 50 game files have an unreferenced, 8-aligned, 48-byte block of zeros in .rodata. It is a
// static const local of an inline function in some widely included header: GCC 2.95 emits those
// even when the inline function is never used. Its real type and contents are unknown (8-byte
// alignment means doubles or s64s). It's emitted where the compiler reaches the inline function,
// and in the original that was after the file's own code (it follows the file's constants), so
// files include this header last. The names are made up, and the unmatched functions keep their
// address names.

struct Struct_static48 {
    /* 0x00 */ double unk0[6];
};

inline const Struct_static48& fn_static48_inline()
{
    static const Struct_static48 lbl = {{0}};
    return lbl;
}

#endif
