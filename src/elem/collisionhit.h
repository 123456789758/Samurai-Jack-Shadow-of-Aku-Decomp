#ifndef ELEM_COLLISIONHIT_H
#define ELEM_COLLISIONHIT_H
// The file name is made up (the original's isn't known).
// What the collision tests report (elem/terrain.cpp's terrain tests, the platforms of
// elem/mud/platform.cpp, the level's collision thing in elem/mud/collisionmesh.cpp and the sim's
// sweeps in elem/thing.cpp, elem/sweep.h). The names are made up.
#include "elem/bent/intersect.h"

// A surface's collision settings: a platform's own, or the surface a hit found
struct SurfaceInfo {
    SurfaceInfo() : mFlags(0x8000), mSpeed(0.0f, 0.0f, 0.0f), mName(0) {}
    SurfaceInfo(unsigned long flags) : mFlags(flags), mSpeed(0.0f, 0.0f, 0.0f), mName(0) {}

    /* 0x00 */ unsigned long mFlags;  // 1: slippery, 8: it moves what stands on it, 0x10: it moves,
                                      // 0x8000: the level's own
    /* 0x04 */ Vec mSpeed;  // the speed it moves things with
    /* 0x10 */ const char* mName;  // "grass", "sand", "water", "lethal"
};

class Thing;

// A hit on a collision mesh (Contact: the point, the normal, the time and the depth)
struct CollisionHit : Contact {
    /* 0x20 */ SurfaceInfo mSurface;
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ Thing* mThing;  // what was hit
};

// A hit of a sweep: a CollisionHit and the velocity of the point hit. It has the same layout,
// but deriving it changes its constructor's code.
struct SweepHit {
    SweepHit() : mThing(0), mPointVelocity(0.0f, 0.0f, 0.0f) {}
    // the surface is too steep to stand on (its value is materialized at every use)
    int isSteep() const { return mNormal.mZ <= 0.6f; }

    /* 0x00 */ Vec mPoint;
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ float mTime;  // of the movement, 0 to 1
    /* 0x1C */ float mDepth;  // when they already overlapped
    /* 0x20 */ SurfaceInfo mSurface;  // (a platform's speed is replaced by the velocity there)
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ Thing* mThing;  // what was hit
    /* 0x40 */ Vec mPointVelocity;  // the velocity of the point hit
};

// A sweep: a capsule moving from mFrom to mTo (what Thing::testSweep tests)
struct Sweep {
    /* 0x00 */ Thing* mMover;
    /* 0x04 */ float mOnPlatforms;  // nonzero: it moves with the platforms
    /* 0x08 */ float mRadius;
    /* 0x0C */ float mHeight;
    /* 0x10 */ float mHeightRatio;  // height / radius
    /* 0x14 */ float mRadiusRatio;  // radius / height
    /* 0x18 */ unsigned long mMask;  // what it collides with
    /* 0x1C */ Vec mFrom;
    /* 0x28 */ Vec mTo;
    /* 0x34 */ Vec mScaledFrom;  // from, scaled to a sphere
    /* 0x40 */ Vec mScaledTo;
};

// A matrix and its inverse (a placement: to the world and from it)
struct MatrixPair {
    MatrixPair() {}
    MatrixPair(const Mat& matrix, const Mat& inverse) : mMatrix(matrix), mInverse(inverse) {}

    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ Mat mInverse;
};

// The collision mesh's tests (unmatched, so they keep their address names)
struct Terrain;
int fn_8016D1B0(const Terrain* terrain, float radius, const Vec& from, const Vec& to, const MatrixPair* transform,
                CollisionHit* hit, unsigned long mask);  // a sweep
int fn_8016D994(const Terrain* terrain, const AABox& box, const MatrixPair& transform, CollisionHit* hit,
                unsigned long mask);  // a box
int fn_8016E138(const Terrain* terrain, const Vec& point, CollisionHit* hit, unsigned long mask);  // straight down
void getTerrainBounds(const Terrain* terrain, AABox& bounds);

#endif
