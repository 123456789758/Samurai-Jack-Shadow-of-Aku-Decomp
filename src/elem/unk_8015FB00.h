#ifndef ELEM_UNK_8015FB00_H
#define ELEM_UNK_8015FB00_H
// Particles drawn as camera-facing quads (elem/unk_8015FB00.cpp), with the settings the particle
// renderer (elem/mud/unk_8012D558.cpp) keeps for them. The names are made up.
#include "elem/bent/unk_80194800.h"

// A color that changes from one value to another over an age range
struct ColorRamp {
    void setAges(float a, float b)  // the ages
    {
        unk18 = a;
        unk1C = b;
    }
    Vec valueAt(float t) const;  // at age t (elem/unk_8015FB00.cpp)

    Vec unk0[2];  // from, to
    float unk18;  // over these ages
    float unk1C;
};

// The same for a number (alpha, size)
struct ValueRamp {
    void setAges(float a, float b)  // the ages
    {
        unk8 = a;
        unkC = b;
    }
    float valueAt(float t) const;  // at age t (elem/unk_8015FB00.cpp)

    float unk0;  // from
    float unk4;  // to
    float unk8;  // over these ages
    float unkC;
};

// How the particles look
struct ParticleLook {
    ParticleLook();  // fn_8012E5EC, in elem/mud/unk_8012D558.cpp

    void* unk0;   // texture
    ColorRamp unk4;
    ValueRamp unk24;  // alpha
    ValueRamp unk34;  // size
    int unk44;    // blend mode
    float unk48;  // the time since the update
};

// A particle
struct Particle {
    /* 0x00 */ Vec mPosition;   // position
    /* 0x0C */ float unkC;
    /* 0x10 */ Vec mVelocity;  // velocity
    /* 0x1C */ float unk1C;
    /* 0x20 */ float mAge;  // age
    /* 0x24 */ float mSize;  // size
    /* 0x28 */ float mDepth;  // depth (the renderer sorts by it)
    /* 0x2C */ float unk2C;
};

// Draws them (the float, mode and last argument are unused)
int fn_8015FB00(float a, ParticleLook* s, unsigned long count, Particle* p, int mode, void* arg);

#endif
