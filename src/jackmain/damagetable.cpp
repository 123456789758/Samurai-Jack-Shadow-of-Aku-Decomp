#line 2 "c:/ad/jack/src/jackmain/damagetable.cpp"
// The file name is made up (the original's isn't known).
// The player's damage table: named amounts ("damage10", "damage25knockdown", ...) worked out from
// the player species' health, and hitting the player with one of them by name. The names are made
// up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdlib.h>
#include <hash_map>
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/game.h"
#include "jackmain/vecops.h"

#include "elem/bent/hash.h"
#include "elem/unk_basicstring.h"

typedef std::hash_map<const char*, int, CStringHash, CStringEqual> Map_800855A8;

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

// A hit message (type 3)
struct HitMessage {
    HitMessage(Critter* from, const Vec& point, float knockback, int damage, int damageType, const char* weapon)
    {
        mFrom = from;
        mPoint.mX = point.mX;
        mPoint.mY = point.mY;
        mPoint.mZ = point.mZ;
        mKnockback = knockback;
        mDamage = damage;
        mDamageType = damageType;
        mWeapon = weapon;
        mType = 3;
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
    KnockbackMessage(Critter* from, const Vec& push, int damage) : mType(0x29), mFrom(from), mPush(push), mDamage(damage), unk18(push)
    {
        
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPush;
    /* 0x14 */ int mDamage;
    /* 0x18 */ Vec unk18;
};

class DamageTable {
public:
    DamageTable();
    void hitPlayerNamed(const char* name);  // hits the player with a named amount
    static DamageTable* getTable();

    /* 0x00 */ Map_800855A8 unk0;
};

static DamageTable* s_damageTable = 0;

// 0x800855A8
DamageTable::DamageTable() : unk0(100)
{
    int health = loadSpecies(g_gameArgs.mPlayerSpecies)->mHitPoints;
    unk0["damage"] = health / 10;
    unk0["damage10"] = health / 10;
    unk0["damage25"] = health / 4;
    unk0["damage50"] = health / 2;
    unk0["damage10knockdown"] = -health / 10;
    unk0["damage25knockdown"] = -health / 4;
    unk0["damage50knockdown"] = -health / 2;
}

// 0x80085C40
void DamageTable::hitPlayerNamed(const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 130 of 232 instructions
    // differ (ours has 2 more), starting before the call to strlen.
    if (name && strlen(name) && unk0.find(name) != unk0.end()) {
        int damage = unk0[name];
        Critter* player = (Critter*)g_sim->playerCritter;
        if ((unsigned int)(player->mAnim - 0xE6) > 3) {
        player->handleMessage(tempPtr(SenderMessage(0x2A, 0)));
        Vec pos = player->mPosition + player->getVelocity();
        player->handleMessage(tempPtr(HitMessage(0, pos, 4.0f, abs(damage), 0x10, 0)));
    }
        if (damage < 0) {
        Quat rot = player->getRotation();
        Vec forward = rot.getYAxis();
        Vec push = -forward * 1000.0f;
        push.mZ = fastSqrt(0.0f);
        player->handleMessage(tempPtr(KnockbackMessage(player, push, 0)));
    }
    }
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// 0x80086A40
DamageTable* DamageTable::getTable()
{
    if (!s_damageTable) {
        s_damageTable = new DamageTable();
    }
    return s_damageTable;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE7C0 = 0;
int lbl_803BE7C4 = 0;
int lbl_803BE7C8 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
