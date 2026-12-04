#ifndef JACKMAIN_PROJECTILE_H
#define JACKMAIN_PROJECTILE_H
// The file name is made up (the original's isn't known).
// Projectiles (jackmain/projectile.cpp). The names are made up.
#include "jackmain/critter.h"
#include "elem/mud/cellposition.h"

struct SweepHit;

// A projectile's description
struct ProjectileDesc {
    /* 0x00 */ const char* mEffect;
    /* 0x04 */ const char* mTargetHitEffect;  // its effect when it hits a target
    /* 0x08 */ const char* mWallBlast;  // its blast when it hits a wall
    /* 0x0C */ const char* mFloorBlast;  // its blast when it lands on the floor
    /* 0x10 */ const char* mExplosion;  // its effect when it explodes
    /* 0x14 */ int unk14;
    /* 0x18 */ float mDamage;
    /* 0x1C */ float mForce;  // the hit's force
    /* 0x20 */ int mKnockDown;  // knocks the player down
    /* 0x24 */ const char* mKind;  // "star", "arrow", ...
    /* 0x28 */ int mTellsPlayer;  // tells the player about the hit (message 0x2B)
};

// A projectile in flight: a transform node (its effect is attached to it) and a task
class Projectile : public EffectHost, public Task {
public:
    Projectile(const ProjectileDesc* desc, Critter* owner, const CellPosition* at,
               const Vec* vel, const Vec* accel, int fixed, float radius);
    virtual void fn_v02(CellList& out);
    virtual int onHit(SweepHit* hit);  // it hit something; nonzero: it is gone
    virtual void timedOut();
    virtual void update();

    // 0x800C2E10
    Critter* getShooter() const { return mShooter.operator->(); }  // who fired it
    // 0x800C2E28
    Critter* getHomingTarget() const { return mHomingTarget.operator->(); }  // what it homes in on
    // 0x800C2E40
    int timesOut() const { return mTimesOut; }
    // 0x800C2E48
    EffectHandle* getEffect() { return &mEffect; }
    // 0x800C2E50
    void setAt(const CellPosition& at) { mAt = at; }
    // 0x800C2E78
    void setVelocity(const Vec& vel) { mVelocity = vel; }
    // 0x800C2E98
    void setAcceleration(const Vec& accel) { mAcceleration = accel; }
    // 0x800C2EB8
    CellPosition* getAt() { return &mAt; }
    // 0x800C2EC0
    Vec* getVelocity() { return &mVelocity; }
    // 0x800C2EC8
    Vec* getAcceleration() { return &mAcceleration; }
    // 0x800C2ED0
    void setShake(float scale) { mShake = scale; }
    // 0x800C2ED8
    void setHitsAll(int arg) { mHitsAll = arg; }
    // 0x800C2EE0
    int isHoming() const { return mHoming; }
    // 0x800C2EE8
    int isDone() const { return mDone; }
    // 0x800C2EF0
    virtual ~Projectile() {}

    void launch(const char* fx, unsigned long flags, int frames);  // starts it
    int findTarget(float r);  // looks for a target within r
    void turnToTarget();  // turns towards the target
    void wallBlast(const Vec& n);  // its blast against a wall
    void playHitEffect();  // its hit effect
    void explode();
    void stopEffect();
    int homeIn(Critter* c);  // homes in on that character
    void floorBlast();
    void makeMatrix(Mat& m);
    void moveEffect();  // moves its effect
    void destroy();  // deletes it

    /* 0x20 */ ProjectileDesc mDesc;
    /* 0x4C */ WeakRef<Critter> mShooter;  // who fired it
    /* 0x54 */ EffectHandle mEffect;
    /* 0x60 */ CellPosition mAt;  // where it is
    /* 0x70 */ Vec mVelocity;
    /* 0x7C */ Vec mAcceleration;
    /* 0x88 */ int mHoming;
    /* 0x8C */ WeakRef<Critter> mHomingTarget;  // what it homes in on
    /* 0x94 */ Vec mTargetPoint;  // where that is
    /* 0xA0 */ int mTimesOut;
    /* 0xA4 */ float mTimeLeft;  // how long it has left
    /* 0xA8 */ int mDone;
    /* 0xAC */ int mFixed;  // stays in place (a fixed radius of 2) and isn't destroyed by a hit
    /* 0xB0 */ float mRadius;
    /* 0xB4 */ float mShake;  // how hard it shakes the camera when it hits
    /* 0xB8 */ int mHitsAll;  // hits things that aren't characters
};

// Fires a projectile (jackmain/projectile.cpp)
Projectile* fireProjectile(const ProjectileDesc* desc, Critter* owner,
                            const CellPosition* at, const Vec* vel, const Vec* accel, int fixed, float radius);

#endif
