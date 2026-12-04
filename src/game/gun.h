#ifndef GAME_GUN_H
#define GAME_GUN_H
// The file name is made up (the original's isn't known).
// A character's gun (game/gun.cpp): a task with the gun's model attached to the
// character's "m_gun" bone, its muzzle and charge effects, and a timer between shots. Its type
// (GunType) is looked up by name; the type's factory makes it. The names are made up; the functions
// whose purpose is unknown keep their address names.
#include <memory>
#include "elem/bent/taskmanager.h"
#include "elem/bent/vecmath.h"
#include "elem/weakref.h"
#include "jackmain/timertask.h"
#include "jackmain/critter.h"

class AttachedEffect;
class Projectile;
class Gun;
struct CellPosition;

// A gun type: an entry of the Lua table "weapon.type" (game/guntypes.cpp), keys in comments
struct GunType {
    GunType();  // adds itself to the list of types

    /* 0x00 */ const char* mName;
    /* 0x04 */ const char* mIconTexture;
    /* 0x08 */ const char* mBody;  // its model
    /* 0x0C */ const char* mAmmo;  // the projectile's effect
    /* 0x10 */ const char* mWallHit;  // wallhit
    /* 0x14 */ const char* mGroundHit;  // groundhit
    /* 0x18 */ const char* mTargetHit;  // targethit
    /* 0x1C */ const char* mDeflectHit;  // deflecthit
    /* 0x20 */ const char* mMuzzle;
    /* 0x24 */ const char* mCharge;
    /* 0x28 */ const char* mNature;
    /* 0x2C */ int mCarouselIndex;
    /* 0x30 */ float mSpeed;
    /* 0x34 */ float mFlightTime;  // with gravity: its time of flight
    /* 0x38 */ float mRange;
    /* 0x3C */ float mRadius;
    /* 0x40 */ float mKnockback;
    /* 0x44 */ int mDamage;  // 0: the species'
    /* 0x48 */ int mRefireDelay;  // in frames
    /* 0x4C */ int mGravity;
    /* 0x50 */ int mUnblockable;
    /* 0x54 */ int mStun;
    /* 0x58 */ Gun* (*unk58)(GunType* p, Critter* c);  // behavior: makes one
};

void registerGunFactory(const char* name, Gun* (*fn)(GunType* p, Critter* c));
void deleteGunTypes();  // deletes the types
void readGunTypes();  // reads the types
GunType* findGunType(const char* name);  // a type by name
int getGunTypeCount();  // how many there are
GunType* getGunType(int i);

class Gun : public Task {
public:
    virtual ~Gun();
    virtual void update();
    virtual void fire();  // fires
    virtual void fireFixed();
    // 0x800E933C
    Critter* getOwner() { return mOwner.get(); }
    // 0x800E9354
    GunType* getType() { return mType; }
    // 0x800E935C
    AttachedEffect* getModel() { return mModel.get(); }
    // 0x800E9364
    void setElevation(float value) { mElevation = value; }
    // 0x800E936C
    void setProjectileVelocity(const Vec& vel) { mProjectileVelocity = vel; }
    // 0x800E938C
    void setLobbed() { mLobbed = 1; }  // lobs
    // 0x800E9398
    void setHoming() { mHoming = 1; }  // homes in on the player
    // 0x800E93A4
    void setFires(int value) { mFires = value; }
    // 0x800E93AC
    virtual void onFired() {}  // after firing
    // 0x800E93B0
    void fire2()  // fires
    {
        fire();
        onFired();
    }
    // 0x800E9408
    void fireAt(const CellPosition* at)  // fires from there
    {
        fireFrom(at);
        onFired();
    }
    // 0x800E944C
    void fireFixed2()
    {
        fireFixed();
        onFired();
    }
    static Gun* makeGun(const char* name, Critter* critter);  // makes one by type name
    Gun(GunType* type, Critter* critter);
    void startProjectile(Projectile* proj);
    int restartTimer();  // restarts the timer if it isn't running

    void attachModel();
    void toBarrelBone(int barrel);
    void makeProjectile(const Vec* vel, const Vec* accel, int fixed, const CellPosition* at);
    void playMuzzleEffect();  // the muzzle effect
    void windUp();
    void fireFrom(const CellPosition* at);

    /* 0x18 */ GunType* mType;
    /* 0x1C */ WeakRef<Critter> mOwner;
    /* 0x24 */ std::auto_ptr<AttachedEffect> mModel;
    /* 0x28 */ std::auto_ptr<AttachedEffect> mChargeEffect;
    /* 0x2C */ float mElevation;  // the shots' upward speed
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int mHoming;
    /* 0x44 */ int mFires;  // what it fires (a name)
    /* 0x48 */ FrameTimer mRefireTimer;  // between shots
    /* 0x6C */ std::auto_ptr<AttachedEffect> mMuzzleEffect;
};

#endif
