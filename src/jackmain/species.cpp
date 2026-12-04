#line 2 "c:/ad/jack/src/jackmain/species.cpp"
// The species (Species in jackmain/critter.h): the Lua table "species" read into a list at
// startup, with each species' hit points and damage per difficulty, its attacks
// ("species.<name>.attackInfo<n>"), and, when a level uses it, its model, animations and their
// sounds. The names are made up.
// NON-MATCHING: 7 of 42 functions still differ (each has a note). Also, the unit's .rodata has an
// unreferenced "basic_string" and a copy of STLport's prime list after the 48 zero bytes.
#include "elem/macros.h"
#include <new>
#include <list>
#include <vector>
#include <hash_map>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/configtable.h"
#include "elem/mud/elua.h"
#include "elem/mud/resourcemanager.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/missiontracker.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// An animation's name and the group of animations that continue each other (-1: none)
struct AnimName {
    /* 0x00 */ const char* mName;
    /* 0x04 */ int mGroup;
};
extern const AnimName g_animNames[0xEF];  // jackmain/critter.cpp

typedef std::hash_multimap<int, const SoundData*> SoundMultimap;

// A species' animation sounds (no user constructor: the synthesized one is out of line)
class AnimSoundMap : public SoundMultimap {
    // 0x800D3E00: the implicit constructor
};

void getPermanentFiles(FileNameSet& out);  // the files loaded (elem/mud/resourcemanager.cpp)
void waitForFiles();  // waits for the files to load (jackmain/game.cpp)
Species* loadSpecies(const char* name);  // a species, loaded (jackmain/critterdesc.cpp)
unsigned long randomInt(unsigned long n);  // a random number below n
inline void* findAnimation(const char* name, ResourceSet* set);  // an animation (defined at the end)
inline void* findSound(const char* name, ResourceSet* set);  // a sound
inline void* findBodyResource(const char* name, ResourceSet* set);  // a model
inline void* findTexture(const char* name, ResourceSet* set);  // a texture
void findAnimSounds(Species* species, int anim, const char* name);

int s_cleaningUpSpecies = 0;
std::list<Species*> g_allSpecies;

static inline void nameField(char* dst, const char* name)  // a name field
{
    if (name) {
        strlcpy(dst, name, 0x50);
    } else {
        dst[0] = 0;
    }
}

inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    buf[0x4F] = 0;
}

// 0x800D3F48
void deleteSpecies()  // deletes the species
{
    s_cleaningUpSpecies = 1;
    for (std::list<Species*>::iterator it = g_allSpecies.begin(); it != g_allSpecies.end(); ++it) {
        delete *it;
    }
}

// 0x800D3FC4
void setLodDistances(Species* species, float valueA, float valueB, float cosine, float dist)  // its detail distances
{
    species->mLodThresholds[0] = valueA;
    species->mLodThresholds[1] = valueB;
    species->mLodThresholds[2] = cosine;
    species->mLodThresholds[3] = dist;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

// 0x800D408C
void* findSpeciesAnim(Species* species, const char* name)  // an animation by name
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has `addi r5, r29, 0x50` where
    // ours has `addi r4, r4, [.rodata]+0x6c@l` near the call to formatFilePath.
    if (!name || !*name) {
        return 0;
    }
    void* anim = findAnimation(name, 0);
    if (!anim) {
        char buf[0x104];
        char* path = buf;
        path[0] = 0;
        formatFilePath(path, "characters/%s/%s", species->mResourceName, name);
        anim = findAnimation(path, 0);
    }
    return anim;
}

// 0x800D4114
void* findSpeciesAnimSound(Species* species, const char* name)  // a sound by name
{
    // NON-MATCHING: ours has an extra `mr r3, r30`; the original has `addi r5, r29, 0xa0` where
    // ours has `addi r4, r4, [.rodata]+0x80@l` near the call to formatFilePath.
    if (!name || !*name) {
        return 0;
    }
    void* sound = findSound(name, 0);
    if (!sound) {
        char buf[0x104];
        char* path = buf;
        path[0] = 0;
        formatFilePath(path, "%s/%s", species->mSoundDir, name);
        sound = findSound(path, 0);
    }
    return sound;
}

