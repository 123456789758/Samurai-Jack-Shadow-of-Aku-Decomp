#ifndef JACKMAIN_MOVEMENT_H
#define JACKMAIN_MOVEMENT_H
// The file name is made up (the original's isn't known).
// A character's movement controller (jackmain/movement.cpp). The names are made up.
#include "elem/weakref.h"
#include "elem/sweep.h"
#include "jackmain/critter.h"
#include "jackmain/mover.h"

// A contact message (type 2)
struct ContactMessage {
    ContactMessage(Thing* from, const Vec& point, const void* arg)
        : mType(2), mFrom(from), mPoint(point), unk14(arg)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ const void* unk14;
};

class MovementController : public CritterController, public Task {
public:
    MovementController();
    // 0x80006078
    virtual ~MovementController() {}
    virtual void setCritter(Critter* critter, const CritterDesc* desc);
    virtual Thing* getGround();  // what it stands on

    void setFloating(int on);
    int isFloating() const;
    Critter* getCritter() const;
    Quat getCritterRotation() const;
    Vec getCritterPosition() const;
    void* getAnimPlayer() const;
    void* fn_800061A0();  // the same as getAnimPlayer (unused)
    float getCritterHeading() const;
    Species* getSpecies() const;
    int getAnim() const;
    float getElapsed() const;  // time since the character was set
    void ride();
    int moveWithGravity(const Quat& rot, const Vec& vel, int arg1, int arg2);
    void sendContact(Thing* thing, const Vec& point, int surface);
    int isAnimDone() const;  // the animation ended (or passed its marker)
    void playAnim(int anim, int mode);
    void setAnimSpeed(float speed);
    float getAnimSpeed(float dist, int anim) const;

    void snapToGround();
    void ride(const Quat& rot);  // rides what it stands on
    void fall(const Quat& rot);  // or rides, or floats
    int moveCritter(float timeStep, const Quat& rot, const Vec& push, int smooth, int extraThings);
    void setUpMover(float timeStep, float gravity, MoverState* mover, const Vec& pos, const Vec& push);
    int pickAnimVariant(int anim, int keep);  // one of the animation's numbered variants

    /* 0x28 */ Critter* mCritter;  // the character
    /* 0x2C */ WeakRef<Thing> mGround;  // what it stands on
    /* 0x34 */ Vec mGroundLocal;  // where, on it
    /* 0x40 */ Vec mGroundPoint;  // where, in the world
    /* 0x4C */ Quat mGroundRotation;  // its rotation
    /* 0x5C */ SurfaceInfo mSurface;
    /* 0x70 */ Vec mGroundNormal;
    /* 0x7C */ int mFloating;  // no gravity; counts as standing
    /* 0x80 */ unsigned long mStartFrame;  // when the character was set
};

#endif
