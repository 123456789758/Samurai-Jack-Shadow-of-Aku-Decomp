#ifndef ELEM_UNK_801641F0_H
#define ELEM_UNK_801641F0_H
// A material's TEV setup: its texture stages, color and alpha operations and colors, applied when
// it draws (elem/unk_801605F4.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

class Class_8015EC1C;

// A texture stage
struct Struct_801641F0_Stage {
    Struct_801641F0_Stage() : unk4(0xC0000), unk8(0), unkC(1.0f), unk10(0) {}

    int unk0;
    int unk4;
    void* unk8;        // the texture
    float unkC;
    const Mat* unk10;  // its texture matrix, or none
};

// A color or alpha operation
struct Struct_801641F0_Op {
    int unk0;
    int unk4;
    int unk8;
    int unkC;
};

// The flags word, written bit by bit (named by bit number from the least significant bit)
struct Struct_801641F0_Flags {
    unsigned long b31 : 1;  // b24-b31: cleared together
    unsigned long b30 : 1;
    unsigned long b29 : 1;
    unsigned long b28 : 1;
    unsigned long b27 : 1;
    unsigned long b26 : 1;
    unsigned long b25 : 1;
    unsigned long b24 : 1;
    unsigned long : 4;
    unsigned long b19 : 1;  // b16-b19: cull mode
    unsigned long b18 : 1;
    unsigned long b17 : 1;
    unsigned long b16 : 1;
    unsigned long : 3;
    unsigned long b12 : 1;  // lit
    unsigned long : 2;
    unsigned long b9 : 1;
    unsigned long b8 : 1;
    unsigned long b7 : 1;  // b4-b7: depth compare
    unsigned long b6 : 1;
    unsigned long b5 : 1;
    unsigned long b4 : 1;
    unsigned long : 3;
    unsigned long b0 : 1;  // depth update
};

class Class_801641F0 {
public:
    Class_801641F0();
    int fn_801614FC(int flag);                  // applies it
    void fn_801608F4();                         // (elem/mud/cellportalgraph.cpp's portals)
    void fn_801643E0(const Vec4& c);            // sets the material color
    void fn_80164410(int i, const Vec4& c);     // sets a register color
    int fn_8016444C();                          // number of operations
    void fn_80164454(int n);                    // sets it
    int fn_801646C8();                          // applies it again
    void fn_80164744(int i, void* tex, int a, int b);  // sets a texture stage
    void fn_801641F0_inline(int a, float b)
    {
        unk4 = a;
        unk8 = b;
    }

    int unk0;   // blend mode
    int unk4;
    float unk8;
    union {
        unsigned long unkC;  // flags
        Struct_801641F0_Flags unkC_f;
    };
    Vec4 unk10;  // colors (three members: an array would get a construction loop)
    Vec4 unk20;
    Vec4 unk30;
    int unk40;           // number of lights
    Class_8015EC1C* unk44[8];
    Struct_801641F0_Stage unk64[8];
    int unk104;          // number of texture stages
    int unk108;          // number of operations
    Struct_801641F0_Op unk10C[8];  // color
    Struct_801641F0_Op unk18C[8];  // alpha
    int unk20C[8];
    int unk22C[8];
    Vec4 unk24C[8];
    int unk2CC[8];
    Vec4 unk2EC;  // material color
    int unk2FC;
};

#endif
