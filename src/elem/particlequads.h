#ifndef ELEM_PARTICLEQUADS_H
#define ELEM_PARTICLEQUADS_H
// The file name is made up (the original's isn't known).
// Particles drawn as camera-facing quads (elem/particlequads.cpp), with the settings the particle
// renderer (elem/mud/particlerenderer.cpp) keeps for them. The names are made up.
#include "elem/bent/vecmath.h"

// A color that changes from one value to another over an age range
struct ColorRamp {
    void setAges(float start, float end)
    {
        mStartAge = start;
        mEndAge = end;
    }
    Vec valueAt(float age) const;  // (elem/particlequads.cpp)

    /* 0x00 */ Vec mColors[2];  // from, to
    /* 0x18 */ float mStartAge;  // over these ages
    /* 0x1C */ float mEndAge;
};

// The same for a number (alpha, size)
struct ValueRamp {
    void setAges(float start, float end)
    {
        mStartAge = start;
        mEndAge = end;
    }
    float valueAt(float age) const;  // (elem/particlequads.cpp)

    /* 0x00 */ float mFrom;
    /* 0x04 */ float mTo;
    /* 0x08 */ float mStartAge;  // over these ages
    /* 0x0C */ float mEndAge;
};

// How the particles look
struct ParticleLook {
    ParticleLook();  // fn_8012E5EC, in elem/mud/particlerenderer.cpp

    /* 0x00 */ void* mTexture;
    /* 0x04 */ ColorRamp mColor;
    /* 0x24 */ ValueRamp mAlpha;
    /* 0x34 */ ValueRamp mSize;
    /* 0x44 */ int mBlendMode;
    /* 0x48 */ float mSinceUpdate;  // the time since the update
};

// A particle
struct Particle {
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ float unkC;
    /* 0x10 */ Vec mVelocity;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float mAge;
    /* 0x24 */ float mSize;
    /* 0x28 */ float mDepth;  // the renderer sorts by it
    /* 0x2C */ float unk2C;
};

// Draws them (the float, mode and last argument are unused)
int drawQuads(float unused, ParticleLook* look, unsigned long count, Particle* particles, int mode, void* arg);

#endif
