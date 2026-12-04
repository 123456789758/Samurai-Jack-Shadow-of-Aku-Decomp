#line 2 "c:/ad/jack/src/jackmain/mover.cpp"
// The file name is made up (the original's isn't known).
// The mover: sweeps a character's capsule through the world, sliding along what it hits, and the
// surface tests by material name. The names are made up, and the unmatched functions keep their
// address names.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/mover.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

extern "C" int strcasecmp(const char* a, const char* b);

float g_maxPushOut = 0.001f;  // the most it pushes out of what it is in, per frame
float g_surfaceExitSpeed = 0.01f;  // how fast it leaves a surface it moves into

// How much it bounces off the n-th surface it hits in a frame
float g_bounceFactors[7] = {0.0f, 0.25f, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f};
int lbl_8026D8B4[64] = {0};

// v without its component along n
static inline Vec fn_80099B2C_inline(const Vec& v, const Vec& n)
{
    float k = fn_vecops_inline(v, n) / fn_vecops_inline(n, n);
    return Vec(v.mX - n.mX * k, v.mY - n.mY * k, v.mZ - n.mZ * k);
}

void MoverState::fn_80099B2C()
{
    // NON-MATCHING: the push-out clamps (the original jumps on `<=` with bso, no fsel), the
    // `slide == carry` test (computed with branches in the original) and register numbers
    // An if/else: its jump is the barrier the loop optimizer moves the seventh-hit exit to.
    float ratio;
    if (mRadius != 0.0f) {
        ratio = mHeight / mRadius;
    } else {
        ratio = 1.0f;
    }
    unk168 = 0;
    unsigned long mask = 0x10;
    mNewVelocity = mVelocity;
    Vec d = mNewVelocity * mTime;
    Vec from = mPosition;
    if (unk34) {
        mask = 0x2010;
    }
    int sliding = 0;  // stored, never read
    Vec start = from;
    Vec to = start + d;
    float t = mTime;
    int tries = 0;
    int n = 0;
    Vec slide;
    for (;;) {
        SweepHit hit;
        if (!fn_80149624((BoxTree*)g_sim->things, mThing, from, to, t, mRadius, mHeight, mask, &hit)) {
            break;
        }
        unk168 = 1;
        int solid = (hit.mThing->mFlags >> 29) & 1;
        t *= 1.0f - hit.mTime;
        if (n == 0 || (solid && (!sliding || hit.mNormal.mZ > mHits.mNormal.mZ))) {
            mHits = hit;
        }
        if (n == 0 || (solid && (!sliding || fabsf(hit.mNormal.mZ) < fabsf(unkD0.mNormal.mZ)))) {
            unkD0 = hit;
        }
        if (n == 0 || (solid && (!sliding || hit.mNormal.mZ < unk11C.mNormal.mZ))) {
            unk11C = hit;
        }
        from = from + (to - from) * hit.mTime;
        Vec carry = hit.mPointVelocity * (hit.mThing->getManager()->mScaledFrameTime / mTime);
        if (++n == 7) {
            mNewVelocity = mHits.mPointVelocity * (mHits.mThing->getManager()->mScaledFrameTime / mTime)
                + fn_80099B2C_inline(unkD0.mPointVelocity * (unkD0.mThing->getManager()->mScaledFrameTime / mTime), mHits.mNormal);
            to = from + mNewVelocity * t;
            break;
        }
        float nn = fn_vecops_inline(hit.mNormal, hit.mNormal);
        float k = fn_vecops_inline(unk28, hit.mNormal) / nn;
        // field by field: the original stores no temporaries here
        Vec base(carry.mX + (unk28.mX - hit.mNormal.mX * k), carry.mY + (unk28.mY - k * hit.mNormal.mY),
                 (unk28.mZ - hit.mNormal.mZ * k) + carry.mZ);
        mNewVelocity -= base;
        Vec along = hit.mNormal * (fn_vecops_inline(mNewVelocity, hit.mNormal) / nn);
        Vec across = mNewVelocity - along;
        Vec leave(0.0f, 0.0f, 0.0f);
        if (fn_vecops_inline(mNewVelocity, hit.mNormal) > 0.0f) {
            leave = hit.mNormal * g_surfaceExitSpeed;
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
            if (d > g_maxPushOut) {
                d = g_maxPushOut;
            }
            mNewVelocity = hit.mNormal * (d / mTime);
        } else {
            float bounce = g_bounceFactors[n - 1];
            mNewVelocity = across * (1.0f - friction * a / b) - along * bounce;
            float d = hit.mDepth + hit.mDepth;
            if (d > g_maxPushOut) {
                d = g_maxPushOut;
            }
            mNewVelocity += hit.mNormal * (d / mTime);
        }
        mNewVelocity += leave;
        mNewVelocity += base;
        Vec out(hit.mNormal.mX, hit.mNormal.mY, hit.mNormal.mZ * ratio);
        to = from + mNewVelocity * t + out * hit.mDepth;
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
    mNewPosition = to;
    if (unk168) {
        mGround = mHits.mThing;
        unk70 = mHits.mSurface;
        mGroundPoint = mHits.mPoint;
        mGroundLocal = mGround->worldToLocal(mGroundPoint);
    } else {
        mGround = 0;
        mHits.mThing = 0;
        unkD0.mThing = 0;
        unk11C.mThing = 0;
        unk70 = SurfaceInfo();
    }
}

// 0x8009A960
int isGrass(const SurfaceInfo* surface)
{
    return surface->mName && !strcasecmp(surface->mName, "grass");
}

// 0x8009A9A4
int isSand(const SurfaceInfo* surface)
{
    return surface->mName && !strcasecmp(surface->mName, "sand");
}

// 0x8009A9E8
int isWater(const SurfaceInfo* surface)
{
    return surface->mName && !strcasecmp(surface->mName, "water");
}

// 0x8009AA2C
int isLethal(const SurfaceInfo* surface)
{
    return surface->mName && !strcasecmp(surface->mName, "lethal");
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEA1C = 0;
int lbl_803BEA20 = 0;
int lbl_803BEA24 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
