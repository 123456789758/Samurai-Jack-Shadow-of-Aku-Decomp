#ifndef JACKMAIN_PICKUP_H
#define JACKMAIN_PICKUP_H
// The file name is made up (the original's isn't known).
// The pickups (jackmain/pickup.cpp): honor, armor, stars, arrows, sushi, relics, scrolls, keys,
// checkpoints and map tablets. The names are made up, and the unmatched functions keep their
// address names.
#include "elem/thing.h"
#include "elem/mud/effecthandle.h"
#include "elem/weakref.h"

// What a pickup came from (it is told when the pickup is taken)
class PickupOwner : public RefList {
public:
    virtual void fn_v00();
    virtual void fn_v01();
    virtual void fn_v02(int id);  // the pickup was taken
    virtual void fn_v03();
    virtual void fn_v04();
    virtual int fn_v05(int id);  // whether it was taken before
};

// A pickup's description (jackmain/pignodes.cpp makes them)
struct PickupDesc {
    PickupDesc();
    ~PickupDesc();

    /* 0x00 */ PickupOwner* unk0;
    /* 0x04 */ int mOwnerIndex;  // its id with the owner
    /* 0x08 */ int mTellOwner;  // tells the owner
    /* 0x0C */ const char* mKind;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ short mCell;
    /* 0x1C */ Vec mPosition;
    /* 0x28 */ Quat mRotation;
};

// A pickup
class Pickup : public Thing {
public:
    Pickup(const PickupDesc& d, int* made);
    virtual ~Pickup();
    virtual float getRadius();
    virtual int testSweep(const void* seg, void* hit);
    virtual void handleMessage(const void* e);

    /* 0x90 */ WeakRef<PickupOwner> unk90;
    /* 0x98 */ int mOwnerIndex;  // its id with the owner
    /* 0x9C */ int mTellOwner;  // tells the owner
    /* 0xA0 */ int mLocked;  // can't be taken (yet)
    /* 0xA4 */ int mKind;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ EffectHandle mEffect;
    /* 0xB8 */ EffectHandle mBurst;  // the burst when it's taken
    /* 0xC4 */ char unkC4[0x4];  // the original's size is 0xC8 (see Thing)
};

const char* findPickupKindName(const char* name);  // a pickup kind's name, if there is one

#endif
