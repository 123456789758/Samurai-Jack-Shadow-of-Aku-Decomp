#ifndef JACKMAIN_RETICLE_H
#define JACKMAIN_RETICLE_H
#pragma interface
// The file name is made up (the original's isn't known).
// The lock-on reticle (jackmain/reticle.cpp). The names are made up, and the unmatched
// functions keep their address names.
#include "elem/mud/effecthandle.h"
#include "elem/weakref.h"
#include "jackmain/critter.h"

class Reticle : public EffectHost, public Task {
public:
    Reticle(Critter* c);
    ~Reticle();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void fn_8008E2C0();  // moves the reticle
    void fn_8008E890(Critter* t);  // targets t
    void fn_8008EA30();  // looks for a target
    // 0x8008F2B4
    void forgetTargets()
    {
        mNearest = (Critter*)0;
        mClosestToHeading = (Critter*)0;
        mTarget = (Critter*)0;
    }
    // 0x8008F3DC
    void fn_8008F3DC(int mode)
    {
        if (mMode != mode) {
            mMode = mode;
            forgetTargets();
        }
    }
    // 0x8008F514
    void fn_8008F514(float radius)
    {
        if (mRange != radius) {
            mRange = radius;
            forgetTargets();
        }
    }
    // 0x8008F64C
    void fn_8008F64C(float yaw, float pitch)
    {
        if (mMaxHeading != yaw || mMaxPitch != pitch) {
            mMaxHeading = yaw;
            mMaxPitch = pitch;
            forgetTargets();
        }
    }
    void setLookInterval(int frames);
    void setHeading(const Quat& q);
    Critter* getTarget();
    void fn_8008F7DC(const Vec& v);
    Vec fn_8008F7FC();
    Vec getPosition();
    void show();
    void hide();  // hides it
    int timeToLook();  // counts a frame: nonzero when it's time to look again
    int hasTarget();  // whether it has a target
    void turnOn();
    void turnOff();

    /* 0x20 */ float mMaxPitch;  // the largest pitch difference to a target
    /* 0x24 */ float mMaxHeading;  // the largest heading difference
    /* 0x28 */ WeakRef<Critter> mCritter;  // the character
    /* 0x30 */ WeakRef<Critter> mNearest;  // the nearest target
    /* 0x38 */ WeakRef<Critter> mClosestToHeading;  // the target closest to the heading
    /* 0x40 */ WeakRef<Critter> mTarget;
    /* 0x48 */ EffectHandle mEffect;  // the reticle
    /* 0x54 */ int mOn;
    /* 0x58 */ int mMode;  // 0 nearest, 1 heading, 2 both
    /* 0x5C */ float mRange;
    /* 0x60 */ int mFramesSinceLook;  // frames since it last looked
    /* 0x64 */ int mLookInterval;  // frames between looks
    /* 0x68 */ int mHidden;
    /* 0x6C */ Vec unk6C;
    /* 0x78 */ Quat mHeading;
    /* 0x88 */ Vec mPosition;  // the reticle's position
};

extern Reticle* g_reticle;  // the player's (jackmain/playercontroller.cpp)

#endif
