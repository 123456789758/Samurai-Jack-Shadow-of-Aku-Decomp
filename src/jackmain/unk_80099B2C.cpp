#line 2 "c:/ad/jack/src/jackmain/unk_80099B2C.cpp"
// The mover: sweeps a character's capsule through the world, sliding along what it hits, and
// the surface tests by material name. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80099B2C.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);

extern "C" int strcasecmp(const char* a, const char* b);

float lbl_803BEA14 = 0.001f;  // the most it pushes out of what it is in, per frame
float lbl_803BEA18 = 0.01f;  // how fast it leaves a surface it moves into

// How much it bounces off the n-th surface it hits in a frame
float lbl_8026D898[7] = {0.0f, 0.25f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f};
int lbl_8026D8B4[64] = {0};

// v without its component along n
static inline Vec fn_80099B2C_inline(const Vec& v, const Vec& n)
{
    float k = fn_vecops_inline(v, n) / fn_vecops_inline(n, n);
    return Vec(v.unk0 - n.unk0 * k, v.unk4 - n.unk4 * k, v.unk8 - n.unk8 * k);
}

void Struct_80099B2C::fn_80099B2C()
{
    // NON-MATCHING: the push-out clamps (the original jumps on `<=` with bso, no fsel), the
    // `slide == carry` test (computed with branches in the original) and register numbers
    // An if/else: its jump is the barrier the loop optimizer moves the seventh-hit exit to.
    float ratio;
    if (unk4 != 0.0f) {
        ratio = unk8 / unk4;
    } else {
        ratio = 1.0f;
    }
    unk168 = 0;
    unsigned long mask = 0x10;
    unk64 = unk1C;
    Vec d = unk64 * unkC;
    Vec from = unk10;
    if (unk34) {
        mask = 0x2010;
    }
    int sliding = 0;  // stored, never read
    Vec start = from;
    Vec to = start + d;
    float t = unkC;
    int tries = 0;
    int n = 0;
    Vec slide;
    for (;;) {
        Struct_80149624_Hit hit;
        if (!fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk0, from, to, t, unk4, unk8, mask, &hit)) {
            break;
        }
        unk168 = 1;
        int solid = (hit.unk3C->unk88 >> 29) & 1;
        t *= 1.0f - hit.unk18;
        if (n == 0 || (solid && (!sliding || hit.unkC.unk8 > unk84.unkC.unk8))) {
            unk84 = hit;
        }
        if (n == 0 || (solid && (!sliding || fabsf(hit.unkC.unk8) < fabsf(unkD0.unkC.unk8)))) {
            unkD0 = hit;
        }
        if (n == 0 || (solid && (!sliding || hit.unkC.unk8 < unk11C.unkC.unk8))) {
            unk11C = hit;
        }
        from = from + (to - from) * hit.unk18;
        Vec carry = hit.unk40 * (hit.unk3C->fn_80191558_inline5()->unk18 / unkC);
        if (++n == 7) {
            unk64 = unk84.unk40 * (unk84.unk3C->fn_80191558_inline5()->unk18 / unkC)
                + fn_80099B2C_inline(unkD0.unk40 * (unkD0.unk3C->fn_80191558_inline5()->unk18 / unkC), unk84.unkC);
            to = from + unk64 * t;
            break;
        }
        float nn = fn_vecops_inline(hit.unkC, hit.unkC);
        float k = fn_vecops_inline(unk28, hit.unkC) / nn;
        // field by field: the original stores no temporaries here
        Vec base(carry.unk0 + (unk28.unk0 - hit.unkC.unk0 * k), carry.unk4 + (unk28.unk4 - k * hit.unkC.unk4),
                 (unk28.unk8 - hit.unkC.unk8 * k) + carry.unk8);
        unk64 -= base;
        Vec along = hit.unkC * (fn_vecops_inline(unk64, hit.unkC) / nn);
        Vec across = unk64 - along;
        Vec leave(0.0f, 0.0f, 0.0f);
        if (fn_vecops_inline(unk64, hit.unkC) > 0.0f) {
            leave = hit.unkC * lbl_803BEA18;
        }
        float friction;
        int flat = hit.unkC.unk8 <= 0.7071f;  // materialized in the original
        if (!flat || unk38) {
            if (hit.unk20.unk0 & 1) {
                friction = 0.2f;
            } else {
                friction = 10.0f;
            }
        } else {
            friction = 0.0f;
        }
        float a = fn_80194800_inline6(along.fn_80194800_inline2());
        float b = fn_80194800_inline6(across.fn_80194800_inline2());
        if (friction * a >= b) {
            float d = hit.unk1C + hit.unk1C;
            if (d > lbl_803BEA14) {
                d = lbl_803BEA14;
            }
            unk64 = hit.unkC * (d / unkC);
        } else {
            float bounce = lbl_8026D898[n - 1];
            unk64 = across * (1.0f - friction * a / b) - along * bounce;
            float d = hit.unk1C + hit.unk1C;
            if (d > lbl_803BEA14) {
                d = lbl_803BEA14;
            }
            unk64 += hit.unkC * (d / unkC);
        }
        unk64 += leave;
        unk64 += base;
        Vec out(hit.unkC.unk0, hit.unkC.unk4, hit.unkC.unk8 * ratio);
        to = from + unk64 * t + out * hit.unk1C;
        if (solid) {
            if (!sliding) {
            sliding = 1;
            slide = carry;
            continue;
        } else if (slide == carry) {
            continue;
        }
        } else {
            if (tries++ != 1) {
                continue;
            }
        }
        mask |= 0x2000;
        unk28.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
    }
    unk58 = to;
    if (unk168) {
        unk3C = unk84.unk3C;
        unk70 = unk84.unk20;
        unk40 = unk84.unk0;
        unk4C = unk3C->fn_8014A8BC(unk40);
    } else {
        unk3C = 0;
        unk84.unk3C = 0;
        unkD0.unk3C = 0;
        unk11C.unk3C = 0;
        unk70 = Struct_80149624_Mat();
    }
}

int fn_8009A960(const Struct_80149624_Mat* s)  // grass
{
    return s->unk10 && !strcasecmp(s->unk10, "grass");
}

int fn_8009A9A4(const Struct_80149624_Mat* s)  // sand
{
    return s->unk10 && !strcasecmp(s->unk10, "sand");
}

int fn_8009A9E8(const Struct_80149624_Mat* s)  // water
{
    return s->unk10 && !strcasecmp(s->unk10, "water");
}

int fn_8009AA2C(const Struct_80149624_Mat* s)  // lethal
{
    return s->unk10 && !strcasecmp(s->unk10, "lethal");
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA1C = 0;
int lbl_803BEA20 = 0;
int lbl_803BEA24 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
