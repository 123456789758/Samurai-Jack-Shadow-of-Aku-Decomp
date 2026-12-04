#ifndef ELEM_UNK_STATIC88_H
#define ELEM_UNK_STATIC88_H
// The file name is made up (the original's isn't known).
// About 110 game files have an unreferenced, 4-aligned, 0x54-byte block in .sdata2, after the
// file's own small constants: the pairs {1, 8}, {7, 8}, {15, 16}, {31, 32}, {31, 32}, {63, 64} (the
// value bits and the size in bits of bool, char, short, int, long and long long?) and nine zero
// words, 21 ints. The linker pads each file's .sdata2 to 8 bytes, so most copies are 0x58 apart;
// the one in elem/projection.cpp (12 bytes of its own before it) shows the block's real size.
// Small (8 bytes or less) const objects go to .sdata2 at -G8, so these are separate objects: static
// const locals of an inline function in some widely included header, like the 48-byte zero block of
// elem/unk_static48.h (GCC 2.95 emits those even when the inline function is never used). They are
// scalars: a local static with a brace initializer (a struct or an array) also leaves a copy of its
// initializer in the file's .rodata, which the original doesn't have. Which header and the real
// names are unknown. Not every file has the block, and which files do is only known per stretch of
// link order between the files that have .sdata2 of their own (jackmain/savegame.cpp does,
// elem/twig/table.cpp doesn't): within a stretch the copies are identical, so the files that
// include this header were chosen by a rule (NonMatching units first, then those that use STLport's
// allocator, then link order), not from evidence. mwld doesn't pad between two compiled units'
// .sdata2 (ProDG makes it 4-aligned) where SN's linker started each block-only file 8-aligned, so
// two linked (Matching) units with the block can't follow each other yet; dtk's assembly for the
// others starts with .balign 8. Files include this header last, and their own .sdata2 objects come
// before the block only if they are emitted where they are defined (extern const): a static const
// one is emitted at the end of the file, after it. The statics are returned by reference (an
// unreferenced one isn't emitted), tested with ifs (a switch puts a jump table into the file's
// .rodata, though the inline is never emitted). The names are made up, and the unmatched functions
// keep their address names.

inline const int& fn_static88_inline(int i)
{
    static const int lbl0 = 1;
    static const int lbl1 = 8;
    static const int lbl2 = 7;
    static const int lbl3 = 8;
    static const int lbl4 = 15;
    static const int lbl5 = 16;
    static const int lbl6 = 31;
    static const int lbl7 = 32;
    static const int lbl8 = 31;
    static const int lbl9 = 32;
    static const int lbl10 = 63;
    static const int lbl11 = 64;
    static const int lbl12 = 0;
    static const int lbl13 = 0;
    static const int lbl14 = 0;
    static const int lbl15 = 0;
    static const int lbl16 = 0;
    static const int lbl17 = 0;
    static const int lbl18 = 0;
    static const int lbl19 = 0;
    static const int lbl20 = 0;
    if (i == 0) {
        return lbl0;
    }
    if (i == 1) {
        return lbl1;
    }
    if (i == 2) {
        return lbl2;
    }
    if (i == 3) {
        return lbl3;
    }
    if (i == 4) {
        return lbl4;
    }
    if (i == 5) {
        return lbl5;
    }
    if (i == 6) {
        return lbl6;
    }
    if (i == 7) {
        return lbl7;
    }
    if (i == 8) {
        return lbl8;
    }
    if (i == 9) {
        return lbl9;
    }
    if (i == 10) {
        return lbl10;
    }
    if (i == 11) {
        return lbl11;
    }
    if (i == 12) {
        return lbl12;
    }
    if (i == 13) {
        return lbl13;
    }
    if (i == 14) {
        return lbl14;
    }
    if (i == 15) {
        return lbl15;
    }
    if (i == 16) {
        return lbl16;
    }
    if (i == 17) {
        return lbl17;
    }
    if (i == 18) {
        return lbl18;
    }
    if (i == 19) {
        return lbl19;
    }
    return lbl20;
}

#endif
