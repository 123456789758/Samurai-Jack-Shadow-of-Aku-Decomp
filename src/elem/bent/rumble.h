#ifndef ELEM_BENT_RUMBLE_H
#define ELEM_BENT_RUMBLE_H
// The file name is made up (the original's isn't known).
// Rumble sources (elem/bent/rumble.cpp): points with a pad rumble and a camera shake, at full
// strength within an inner radius and fading out to an outer one. Each frame the strongest of each
// value at the camera is gathered (the "rumble" node type sets them).
#include "elem/bent/vecmath.h"

class RumbleSource {
public:
    RumbleSource();
    ~RumbleSource();
    void updateActive();  // in the manager's set while any value is positive
    void setRumble(float rumble0, float rumble1);
    void setShake(float shakeX, float shakeY);
    void fn_80190CE0(const Vec& pos, float inner, float outer);  // places it
    void makeGlobal();

    /* 0x00 */ float mRumble0;
    /* 0x04 */ float mRumble1;
    /* 0x08 */ float mShakeX;
    /* 0x0C */ float mShakeY;
    /* 0x10 */ Vec mPosition;
    /* 0x1C */ float mInnerRadius;  // negative: everywhere
    /* 0x20 */ float mOuterRadius;
    /* 0x24 */ int mActive;
};

void fn_8018FD38(const Vec& pos);  // gathers the values at pos
void enableRumble(int rumble, int shake);
void getRumble(float* rumble0, float* rumble1);
void getShake(float* shakeX, float* shakeY);

#endif
