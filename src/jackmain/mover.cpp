#line 2 "c:/ad/jack/src/jackmain/mover.cpp"
// The file name is made up (the original's isn't known).
// The mover: sweeps a character's capsule through the world, sliding along what it hits, and the
// surface tests by material name. The names are made up.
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
static inline Vec withoutAlong(const Vec& vec, const Vec& normal)
{
    float scale = dotProduct(vec, normal) / dotProduct(normal, normal);
    return Vec(vec.mX - normal.mX * scale, vec.mY - normal.mY * scale, vec.mZ - normal.mZ * scale);
}

// 0x80099B2C
void MoverState::simulate()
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
    mTouched = 0;
    unsigned long mask = 0x10;
    mNewVelocity = mVelocity;
    Vec step = mNewVelocity * mTime;
    Vec from = mPosition;
    if (unk34) {
        mask = 0x2010;
    }
    int sliding = 0;  // stored, never read
    Vec start = from;
    Vec to = start + step;
    float timeLeft = mTime;
    int tries = 0;
    int hits = 0;
    Vec slide;
    for (;;) {
        SweepHit hit;
        if (!sweepTree((BoxTree*)g_sim->things, mThing, from, to, timeLeft, mRadius, mHeight, mask, &hit)) {
            break;
        }
        mTouched = 1;
        int solid = (hit.mThing->mFlags >> 29) & 1;
        timeLeft *= 1.0f - hit.mTime;
        if (hits == 0 || (solid && (!sliding || hit.mNormal.mZ > mHits.mNormal.mZ))) {
            mHits = hit;
        }
        if (hits == 0 || (solid && (!sliding || fabsf(hit.mNormal.mZ) < fabsf(mWallHit.mNormal.mZ)))) {
            mWallHit = hit;
        }
        if (hits == 0 || (solid && (!sliding || hit.mNormal.mZ < mCeilingHit.mNormal.mZ))) {
            mCeilingHit = hit;
        }
        from = from + (to - from) * hit.mTime;
        Vec carry = hit.mPointVelocity * (hit.mThing->getManager()->mScaledFrameTime / mTime);
        if (++hits == 7) {
            mNewVelocity = mHits.mPointVelocity * (mHits.mThing->getManager()->mScaledFrameTime / mTime)
                + withoutAlong(mWallHit.mPointVelocity * (mWallHit.mThing->getManager()->mScaledFrameTime / mTime), mHits.mNormal);
            to = from + mNewVelocity * timeLeft;
            break;
        }
        float normalSq = dotProduct(hit.mNormal, hit.mNormal);
        float scale = dotProduct(mPush, hit.mNormal) / normalSq;
        // field by field: the original stores no temporaries here
        Vec base(carry.mX + (mPush.mX - hit.mNormal.mX * scale), carry.mY + (mPush.mY - scale * hit.mNormal.mY),
                 (mPush.mZ - hit.mNormal.mZ * scale) + carry.mZ);
        mNewVelocity -= base;
        Vec along = hit.mNormal * (dotProduct(mNewVelocity, hit.mNormal) / normalSq);
        Vec across = mNewVelocity - along;
        Vec leave(0.0f, 0.0f, 0.0f);
        if (dotProduct(mNewVelocity, hit.mNormal) > 0.0f) {
            leave = hit.mNormal * g_surfaceExitSpeed;
        }
        float friction;
        int flat = hit.mNormal.mZ <= 0.7071f;  // materialized in the original
        if (!flat || mGripSlopes) {
            if (hit.mSurface.mFlags & 1) {
                friction = 0.2f;
            } else {
                friction = 10.0f;
            }
        } else {
            friction = 0.0f;
        }
        float alongLen = fastSqrt(along.lengthSquared());
        float acrossLen = fastSqrt(across.lengthSquared());
        if (friction * alongLen >= acrossLen) {
            float push = hit.mDepth + hit.mDepth;
            if (push > g_maxPushOut) {
                push = g_maxPushOut;
            }
            mNewVelocity = hit.mNormal * (push / mTime);
        } else {
            float bounce = g_bounceFactors[hits - 1];
            mNewVelocity = across * (1.0f - friction * alongLen / acrossLen) - along * bounce;
            float push = hit.mDepth + hit.mDepth;
            if (push > g_maxPushOut) {
                push = g_maxPushOut;
            }
            mNewVelocity += hit.mNormal * (push / mTime);
        }
        mNewVelocity += leave;
        mNewVelocity += base;
        Vec out(hit.mNormal.mX, hit.mNormal.mY, hit.mNormal.mZ * ratio);
        to = from + mNewVelocity * timeLeft + out * hit.mDepth;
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
        mPush.set(0.0f, 0.0f, 0.0f);
    }
    mNewPosition = to;
    if (mTouched) {
        mGround = mHits.mThing;
        mGroundSurface = mHits.mSurface;
        mGroundPoint = mHits.mPoint;
        mGroundLocal = mGround->worldToLocal(mGroundPoint);
    } else {
        mGround = 0;
        mHits.mThing = 0;
        mWallHit.mThing = 0;
        mCeilingHit.mThing = 0;
        mGroundSurface = SurfaceInfo();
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