// 0x800D419C
void setAnim(Species* species, int anim, const char* name)  // sets an animation
{
    // NON-MATCHING: the original has `mr r6, r31` where ours has `mr r3, r30`; ours has an extra
    // `mr r6, r31` near the call to formatFilePath.
    findAnimSounds(species, anim, name);
    species->mAnims[anim] = (int)findSpeciesAnim(species, name);
}

// 0x800D423C
int animNumber(Species* species, const char* name)  // an animation's number
{
    // NON-MATCHING: the format call's argument-order tie (as in findSpeciesAnim), and the first
    // lookup's result stays in r3 in the original
    if (name && *name) {
        void* data = findSpeciesAnim(species, name);
        if (!data) {
            return -1;
        }
        for (int i = 0; i < 0xEF; i++) {
            if (species->mAnims[i] == (int)data) {
                return i;
            }
        }
    }
    return -1;
}

// 0x800D4300
int animContinues(int first, int second)  // whether the second animation continues the first
{
    if (first == -1) {
        return 0;
    }
    if (second == -1) {
        return 0;
    }
    int firstGroup = g_animNames[first].mGroup;
    if (firstGroup == -1) {
        return 0;
    }
    int secondGroup = g_animNames[second].mGroup;
    if (secondGroup == -1) {
        return 0;
    }
    return firstGroup == secondGroup;
}

// 0x800D435C
int getSpeciesDamage(Species* species)  // its damage
{
    if (g_pMissionTracker) {
        switch (g_pMissionTracker->mMission) {
        case 0:
            return species->mDamageEasy;
        case 1:
            return species->mDamageNormal;
        }
    }
    return species->mDamage;
}

// 0x800D4398
AttackInfo* findAttack(Species* species, const char* name)  // an attack by name
{
    for (unsigned long i = 0; i < species->mAttacks.size(); i++) {
        if (!strcmp(name, species->mAttacks[i].mAnimName)) {
            return &species->mAttacks[i];
        }
    }
    return 0;
}

// 0x800D4448
int getSpeciesHealth(Species* species)  // its health
{
    if (g_pMissionTracker) {
        switch (g_pMissionTracker->mMission) {
        case 0:
            return species->mHitPointsEasy;
        case 1:
            return species->mHitPointsNormal;
        }
    }
    return species->mHitPointsHard;
}

