#ifndef ELEM_UNK_8015FB00_H
#define ELEM_UNK_8015FB00_H
// Particles drawn as camera-facing quads (elem/unk_8015FB00.cpp), with the settings the particle
// renderer (elem/mud/unk_8012D558.cpp) keeps for them. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80194800.h"

// A color that changes from one value to another over an age range
struct Struct_8015FB00_Color {
    void fn_8015FB00_inline(float a, float b)  // the ages
    {
        unk18 = a;
        unk1C = b;
    }
    Vec fn_8015FB00_inline2(float t) const;  // at age t (elem/unk_8015FB00.cpp)

    Vec unk0[2];  // from, to
    float unk18;  // over these ages
    float unk1C;
};

// The same for a number (alpha, size)
struct Struct_8015FB00_Ramp {
    void fn_8015FB00_inline(float a, float b)  // the ages
    {
        unk8 = a;
        unkC = b;
    }
    float fn_8015FB00_inline2(float t) const;  // at age t (elem/unk_8015FB00.cpp)

    float unk0;  // from
    float unk4;  // to
    float unk8;  // over these ages
    float unkC;
};

// How the particles look
struct Struct_8015FB00 {
    Struct_8015FB00();  // fn_8012E5EC, in elem/mud/unk_8012D558.cpp

    void* unk0;   // texture
    Struct_8015FB00_Color unk4;
    Struct_8015FB00_Ramp unk24;  // alpha
    Struct_8015FB00_Ramp unk34;  // size
    int unk44;    // blend mode
    float unk48;  // the time since the update
};

// A particle
struct Struct_8012D5A8 {
    Vec unk0;   // position
    float unkC;
    Vec unk10;  // velocity
    float unk1C;
    float unk20;  // age
    float unk24;  // size
    float unk28;  // depth (the renderer sorts by it)
    float unk2C;
};

// Draws them (the float, mode and last argument are unused)
int fn_8015FB00(float a, Struct_8015FB00* s, unsigned long count, Struct_8012D5A8* p, int mode, void* arg);

#endif
