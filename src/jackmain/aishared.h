#ifndef JACKMAIN_AISHARED_H
#define JACKMAIN_AISHARED_H
// The file name is made up (the original's isn't known).
// What the behaviour files share: the hit and knockback messages, timers, paths and the player.
// (jackmain/aimonsters.cpp and jackmain/aienemies.cpp still have their own copies.) The names
// are made up.
#include "elem/mud/sim.h"
#include "jackmain/aicontroller.h"
#include "jackmain/projectile.h"
#include "elem/mud/cellposition.h"
#include "game/path.h"

extern "C" long long OSGetTime(void);

// A timer (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { mStart = OSGetTime(); }
    float elapsed();  // seconds since it was set
    void reset() { mStart = OSGetTime(); }

    /* 0x00 */ long long mStart;
};

// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& point, float knockback, int damage, int damageType, const char* weapon)
        : mType(3), mFrom(from), mPoint(point), mKnockback(knockback), mDamage(damage), mDamageType(damageType), mWeapon(weapon)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ float mKnockback;
    /* 0x18 */ int mDamage;
    /* 0x1C */ int mDamageType;
    /* 0x20 */ const char* mWeapon;  // the attack's name ("arrow", "double_jump_attack"), or 0
};

// A knockback message (type 0x29)
struct KnockbackMessage {
    KnockbackMessage(Critter* from, const Vec& push, int damage) : mPush(push), unk18(push)
    {
        mType = 0x29;
        mFrom = from;
        mDamage = damage;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPush;
    /* 0x14 */ int mDamage;
    /* 0x18 */ Vec unk18;
};

// A message with only a type and a sender (0x2A: knocked down)
struct SenderMessage {
    SenderMessage(int type, Critter* from)
    {
        mType = type;
        mFrom = from;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
};

static inline Critter* getPlayer()
{
    return (Critter*)g_sim->playerCritter;
}

#endif
