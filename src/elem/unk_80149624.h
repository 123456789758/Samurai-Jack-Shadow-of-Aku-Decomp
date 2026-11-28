#ifndef ELEM_UNK_80149624_H
#define ELEM_UNK_80149624_H
// The hits of the sim's sweep queries (elem/unk_8014928C.cpp, which still declares its own
// layout). All names are placeholders (see CLAUDE.md).
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017CF2C.h"

// A surface's material (in a hit)
struct Struct_80149624_Mat {
    Struct_80149624_Mat() : unk0(0x8000), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}
    Struct_80149624_Mat(int flags) : unk0(flags), unk4(0.0f, 0.0f, 0.0f), unk10(0) {}

    int unk0;  // flags (1: slippery)
    Vec unk4;
    const char* unk10;  // its name ("grass", "sand", "water", "lethal")
};

// A hit of a sweep (elem/unk_8014928C.cpp)
struct Struct_80149624_Hit {
    Struct_80149624_Hit() : unk3C(0), unk40(0.0f, 0.0f, 0.0f) {}
    // the surface is too steep to stand on (its value is materialized at every use)
    int fn_80149624_inline() const { return unkC.unk8 <= 0.6f; }

    Vec unk0;  // point
    Vec unkC;  // normal
    float unk18;  // when
    float unk1C;  // how deep it is in
    Struct_80149624_Mat unk20;
    int unk34;
    int unk38;
    Class_80149CAC* unk3C;  // what was hit
    Vec unk40;
};

int fn_80149624(float t, float r, float h, Class_8017D3F8* tree, Class_80149CAC* self, const Vec& from,
                const Vec& to, unsigned long mask, Struct_80149624_Hit* hit);

#endif
