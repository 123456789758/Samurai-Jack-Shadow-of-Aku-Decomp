#ifndef JACKMAIN_CRITTER_H
#define JACKMAIN_CRITTER_H
// The file name is made up (the original's isn't known).
// The characters (sim objects with a skeleton, animations and parameters) and the base of their
// controllers (jackmain/critter.cpp). Only what other files use is declared so far. Critter
// and Species follow the game's strings (the sim's playerCritter, "this is a NULL critter",
// "Species going away!"); the other names are made up; the functions whose purpose is unknown keep
// their address names.
#include <string>
#include <vector>
#include <memory>
#include <hash_map>
#include "elem/renderthing.h"
#include "elem/weakref.h"
#include "elem/mud/renderable.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effecthandle.h"

struct SweepHit;
struct SoundData;
struct ThingState;
class Critter;
class CritterController;
class Gun;
class VisibilityCheck;
class Sound;
struct CritterDesc;

// Bone names. Most jackmain files have the strings in .rodata after the node graph's "NULL" and
// these pointers, unreferenced, first in their .sdata.
static const char* s_rootBone = "m_root";
static const char* s_headBone = "m_head";
static const char* s_grabBone = "m_grab";
static const char* s_alphaBone = "m_alpha";
static const char* s_damageBone = "m_damage";
static const char* s_damage2Bone = "m_damage2";
static const char* s_hitLocationBone = "m_hitLocation";
static const char* s_waterSurfaceBone = "m_waterSurface";

// An attack of a species (its "attackInfo" tables, jackmain/species.cpp)
struct AttackInfo {
    ~AttackInfo() {}

    /* 0x00 */ const char* mAnimName;
    /* 0x04 */ int mDamage;
    /* 0x08 */ int mKnockdown;
    /* 0x0C */ int mUnblockable;
    /* 0x10 */ int mRumble;
    /* 0x14 */ int mTrackPlayer;
};

// A species: a character's parameters, from the Lua table "species" (jackmain/species.cpp). The
// fields are named after the keys.
struct Species {
    Species(const char* name);
    ~Species();

