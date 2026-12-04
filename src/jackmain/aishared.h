#ifndef JACKMAIN_AISHARED_H
#define JACKMAIN_AISHARED_H
// The file name is made up (the original's isn't known).
// What the behaviour files share: the hit and knockback messages, timers, paths and the player.
// (jackmain/aimonsters.cpp and jackmain/aienemies.cpp still have their own copies.) The names
// are made up, and the unmatched functions keep their address names.
#include "elem/mud/sim.h"
#include "jackmain/aicontroller.h"
#include "jackmain/projectile.h"
#include "elem/mud/cellposition.h"
#include "game/path.h"

extern "C" long long OSGetTime(void);

// A timer (elem/bent/timer.cpp)
class Stopwatch {
public:
    Stopwatch() { unk0 = OSGetTime(); }
    float elapsed();  // seconds since it was set
    void reset() { unk0 = OSGetTime(); }

    long long unk0;
};

// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& p, float amount, int kind, int a, int b)
        : mType(3), mFrom(from), mPoint(p), mDamage(amount), mKind(kind), unk1C(a), unk20(b)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ float mDamage;
    /* 0x18 */ int mKind;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// A knockback message (type 0x29)
struct KnockbackMessage {
    KnockbackMessage(Critter* from, const Vec& v, int damage) : mPush(v), unk18(v)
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

static inline Critter* fn_8000E4D0_inline()  // the player
{
    return (Critter*)g_sim->playerCritter;
}

#endif
