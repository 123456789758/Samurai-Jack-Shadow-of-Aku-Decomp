#line 2 "c:/ad/jack/src/jackmain/JackArmor.cpp"
// Jack's armor (jackmain/JackArmor.h): its effects, its levels and the bones it hides. The names
// are made up, except the parameter names armorType and typeInfo (from its asserts).
// NON-MATCHING: the original also has copies of __node_alloc's pair and of a map<string, 4-byte>
// erase (first copy fn_8004C604) from a header not identified yet (game.cpp lacks them too).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/aicontroller.h"
#include "jackmain/JackArmor.h"
#include "elem/unk_basicstring.h"

// From the assert "armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE"
enum {
    JACK_ARMOR_NONE = -1,
    JACK_ARMOR_TYPE_COUNT = 4
};

// A bone of an animation player (its matrix and whether it is overridden)

CellId getThingCell(Thing* o);  // its cell
TaskManager* getGameScheduler();  // jackmain/game.cpp
void makeTranslation(Mat& m, const Vec& t);  // elem/bent/vecmath.cpp

ArmorTypeInfo g_armorTypes[4] = {
    {"characters/jack3/fx/fx_armor_bamboo_1", "characters/jack3/fx/fx_armor_bamboo_2",
     "characters/jack3/fx/fx_armor_bamboo_3", "characters/jack3/fx/fx_armor_bamboo_break", 2, 1.0f},
    {"characters/jack3/fx/fx_armor_rock_1", "characters/jack3/fx/fx_armor_rock_2",
     "characters/jack3/fx/fx_armor_rock_3", "characters/jack3/fx/fx_armor_rock_break", 3, 1.0f},
    {"characters/jack3/fx/fx_armor_leather_1", "characters/jack3/fx/fx_armor_leather_2",
     "characters/jack3/fx/fx_armor_leather_3", "characters/jack3/fx/fx_armor_leather_break", 1, 1.0f},
    {"characters/jack3/fx/fx_armor_urban_1", "characters/jack3/fx/fx_armor_urban_2",
     "characters/jack3/fx/fx_armor_urban_3", "characters/jack3/fx/fx_armor_urban_break", 4, 1.0f},
};

// 0x40 unreferenced zero bytes after the table (an explicitly initialized object)
float lbl_80262350[16] = {0.0f};

// 0x80088784
void JackArmor::putOn(int armorType)
{
    // NON-MATCHING: 52 of 147 instructions differ (ours has 1 more), starting before the call to
    // assertFailed.
    if (!mPlayer.operator->()) {
        return;
    }
    ELEM_ASSERT(55, armorType<JACK_ARMOR_TYPE_COUNT && armorType >= JACK_ARMOR_NONE);
    if (mTypeInfo) {
        mEffect.stop(1);
        mEffect.release();
    }
    mArmorType = armorType;
    if (armorType == -1) {
        showBones();
        mTypeInfo = 0;
        mLevel = 0;
    } else {
        applyToPlayer();
        const ArmorTypeInfo* typeInfo = &g_armorTypes[armorType];
        mTypeInfo = typeInfo;
        ELEM_ASSERT(75, typeInfo);
        mHits = 0;
        mLevel = 3;
        const char* name = mTypeInfo->mEffect3;
        Critter* player = mPlayer.operator->();
        CellList cells(getThingCell(player));
        mEffect.startNamed(name, &cells, 8, player, 0, getGameScheduler(), 8);
    }
}

// 0x800889CC
void JackArmor::setLevel(int level)
{
    // NON-MATCHING: an if/else is laid out the other way round; 16 of 178 instructions differ (ours
    // has 4 more), starting before the call to getThingCell.
    mLevel = level;
    if (!mTypeInfo) {
        return;
    }
    const char* name = 0;
    switch (level) {
    case 3:
        name = mTypeInfo->mEffect3;
        break;
    case 2:
        name = mTypeInfo->mEffect2;
        break;
    case 1:
        name = mTypeInfo->mEffect1;
        break;
    }
    Critter* player = (Critter*)g_sim->playerCritter;
    Mat matrix;
    makeTranslation(matrix, player->getCenter());
    EffectHandle effect;
    {
        const char* hit = mTypeInfo->mLoseEffect;
        CellList cells;
        CellId id = getThingCell(player);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        effect.startNamed(hit, &cells, 9, 0, &matrix, getGameScheduler(), 8);
    }
    mEffect.stop(1);
    mEffect.release();
    if (name) {
        CellId id = getThingCell(player);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        mEffect.startNamed(name, &cells, 8, player, 0, getGameScheduler(), 8);
    } else {
        showBones();
        mArmorType = -1;
        mTypeInfo = 0;
        mLevel = 0;
    }
    mHits = 0;
}