    /* 0x000 */ char mName[0x50];
    /* 0x050 */ char mResourceName[0x50];  // its model
    /* 0x0A0 */ char mSoundDir[0x50];
    /* 0x0F0 */ int mUseSkeletonCollision;    // its bounds follow its animation
    /* 0x0F4 */ float mBaseCollisionRadius;
    /* 0x0F8 */ float mCollisionAspectRatio;  // height, in radii
    /* 0x0FC */ float mAnchorZ;  // how high its model sits
    /* 0x100 */ float mDefaultScale;
    /* 0x104 */ float mBoundRadius;  // how much its bounds are grown
    /* 0x108 */ float mFarClip;  // the farthest it is drawn
    /* 0x10C */ float mAwakeDistance;  // how far from the player it can be before it sleeps
    /* 0x110 */ float mWalkSpeed;
    /* 0x114 */ float mWalkAnimSpeed;
    /* 0x118 */ float mRunSpeed;
    /* 0x11C */ float mRunAnimSpeed;
    /* 0x120 */ float mTurnSpeed;
    /* 0x124 */ unsigned long mShowFeatures;  // its sim flags
    /* 0x128 */ int mAlwaysGlued;
    /* 0x12C */ float mAttackRadius;
    /* 0x130 */ float mShadowSize;  // its shadow's radius, in radii
    /* 0x134 */ float mClipPlaneOffset;  // its shadow's depth
    /* 0x138 */ char mShadowTextureName[0x50];
    /* 0x188 */ float mSoundMinDist;
    /* 0x18C */ float mSoundMaxDist;
    /* 0x190 */ float mAmbientCutoffDistance;  // its looped sound's far distance
    /* 0x194 */ float mKnockback;
    /* 0x198 */ int mHitPoints;
    /* 0x19C */ int mHitPointsNormal;
    /* 0x1A0 */ int mHitPointsEasy;
    /* 0x1A4 */ int mHitPointsHard;
    /* 0x1A8 */ int mDamage;  // then damage_Hard
    /* 0x1AC */ int mDamageNormal;
    /* 0x1B0 */ int mDamageEasy;
    /* 0x1B4 */ int mFriendly;  // takes no hits
    /* 0x1B8 */ int mCanGuard;
    /* 0x1BC */ int mMaxHonor;
    /* 0x1C0 */ float mDeflectionMultiplier;
    /* 0x1C4 */ int mCinematicDeath;  // a kill counts as several
    /* 0x1C8 */ int mCameraLOSFade;  // it fades when the camera looks away
    /* 0x1CC */ int mUseJackScheduler;  // its animations run on the second scheduler
    /* 0x1D0 */ int mFallMinDamagePoints;
    /* 0x1D4 */ int mFallMaxDamagePoints;
    /* 0x1D8 */ float mFallDamageBegin;
    /* 0x1DC */ float mFallDamageEnd;
    /* 0x1E0 */ const char* mChildSpecies;
    /* 0x1E4 */ const void* mWeapons[5];  // weapon1-5: its guns
    /* 0x1F8 */ int mChargeLengths[5];  // chargeLength1-5: the frame each gun's shot comes out
    /* 0x20C */ unsigned char mVulnerable;  // the damage types it is weak to
    /* 0x20D */ unsigned char mImmune;  // the damage types it is resistant to
    /* 0x20E */ char unk20E[0x2];
    /* 0x210 */ const char* mPickupType;  // what it drops
    /* 0x214 */ int mPickupCount;
    /* 0x218 */ const char* mDefaultScript;  // its name if none
    /* 0x21C */ const char* mSpecialAI;  // its behaviours' prefix
    /* 0x220 */ const char* mAugEffect;
    /* 0x224 */ const char* mTrailEffect;  // its hit effect
    /* 0x228 */ float mReticleOffsetScale;
    /* 0x22C */ int mCanDeflect;
    /* 0x230 */ std::vector<AttackInfo> mAttacks;
    /* 0x240 */ float mLodThresholds[4];  // lodThreshold0-3: the distances of its detail levels
    /* 0x250 */ void* mModel;
    /* 0x254 */ int mAnims[0xEF];  // by number (jackmain/critter.cpp's names)
    /* 0x610 */ void* mShadowTexture;
    /* 0x614 */ const struct SoundData* mLoopSound;  // its looped sound
    /* 0x618 */ std::hash_multimap<int, const SoundData*>* mAnimSounds;  // its animations' sounds
};
#include "game/animplayer.h"  // the animation player

// A bone of a weapon: its position and radius (0: not used)
struct WeaponBone {
    const Vec& getPosition() const { return mPosition; }  // the position

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ float mRadius;
};

// What a weapon bone has hit (a class: its vector keeps STLport's element destroy loops)
struct WeaponHit {
    WeaponHit(Thing* thing) : mThing(thing) {}

    /* 0x00 */ Thing* mThing;
};

// A weapon's hit detection, made on demand (jackmain/weapontracker.cpp): up to 21 bones of the
// character, named by the user (3: the hand, 9: the tip, ...), each sweeping a sphere from its last
// position; what each bone has hit since its last reset is remembered.
class WeaponTracker {
public:
    WeaponTracker(Critter* c, void (*hit)(Critter* c, int i, SweepHit* h));
    ~WeaponTracker();
    int isBoneUsed(int i);  // whether bone i is used
    float getBoneRadius(int i);  // bone i's radius
    Vec getBonePosition(int i);  // bone i's position
    void setBone(int i, const char* name);  // sets bone i
    int isBone(int i);  // whether i is a bone
    int sweepBones(float r, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask);
    void drawBone(int i);  // draws bone i (-1: all of them)
    virtual WeaponBone getWeaponBone(int i);  // bone i
    virtual int hasHit(int i, Thing* target);  // whether bone i has hit the target
    virtual int sweepBone(int i, int again);  // sweeps bone i (-1: all of them)
    virtual void forget(int i);  // forgets what bone i has hit (-1: all of them)

