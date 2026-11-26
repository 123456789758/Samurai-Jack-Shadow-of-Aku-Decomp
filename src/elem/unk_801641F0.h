#ifndef ELEM_UNK_801641F0_H
#define ELEM_UNK_801641F0_H
// A material's TEV setup: its texture stages, color and alpha operations and colors, applied when
// it draws (elem/unk_801605F4.cpp). All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

struct Struct_80132764_Light;

// A texture stage
struct Struct_801641F0_Stage {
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
    unsigned long unkC;  // flags
    Vec4 unk10[3];       // colors
    int unk40;           // number of lights
    Struct_80132764_Light* unk44[8];
    Struct_801641F0_Stage unk64[8];
    int unk104;          // number of texture stages
    int unk108;          // number of operations
    Struct_801641F0_Op unk10C[8];  // color
    Struct_801641F0_Op unk18C[8];  // alpha
    char unk20C[0x40];
    Vec4 unk24C[8];
    int unk2CC[8];
    Vec4 unk2EC;  // material color
    int unk2FC;
};

#endif
