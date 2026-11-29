#line 2 "c:/ad/jack/src/game/unk_800F0344.cpp"
// The sound buses (game/unk_800F0344.h): a master bus with four under it, made when first asked
// for, and the volume controls that add their offsets to a bus. No <new> (no "bad_alloc"). All
// names are placeholders (see CLAUDE.md).
// NON-MATCHING: 3 of 18 functions still differ (each has a note).
#include "game/unk_800F0344.h"

Class_800F04A4* lbl_8035A3FC[5];  // the master bus, then the four under it

// Makes the buses when they're first asked for
static inline Class_800F04A4** fn_800F0344_inline()
{
    if (!lbl_8035A3FC[0]) {
        Class_800F04A4* b = new Class_800F04A4[5];
        lbl_8035A3FC[0] = b;
        // NON-MATCHING: our first loop pass replaces `i` by a pointer compare (biv elimination);
        // the original keeps it and reverses it in the second pass (`li r30, 4` ... `subic.`).
        for (int i = 1; i < 5; i++) {
            lbl_8035A3FC[i] = b + i;
            lbl_8035A3FC[i]->fn_800F04C4(lbl_8035A3FC[0]);
        }
    }
    return lbl_8035A3FC;
}

Class_800F04A4* fn_800F0344()
{
    return fn_800F0344_inline()[0];
}

Class_800F04A4* fn_800F03EC(int bus)
{
    Class_800F04A4** subs = fn_800F0344_inline() + 1;
    return subs[bus];
}

Class_800F04A4::Class_800F04A4(Class_800F04A4* parent)
{
    // NON-MATCHING: sched1 moves the return copy `r3 = this` up between the stores (it has a
    // dependent, the final use), so `this` can't share r3 and gets r9 (`mr r9, r3`). The
    // original keeps the copy last and stores through r3; no order of these four stores does.
    unkC = 0;
    unk8 = unk4 = 0.0f;
    unk0 = parent;
}

void Class_800F04A4::fn_800F04C4(Class_800F04A4* parent)
{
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
    float v = 0.0f;
    for (Class_800F04A4* b = this; b; b = b->unk0) {
        v += b->unk4;
    }
    return v;
}

float Class_800F04A4::fn_800F0540()
{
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
    unk0 = bus;
    unk8 = unk4 = 0.0f;
}

Class_800F05D8::~Class_800F05D8()
{
    if (unk0) {
        unk0->fn_800F0568(-unk4);
        unk0->fn_800F0578(-unk8);
    }
}

void Class_800F05D8::fn_800F0654(Class_800F04A4* bus)
{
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
    float r;
    if (v > lo) {
        if (v < hi) {
            r = v;
        } else {
            r = hi;
        }
    } else {
        r = lo;
    }
    return r;
}

void Class_800F05D8::fn_800F06C8(float v)
{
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

#include "elem/unk_static88.h"