    /* 0x000 */ std::vector<WeaponHit> mHits[21];  // what each bone has hit
    /* 0x150 */ Vec mLastPositions[21];
    /* 0x24C */ int mStale[21];  // their last positions are stale
    /* 0x2A0 */ WeakRef<Critter> mCritter;  // the character
    /* 0x2A8 */ std::string mBoneNames[21];  // the bones' names
    /* 0x3F8 */ void (*mHitCallback)(Critter* c, int i, SweepHit* h);
};

// What made a character: elem/mud/angles.cpp's GeneratorOwner (its list comes first, then its
// vtable pointer)
class CritterOwner : public RefList {
public:
    virtual ~CritterOwner();
    virtual Vec getSpawnPoint(int i);
    virtual void critterRemoved(int i);
    virtual void critterGone(int i);
    virtual void getRespawnPlace(int i, Vec& pos, Mat& matrix);
    virtual int respawns();
    virtual const char* getOwnerName();
};

// A character (jackmain/critter.cpp): a simulated object, a renderable and a transform node
// (the parent of its effects)
class Critter : public RenderableThing, public EffectHost {
public:
    Critter(const CritterDesc* desc);
    virtual ~Critter();
    virtual void update();
    virtual int asCritter();
    virtual Vec worldToLocal(const Vec& p) const;
    virtual Vec localToWorld(const Vec& p) const;
    virtual Quat getRotation() const;
    virtual Vec getVelocity() const;
    virtual int getTarget();
    virtual float getRadius();
    virtual int testSweep(const void* seg, void* hit);
    virtual int testBox(void* a, const Mat* m, unsigned long mask, void* out);
    virtual void getState(ThingState* out);
    virtual void handleMessage(const void* e);
    virtual float getMaxDistance();
    virtual void drawItem(int what, const void* arg);
    virtual void drawWith(int what, void* arg);
    virtual const AABox* getRenderBounds();
    virtual int isReflection();
    virtual void getMatrix(Mat& m);
    virtual void fn_v02(CellList& out);
    virtual int findBone(const char* name);
    virtual void getBone(int bone, BoneInfo* out);
    virtual void attachRenderable(Renderable* r);
    virtual void detachRenderable(Renderable* r);
    virtual void updateBounds();
    virtual void despawn(int quiet);  // quiet: its owner isn't told

    // The fields that both the simulated object and the renderable have
    using Thing::unk74;
    using Thing::mZone;
    using Thing::mPosition;

