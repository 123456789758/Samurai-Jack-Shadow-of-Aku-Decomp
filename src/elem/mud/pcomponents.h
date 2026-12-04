#ifndef ELEM_MUD_PCOMPONENTS_H
#define ELEM_MUD_PCOMPONENTS_H
#pragma interface
// The particle system's components (elem/mud/pcomponents.cpp, which implements this header):
// emitters (emit), forces (affect) and sinks (kill). The particle nodes of
// elem/mud/unk_80116DBC.cpp construct them. The components are named after
// their node types (pEmitter, pGravity, ...); the other names are made up.
#include "elem/mud/unk_8011FDF4.h"
#include "elem/bent/unk_8017E22C.h"

class ParticleSystem;
class ParticleRange;

// A range a value is picked from at random
struct RandomRange {
    // a user-written copy constructor makes it BLKmode: assignments are word copies (the original's
    // second word comes first)
    RandomRange() {}
    RandomRange(float a, float b) : mMin(a), mMax(b) {}
    RandomRange(const RandomRange& o) : mMin(o.mMin), mMax(o.mMax) {}

    /* 0x00 */ float mMin;
    /* 0x04 */ float mMax;
};

// An emission rate with the fraction of a particle carried over to the next frame
struct EmissionRate {
    EmissionRate(float rate, float carry) : mPerSecond(rate), mCarry(carry) {}
    int advance(float dt)  // how many to emit this frame
    {
        mCarry = mPerSecond * dt + mCarry;
        int n = (int)floor(mCarry);
        mCarry -= n;
        return n;
    }

    /* 0x00 */ float mPerSecond;  // per second
    /* 0x04 */ float mCarry;  // carried over
};

// Emits particles at its position
class PointEmitter : public ParticleComponent {
public:
    // 0x80124E4C: the implicit destructor
    PointEmitter() : mRate(100.0f, 0.0f), mOffset(0.0f, 0.0f, 0.0f), mVelocity(0.0f, 0.0f, 0.0f),
                       mVelocityVariation(0.0f, 0.0f, 0.0f), mSizeRange(1.0f, 1.0f), mLastSystem(0), mInheritedVelocity(0.0f)
    {
    }
    void fn_80124F28(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        mRate.mPerSecond = rate;
    }
    // 0x80124F48
    void setOffset(const Vec& offset) { mOffset = offset; }
    // 0x80124F68
    void setVelocity(const Vec& velocity) { mVelocity = velocity; }
    // 0x80124F88
    void setVelocityVariation(const Vec& variation) { mVelocityVariation = variation; }
    // 0x80124FA8
    void setSizeRange(const RandomRange& range)
    {
        mSizeRange = range;
    }
    // 0x80124FBC
    void setInheritedVelocity(float amount) { mInheritedVelocity = amount; }
    // 0x80124FC4
    virtual int emits() { return 1; }
    virtual void debugDraw(const void* color);
    virtual void emit(void* range, void* system);

    /* 0x98 */ Mat mLastMatrix;    // its matrix at the last emission
    /* 0xD8 */ EmissionRate mRate;  // particles per second
    /* 0xE0 */ Vec mOffset;    // how far from it they start
    /* 0xEC */ Vec mVelocity;    // velocity
    /* 0xF8 */ Vec mVelocityVariation;    // its variation
    /* 0x104 */ RandomRange mSizeRange;  // size
    /* 0x10C */ ParticleSystem* mLastSystem;  // the system it last emitted into
    /* 0x110 */ float mInheritedVelocity;  // how much of its own velocity they get
};

// What BodyEmitter emits from: a skeleton (its vtable pointer is at 4)
class EmitterSkeleton {
public:
    /* 0x00 */ int unk0;
    virtual ~EmitterSkeleton();
    virtual void fn_v01();
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void getBoneMatrix(int i, Mat& m);  // a bone's matrix
    virtual int getBoneCount();                // number of bones
    virtual int getFirstBone();                // the first one
};

