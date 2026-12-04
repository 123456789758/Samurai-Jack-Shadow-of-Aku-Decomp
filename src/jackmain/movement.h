#ifndef JACKMAIN_MOVEMENT_H
#define JACKMAIN_MOVEMENT_H
// The file name is made up (the original's isn't known).
// A character's movement controller (jackmain/movement.cpp). The names are made up, and the
// unmatched functions keep their address names.
#include "elem/weakref.h"
#include "elem/sweep.h"
#include "jackmain/critter.h"
#include "jackmain/mover.h"

// A contact message (type 2)
struct ContactMessage {
    ContactMessage(Thing* from, const Vec& p, const void* x)
        : unk0(2), unk4(from), unk8(p), unk14(x)
    {
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Thing* unk4;
    /* 0x08 */ Vec unk8;
    /* 0x14 */ const void* unk14;
};

class MovementController : public CritterController, public Task {
public:
    MovementController();
    // 0x80006078
    virtual ~MovementController() {}
    virtual void setCritter(Critter* c, const CritterDesc* desc);  // sets the character
    virtual Thing* getGround();         // what it stands on

    void fn_8000610C(int a);
    int fn_80006114() const;
    Critter* getCritter() const;
    Quat getCritterRotation() const;
    Vec getCritterPosition() const;
    void* getAnimPlayer() const;
    void* fn_800061A0();
    float getCritterHeading() const;  // heading
    Species* getSpecies() const;
    int getAnim() const;
    float getElapsed() const;  // time since the character was set
    void ride();
    int moveWithGravity(const Quat& rot, const Vec& v, int a, int b);
    void sendContact(Thing* o, const Vec& p, int x);
    int fn_800063C4() const;
    void playAnim(int anim, int mode);
    void setAnimSpeed(float speed);
    float getAnimSpeed(float d, int anim) const;

    void fn_80004E38();  // snaps the character to the ground
    void ride(const Quat& rot);  // rides what it stands on
    void fn_80005318(const Quat& rot);
    int fn_80005404(float t, const Quat& rot, const Vec& v, int a, int b);  // moves the character
    void fn_8000593C(float t, float g, MoverState* m, const Vec& pos, const Vec& v);
    int fn_80005A98(int anim, int keep);  // picks a variant of the animation

    /* 0x28 */ Critter* mCritter;  // the character
    /* 0x2C */ WeakRef<Thing> mGround;  // what it stands on
    /* 0x34 */ Vec mGroundLocal;  // where, on it
    /* 0x40 */ Vec mGroundPoint;  // where, in the world
    /* 0x4C */ Quat mGroundRotation;  // its rotation
    /* 0x5C */ SurfaceInfo mSurface;
    /* 0x70 */ Vec mGroundNormal;
    /* 0x7C */ int unk7C;
    /* 0x80 */ unsigned long mStartFrame;  // when the character was set
};

#endif