    void setSpecies(const CritterDesc* desc);  // and its model and animation player
    void remove();  // for good
    void respawn();
    static Critter* findById(int id);
    static Critter* findByOwner(const char* owner, int i);
    void playAnimSound(const SoundData* sound, int looped);
    void updateSounds();
    void moveTo(float timeStep, const Vec& pos, const Quat& rot);
    void placeAt(const Vec& pos, const Quat& rot, LevelCell* cell);
    float adjustDamage(float damage, int type);  // its weaknesses and resistances
    void startEffect(const char* name);
    int broadcast(float radius, const Vec& pos, const void* msg, int crittersOnly);  // sends to everything around
    void updateCameraFade();  // fades it when it stands between the camera and the player
    void updateFlash();  // the white flash after a hit
    void startHitEffect();  // its species' trail effect
    int getCritterId();
    float getDeflectionMultiplier();
    Species* getSpecies();
    AnimPlayer* getAnimPlayer();
    AnimPlayer* fn_8006A88C();  // the same as getAnimPlayer (unused)
    int getAnim();
    int getResource();  // the current animation's resource
    Gun* getGun(int i);
    void setTarget(Thing* thing);
    int isInvulnerable();
    void setInvulnerable(int on);
    int fn_8006A990();
    void fn_8006A998(int value);
    int isForceSpawned();
    int hasSpawnEffect();
    void setBeingBorn(int on);
    int isBeingBorn();
    float getScale();
    void setWaterHeight(float height);
    float getWaterHeight();
    int getAIState();
    void setAIState(int state);
    void setWeaponTracker(WeaponTracker* tracker);
    WeaponTracker* getWeaponTracker();
    float getLeashDistance();
    void setLeashDistance(float dist);
    int fn_8006AA0C();
    void setFlashTime(int frames);
    int isFlashing();
    int getFlashTime();
    void makeIntangible();
    void makeTangible();
    float getKnockback();
    void heal(int amount);
    int getHealth();
    void setHonor(float honor);
    float getHonor();
    void useKeys(int count);
    int fn_8006AABC();
    void fn_8006AAC4();  // clears it
    int fn_8006AAD0();
    void fn_8006AAD8(int value);
    float getOpacity();
    void setOpacity(float opacity);
    RefList* getOwner();
    int getOwnerIndex();
    void setAttackInfo(int info);
    int getAttackInfo();
    void setModel(void* model);
    void setController(CritterController* controller, int setUp);  // setUp: its setCritter with a blank description
    void setScale(float scale);
    void getUnscaledTransform(Mat& matrix);
    void getTransform(Mat& matrix);
    void playAnim(int anim, int mode);
    void playAnimWithSound(int anim, int sound, int mode);
    // Places it so that a bone of its current animation is at a point
    void placeAtBone(const Vec& pos, const char* bone, const Vec& to, const Quat& rot, LevelCell* cell);
    void moveToBone(float timeStep, const Vec& pos, const char* bone, const Vec& to, const Quat& rot);
    void move(const Vec& delta);
    void setKnockback(float damage);
    void setHealth(int health);
    int takeDamage(int damage);
    void resetHealth();
    float addHonor(float honor);
    void resetHonor();
    float getMaxHonor();
    void setBlocking(int on);
    int isBlocking();
    int addKeys(int count);
    void setKeys(int count);
    int getKeys();
    void getLastHit(Vec* point, Vec* dir);
    void setLastHit(const Vec* point, const Vec* dir);
    void stopEffect();
    void resetPose();
    void setGun(Gun* gun, int i);
    int fn_8006BC38(int value);
    void stopHitEffect();
    int isVisibleToPlayer();

    /* 0x130 */ VisibilityCheck* mVisibility;  // what checks whether the player can see it
    /* 0x134 */ Species* mSpecies;
    /* 0x138 */ AnimPlayer* mAnimPlayer;
    /* 0x13C */ CritterController* mController;
    /* 0x140 */ float mCameraDistance;  // how far it is from the camera
    /* 0x144 */ float mScale;
    /* 0x148 */ Quat mRotation;
    /* 0x158 */ Vec mModelPosition;    // where its model is
    /* 0x164 */ AABox mBounds;
    /* 0x17C */ WeakRef<CritterOwner> mOwner;  // what made it
    /* 0x184 */ int mOwnerIndex;  // its number there
    /* 0x188 */ int mCritterId;  // id
    /* 0x18C */ int mAnim;  // the current animation
    /* 0x190 */ int mResource;
    /* 0x194 */ Sound* mAnimSound;
    /* 0x198 */ Sound* mFadingSounds[5];  // sounds that are fading out
    /* 0x1AC */ int mFadingSoundIndex;  // the slot the last one went to
    /* 0x1B0 */ int unk1B0[2];
    /* 0x1B8 */ int mInvulnerable;  // takes no damage
    /* 0x1BC */ EffectHandle unk1BC;
    /* 0x1C8 */ EffectHandle mEffect;  // startEffect's
    /* 0x1D4 */ EffectHandle mHitEffect;  // startHitEffect's
    /* 0x1E0 */ std::vector<Renderable*> mAttached;  // what is attached to it
    /* 0x1F0 */ Vec mHitPoint;  // where it was last hit
    /* 0x1FC */ Vec mHitDirection;  // the direction it was hit in
    /* 0x208 */ void* mAttackInfo;  // the attack in progress (an AttackInfo; the new enemies' WeaponHitSettings)
    /* 0x20C */ float mWaterHeight;
    /* 0x210 */ float mFarTime;  // how long it has been far from the player
    /* 0x214 */ int unk214;
    /* 0x218 */ float mDetail;  // detail level
    /* 0x21C */ float mTargetDetail;  // the detail level it goes to
    /* 0x220 */ float mLeashDistance;  // how far from its owner's point it may go
    /* 0x224 */ float mOpacity;
    /* 0x228 */ float mKnockback;  // how much it is knocked back
    /* 0x22C */ int mHealth;
    /* 0x230 */ float mHonor;
    /* 0x234 */ int unk234;
    /* 0x238 */ int mBlocking;
    /* 0x23C */ int mAIState;
    /* 0x240 */ int unk240;
    /* 0x244 */ int mKeys;
    /* 0x248 */ float unk248;
    /* 0x24C */ int mFlashState;
    /* 0x250 */ int unk250;
    /* 0x254 */ int mFlashTime;  // how long it flashes
    /* 0x258 */ int mForceSpawned;  // made at once, not queued (CritterDesc::mForceSpawn)
    /* 0x25C */ int mSpawnEffect;  // CritterDesc::mSpawnEffect
    /* 0x260 */ int mBeingBorn;
    /* 0x264 */ float mDeflectionMultiplier;  // its species'
    /* 0x268 */ Sound* mLoopSound;  // its looped sound
    /* 0x26C */ std::auto_ptr<Gun> mGuns[5];
    /* 0x280 */ WeakRef<Thing> mTarget;
    /* 0x288 */ WeaponTracker* mWeaponTracker;
    /* 0x28C */ int mIntangible;  // sweeps pass through it
    /* 0x290 */ int unk290;
    /* 0x294 */ char unk294[0x44];
};