// Emits particles at the bones of a skeleton, one after the other
class BodyEmitter : public ParticleComponent {
public:
    // 0x80124FCC: the implicit destructor
    BodyEmitter(EmitterSkeleton* body)
        : mNextBone(0), mRate(100.0f, 0.0f), mOffset(0.0f, 0.0f, 0.0f), mVelocity(0.0f, 0.0f, 0.0f),
          mVelocityVariation(0.0f, 0.0f, 0.0f), mSizeRange(1.0f, 1.0f), mLastSystem(0), mInheritedVelocity(0.0f), mSkeleton(body)
    {
    }
    void fn_801250B4(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        mRate.mPerSecond = rate;
    }
    // 0x801250D4
    void setOffset(const Vec& offset) { mOffset = offset; }
    // 0x801250F4
    void setVelocity(const Vec& velocity) { mVelocity = velocity; }
    // 0x80125114
    void setVelocityVariation(const Vec& variation) { mVelocityVariation = variation; }
    // 0x80125134
    void setSizeRange(const RandomRange& range)
    {
        mSizeRange = range;
    }
    // 0x80125148
    void setInheritedVelocity(float amount) { mInheritedVelocity = amount; }
    // 0x80125150
    virtual int emits() { return 1; }
    virtual void debugDraw(const void* color);
    virtual void emit(void* range, void* system);

    /* 0x98 */ Mat mLastMatrix;
    /* 0xD8 */ int mNextBone;    // the next bone
    /* 0xDC */ EmissionRate mRate;  // particles per second
    /* 0xE4 */ Vec mOffset;
    /* 0xF0 */ Vec mVelocity;
    /* 0xFC */ Vec mVelocityVariation;
    /* 0x108 */ RandomRange mSizeRange;
    /* 0x110 */ ParticleSystem* mLastSystem;
    /* 0x114 */ float mInheritedVelocity;
    /* 0x118 */ EmitterSkeleton* mSkeleton;
};

// Emits particles along jagged branching lines to its targets
class BurstEmitter : public ParticleComponent {
public:
    // 0x80125158: the implicit destructor
    BurstEmitter()
        : mRate(15.0f, 0.0f), mSpacing(0.01f), mMaxParticles(100), mVelocity(0.0f, 0.0f, 0.0f),
          mVelocityVariation(0.0f, 0.0f, 0.0f), mTargets(0), mTargetCount(0), mTargetCapacity(0)
    {
        // NON-MATCHING: the vtable and count stores are scheduled after the float constants' loads in
        // the original
        mSegments.mMin = 0.0f;
        mSegments.mMax = 0.0f;
        mStray.mMin = 0.0f;
        mStray.mMax = 0.0f;
        mStrayAlong.mMin = 0.0f;
        mStrayAlong.mMax = 0.0f;
        mSmoothing.mMin = 0.0f;
        mSmoothing.mMax = 0.0f;
        mBranchPoint.mMin = 0.0f;
        mBranchPoint.mMax = 1.0f;
        mBranches.mMin = 2.0f;
        mBranches.mMax = 5.0f;
    }
    void fn_80125274(float rate)
    {
        // NON-MATCHING: the original tests rate >= 0 in the bso form (cror + bso) and keeps rate in
        // f1; unsolved (see CLAUDE.md)
        if (rate < 0.0f) {
            rate = 0.0f;
        }
        mRate.mPerSecond = rate;
    }
    // 0x80125294
    void setSpacing(float spacing) { mSpacing = spacing; }
    // 0x8012529C
    void setMaxParticles(int count) { mMaxParticles = count; }
    // 0x801252A4
    void setVelocity(const Vec& velocity) { mVelocity = velocity; }
    // 0x801252C4
    void setVelocityVariation(const Vec& variation) { mVelocityVariation = variation; }
    // 0x801252E4
    void setSegments(const RandomRange& range)
    {
        mSegments = range;
    }
    // 0x801252F8
    void setStray(const RandomRange& range)
    {
        mStray = range;
    }
    // 0x8012530C
    void setStrayAlong(const RandomRange& range)
    {
        mStrayAlong = range;
    }
    // 0x80125320
    void setSmoothing(const RandomRange& range)
    {
        mSmoothing = range;
    }
    // 0x80125334
    void setBranchPoint(const RandomRange& range)
    {
        mBranchPoint = range;
    }
    // 0x80125348
    void setBranches(const RandomRange& range)
    {
        mBranches = range;
    }
    // 0x8012535C
    virtual int emits() { return 1; }
    virtual void emit(void* range, void* system);
    int reserveTargets(int n);                // makes room for n targets
    void addTarget(ParticleTransform* t);   // adds a target
    bool fn_80121594(float carry, ParticleRange* r, int* budget, const Vec& from,
                     ParticleTransform** targets, int n, int segments);
    Vec fn_80121F50(int i, int n, const Vec& a, const Vec& b);  // a point of a line
    bool fn_80122240(ParticleRange* r, int* budget, const Vec& p0, const Vec& t0, const Vec& p1,
                     const Vec& t1, float* carry);  // emits along a curve

