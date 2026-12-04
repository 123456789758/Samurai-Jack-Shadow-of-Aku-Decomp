#ifndef GAME_GUN_H
#define GAME_GUN_H
// The file name is made up (the original's isn't known).
// A character's gun (game/gun.cpp): a task with the gun's model attached to the
// character's "m_gun" bone, its muzzle and charge effects, and a timer between shots. Its type
// (GunType) is looked up by name; the type's factory makes it. The names are made up, and the
// unmatched functions keep their address names.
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
void fn_800E9D84();  // reads the types
GunType* findGunType(const char* name);  // a type by name
int getGunTypeCount();  // how many there are
GunType* getGunType(int i);

class Gun : public Task {
public:
    virtual ~Gun();
    virtual void update();
    virtual void fire();  // fires
    virtual void fn_800E8DC4();
    // 0x800E933C
    Critter* getOwner() { return mOwner.get(); }
    // 0x800E9354
    GunType* getType() { return unk18; }
    // 0x800E935C
    AttachedEffect* getModel() { return mModel.get(); }
    // 0x800E9364
    void fn_800E9364(float value) { unk2C = value; }
    // 0x800E936C
    void setProjectileVelocity(const Vec& vel) { mProjectileVelocity = vel; }
    // 0x800E938C
    void setLobbed() { mLobbed = 1; }  // lobs
    // 0x800E9398
    void setHoming() { mHoming = 1; }  // homes in on the player
    // 0x800E93A4
    void fn_800E93A4(int value) { unk44 = value; }
    // 0x800E93AC
    virtual void fn_800E93AC() {}
    // 0x800E93B0
    void fn_800E93B0()  // fires
    {
        fire();
        fn_800E93AC();
    }
    // 0x800E9408
    void fn_800E9408(const CellPosition* at)  // fires from there
    {
        fireFrom(at);
        fn_800E93AC();
    }
    // 0x800E944C
    void fn_800E944C()
    {
        fn_800E8DC4();
        fn_800E93AC();
    }
    static Gun* makeGun(const char* name, Critter* c);  // makes one by type name
    Gun(GunType* p, Critter* c);
    void startProjectile(Projectile* proj);
    int fn_800E9674();  // restarts the timer if it isn't running

    void attachModel();
    void toBarrelBone(int barrel);
    void makeProjectile(const Vec* v, const Vec* a, int b, const CellPosition* at);
    void playMuzzleEffect();  // the muzzle effect
    void windUp();
    void fireFrom(const CellPosition* at);

    /* 0x18 */ GunType* unk18;
    /* 0x1C */ WeakRef<Critter> mOwner;
    /* 0x24 */ std::auto_ptr<AttachedEffect> mModel;
    /* 0x28 */ std::auto_ptr<AttachedEffect> mChargeEffect;
    /* 0x2C */ float unk2C;
    /* 0x30 */ Vec mProjectileVelocity;
    /* 0x3C */ int mLobbed;
    /* 0x40 */ int mHoming;
    /* 0x44 */ int unk44;
    /* 0x48 */ FrameTimer mRefireTimer;  // between shots
    /* 0x6C */ std::auto_ptr<AttachedEffect> mMuzzleEffect;
};

#endif