// The base of the controllers (jackmain/critter.cpp)
// A place to put the player (the sim requests' mPlayerStart; the player controller passes it on as
// mResetPoint)
struct PlayerReset {
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Quat mRotation;
    /* 0x1C */ unsigned short mCell;
};

class CritterController {
public:
    CritterController();
    virtual ~CritterController();
    virtual void setCritter(Critter* c, const CritterDesc* desc);
    virtual void onMessage(const int* msg);
    virtual void onDraw();
    virtual void canPause(ThingState* s);
    virtual int canRespawn();  // it can be respawned
    virtual Thing* getGround();

    void fn_8006A810();
    void setVelocity(const Vec& v);

    /* 0x00 */ Vec mVelocity;
};

// What it takes to make a character (jackmain/critterdesc.cpp)
struct CritterDesc {
    CritterDesc();
    ~CritterDesc();  // fn_8006C1DC
    Critter* make(int* ok);  // makes it (or has it respawned)

    /* 0x00 */ RefList* mOwner;  // what makes it (CritterOwner)
    /* 0x04 */ int mOwnerIndex;  // its number there
    /* 0x08 */ Species* mSpecies;
    /* 0x0C */ const char* mName;
    /* 0x10 */ void* mCell;
    /* 0x14 */ Vec mPosition;
    /* 0x20 */ Quat mRotation;
    /* 0x30 */ CritterController* mController;  // none: a new one
    /* 0x34 */ Thing* mGround;  // what it stands on
    /* 0x38 */ int mNoEffects;  // a generator's attribute 4 off; such characters can wait to be made
    /* 0x3C */ int mStartAnim;  // it starts with its first animation
    /* 0x40 */ int mSpawnEffect;  // the spawn vortex (the generator's "spawnEffect_off")
    /* 0x44 */ int mForceSpawn;  // the generator's "forceSpawn"
    /* 0x48 */ int mIntangible;
};

Species* loadSpecies(const char* name);  // a species

// What respawns characters (g_sim->unkFC)
class CritterRespawner {
public:
    virtual void fn_v00(const CritterDesc* desc);  // respawns one
    virtual int fn_v01(Critter* c);  // whether it can sleep (jackmain/critterspawner.cpp)
    virtual int fn_v02(const CritterDesc* desc);   // whether it has to wait
};

#endif
