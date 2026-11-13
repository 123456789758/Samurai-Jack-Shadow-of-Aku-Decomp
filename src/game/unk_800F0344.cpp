#line 2 "c:/ad/jack/src/game/unk_800F0344.cpp"
// The sound buses (game/unk_800F0344.h): a master bus with four under it, made when first asked
// for, and the volume controls that add their offsets to a bus. No <new> (no "bad_alloc"). All
// names are placeholders (see CLAUDE.md).
// NON-MATCHING: first draft
#include "game/unk_800F0344.h"

Class_800F04A4* lbl_8035A3FC[5];  // the master bus, then the four under it

// Makes the buses when they're first asked for
static inline void fn_800F0344_inline()
{
    if (!lbl_8035A3FC[0]) {
        Class_800F04A4* b = new Class_800F04A4[5];
        lbl_8035A3FC[0] = b;
        for (int i = 0; i < 4; i++) {
            lbl_8035A3FC[i + 1] = &b[i + 1];
            lbl_8035A3FC[i + 1]->fn_800F04C4(lbl_8035A3FC[0]);
        }
    }
}

Class_800F04A4* fn_800F0344()
{
    // NON-MATCHING: first draft
    fn_800F0344_inline();
    return lbl_8035A3FC[0];
}

Class_800F04A4* fn_800F03EC(int bus)
{
    // NON-MATCHING: first draft
    fn_800F0344_inline();
    return lbl_8035A3FC[bus + 1];
}

Class_800F04A4::Class_800F04A4(Class_800F04A4* parent)
{
    // NON-MATCHING: first draft
    unkC = 0;
    unk4 = unk8 = 0.0f;
    unk0 = parent;
}

void Class_800F04A4::fn_800F04C4(Class_800F04A4* parent)
{
    // NON-MATCHING: first draft
    for (Class_800F04A4* b = unk0; b; b = b->unk0) {
        b->unkC -= unkC;
    }
    unk0 = parent;
    for (Class_800F04A4* b = parent; b; b = b->unk0) {
        b->unkC += unkC;
    }
}

float Class_800F04A4::fn_800F0518()
{
    // NON-MATCHING: first draft
    float v = 0.0f;
    for (Class_800F04A4* b = this; b; b = b->unk0) {
        v += b->unk4;
    }
    return v;
}

float Class_800F04A4::fn_800F0540()
{
    // NON-MATCHING: first draft
    float v = 0.0f;
    for (Class_800F04A4* b = this; b; b = b->unk0) {
        v += b->unk8;
    }
    return v;
}

void Class_800F04A4::fn_800F0568(float v)
{
    unk4 += v;
}

void Class_800F04A4::fn_800F0578(float v)
{
    unk8 += v;
}

void Class_800F04A4::fn_800F0588()
{
    for (Class_800F04A4* b = this; b; b = b->unk0) {
        b->unkC++;
    }
}

void Class_800F04A4::fn_800F05AC()
{
    for (Class_800F04A4* b = this; b; b = b->unk0) {
        b->unkC--;
    }
}

int Class_800F04A4::fn_800F05D0()
{
    return unkC;
}

Class_800F05D8::Class_800F05D8(Class_800F04A4* bus)
{
    // NON-MATCHING: first draft
    unk0 = bus;
    unk4 = unk8 = 0.0f;
}

Class_800F05D8::~Class_800F05D8()
{
    // NON-MATCHING: first draft
    if (unk0) {
        unk0->fn_800F0568(-unk4);
        unk0->fn_800F0578(-unk8);
    }
}

void Class_800F05D8::fn_800F0654(Class_800F04A4* bus)
{
    // NON-MATCHING: first draft
    if (unk0 == bus) {
        return;
    }
    if (unk0) {
        unk0->fn_800F0568(-unk4);
        unk0->fn_800F0578(-unk8);
    }
    unk0 = bus;
    if (bus) {
        unk0->fn_800F0568(unk4);
        unk0->fn_800F0578(unk8);
    }
}

// A value clamped to a range
static inline float fn_800F06C8_inline(float v, float lo, float hi)
{
    float r = lo;
    if (v > lo) {
        r = hi;
        if (v < hi) {
            r = v;
        }
    }
    return r;
}

void Class_800F05D8::fn_800F06C8(float v)
{
    // NON-MATCHING: first draft
    float c = fn_800F06C8_inline(v, -1000.0f, 1000.0f);
    if (c != unk4) {
        if (unk0) {
            unk0->fn_800F0568(c - unk4);
        }
        unk4 = c;
    }
}

float Class_800F05D8::fn_800F0728()
{
    return unk4;
}

void Class_800F05D8::fn_800F0730(float v)
{
    // NON-MATCHING: first draft
    if (v != unk8) {
        if (unk0) {
            unk0->fn_800F0578(v - unk8);
        }
        unk8 = v;
    }
}

float Class_800F05D8::fn_800F0760()
{
    return unk8;
}