// 0x80088C84
int JackArmor::takeHit(int damage)
{
    if (!mTypeInfo) {
        return damage;
    }
    damage = (int)floorf((float)damage * (1.0f - mTypeInfo->mDamageScale) + 0.5f);
    FrameTimer& frameTimer = mCooldown;
    if (frameTimer.mState == 0 || frameTimer.mState == 3) {
        mHits++;
        frameTimer.stopTimer();
        frameTimer.startTimer(1.0f);
    }
    if (mHits >= mTypeInfo->mHitsPerLevel) {
        if (mPlayer.operator->()) {
            setLevel(mLevel - 1);
        }
        damage = 0;
    }
    return damage;
}

// Scales a bone's first three rows
static inline void scaleBoneRows(Mat& matrix, float scale)
{
    matrix[0][0] *= scale;
    matrix[0][1] *= scale;
    matrix[0][2] *= scale;
    matrix[0][3] *= scale;
    matrix[1][0] *= scale;
    matrix[1][1] *= scale;
    matrix[1][2] *= scale;
    matrix[1][3] *= scale;
    matrix[2][0] *= scale;
    matrix[2][1] *= scale;
    matrix[2][2] *= scale;
    matrix[2][3] *= scale;
}

// Scales a bone away (hides it)
static inline void hideBone(JointState* joint)
{
    if (joint) {
        scaleBoneRows(joint->mLocal, 0.0f);
        *(Vec4*)joint->mLocal[3] = Vec4(0.0f, 0.0f, 0.0f, 1.0f);
        joint->mSetOutside = 1;
    }
}

// 0x80088D94
void JackArmor::applyToPlayer()
{
    // NON-MATCHING: 136 of 390 instructions differ (ours has 10 fewer), starting before the call to
    // AnimPlayer::findJointState.
    if (!mPlayer.operator->()) {
        return;
    }
    AnimPlayer* anims = mPlayer->mAnimPlayer;
    if (!anims) {
        return;
    }
    hideBone(anims->findJointState("R_LowArmScale1"));
    hideBone(anims->findJointState("R_LowArmScale2"));
    hideBone(anims->findJointState("L_LowArmScale1"));
    hideBone(anims->findJointState("L_LowArmScale2"));
    JointState* hair = anims->findJointState("hair");
    if (hair) {
        scaleBoneRows(hair->mLocal, 0.0f);
        hair->mSetOutside = 1;
    }
    hideBone(anims->findJointState("pony1"));
}

// 0x800893AC
void JackArmor::showBones()
{
    if (!mPlayer.operator->()) {
        return;
    }
    AnimPlayer* player = mPlayer->mAnimPlayer;
    if (!player) {
        return;
    }
    JointState* joint;
    if ((joint = player->findJointState("R_LowArmScale1")) != 0) {
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("R_LowArmScale2")) != 0) {
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("L_LowArmScale1")) != 0) {
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("L_LowArmScale2")) != 0) {
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("hair")) != 0) {
        *(Vec4*)joint->mLocal[0] = g_identity.getRow(0);
        *(Vec4*)joint->mLocal[1] = g_identity.getRow(1);
        *(Vec4*)joint->mLocal[2] = g_identity.getRow(2);
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("pony1")) != 0) {
        joint->mSetOutside = 0;
    }
    if ((joint = player->findJointState("pony2")) != 0) {
        joint->mSetOutside = 0;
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
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// 0x8008995C
void JackArmor::loseLevel()
{
    if (mPlayer.operator->()) {
        setLevel(mLevel - 1);
    }
}

// 0x800899A0
int JackArmor::getHits()
{
    return mHits;
}

// 0x800899A8
int JackArmor::getMaxHits()
{
    return g_armorTypes[mArmorType].mHitsPerLevel * 3;
}

// 0x800899CC
int JackArmor::getHitsLeft()
{
    return mLevel * g_armorTypes[mArmorType].mHitsPerLevel - mHits;
}

// 0x800899F8
void JackArmor::hideBones()
{
    if (mArmorType > -1) {
        applyToPlayer();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE818 = 0;
int lbl_803BE81C = 0;
int lbl_803BE820 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
