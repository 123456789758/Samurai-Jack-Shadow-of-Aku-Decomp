#ifndef ELEM_MUD_UNK_800FFE88_H
#define ELEM_MUD_UNK_800FFE88_H
// A bitmap font resource ('font', elem/mud/unk_800FFE88.cpp). All names are placeholders (see
// CLAUDE.md).
#include "elem/bent/unk_80194800.h"

struct Struct_80100058_UV {
    float unk0;
    float unk4;
};

struct Struct_80100058 {  // a glyph
    float unk0;   // u0
    float unk4;   // v0
    float unk8;   // u1
    float unkC;   // v1
    short unk10;  // x
    short unk12;  // y
    short unk14;  // width
    short unk16;  // height
    short unk18;  // advance
    char unk1A[0x6];
};

// A self-relative array: its number of elements and where they are
struct Struct_800FFE88_Array {
    const char* fn_800FFE88_inline2() const { return (const char*)&unk4 + unk4; }  // the elements

    int unk0;  // number
    int unk4;  // the elements (self-relative)
};

struct Struct_800FFE88_Range {
    unsigned short unk0;         // first character
    unsigned short unk2;
    Struct_800FFE88_Array unk4;  // the glyphs
};

class Class_800FFE88 {
public:
    float fn_800FFE88(const int* s);
    float fn_800FFF64(const int* s, int n);
    const Struct_80100058& fn_80100324(char c);
    const Struct_80100058& fn_80100350(int c);
    float fn_801003C8(const char* s);
    float fn_80100474(const char* s, int n);

    inline const Struct_80100058& fn_800FFE88_inline(int c);

    int unk0;  // the texture (self-relative, 1 for none)
    int unk4;  // line height (with unk14)
    char unk8[0xC];
    int unk14;
    Struct_800FFE88_Array unk18;  // the character ranges
};

void fn_80100058(const Struct_80100058& g, const Vec& pos, const Vec& up, const Vec& right);
void fn_801002D4(Class_800FFE88* f, const void* color);

#endif
