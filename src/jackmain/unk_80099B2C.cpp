#line 2 "c:/ad/jack/src/jackmain/unk_80099B2C.cpp"
// The mover: sweeps a character's capsule through the world, sliding along what it hits, and
// the surface tests by material name. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80099B2C.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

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
    return Vec(v.mX - n.mX * k, v.mY - n.mY * k, v.mZ - n.mZ * k);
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
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, unk0, from, to, t, unk4, unk8, mask, &hit)) {
            break;
        }
        unk168 = 1;
        int solid = (hit.mThing->mFlags >> 29) & 1;
        t *= 1.0f - hit.mTime;
        if (n == 0 || (solid && (!sliding || hit.mNormal.mZ > unk84.mNormal.mZ))) {
            unk84 = hit;
        }
        if (n == 0 || (solid && (!sliding || fabsf(hit.mNormal.mZ) < fabsf(unkD0.mNormal.mZ)))) {
            unkD0 = hit;
        }
        if (n == 0 || (solid && (!sliding || hit.mNormal.mZ < unk11C.mNormal.mZ))) {
            unk11C = hit;
        }
        from = from + (to - from) * hit.mTime;
        Vec carry = hit.unk40 * (hit.mThing->getManager()->mScaledFrameTime / unkC);
        if (++n == 7) {
            unk64 = unk84.unk40 * (unk84.mThing->getManager()->mScaledFrameTime / unkC)
                + fn_80099B2C_inline(unkD0.unk40 * (unkD0.mThing->getManager()->mScaledFrameTime / unkC), unk84.mNormal);
            to = from + unk64 * t;
            break;
        }
        float nn = fn_vecops_inline(hit.mNormal, hit.mNormal);
        float k = fn_vecops_inline(unk28, hit.mNormal) / nn;
        // field by field: the original stores no temporaries here
        Vec base(carry.mX + (unk28.mX - hit.mNormal.mX * k), carry.mY + (unk28.mY - k * hit.mNormal.mY),
                 (unk28.mZ - hit.mNormal.mZ * k) + carry.mZ);
        unk64 -= base;
        Vec along = hit.mNormal * (fn_vecops_inline(unk64, hit.mNormal) / nn);
        Vec across = unk64 - along;
        Vec leave(0.0f, 0.0f, 0.0f);
        if (fn_vecops_inline(unk64, hit.mNormal) > 0.0f) {
            leave = hit.mNormal * lbl_803BEA18;
        }
        float friction;
        int flat = hit.mNormal.mZ <= 0.7071f;  // materialized in the original
        if (!flat || unk38) {
            if (hit.mSurface.mFlags & 1) {
                friction = 0.2f;
            } else {
                friction = 10.0f;
            }
        } else {
            friction = 0.0f;
        }
        float a = fastSqrt(along.lengthSquared());
        float b = fastSqrt(across.lengthSquared());
        if (friction * a >= b) {
            float d = hit.mDepth + hit.mDepth;
            if (d > lbl_803BEA14) {
                d = lbl_803BEA14;
            }
            unk64 = hit.mNormal * (d / unkC);
        } else {
            float bounce = lbl_8026D898[n - 1];
            unk64 = across * (1.0f - friction * a / b) - along * bounce;
            float d = hit.mDepth + hit.mDepth;
            if (d > lbl_803BEA14) {
                d = lbl_803BEA14;
            }
            unk64 += hit.mNormal * (d / unkC);
        }
        unk64 += leave;
        unk64 += base;
        Vec out(hit.mNormal.mX, hit.mNormal.mY, hit.mNormal.mZ * ratio);
        to = from + unk64 * t + out * hit.mDepth;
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
        unk28.set(0.0f, 0.0f, 0.0f);
    }
    unk58 = to;
    if (unk168) {
        unk3C = unk84.mThing;
        unk70 = unk84.mSurface;
        unk40 = unk84.mPoint;
        unk4C = unk3C->worldToLocal(unk40);
    } else {
        unk3C = 0;
        unk84.mThing = 0;
        unkD0.mThing = 0;
        unk11C.mThing = 0;
        unk70 = HitSurface();
    }
}

int fn_8009A960(const HitSurface* s)  // grass
{
    return s->mName && !strcasecmp(s->mName, "grass");
}

int fn_8009A9A4(const HitSurface* s)  // sand
{
    return s->mName && !strcasecmp(s->mName, "sand");
}

int fn_8009A9E8(const HitSurface* s)  // water
{
    return s->mName && !strcasecmp(s->mName, "water");
}

int fn_8009AA2C(const HitSurface* s)  // lethal
{
    return s->mName && !strcasecmp(s->mName, "lethal");
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA1C = 0;
int lbl_803BEA20 = 0;
int lbl_803BEA24 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
