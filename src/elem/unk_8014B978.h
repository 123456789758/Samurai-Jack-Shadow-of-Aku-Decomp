#ifndef ELEM_UNK_8014B978_H
#define ELEM_UNK_8014B978_H
// The screen size (elem/unk_8014B978.cpp). All names are placeholders (see CLAUDE.md).

// Two floats with a user-written copy constructor: callers pass the result's address as an
// ordinary argument (a plain struct would get a crclr), and fn_8014BD20 builds it in place.
struct Struct_8014BD20 {
    Struct_8014BD20() {}
    Struct_8014BD20(float x, float y) : unk0(x), unk4(y) {}
    Struct_8014BD20(const Struct_8014BD20& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;  // width
    float unk4;  // height
};

Struct_8014BD20 fn_8014BD20();  // the screen size
void fn_8014BA38(unsigned long align, const Struct_8014BD20& scale);  // sets up 2D drawing (align: 0xF horizontal, 0xF0 vertical)

#endif
