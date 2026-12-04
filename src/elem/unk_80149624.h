#ifndef ELEM_UNK_80149624_H
#define ELEM_UNK_80149624_H
// The hits of the sim's sweep queries (elem/unk_8014928C.cpp, which still declares its own
// layout). The names are made up. They are probably the same types as elem/mud/platform.h's
// SurfaceInfo and its hits, but the drafts' default constructors differ (merging them changes code).
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017CF2C.h"

// A surface's material (in a hit; platform.h's SurfaceInfo)
struct HitSurface {
    HitSurface() : mFlags(0x8000), mSpeed(0.0f, 0.0f, 0.0f), mName(0) {}
    HitSurface(int flags) : mFlags(flags), mSpeed(0.0f, 0.0f, 0.0f), mName(0) {}

    /* 0x00 */ int mFlags;  // 1: slippery
    /* 0x04 */ Vec mSpeed;  // a moving surface's
    /* 0x10 */ const char* mName;  // "grass", "sand", "water", "lethal"
};

// A hit of a sweep (elem/unk_8014928C.cpp)
struct SweepHit {
    SweepHit() : mThing(0), unk40(0.0f, 0.0f, 0.0f) {}
    // the surface is too steep to stand on (its value is materialized at every use)
    int isSteep() const { return mNormal.mZ <= 0.6f; }

    // The first 0x20 bytes are a Contact (elem/bent/unk_80187B50.h)
    /* 0x00 */ Vec mPoint;
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ float mTime;  // of the movement, 0 to 1
    /* 0x1C */ float mDepth;  // when they already overlapped
    /* 0x20 */ HitSurface mSurface;
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ Thing* mThing;  // what was hit
    /* 0x40 */ Vec unk40;
};

// The sweep of a capsule (unmatched, so it keeps its address name)
int fn_80149624(BoxTree* tree, Thing* self, const Vec& from, const Vec& to, float time,
                float radius, float height, unsigned long mask, SweepHit* hit);

#endif