// 0x800D13C8
void readSpecies()
{
    ConfigTable diff("difficulty");
    float hpNormal = diff.getFloat("default_HP_Normal_perc", 0.0f);
    float dmNormal = diff.getFloat("default_DM_Normal_perc", 0.0f);
    float hpEasy = diff.getFloat("default_HP_Easy_perc", 0.0f);
    float dmEasy = diff.getFloat("default_DM_Easy_perc", 0.0f);
    float hpHard = diff.getFloat("default_HP_Hard_perc", 0.0f);
    float dmHard = diff.getFloat("default_DM_Hard_perc", 0.0f);
    lua_State* L = g_luaState;
    lua_pushstring(L, "species");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        Species* species = new Species(name);
        ConfigTable table2("species");
        table2.descend(name);
        nameField(species->mResourceName, table2.getString("resourceName", name));
        nameField(species->mSoundDir, table2.getString("soundDir", 0));
        species->mUseSkeletonCollision = table2.getBool("useSkeletonCollision", 0);
        species->mBaseCollisionRadius = table2.getFloat("baseCollisionRadius", 0.0f);
        species->mCollisionAspectRatio = table2.getFloat("collisionAspectRatio", 1.0f);
        species->mAnchorZ = table2.getFloat("anchorZ", 0.0f);
        species->mDefaultScale = table2.getFloat("defaultScale", 1.0f);
        species->mBoundRadius = table2.getFloat("boundRadius", 1.0f);
        species->mFarClip = table2.getFloat("farClip", 0.0f);
        species->mAwakeDistance = table2.getFloat("awakeDistance", 0.0f);
        species->mWalkSpeed = table2.getFloat("walkSpeed", 1.0f);
        species->mRunSpeed = table2.getFloat("runSpeed", 5.0f);
        species->mWalkAnimSpeed = table2.getFloat("walkAnimSpeed", 1.0f);
        species->mRunAnimSpeed = table2.getFloat("runAnimSpeed", 5.0f);
        species->mTurnSpeed = table2.getFloat("turnSpeed", 360.0f);
        species->mShowFeatures = table2.getInt("showFeatures", 0x41);
        species->mAlwaysGlued = table2.getBool("alwaysGlued", 0);
        species->mAttackRadius = table2.getFloat("attackRadius", 3.0f);
        species->mShadowSize = table2.getFloat("shadowSize", 0.0f);
        species->mClipPlaneOffset = table2.getFloat("clipPlaneOffset", 0.0f);
        nameField(species->mShadowTextureName, table2.getString("shadowTextureName", 0));
        species->mSoundMinDist = table2.getFloat("soundMinDist", 5.0f);
        species->mSoundMaxDist = table2.getFloat("soundMaxDist", 20.0f);
        species->mAmbientCutoffDistance = table2.getFloat("ambientCutoffDistance", 0.0f);
        species->mWeapons[0] = table2.getString("weapon", "");
        if (!strcmp((const char*)species->mWeapons[0], "")) {
            species->mWeapons[0] = table2.getString("weapon1", "");
        }
        species->mWeapons[1] = table2.getString("weapon2", "");
        species->mWeapons[2] = table2.getString("weapon3", "");
        species->mWeapons[3] = table2.getString("weapon4", "");
        species->mWeapons[4] = table2.getString("weapon5", "");
        species->mChargeLengths[0] = table2.getInt("chargeLength", 0);
        if (!species->mChargeLengths[0]) {
            species->mChargeLengths[0] = table2.getInt("chargeLength1", 0);
        }
        species->mChargeLengths[1] = table2.getInt("chargeLength2", 0);
        species->mChargeLengths[2] = table2.getInt("chargeLength3", 0);
        species->mChargeLengths[3] = table2.getInt("chargeLength4", 0);
        species->mChargeLengths[4] = table2.getInt("chargeLength5", 0);
        species->mChildSpecies = table2.getString("childSpecies", 0);
        species->mPickupType = table2.getString("pickupType", "honor_coin");
        species->mPickupCount = table2.getInt("pickupCount", 7);
        species->mDefaultScript = table2.getString("defaultScript", 0);
        if (!species->mDefaultScript) {
            species->mDefaultScript = species->mName;
        }
        species->mSpecialAI = table2.getString("specialAI", 0);
        species->mLodThresholds[0] = table2.getFloatFromInt("lodThreshold0", 0);
        species->mLodThresholds[1] = table2.getFloatFromInt("lodThreshold1", 0);
        species->mLodThresholds[2] = table2.getFloatFromInt("lodThreshold2", 0);
        species->mLodThresholds[3] = table2.getFloatFromInt("lodThreshold3", 0);
        species->mKnockback = table2.getFloat("knockback", 0.3f);
        species->mHitPoints = table2.getInt("hitPoints", 1);
        species->mDamage = table2.getInt("damage", 1);
        species->mHitPointsNormal = table2.getInt("hitPoints_Normal", (int)(species->mHitPoints * hpNormal));
        species->mHitPointsEasy = table2.getInt("hitPoints_Easy", (int)(species->mHitPoints * hpEasy));
        species->mDamageNormal = table2.getInt("damage_Normal", (int)(species->mDamage * dmNormal));
        species->mDamageEasy = table2.getInt("damage_Easy", (int)(species->mDamage * dmEasy));
        species->mHitPointsHard = table2.getInt("hitPoints_Hard", (int)(species->mHitPoints * hpHard));
        species->mDamage = table2.getInt("damage_Hard", (int)(species->mDamage * dmHard));
        species->mCanGuard = table2.getBool("canGuard", 0);
        species->mFriendly = table2.getBool("friendly", 0);
        species->mMaxHonor = table2.getInt("maxHonor", 100);
        species->mDeflectionMultiplier = table2.getFloat("deflectionMultiplier", 10.0f);
        species->mFallDamageBegin = table2.getFloatFromInt("fallDamageBegin", 1);
        species->mFallDamageEnd = table2.getFloat("fallDamageEnd", 10.0f);
        species->mFallMinDamagePoints = table2.getInt("fallMinDamagePoints", 0);
        species->mFallMaxDamagePoints = table2.getInt("fallMaxDamagePoints", 5);
        species->mImmune = table2.getInt("immune", 0);
        species->mVulnerable = table2.getInt("vulnerable", 0);
        species->mCinematicDeath = table2.getBool("cinematicDeath", 0);
        species->mCameraLOSFade = table2.getBool("cameraLOSFade", 0);
        species->mUseJackScheduler = table2.getBool("useJackScheduler", 0);
        species->mReticleOffsetScale = table2.getFloatFromInt("reticleOffsetScale", 1);
        species->mAugEffect = table2.getString("augEffect", "");
        species->mTrailEffect = table2.getString("trailEffect", "");
        species->mCanDeflect = table2.getBool("canDeflect", 0);
        if (!species->mSoundDir[0]) {
            formatText80(species->mSoundDir, "characters/%s/sounds", species->mResourceName);
        }
        int i = 0;
        for (;;) {
            char key[0x80];
            sprintf(key, "species.%s.attackInfo%d", name, i);
            ConfigTable table;
            if (!table.setGlobalTable(key)) {
                break;
            }
            AttackInfo info;
            info.mAnimName = table.getString("animName", "");
            info.mDamage = table.getInt("damage", 0);
            info.mUnblockable = table.getBool("unblockable", 0);
            info.mKnockdown = table.getBool("knockdown", 0);
            info.mRumble = table.getBool("rumble", 0);
            info.mTrackPlayer = table.getBool("trackPlayer", 0);
            species->mAttacks.push_back(info);
            i++;
        }
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

// 0x800D23EC
Species* findSpecies(const char* name)  // a species by name
{
    if (!strcmp(name, "zombie_new_1")) {
        name = "zombie_new_2";
    }
    std::list<Species*>::iterator it;
    for (it = g_allSpecies.begin(); it != g_allSpecies.end(); ++it) {
        Species* species = *it;
        if (!strcmp(species->mName, name)) {
            return species;
        }
    }
    return 0;
}

// 0x800D2498
void findAnimSounds(Species* species, int anim, const char* name)
{
    if (!name || !*name) {
        return;
    }
    FileName buf;
    for (int i = 0; i <= 19; i++) {
        if (i == 0) {
            formatFilePath(buf.mText, "%s/%s", species->mSoundDir, name);
        } else {
            formatFilePath(buf.mText, "%s/%s_%c", species->mSoundDir, name, i + 0x60);
        }
        char* buf2 = buf.mText;
        const SoundData* sound = (const SoundData*)findSound(buf2, 0);
        if (sound) {
            species->mAnimSounds->insert(std::make_pair(anim, sound));
        }
    }
}

// 0x800D2588
const SoundData* getAnimSound(const Species* species, int anim)  // an animation's sound
{
    // NON-MATCHING: 10 of 60 instructions differ, starting before the call to equal_range.
    unsigned long count = species->mAnimSounds->count((int)anim);
    if (!count) {
        return 0;
    }
    std::pair<SoundMultimap::iterator, SoundMultimap::iterator> range = species->mAnimSounds->equal_range((int)anim);
    int pick = randomInt(count);
    while (pick--) {
        ++range.first;
    }
    return (*range.first).second;
}

// 0x800D2678
void loadModel(Species* species)  // loads its model and animations
{
    // NON-MATCHING: largely different code; the original calls findAnimSounds where ours inlines it;
    // ours calls formatFilePath, findSound, insert_equal_noresize where the original inlines it; the
    // original's stack frame is 0x20 bytes smaller; 116 of 205 instructions differ (ours has 51
    // more), starting before the call to formatFilePath.
    FileName path;
    formatFilePath(path.mText, "characters/%s", species->mResourceName);
    void* model = findBodyResource(path.mText, 0);
    if (!model) {
        FileName res;
        formatFilePath(res.mText, "%s.res", path.mText);
        {
            FileNameSet files;
            getPermanentFiles(files);
            files.insert(res.mText);
            setPermanentFiles(files, 0);
            waitForFiles();
        }
        model = findBodyResource(path.mText, 0);
    }
    if (model != species->mModel) {
        species->mModel = model;
        species->mAnimSounds->clear();
        for (int i = 0; i <= 0xEE; i++) {
            const char* name = g_animNames[i].mName;
            findAnimSounds(species, i, name);
            species->mAnims[i] = (int)findSpeciesAnim(species, name);
        }
        species->mShadowTexture = findTexture(species->mShadowTextureName, 0);
    }
    if (species->mChildSpecies && strlen(species->mChildSpecies)) {
        char res[0x104];
        res[0] = 0;
        formatFilePath(res, "%s.res", species->mChildSpecies);
        loadSpecies(species->mChildSpecies);
    }
}

// 0x800D28E0
Species::Species(const char* name)
{
    // NON-MATCHING: 48 of 126 instructions differ, starting before the call to strlcpy.
    nameField(mName, name);
    nameField(mResourceName, name);
    mSoundDir[0] = 0;
    mUseSkeletonCollision = 0;
    mShowFeatures = 1;
    mShadowTextureName[0] = 0;
    mHitPoints = 1;
    mHitPointsNormal = 1;
    mWalkAnimSpeed = 1.0f;
    mRunAnimSpeed = 5.0f;
    mTurnSpeed = 360.0f;
    mAttackRadius = 3.0f;
    mSoundMinDist = 15.0f;
    mSoundMaxDist = 100.0f;
    mKnockback = 0.3f;
    mCollisionAspectRatio = 1.0f;
    mDefaultScale = 1.0f;
    mWalkSpeed = 1.0f;
    mRunSpeed = 5.0f;
    mBaseCollisionRadius = 0.0f;
    mAnchorZ = 0.0f;
    mBoundRadius = 0.0f;
    mFarClip = 0.0f;
    mAwakeDistance = 0.0f;
    mShadowSize = 0.0f;
    mClipPlaneOffset = 0.0f;
    mAmbientCutoffDistance = 0.0f;
    mHitPointsEasy = 1;
    mDamageEasy = 1;
    mDamage = 1;
    mDamageNormal = 1;
    mDefaultScript = 0;
    mSpecialAI = 0;
    mLoopSound = 0;
    mFriendly = 0;
    mAnimSounds = new AnimSoundMap;
    int i;
    for (i = 3; i >= 0; i--) {
        mLodThresholds[i] = 0.0f;
    }
    for (i = 4; i >= 0; i--) {
        mWeapons[i] = 0;
    }
    for (i = 0xEE; i >= 0; i--) {
        mAnims[i] = 0;
    }
    g_allSpecies.push_back(this);
}

// 0x800D2AD8
Species::~Species()
{
    ELEM_ASSERT(485, s_cleaningUpSpecies || (!"Species going away! Don't do this"));
}

inline void* findAnimation(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('b', 'a', 'n', 'm'), set);
}

inline void* findSound(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

inline void* findBodyResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('b', 'o', 'd', 'y'), set);
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE14 = 0;
int lbl_803BEE18 = 0;
int lbl_803BEE1C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