    /* 0x98 */ EmissionRate mRate;  // lines per second
    /* 0xA0 */ float mSpacing;   // the distance between particles
    /* 0xA4 */ int mMaxParticles;     // the most particles per line
    /* 0xA8 */ Vec mVelocity;     // velocity
    /* 0xB4 */ Vec mVelocityVariation;     // its variation
    /* 0xC0 */ RandomRange mSegments;  // segments
    /* 0xC8 */ RandomRange mStray;  // how far the points stray
    /* 0xD0 */ RandomRange mStrayAlong;  // how far along they stray
    /* 0xD8 */ RandomRange mSmoothing;  // smoothing
    /* 0xE0 */ RandomRange mBranchPoint;  // where the line branches
    /* 0xE8 */ RandomRange mBranches;  // branches
    /* 0xF0 */ ParticleTransform** mTargets;  // targets
    /* 0xF4 */ int mTargetCount;
    /* 0xF8 */ int mTargetCapacity;
};

// Moves the particles by their velocity
class NullComponent : public ParticleComponent {
public:
    // 0x80125364: the implicit destructor
    // 0x80125398
    virtual int affects() { return 1; }
    // 0x801253A0
    virtual int getPriority() { return -9; }
    virtual void affect(void* range, void* system);
};

// Accelerates the particles along its direction, by a strength that changes with the distance
class Accelerator : public ParticleComponent {
public:
    // 0x801253A8: the implicit destructor
    // 0x801253DC
    Accelerator() : mInnerStrength(5.0f), mOuterStrength(5.0f), mRadius(0.0f) {}
    // 0x8012543C
    void setStrength(float strength)
    {
        mOuterStrength = strength;
        mInnerStrength = strength;
    }
    // 0x80125448
    void setInnerStrength(float strength) { mInnerStrength = strength; }
    // 0x80125450
    void setOuterStrength(float strength) { mOuterStrength = strength; }
    // 0x80125458
    void setRadius(float radius) { mRadius = radius; }
    // 0x80125460
    virtual int affects() { return 1; }
    virtual void affect(void* range, void* system);
    Accelerator(float strength);
    Accelerator(const Vec& direction);  // along a, by its length

    /* 0x98 */ float mInnerStrength;  // strength at it
    /* 0x9C */ float mOuterStrength;  // at the radius
    /* 0xA0 */ float mRadius;  // radius, or 0 for everywhere
};

// Pulls the particles towards it
class Gravity : public ParticleComponent {
public:
    // 0x80125468: the implicit destructor
    // 0x8012549C
    Gravity() : mStrength(5.0f), mRadius(0.0f) {}
    // 0x801254F8
    void setStrength(float strength) { mStrength = strength; }
    // 0x80125500
    void setRadius(float radius) { mRadius = radius; }
    // 0x80125508
    virtual int affects() { return 1; }
    virtual void affect(void* range, void* system);
    Gravity(float strength, const Vec& pos);

    /* 0x98 */ float mStrength;  // strength
    /* 0x9C */ float mRadius;  // radius, or 0 for everywhere
};

// A plane
struct DeflectorPlane {
    /* 0x00 */ Vec mNormal;  // normal
    /* 0x0C */ float unkC;
    /* 0x10 */ float mDistance;  // distance
};

