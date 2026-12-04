#ifndef JACKMAIN_JACKARMOR_H
#define JACKMAIN_JACKARMOR_H
// The file name is made up (the original's isn't known).
// Jack's armor (jackmain/JackArmor.cpp): an armor type (bamboo, rock, leather, urban; -1 none) worn
// at a level of 3 down to 1, losing a level after a number of hits. The names are made up, except
// the parameter names armorType and typeInfo (from its asserts); the unmatched functions keep their
// address names.
#include "elem/mud/effecthandle.h"
#include "elem/weakref.h"
#include "elem/renderthing.h"
#include "jackmain/timertask.h"
#include "jackmain/critter.h"

class Critter;

// An armor type (g_armorTypes)
struct ArmorTypeInfo {
    /* 0x00 */ const char* mEffect3;  // its effect at level 3
    /* 0x04 */ const char* mEffect2;  // level 2
    /* 0x08 */ const char* mEffect1;  // level 1
    /* 0x0C */ const char* mLoseEffect;  // losing a level
    /* 0x10 */ int mHitsPerLevel;
    /* 0x14 */ float mDamageScale;  // how much of the damage it takes
};

class JackArmor {
public:
    JackArmor(Critter* player)
        : mTypeInfo(0), mArmorType(-1), mLevel(0), mHits(0), mPlayer(player), mCooldown(player->getManager(), 5)
    {
    }
    void fn_80088784(int armorType);  // puts it on (-1: takes it off)
    void fn_800889CC(int level);
    int takeHit(int damage);  // takes a hit: the damage that gets through
    void fn_80088D94();  // hides the bones under the armor
    void showBones();  // shows them again
    void loseLevel();  // loses a level
    int getHits();  // hits taken at this level
    int getMaxHits();  // most hits it can take
    int getHitsLeft();  // hits it can still take
    void hideBones();  // hides the bones again if it is worn

    /* 0x00 */ const ArmorTypeInfo* mTypeInfo;
    /* 0x04 */ int mArmorType;
    /* 0x08 */ int mLevel;
    /* 0x0C */ int mHits;  // hits taken at this level
    /* 0x10 */ EffectHandle mEffect;
    /* 0x1C */ WeakRef<Critter> mPlayer;
    /* 0x24 */ FrameTimer mCooldown;  // hit cooldown
};

extern JackArmor* g_jackArmor;

#endif