// Bounces the particles off its plane
class PlaneDeflector : public ParticleComponent {
public:
    // 0x80125510: the implicit destructor
    // 0x80125544
    PlaneDeflector() : mBounce(1.0f), mFriction(1.0f) {}
    // 0x80125598
    PlaneDeflector(float bounce, float friction) : mBounce(bounce), mFriction(friction) {}
    // 0x801255FC
    void setBounce(float bounce) { mBounce = bounce; }
    // 0x80125604
    void setFriction(float friction) { mFriction = friction; }
    // 0x8012560C
    virtual int affects() { return 1; }
    // 0x80125614
    virtual int getPriority() { return 5; }
    virtual void affect(void* range, void* system);
    PlaneDeflector(float bounce, float friction, const DeflectorPlane& p);

    /* 0x98 */ float mBounce;  // bounce
    /* 0x9C */ float mFriction;  // what the velocity along the plane keeps
};

// Bounces the particles off its sphere
class SphereDeflector : public ParticleComponent {
public:
    // 0x8012561C: the implicit destructor
    // 0x80125650
    SphereDeflector() : mRadius(0.5f), mBounce(1.0f), mFriction(1.0f) {}
    // 0x801256B0
    SphereDeflector(float radius, float bounce, float friction, const Vec& pos)
        : mRadius(radius), mBounce(bounce), mFriction(friction)
    {
        translate(pos);
    }
    // 0x80125734
    void setRadius(float radius) { mRadius = radius; }
    // 0x8012573C
    void setBounce(float bounce) { mBounce = bounce; }
    // 0x80125744
    void setFriction(float friction) { mFriction = friction; }
    // 0x8012574C
    virtual int affects() { return 1; }
    // 0x80125754
    virtual int getPriority() { return 5; }
    virtual void affect(void* range, void* system);

    /* 0x98 */ float mRadius;  // radius
    /* 0x9C */ float mBounce;
    /* 0xA0 */ float mFriction;
};

// Spins the particles around its axis
class Vortex : public ParticleComponent {
public:
    // 0x8012575C: the implicit destructor
    // 0x80125790
    Vortex() : mRadius(0.0f) {}
    // 0x801257E0
    void setRadius(float radius) { mRadius = radius; }
    // 0x801257E8
    virtual int affects() { return 1; }
    virtual void affect(void* range, void* system);

    /* 0x98 */ float mRadius;  // radius, or 0 for everywhere
};

// Kills the particles older than an age, or only those in its sphere
class Sink : public ParticleComponent {
public:
    // 0x801257F0: the implicit destructor
    // 0x80125824
    Sink() : mMaxAge(5.0f), mRadius(0.0f), mKilledLast(0), mKilledTotal(0) {}
    // 0x8012588C
    void setMaxAge(float age) { mMaxAge = age; }
    // 0x80125894
    void setRadius(float radius) { mRadius = radius; }
    // 0x8012589C
    int getKilledLast() { return mKilledLast; }
    // 0x801258A4
    int getKilledTotal() { return mKilledTotal; }
    // 0x801258AC
    virtual int kills() { return 1; }
    virtual void kill(void* range, void* system);

    /* 0x98 */ float mMaxAge;  // age
    /* 0x9C */ float mRadius;  // radius, or 0 for everywhere
    /* 0xA0 */ unsigned int mKilledLast;  // killed in the last update
    /* 0xA4 */ unsigned int mKilledTotal;  // killed in all
};

// Kills the particles in its box
class BoxSink : public ParticleComponent {
public:
    // 0x801258B4: the implicit destructor
    // 0x801258E8
    BoxSink() : mSize(1.0f, 1.0f, 1.0f), mKilledLast(0), mKilledTotal(0) {}
    // 0x80125950
    void setSize(const Vec& size) { mSize = size; }
    // 0x80125970
    int getKilledLast() { return mKilledLast; }
    // 0x80125978
    int getKilledTotal() { return mKilledTotal; }
    // 0x80125980
    virtual int kills() { return 1; }
    virtual void debugDraw(const void* color);
    virtual void kill(void* range, void* system);

    /* 0x98 */ Vec mSize;  // size
    /* 0xA4 */ unsigned int mKilledLast;
    /* 0xA8 */ unsigned int mKilledTotal;
};

// 0x80125988
// Advances a rate's fraction (nothing uses it)
inline int advanceRate(float* rate, float dt)
{
    rate[1] = rate[0] * dt + rate[1];
    int count = (int)floor(rate[1]);
    rate[1] -= count;
    return count;
}

#endif
