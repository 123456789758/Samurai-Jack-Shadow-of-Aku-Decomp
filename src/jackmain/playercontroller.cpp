#line 2 "c:/ad/jack/src/jackmain/playercontroller.cpp"
// The file name is made up (the original's isn't known).
// The player's controller: Jack's moves, combos (the "combatScripts" nodes), weapons, pickups and
// cheats, driven by the pad. The names are made up; the functions whose purpose is unknown keep
// their address names.
// NON-MATCHING: 49 of 137 functions still differ (each has a note). Also, the .data, the map erase
// copy at 800BD2E0 and the mover constructor's local copy at 800BD8E8 are still missing.
#include "elem/macros.h"
#include <new>
#include <list>
#include <string>
#include <vector>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/elua.h"
#include "elem/mud/angles.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "elem/settings.h"
#include "jackmain/vecops.h"
#include "jackmain/game.h"
#include "jackmain/critter.h"
#include "jackmain/movement.h"
#include "jackmain/aishared.h"
#include "jackmain/missiontracker.h"
#include "jackmain/options.h"
#include "elem/sweep.h"
#include "jackmain/critter.h"
#include "jackmain/mover.h"
#include "elem/mud/sharedvar.h"
#include "jackmain/JackArmor.h"
#include "jackmain/reticle.h"
#include "jackmain/dynmusic.h"
#include "jackmain/projectile.h"
#include "elem/sound.h"
#include "jackmain/ui.h"
#include "elem/mud/menus.h"
#include "elem/mud/nodes.h"
#include "jackmain/interaction.h"

// The limbs' bone names
const char* g_playerBoneNames[5] = {"L_toe", "R_toe", "L_middle1", "R_middle1", "sword"};

// Unreferenced binary data after them, extracted from main.dol at build time. The second blob is
// a font (its names are "font/quagmiremedium32"); the only pointer to it is the font global
// lbl_803BEF24 (in .sdata between ui.cpp's and game/animplayer.cpp's), so both blobs probably
// belong to a later data-only file, not this one. The first one has the same byte statistics.
unsigned char lbl_8026D9C8[0x20498] = {
#include "jackmain/lbl_8026D9C8.inc"
};
unsigned char lbl_8028DE60[0x222A0] = {
#include "jackmain/lbl_8028DE60.inc"
};

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
extern "C" void PSMTX44Identity(float m[4][4]);
float randomFloat(float lo, float hi);  // random in [lo, hi)
void makeAxisRotation(Mat& matrix, const Vec& axis, float angle);  // a rotation about an axis
TaskManager* getEffectScheduler();  // jackmain/game.cpp
extern DynamicMusic g_dynamicMusic;  // the music
extern SettingHandle g_disableGuardTimer;  // settings (defined before the freeze task)
extern SettingHandle g_freezeFrame;
extern SettingHandle g_freezeFrameTweak;
extern SettingHandle g_renderHitzones;
extern unsigned long g_aiPauseFlags;  // what the AI is paused for (jackmain/airegistry.cpp)
unsigned long getSpeciesHealth(Species* species);  // its full health
float getGameSpeed();  // jackmain/game.cpp
float getDifficultySpeed();
class ResourceSet;
void* findResource(const char* name, unsigned long type, ResourceSet* s);
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource (defined at the end)
inline void* findBodyResource(const char* name, ResourceSet* set);  // a 'body' resource (defined at the end)
void reloadGame(int slot, const char* spot);  // loads the game again
extern int g_slotChosen;  // the save slot (jackmain/frontend.cpp)
extern int lbl_803BEBF4;  // (defined with the jump's tunables)
extern int g_slashQueued;

extern lua_State* g_luaState;
extern int g_maxSurrounding;  // how many critters may surround the player

std::string toLowerCase(const std::string& s);
float getHeadingAlt(const Vec& v);  // heading
void moveTowards(float* v, float to, float timeStep, float rate);  // moves a value towards another
void* findSpeciesAnim(Species* species, const char* name);  // an animation by name
int findSpeciesAnimSound(Species* species, const char* name);  // a sound by name

// The bow and the sword (jackmain/bow.cpp, jackmain/sword.cpp)
class Bow : public EffectHost, public Task {
public:
    Bow(Critter* c);
    virtual ~Bow();
    virtual void fn_v02(CellList& out);
    virtual void update();
    void showBow();
    void showArrow(int kind);
    void hideBow();  // hides the bow
    void hideArrow();  // hides the arrow
    /* 0x20 */ char unk20[0x20];
};
class Sword : public EffectHost, public Task {
public:
    Sword(Critter* c);
    virtual ~Sword();
    virtual void fn_v02(CellList& out);
    virtual void update();
    /* 0x20 */ char unk20[0x30];
    /* 0x50 */ int mElement;  // the sword's element
    /* 0x54 */ int mUpgrade;  // the power level
    void unsheathe();  // draws it
    void sheathe();  // puts it away
    void pickElement(int element);  // picks a sword
    void startTrail();  // starts its trail
    void hideTrail();  // stops it
};
void setGameSpeed(float t);  // jackmain/game.cpp
void setDifficultySpeed(float t);
void queueLine(const Vec& a, const Vec& b, const Vec4& color, int c);  // a debug line
void queueSphere(float r, const Vec& p, const Vec4& color);  // a debug sphere
extern Vec4 g_redF;  // debug colours
extern Vec4 g_greenF;
extern Vec4 g_yellowF;
extern SettingHandle g_renderCombatStuff;  // render/combatstuff
extern int g_playerPad;
extern SettingHandle g_renderFadeOut;  // jackmain/game.cpp
extern int g_movieLevel;  // jackmain/game.cpp
extern float g_hurtingFallSpeed;  // the height of a fall that hurts
CellId getThingCell(Thing* o);  // its cell
void makeTranslation(Mat& m, const Vec& t);
int randomInt(int lo, int hi);  // a random number
unsigned long randomInt(unsigned long n);  // a random number below n
extern SharedVarHandle g_padJumpButton;  // the pad, as level variables
extern SharedVarHandle g_padAttack1Button;
extern SharedVarHandle g_padAttack2Button;
extern SharedVarHandle g_padGuardButton;
extern SharedVarHandle g_padFirstPersonButton;
extern SharedVarHandle g_padVengeanceButton;
extern SharedVarHandle g_padStick1X;
extern SharedVarHandle g_padStick1Y;
void* getCellZone(Sim* sim, const CellId* cell);  // a cell's zone


// The fader (elem/mud)
class Fader {
public:
    virtual void fn_v00(float t, const Vec4& color);
    virtual void fn_v01(float t, const Vec4& color);
    virtual const Vec4* fn_v02();  // the color now
    virtual void fn_v03();
    virtual void fn_v04();
    virtual ~Fader();
};

// The player's damage table (jackmain/damagetable.cpp)
class DamageTable {
public:
    void hitPlayerNamed(const char* name);  // hits the player with a named amount
    static DamageTable* getTable();
};

// What is under a point (elem/thing.cpp)
void surfaceAt(BoxTree* tree, const Vec& point, Thing* self, SurfaceInfo* out, float* water,
                 int a);

// A three-word message (0x1A: a camera mode; 0x1D/0x1E: an attack starts/ends; 0x1F: thrown at;
// 0x21: a hit landed)
struct CameraMessage {
    CameraMessage() {}
    CameraMessage(int a, int b, int c) : mType(a), mArg1(b), mArg2(c) {}

    /* 0x00 */ int mType;
    /* 0x04 */ int mArg1;
    /* 0x08 */ int mArg2;
};

// What the pad and the character say this frame
// A stick: where it is, how far it is pushed and which way
struct StickState {
    /* 0x00 */ PadAxis mPosition;
    /* 0x08 */ float mAmount;
    /* 0x0C */ float mHeading;
};

struct PlayerInput {
    // 0x800BDD68: the implicit constructor
    /* 0x000 */ Mat mRotation;
    /* 0x040 */ Critter* mCritter;  // the character
    /* 0x044 */ float mFrameTime;
    /* 0x048 */ StickState mSticks[PAD_AXIS_COUNT];
    /* 0x078 */ float mCameraHeading;
    /* 0x07C */ float mHeading;  // the character's heading
    // The buttons, held and pressed this frame (B jump, A/X attacks, A shoot, L guard, R vengeance,
    // Y throw, Z bow)
    bool mJumpHeld : 1;
    bool mJumpPressed : 1;
    bool mGliding : 1;
    bool mAttack1Held : 1;
    bool mAttack1Pressed : 1;
    bool mAttack2Held : 1;
    bool mAttack2Pressed : 1;
    bool mShootHeld : 1;
    bool mShootPressed : 1;
    bool mGuardHeld : 1;
    bool mGuardPressed : 1;
    bool mFirstPersonHeld : 1;
    bool mFirstPersonPressed : 1;
    bool mVengeanceHeld : 1;
    bool mVengeancePressed : 1;
    bool mThrowHeld : 1;
    bool mThrowPressed : 1;
    bool mBowHeld : 1;
    bool mBowPressed : 1;
    bool mDPadDown : 1;
    bool unk80_11 : 1;
    bool unk80_10 : 1;
    bool unk80_9 : 1;
    bool unk80_8 : 1;
    bool unk80_7 : 1;
    bool unk80_6 : 1;
    bool unk80_5 : 1;
    bool unk80_4 : 1;
    bool unk80_3 : 1;
    bool unk80_2 : 1;
    bool unk80_1 : 1;
    bool unk80_0 : 1;
    /* 0x084 */ float mPitch;
    unsigned int mRoll : 1;
    unsigned int mOnPath : 1;  // moved by a path (no control)
    unsigned int mInCombo : 1;  // a combat node is running
    unsigned int unk88_0 : 29;
    /* 0x08C */ int mNoAutoOrient;
    unsigned int unk90_31 : 1;
    unsigned int unk90_0 : 31;
    /* 0x094 */ int mNoControl;
    /* 0x098 */ Species* mSpecies;  // the character's parameters
    /* 0x09C */ float mTargetHeading;  // the heading it turns to
    /* 0x0A0 */ Vec mStartPosition;
    /* 0x0AC */ Vec mPosition;  // the character's position
    /* 0x0B8 */ Vec mGroundMove;  // how far what it stands on moved
    /* 0x0C4 */ Vec mVelocity;  // how fast it moves
    /* 0x0D0 */ Vec mPush;  // how it is being moved
    /* 0x0DC */ float mNewHeading;
    /* 0x0E0 */ Quat mNewRotation;
    /* 0x0F0 */ Quat mOrientation;  // the character's rotation
    /* 0x100 */ float mMoveHeading;  // the heading it moves along
    /* 0x104 */ float mMoveAmount;  // how fast, 0 to 1
    /* 0x108 */ Vec mMoveDirection;
    /* 0x114 */ SurfaceInfo mGround;
    /* 0x128 */ float mWaterHeight;
    /* 0x12C */ int mTurnSlowly;
    /* 0x130 */ int mDPad;  // left/right
    /* 0x134 */ std::vector<int> unk134;
    /* 0x144 */ int mAimingBow;
};

// A link from a combat node to the next ones
struct ComboLink {
    // 0x800BD9CC: the implicit destructor
    // 0x800BDAAC: the implicit copy constructor
    /* 0x00 */ int mCondition;  // if_condition
    /* 0x04 */ std::vector<int> mCallupSequence;
    /* 0x14 */ std::vector<std::string> mThenGoto;
};

// A combat node (from combatScripts.combatNodes)
struct CombatNode {
    // 0x800BDC24: the implicit destructor
    CombatNode() { unk5C = 0; }

    /* 0x00 */ std::string mName;
    /* 0x10 */ std::string mAnim;
    /* 0x20 */ std::string unk20;
    /* 0x30 */ std::string mEmote;
    /* 0x40 */ float mAnimRate;  // animrate
    /* 0x44 */ int mDamage;
    /* 0x48 */ float mKnockback;
    /* 0x4C */ int mNoAutoOrient;
    /* 0x50 */ int mNotifyTag;  // notifytag
    /* 0x54 */ int mUseAutoSakai;
    /* 0x58 */ int mScrollId;
    /* 0x5C */ int unk5C;
    /* 0x60 */ void* mAnimResource;  // its animation
    /* 0x64 */ int mSound;
    /* 0x68 */ std::vector<ComboLink> mLinks;
};

// Something a limb has hit (each is hit once per attack)
struct LimbHit {
    /* 0x00 */ Thing* mThing;
    /* 0x04 */ int mLimb;
    /* 0x08 */ int mFrame;
};

// A bone's sphere
struct BoneSphere {
    BoneSphere() : mCenter(0.0f, 0.0f, 0.0f), mRadius(0.0f) {}
    BoneSphere& operator=(const BoneSphere& o)
    {
        mCenter.mX = o.mCenter.mX;
        mCenter.mY = o.mCenter.mY;
        mCenter.mZ = o.mCenter.mZ;
        mRadius = o.mRadius;
        return *this;
    }

    /* 0x00 */ Vec mCenter;
    /* 0x0C */ float mRadius;  // 0: none
};

// The player's controller
class PlayerController : public MovementController {
public:
    PlayerController();
    virtual ~PlayerController();
    virtual void setCritter(Critter* c, const CritterDesc* desc);
    virtual void onMessage(const int* msg);
    virtual void canPause(ThingState* s);
    virtual int landingSound();
    virtual void update();

    int findLadder(const Vec& from, const Vec& to, SweepHit* hit);  // finds a ladder on the way
    void takeHit(const HitMessage* m, int armored);  // it is hit
    CombatNode* findCombatNode(std::string name);  // a combat node
    void readCombatNodes();  // reads the combat nodes
    void deleteCombatNodes();
    void monsterHitEffect(const Vec& at);
    void loadShirtless();
    void playCritterSound(const char* sound, int a);  // plays a sound
    void shirtlessWhenHurt();
    int readComboButtons(PlayerInput* in);  // reads the buttons into the combo history
    int pickNextNode(PlayerInput* in);  // picks the next combat node
    void startCombatNode(PlayerInput* in, CombatNode* n);
    int sweepFrom(float r, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask);
    void loopSound(const char* sound);  // the looped sound
    void readInput(PlayerInput* in);  // reads the pad and the character
    int placeAtStart();  // puts the player back where the sim asks
    void movePlayer(float g, MoverState* m, PlayerInput* in, const Vec& push, int a);  // moves it
    void aimSpineAt(float pitch);
    void forgetGround();
    void findGround(PlayerInput* in, MoverState* m, SweepHit* g);  // what it stands on
    int idleAnim();
    void hitSparks(const Vec& at);
    void swingSoundAndAnim();
    void land(PlayerInput* in, MoverState* m);  // lands
    void playSoundRandomPitch(float volume, const char* sound, int a);
    int isLowHealth();
    void updateOnGround(PlayerInput* in);  // on the ground
    void standTurnedByAnim(PlayerInput* in, int a);
    int inWater();
    void setGround(PlayerInput* in, SweepHit* g);
    void groundAfterMove(PlayerInput* in, MoverState* m);
    int jump(PlayerInput* in);
    int startCombo(PlayerInput* in);  // starts a combo
    int updateBow(PlayerInput* in);  // the bow
    int guard(PlayerInput* in);  // guards
    BoneSphere getBoneSphere(const char* bone);  // a bone's sphere
    int swordHits(PlayerInput* in, const SweepHit* h);  // the sword hits
    void swordHitEffect(const Vec& at);
    void swordMissEffect(const Vec& at);
    void broadcast(float r, Vec p, const void* msg, int a);  // tells everything around
    int limbAttacks(PlayerInput* in);  // kicks and punches
    int limbHitAlready(int limb, Thing* o);  // the limb has hit it already
    void punchSound();
    void kickSound();
    void swordSwingSound();
    void forgetLimbHits(int limb);  // forgets what a limb has hit
    int swordBlade(PlayerInput* in);  // the sword's blade
    void updateAttacking(PlayerInput* in);  // attacking
    int pastSwordSwitch();
    void updateOnLadder(PlayerInput* in);  // on a ladder
    void movedByAnim(PlayerInput* in, int a);
    int startRoll(PlayerInput* in);  // starts a roll
    void updateRolling(PlayerInput* in);  // rolling
    void updateKnockedBack(PlayerInput* in);  // knocked back
    void updateInAir(PlayerInput* in);  // in the air
    void updateSliding(PlayerInput* in);  // sliding down a slope
    void shockWave(float r, float a, float b, Critter* c, int damage);  // a shock wave
    void padIdleTime();  // how long the pad has been left alone
    int freezeOnHit();  // a hit landed: freezes the game
    void updateState(PlayerInput* in);  // the states
    void touchSurroundings();  // touches what it stands in
    void waterLoopSound(PlayerInput* in);
    void updateCarried(PlayerInput* in);  // carried
    int grabPole(PlayerInput* in);  // grabs a pole
    void putShirtOn();  // puts its shirt back on
    int continueVengeance(PlayerInput* in);
    void startVengeance();
    void endVengeance();
    int canStartVengeance(PlayerInput* in);
    void endSakai();
    void startSakai();
    void updateWater(PlayerInput* in);
    int aimBow(PlayerInput* in);
    int throwShuriken(PlayerInput* in);
    int fn_800BEEF4(PlayerInput* in);
    int startSidestep(PlayerInput* in);
    void updateSidestep(PlayerInput* in);
    void updateShuriken(PlayerInput* in);
    void updatePushedBack(PlayerInput* in);
    void shootArrow(PlayerInput* in);  // shoots an arrow
    void shout();
    void otherShout();
    void turnNeck();
    void turnHead();
    Vec aimSpine();
    void slowMotion(float a, float b);
    void normalSpeed();
    void setState(int s);
    int groundBelow(float t, const Vec& from, const Vec& to, SweepHit* hit);
    int pressedB(PlayerInput* in);
    int slash(PlayerInput* in);
    int overhead(PlayerInput* in);
    void attack();
    void fn_800BE350();
    void hitReaction(float a);
    void fn_800BEF68();
    // --- members ---

    /* 0x084 */ VolumeControl* mMusicVolume;  // used in slow motion
    /* 0x088 */ int mSlowMotion;
    /* 0x08C */ EffectHandle mHatEffect;
    /* 0x098 */ int mLadderStep;
    /* 0x09C */ int mGuardFrames;
    /* 0x0A0 */ int mHitLanded;
    /* 0x0A4 */ int mVengeanceHits;
    /* 0x0A8 */ float mVengeanceDecay;
    /* 0x0AC */ std::vector<LimbHit> mLimbHits;  // what the limbs have hit
    /* 0x0BC */ std::list<CombatNode*> mCombatNodes;
    /* 0x0C4 */ CombatNode* mNode;  // the node it is in
    /* 0x0C8 */ CombatNode* mNextNode;  // the next one
    /* 0x0CC */ int mAttackButton;
    /* 0x0D0 */ int mNewSwing;
    /* 0x0D4 */ std::vector<int> mRecentInputs;  // the inputs of the last frames
    /* 0x0E4 */ int mPressedEarly;
    /* 0x0E8 */ int mStars;
    /* 0x0EC */ int mMaxStars;
    /* 0x0F0 */ int mArrows;
    /* 0x0F4 */ int mMaxArrows;
    /* 0x0F8 */ EffectHandle mKeyEffect;
    /* 0x104 */ EffectHandle mGiftEffect;
    /* 0x110 */ Thing* mLadder;
    /* 0x114 */ Thing* mTargetRung;  // the rung it climbs to
    /* 0x118 */ Thing* mRung;  // the rung it is on
    /* 0x11C */ float mIdleTime;
    /* 0x120 */ float mFallTime;
    /* 0x124 */ float mVengeanceTime;
    /* 0x128 */ float mTargetHeading;
    /* 0x12C */ int mState;
    /* 0x130 */ int mPrevState;
    /* 0x134 */ float mStateTime;
    /* 0x138 */ float mLevelTime;  // time in the level
    /* 0x13C */ char unk13C[0x4];
    /* 0x140 */ float mStateTimeLimit;
    /* 0x144 */ Vec mGroundNormal;
    /* 0x150 */ Vec mGroundVelocity;  // the velocity of what it stood on, last frame
    /* 0x15C */ int mHadGround;
    /* 0x160 */ float unk160;
    /* 0x164 */ int unk164;
    /* 0x168 */ float mGiftTime;
    /* 0x16C */ int mGiftType;
    /* 0x170 */ char unk170[0xC];
    /* 0x17C */ Quat mLockedRotation;
    /* 0x18C */ Vec mRollVelocity;
    /* 0x198 */ int mShirtless;
    /* 0x19C */ int unk19C;
    /* 0x1A0 */ int mAimingBow;
    /* 0x1A4 */ int mArmed;
    /* 0x1A8 */ int mInJump;
    /* 0x1AC */ int mCanDoubleJump;
    /* 0x1B0 */ int mDoubleJumped;
    /* 0x1B4 */ int mDiveAttack;
    /* 0x1B8 */ char unk1B8[0x4];
    /* 0x1BC */ int mInVengeance;
    /* 0x1C0 */ Quat mGroundRotation;  // the rotation of what it stands on, last frame
    /* 0x1D0 */ float unk1D0;
    unsigned int mGripSlopes : 1;
    unsigned int unk1D4_1 : 31;
    /* 0x1D8 */ int mBusy;
    /* 0x1DC */ Sound* mLoopedSound;
    /* 0x1E0 */ int mInWater;
    /* 0x1E4 */ float mPrevProgress;
    /* 0x1E8 */ float mProgress;
    /* 0x1EC */ char unk1EC[0x4];
    /* 0x1F0 */ float mCollisionHeight;
    /* 0x1F4 */ float mSpeedBonus;
    /* 0x1F8 */ int mAttackDamage;
    /* 0x1FC */ void* mShirtlessModel;
    /* 0x200 */ int mMadJack;
    /* 0x204 */ float mFallDistance;
};

// Tunables (most read from "controlSettings")
float lbl_803BEB00 = 0.0f;
float lbl_803BEB04 = 0.3f;
float g_playerRadius = 0.5f;
float g_playerHeight = 1.0f;
float lbl_803BEB10 = 0.3f;
float lbl_803BEB14 = 1.0f;
int g_slashDamage = 1;
int g_overheadDamage = 4;
int g_coinHonor = 2;
float g_maxVengeanceTime = 15.0f;
float g_airAkuSpeedBoost = 16.0f;
float g_jumpHeight = 2.5f;
float g_shockWaveRadius = 4.0f;
float g_shockWaveHeight = 4.0f;
int g_doubleJumpAttackDamage = 500;
float g_shockWaveKnockback = 1.0f;
int g_shurikenDamage = 10;
int g_arrowDamage = 25;
float g_hitRumbleDuration = 0.25f;
float g_hitRumbleStrength = 1.0f;
float g_jumpRumbleDuration = 0.2f;
float g_jumpRumbleStrength = 1.0f;
float g_damageRumbleDuration = 0.2f;
float g_damageRumbleStrength = 1.0f;
float g_jumpAttackADamage = 30.0f;
float g_jumpAttackBDamage = 40.0f;
int g_smallSushiValue = 20;
int g_largeSushiValue = 100;
int g_smallStarsValue = 3;
int g_largeStarsValue = 5;
int g_smallArrowValue = 3;
int g_largeArrowValue = 5;
int g_vengeanceHits = 4;
float g_vengeanceDecayTime = 4.0f;
float g_uiPadSensitivity = 0.05f;
float g_perHitHonorCost = 0.25f;
Sword* g_sword = 0;
Bow* g_bow = 0;

JackArmor* g_jackArmor = 0;  // the armor
Reticle* g_reticle = 0;  // the lock-on reticle
int g_cheatUnattendedLotus = 0;
int g_cheatInfiniteShurikens = 0;
int g_cheatInfiniteArrows = 0;
unsigned int g_hitRumbleFrames = 0;
unsigned int g_jumpRumbleFrames = 0;
unsigned int g_damageRumbleFrames = 0;
float g_maxFallDuration = 3.0f;
float g_smoothedSpeed = 0.0f;  // how fast it moves, smoothed
int g_dpadHeld = 0;
int g_jackGoneMad = 0;
int g_leftStickHeld = 0;
int g_rightStickHeld = 0;
float g_lookPitch = 0.0f;  // the pitch it looks at
int g_wasInCombo = 0;  // last frame's mInCombo
int g_hitsWhileDown = 0;  // hits in a row while down
int g_inComboInput = 0;
int g_comboInputTimeout = 0;

// Rotates a vector by a quaternion
static inline Vec rotateByQuat(const Quat& rot, const Vec& vec)
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

static inline Vec downVec() { return Vec(0.0f, 0.0f, -1.0f); }  // down (as followcamera.cpp's)

static inline Vec upVec() { return Vec(0.0f, 0.0f, 1.0f); }  // up
static inline Vec forwardVec() { return Vec(0.0f, 1.0f, 0.0f); }  // forward

static inline float wrapAngle(float angle, float low, float high)  // wraps an angle
{
    float wrapped = fmodf(angle - low, high - low);
    if (wrapped < 0.0f) {
        wrapped += high - low;
    }
    return wrapped + low;
}

static inline float clampValue(float value, float low, float high)  // clamps
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x800A4E94
int PlayerController::findLadder(const Vec& from, const Vec& to, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 26 of 70 instructions differ
    // (ours has 1 fewer), starting before the call to sweepTree.
    float radius = 0.0f;
    int tries = 0;
    int found = sweepTree((BoxTree*)g_sim->things, mCritter, from, to, radius, radius, radius, 0x20, hit);
    do {
        if (!found || (hit->mThing->mFlags & 0x10)) {
            break;
        }
        Vec point = from + (to - from) * hit->mTime;
        Vec end = to;
        tries++;
        found = sweepTree((BoxTree*)g_sim->things, hit->mThing, point, end, radius, radius, radius, 0x20, hit);
    } while (tries <= 15);
    return found;
}

// 0x800A4FAC
void turnCritter(PlayerInput* in)  // turns the character
{
    // NON-MATCHING: 22 of 406 instructions differ (ours has 1 fewer), starting before the call to
    // fmodf.
    float most = in->mFrameTime * 13.08997f;
    float turn;
    if (in->mOnPath) {
        in->mTargetHeading = in->mMoveHeading;
        turn = wrapAngle(in->mMoveHeading - in->mHeading, -3.1415927f, 3.1415927f);
    } else {
        if (!in->mInCombo && in->mCritter->isBlocking()) {
            if (0.25f < in->mSticks[PAD_C_STICK].mAmount) {
                in->mTargetHeading = wrapAngle(in->mSticks[PAD_C_STICK].mHeading + 3.1415927f, -3.1415927f, 3.1415927f);
                most = in->mSticks[PAD_C_STICK].mAmount * 2.6179938f * in->mFrameTime;
            }
        } else if (!in->mInCombo && in->mSticks[PAD_CONTROL_STICK].mAmount > 0.25f) {
            in->mTargetHeading = in->mSticks[PAD_CONTROL_STICK].mHeading;
        } else {
            static WeakRef<Critter> target;
            bool find = false;
            if (in->mInCombo) {
                if (!g_wasInCombo || !target.get()) {
                    find = true;
                }
            }
            g_wasInCombo = in->mInCombo;
            Critter* boss = 0;
            if (!in->mNoAutoOrient && find) {
                boss = g_reticle->mTarget.get();
                bool near = false;
                float heading;
                if (boss) {
                    Vec delta = boss->getCenter() - in->mCritter->getCenter();
                    if (delta.lengthSquared() < 225.0f) {
                        near = true;
                        heading = getHeading(delta);
                    }
                }
                if (near) {
                    in->mTargetHeading = heading;
                } else {
                    in->mTargetHeading = getHeading(in->mCritter->getRotation());
                }
            }
            target.attach(boss);
        }
        if (in->mAimingBow) {
            float absX = fabsf(in->mSticks[PAD_CONTROL_STICK].mPosition.mX);
            float absY = fabsf(in->mSticks[PAD_CONTROL_STICK].mPosition.mY);
            float turnX;
            if (absX > 0.25f) {
                turnX = (absX - 0.25f) / 0.75f;
            } else {
                turnX = 0.0f;
            }
            float turnY;
            if (absY > 0.25f) {
                turnY = (absY - 0.25f) / 0.75f;
            } else {
                turnY = 0.0f;
            }
            float sign;
            if (absY != 0.0f) {
                sign = in->mSticks[PAD_CONTROL_STICK].mPosition.mY / absY;
            } else {
                sign = 0.0f;
            }
            Critter* boss = g_reticle->mTarget.get();
            if (boss && turnX + turnY < 0.125f) {
                Vec delta = boss->getCenter() - in->mCritter->getCenter();
                g_lookPitch = (getPitch(delta) - g_lookPitch) * 10.0 * in->mFrameTime + g_lookPitch;
                in->mTargetHeading = getHeading(delta);
                most = in->mFrameTime * 10.0f;
            } else {
                float pitch = g_lookPitch + (-sign * turnY * 100.0 * 0.01745329238474369 * in->mFrameTime);
                g_lookPitch = clampValue(pitch, -1.0470928f, 1.0470928f);
                most = turnX * 100.0 * 0.01745329238474369 * in->mFrameTime;
            }
        } else {
            g_lookPitch = 0.0f;
        }
        float headingTurn = wrapAngle(in->mTargetHeading - in->mHeading, -3.1415927f, 3.1415927f) * most;
        in->mPitch = g_lookPitch;
        if (in->mTurnSlowly) {
            headingTurn *= 0.25f;
        }
        turn = clampValue(headingTurn, -most, most);
    }
    in->mNewHeading = turn + in->mHeading;
    in->mNewRotation = rotationFromAngles(in->mNewHeading, 0.0f, 0.0f);
}

// 0x800A5604
void moveDirection(PlayerInput* in)  // which way and how fast it moves
{
    if (in->mOnPath) {
        const Vec& delta = in->mPush;
        float length = fastSqrt(delta.mX * delta.mX + delta.mY * delta.mY);
        if (0.01f < length) {
            in->mMoveHeading = getHeadingAlt(in->mPush);
            float scale = length / (in->mSpecies->mRunSpeed * in->mFrameTime);
            in->mMoveAmount = scale;
            if (1.0f < scale) {
                in->mMoveAmount = 1.0f;
            }
        } else {
            in->mMoveHeading = in->mHeading;
            in->mMoveAmount = 0.0f;
        }
    } else {
        float speed;
        if (0.5f < in->mSticks[PAD_CONTROL_STICK].mAmount) {
            speed = (in->mSticks[PAD_CONTROL_STICK].mAmount - 0.5f) * 2.0f;
        } else {
            speed = 0.0f;
        }
        in->mMoveHeading = !(speed == 0.0f) ? in->mSticks[PAD_CONTROL_STICK].mHeading : in->mHeading;
        moveTowards(&g_smoothedSpeed, speed, in->mFrameTime, 2.0f);
        in->mMoveAmount = clampValue(g_smoothedSpeed, 0.0f, 1.0f);
    }
    in->mMoveDirection = directionFromAngles(in->mMoveHeading, 0.0f);
}

// 0x800A5794
PlayerController::PlayerController() : mMusicVolume(0), mSlowMotion(0), mGuardFrames(0), mHitLanded(0), mVengeanceDecay(0.0f), mVengeanceHits(0), mNode(0), mNextNode(0), mAttackButton(0), mNewSwing(0), mPressedEarly(0), mStateTimeLimit(3.4028235e38f), mIdleTime(0.0f), mFallTime(0.0f), mVengeanceTime(0.0f), mTargetHeading(0.0f), mStateTime(0.0f), mPrevState(1), mLadder(0), mTargetRung(0), mRung(0), mState(1)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 222 of 585 instructions differ
    // (ours has 13 fewer), starting before the call to __14Class_80004D5C.
    
    Vec& normal = mGroundNormal;
    normal.mX = 0.0f;
    normal.mY = 0.0f;
    normal.mZ = 1.0f;
    Vec& ref = mGroundVelocity;
    ref.mX = 0.0f;
    ref[2] = 0.0f;
    ref.mY = 0.0f;
    mGiftTime = 0.0f;
    mHadGround = 0;
    unk164 = 0;
    mGiftType = 0;
    mLockedRotation = rotationFromAngles(0.0f, 0.0f, 0.0f);
    mGroundRotation.mX = 0.0f;
    mShirtless = 0;
    unk19C = 0;
    mAimingBow = 0;
    mArmed = 0;
    mCanDoubleJump = 0;
    mDoubleJumped = 0;
    mDiveAttack = 0;
    mInVengeance = 0;
    __typeof__(mGroundRotation)& q = mGroundRotation;
    q.mY = 0.0f;
    q.mZ = 0.0f;
    q.mW = 1.0f;
    mFallDistance = 0.0f;
    unk1D0 = 0.0f;
    mPrevProgress = 0.0f;
    mProgress = 0.0f;
    mSpeedBonus = 0.0f;
    mCollisionHeight = 1.0f;
    mMadJack = 0;
    mBusy = 0;
    mLoopedSound = 0;
    mInWater = 0;
    mShirtlessModel = 0;
    mGripSlopes = 0;
    ConfigTable table("controlSettings");
    lbl_803BEB14 = 0.25f;
    g_jumpAttackADamage = table.getInt("jumpAttackADamage", g_jumpAttackADamage);
    g_jumpAttackBDamage = table.getInt("jumpAttackBDamage", g_jumpAttackBDamage);
    g_slashDamage = table.getInt("slashDamage", g_slashDamage);
    g_overheadDamage = table.getInt("overheadDamage", g_overheadDamage);
    g_coinHonor = table.getInt("coinHonor", g_coinHonor);
    g_maxVengeanceTime = table.getFloat("maxVengeanceTime", g_maxVengeanceTime);
    g_smallSushiValue = table.getInt("smallSushiValue", g_smallSushiValue);
    g_largeSushiValue = table.getInt("largeSushiValue", g_largeSushiValue);
    const char* key;
    if (g_pMissionTracker->mMission != 0) {
        if (g_pMissionTracker->mMission != 1) {
        g_smallStarsValue = table.getInt("smallStarsValue_H", g_smallStarsValue);
        g_largeStarsValue = table.getInt("largeStarsValue_H", g_largeStarsValue);
        g_smallArrowValue = table.getInt("smallArrowValue_H", g_smallArrowValue);
        key = "largeArrowValue_H";
    } else {
        g_smallStarsValue = table.getInt("smallStarsValue", g_smallStarsValue);
        g_largeStarsValue = table.getInt("largeStarsValue", g_largeStarsValue);
        g_smallArrowValue = table.getInt("smallArrowValue", g_smallArrowValue);
        key = "largeArrowValue";
    }
    } else {
        g_smallStarsValue = table.getInt("smallStarsValue_E", g_smallStarsValue);
        g_largeStarsValue = table.getInt("largeStarsValue_E", g_largeStarsValue);
        g_smallArrowValue = table.getInt("smallArrowValue_E", g_smallArrowValue);
        key = "largeArrowValue_E";
    }
    g_largeArrowValue = table.getInt(key, g_largeArrowValue);
    g_airAkuSpeedBoost = table.getFloat("airAkuSpeedBoost", g_airAkuSpeedBoost);
    g_uiPadSensitivity = table.getFloat("uiPadSensitivity", g_uiPadSensitivity);
    g_hitRumbleDuration = table.getFloat("hitRumbleDuration", g_hitRumbleDuration);
    g_hitRumbleStrength = table.getFloat("hitRumbleStrength", g_hitRumbleStrength);
    g_jumpRumbleDuration = table.getFloat("jumpRumbleDuration", g_jumpRumbleDuration);
    g_jumpRumbleStrength = table.getFloat("jumpRumbleStrength", g_jumpRumbleStrength);
    g_damageRumbleDuration = table.getFloat("damageRumbleDuration", g_damageRumbleDuration);
    g_damageRumbleStrength = table.getFloat("damageRumbleStrength", g_damageRumbleStrength);
    g_doubleJumpAttackDamage = table.getInt("doubleJumpAttackDamage", g_doubleJumpAttackDamage);
    g_shurikenDamage = table.getInt("shurikenDamage", g_shurikenDamage);
    g_arrowDamage = table.getInt("arrowDamage", g_arrowDamage);
    g_perHitHonorCost = table.getFloat("perHitHonorCost", g_perHitHonorCost);
    g_maxFallDuration = table.getFloat("maxFallDuration", g_maxFallDuration);
    mArrows = 0;
    mStars = 0;
    mMaxArrows = 50;
    mMaxStars = 50;
    loadShirtless();
    g_maxSurrounding = (int)table.getFloat("maxSurroundingCritter", 10.0f);
}

// Knocks it away from a point
static inline void knockAwayFrom(PlayerController* self, const Vec& from)
{
    self->CritterController::mVelocity = Vec(0.0f, 0.0f, 0.0f);
    Vec away = self->mCritter->getCenter() - from;
    float lenSq = away.lengthSquared();
    if (lenSq != 0.0f) {
        float invLen = fastRsqrt(lenSq);
        away.mX *= invLen;
        away.mY = away.mY * invLen;
    }
    float up = fastSqrt(g_jumpHeight * 4.0f * 50.0f) + 0.0f;
    Vec vel(away.mX * 4.0f, away.mY * 4.0f, up);
    KnockbackMessage push(self->mCritter, vel, 0);
    self->onMessage((const int*)&push);
}

// 0x800A60B8
void PlayerController::takeHit(const HitMessage* msg, int armored)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 231 of 436 instructions differ (ours has 19 fewer),
    // starting before the call to JackArmor::takeHit.
    int damage = armored ? g_jackArmor->takeHit(msg->mDamage) : msg->mDamage;
    Vec at = msg->mPoint;
    const Vec* from = &msg->mPoint;
    if (msg->mFrom) {
        from = &msg->mFrom->mPosition;
    }
    Vec src = *from;
    Critter* critter = mCritter;
    Vec delta = src - critter->mPosition;
    float rel = wrapAngle(getHeading(delta) - getHeading(mCritter->getRotation()), -3.1415927f,
                                   3.1415927f);
    if (critter->mInvulnerable) {
        return;
    }
    critter->mFlashTime = 60;
    critter->takeDamage(damage);
    shirtlessWhenHurt();
    monsterHitEffect(at);
    if (mState == 18) {
        mAimingBow = 0;
        g_bow->hideArrow();
        g_bow->hideBow();
    }
    if (critter->mHealth < 1 && critter->mAnim != 99) {
        mState = 4;
        critter->playAnim(99, 4);
        return;
    }
    if (mState == 19) {
        return;
    }
    ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, 0, 0)));
    playCritterSound("characters/jack3/sounds/damage_01", 0);
    if (mState == 6) {
        return;
    }
    if (mState == 0) {
        int curAnim = mCritter->mAnim;
        if ((curAnim - 0xEA) < 2) {
            return;
        }
        int anim = 0;
        if ((unsigned int)(curAnim - 0x28) < 3) {
            anim = 0xEA;
        } else if ((unsigned int)(curAnim - 0x25) < 3) {
            anim = 0xEB;
        }
        if (anim) {
            playAnim(anim, 0xD);
            critter->mAnimPlayer->setSpeed(1.5f);
            critter->mAnimPlayer->setWeight(1.0f, 0);
            critter->mAnimPlayer->mBlendTime = critter->getManager()->mScaledFrameTime * 2.0f;
            return;
        }
    }
    if (mState == 1) {
        knockAwayFrom(this, src);
        return;
    }
    if (mState == 15) {
        return;
    }
    mState = 13;
    if ((unsigned int)(mCritter->mAnim - 0xE6) >= 4) {
        g_hitsWhileDown = 0;
    } else {
        if (2 < ++g_hitsWhileDown) {
            knockAwayFrom(this, src);
            g_hitsWhileDown = 0;
            return;
        }
    }
    if (fabsf(rel) < 1.5707964f) {
        if (mArmed) {
            critter->playAnim(0xE7, 5);
        } else {
            critter->playAnim(0xE6, 5);
        }
    } else {
        if (mArmed) {
            critter->playAnim(0xE9, 5);
        } else {
            critter->playAnim(0xE8, 5);
        }
    }
    critter->mAnimPlayer->mBlendTime = critter->getManager()->mScaledFrameTime * 10.0f;
}

CombatNode* PlayerController::findCombatNode(std::string name)
{
    std::list<CombatNode*>::iterator it;
    for (it = mCombatNodes.begin(); it != mCombatNodes.end(); ++it) {
        CombatNode* node = *it;
        if (node->mName == name) {
            return node;
        }
    }
    return 0;
}

// 0x800A6868
void PlayerController::readCombatNodes()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes larger; 165 of 1239 instructions
    // differ (ours has 11 fewer), starting before the call to lua_pushstring.
    lua_State* L = g_luaState;
    Species* params = mCritter->mSpecies;
    lua_pushstring(L, "combatScripts");
    lua_gettable(L, LUA_GLOBALSINDEX);
    lua_pushstring(L, "combatNodes");
    lua_rawget(L, -2);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        const char* name = lua_tostring(L, -2);
        ConfigTable table("combatScripts.combatNodes");
        table.descend(name);
        CombatNode* node = new CombatNode;
        node->mName = toLowerCase(std::string(name));
        node->mAnim = toLowerCase(std::string(table.getString("anim", "")));
        node->mEmote = toLowerCase(std::string(table.getString("emote", "")));
        node->mAnimResource = findSpeciesAnim(params, node->mAnim.c_str());
        std::string sound(table.getString("sound", ""));
        node->mSound = findSpeciesAnimSound(params, sound.empty() ? node->mAnim.c_str() : sound.c_str());
        node->mAnimRate = table.getFloat("animrate", 1.0f);
        node->mDamage = (int)table.getFloat("damage", 1.0);
        node->mKnockback = table.getFloat("knockback", 0.0f);
        node->mNoAutoOrient = table.getBool("noAutoOrient", 0);
        node->mNotifyTag = (int)table.getFloat("notifytag", 0.0) == 1;
        node->mUseAutoSakai = table.getBool("useAutoSakai", 0);
        node->mScrollId = table.getInt("scrollId", 0x7FFFFFFF);
        for (int i = 0;; i++) {
            ConfigTable linkTable("combatScripts.combatNodes");
            char buf[256];
            sprintf(buf, "%s.link%d", name, i);
            if (!linkTable.descend(buf)) {
                break;
            }
            ComboLink link;
            link.mCondition = (int)linkTable.getFloat("if_condition", 0.0);
            if (link.mCondition == 0) {
                ConfigTable seq(linkTable, "callupSequence");
                for (int step = 0; step < seq.getSize(); step++) {
                    if (seq.getType(step) == 2) {
                        link.mCallupSequence.push_back((int)seq.getFloatAt(step, 0.0));
                    }
                }
            }
            strcpy(buf, linkTable.getString("then_goto", 0));
            char* tok = strtok(buf, " \t\r\n");
            while (tok) {
                if (!strcmp(tok, "or")) {
                    tok = strtok(0, " \t\r\n");
                    continue;
                }
                std::string token(tok);
                token = toLowerCase(token);
                link.mThenGoto.push_back(token);
                tok = strtok(0, " \t\r\n");
            }
            node->mLinks.push_back(link);
        }
        mCombatNodes.push_back(node);
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

// 0x800A7BC4
void PlayerController::deleteCombatNodes()
{
    std::list<CombatNode*>::iterator it;
    for (it = mCombatNodes.begin(); it != mCombatNodes.end(); ++it) {
        delete *it;
    }
    mCombatNodes.clear();
}


// A button with the stick's direction
static inline int buttonWithDirection(int button, float stickX, float stickY)
{
    int result = button;
    if (fabsf(stickX) <= fabsf(stickY)) {
        if (fabsf(stickX) < fabsf(stickY)) {
            if (-0.5f > stickY) {
                result = button | 0x10000;
            } else if (0.5f < stickY) {
                result = 0x8000 | button;
            }
        }
    } else if (stickX < -0.5f) {
        result = button | 0x2000;
    } else if (0.5f < stickX) {
        result = button | 0x4000;
    }
    return result;
}

// A button press that is used up (it doesn't count again until it is let go)
static inline bool useButton(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return true;
    }
    return false;
}

// 0x800A7C54
int PlayerController::readComboButtons(PlayerInput* in)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; an if/else is laid out the
    // other way round; 233 of 552 instructions differ (ours has 12 fewer), starting before the call
    // to __builtin_new.
    int busy = g_inComboInput;
    if (!busy) {
        g_inComboInput = 1;
        bool expired = false;
        if (0 < g_comboInputTimeout) {
            g_comboInputTimeout--;
            expired = g_comboInputTimeout == 0;
        }
        if (expired || 32 < mRecentInputs.size()) {
            g_comboInputTimeout = busy;
            mRecentInputs.erase(mRecentInputs.begin(), mRecentInputs.end());
        }
        float stickX = in->mSticks[PAD_CONTROL_STICK].mPosition.mX;
        float stickY = in->mSticks[PAD_CONTROL_STICK].mPosition.mY;
        if (in->mAttack1Pressed) {
            unsigned int input = buttonWithDirection(1, stickX, stickY);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(input);
        }
        if (in->mAttack2Pressed) {
            mAttackButton = 2;
            int input = buttonWithDirection(2, stickX, stickY);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(input);
        }
        if (in->mJumpPressed) {
            PadState* pad = getPad(g_playerPad);
            useButton(pad, PAD_B);
            int input = buttonWithDirection(4, stickX, stickY);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(input);
        }
        mNode = findCombatNode(std::string("base_combat_node"));
        ComboLink* found = 0;
        for (unsigned int i = 0; mNode->mLinks.size() > i; i++) {
            ComboLink& link = mNode->mLinks[i];
            if (link.mCondition == 0) {
                unsigned int count = link.mCallupSequence.size();
                if (count && mRecentInputs.size() >= count) {
                    const unsigned int* sequence = (const unsigned int*)link.mCallupSequence.begin();
                    const unsigned int* recent = (const unsigned int*)mRecentInputs.begin() + (mRecentInputs.size() - count);
                    unsigned int step;
                    for (step = 0; step < count; step++) {
                        unsigned int want = sequence[step];
                        unsigned int input = recent[step];
                        if (want != input && ((want & 0x1E000) || !(input & 0x1E000) || (input & 0xFFFE1FFF) != want)) {
                            break;
                        }
                    }
                    if (step >= link.mCallupSequence.size()) {
                        found = &link;
                        break;
                    }
                }
            }
        }
        if (!(!found)) {
            if (!strcmp(found->mThenGoto[0].c_str(), "jack_gone_mad")) {
                g_jackGoneMad = !g_jackGoneMad;
                mNode = 0;
                mRecentInputs.erase(mRecentInputs.begin(), mRecentInputs.end());
                g_comboInputTimeout = 0;
                return 0;
            }
            mGuardFrames = 0;
            CombatNode* count = findCombatNode(std::string(found->mThenGoto[0].c_str()));
            // indexed as a pointer: the array form computes the address in another order
            if (count->mScrollId == -1 || ((int*)g_pMissionTracker->m_pickupsSeen)[count->mScrollId + 8]) {
                startCombatNode(in, count);
            }
            mRecentInputs.erase(mRecentInputs.begin(), mRecentInputs.end());
            g_comboInputTimeout = 0;
        } else {
            mNode = 0;
        }
    }
    g_inComboInput = 0;
    return mNode != 0;
}

int g_comboInputDelay = 0;  // frames before the next combo input counts

// 0x800A84F4
int PlayerController::pickNextNode(PlayerInput* in)
{
    // NON-MATCHING: 284 of 1337 instructions differ (ours has 16 more), starting before the call to
    // getPad.
    if (!in->mGuardHeld) {
        if (g_comboInputDelay) {
            if (in->mAttack1Pressed || in->mAttack2Pressed) {
                mPressedEarly = 1;
            }
            g_comboInputDelay--;
        }
        if (mPressedEarly) {
            return 0;
        }
    }
    if ((in->mGuardHeld || (!g_comboInputDelay && mNode)) && !mNextNode) {
        for (unsigned int i = 0; i < mNode->mLinks.size(); i++) {
            ComboLink& link = mNode->mLinks[i];
            unsigned long cond = link.mCondition;
            if (!cond) {
                continue;
            }
            if ((cond & 0x200000) && !mArmed) {
                cond &= ~0x200000;
            }
            if ((cond & 1) && in->mAttack1Pressed) {
                mAttackButton = 0;
                int flag = in->mAttack1Pressed;
                PadState* pad = getPad(g_playerPad);
                useButton(pad, flag);
                cond &= ~1;
            }
            if ((cond & 2) && in->mAttack2Pressed) {
                mAttackButton = 2;
                int flag = in->mAttack2Pressed;
                PadState* pad = getPad(g_playerPad);
                useButton(pad, flag);
                cond &= ~2;
            }
            if ((cond & 4) && in->mJumpPressed) {
                cond &= ~4;
            }
            if ((cond & 8) && in->mThrowPressed) {
                cond &= ~8;
            }
            if ((cond & 0x10) && in->mGuardPressed) {
                cond &= ~0x10;
            }
            PadAxis stick(in->mSticks[PAD_CONTROL_STICK].mPosition);
            if (cond & 0x2000) {
                if (fabsf(stick.mX) > fabsf(stick.mY) && stick.mX < -0.5f) {
                    cond &= ~0x2000;
                }
            } else if (cond & 0x4000) {
                if (fabsf(stick.mX) > fabsf(stick.mY) && stick.mX > 0.5f) {
                    cond &= ~0x4000;
                }
            } else if (cond & 0x8000) {
                if (fabsf(stick.mY) > fabsf(stick.mX) && stick.mY > 0.5f) {
                    cond &= ~0x8000;
                }
            } else if ((cond & 0x10000) && fabsf(stick.mY) > fabsf(stick.mX) && stick.mY < -0.5f) {
                cond &= ~0x10000;
            }
            if (g_renderCombatStuff.getValue()) {
                queueSphere(1.5f, in->mPosition, g_yellowF);
            }
            int result = 0;
            if (cond & 0x20) {
                Vec ahead = in->mNewRotation.getYAxis() * 1.5f;
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x20;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x40) {
                Vec ahead = -in->mNewRotation.getYAxis() * 1.5f;
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x40;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x100) {
                Vec ahead = in->mNewRotation.getXAxis() * 1.5f;
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        mTargetHeading = wrapAngle(getHeading(ahead) + 1.5707964f, -3.1415927f, 3.1415927f);
                        cond &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x80) {
                Vec ahead = -in->mNewRotation.getXAxis() * 1.5f;
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        mTargetHeading = wrapAngle(getHeading(ahead) - 1.5707964f, -3.1415927f, 3.1415927f);
                        cond &= ~0x80;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            // The diagonals clear the right-hand bit (0x100), not their own
            if (cond & 0x200) {
                Vec ahead = in->mNewRotation.getYAxis() + -in->mNewRotation.getXAxis();
                scaleToLength(ahead, 1.5f);
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x800) {
                Vec ahead = in->mNewRotation.getYAxis() + in->mNewRotation.getXAxis();
                scaleToLength(ahead, 1.5f);
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x400) {
                Vec ahead = -in->mNewRotation.getYAxis() + -in->mNewRotation.getXAxis();
                scaleToLength(ahead, 1.5f);
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond & 0x1000) {
                Vec ahead = -in->mNewRotation.getYAxis() + in->mNewRotation.getXAxis();
                scaleToLength(ahead, 1.5f);
                SweepHit hit;
                result = sweepFrom(0.125f, in->mPosition, in->mPosition + ahead, &hit, 0x10);
                if (result) {
                    Critter* other = (Critter*)hit.mThing->asCritter();
                    if (other && other->mSpecies->mFriendly == 0) {
                        cond &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + ahead, result ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + ahead, result ? g_redF : g_greenF);
                }
            }
            if (cond == 0) {
                CombatNode* best = findCombatNode(std::string(link.mThenGoto[0].c_str()));
                if (best) {
                    for (unsigned int flag = 1; link.mThenGoto.size() > flag; flag++) {
                        CombatNode* other = findCombatNode(std::string(link.mThenGoto[flag].c_str()));
                        if (other->unk5C < best->unk5C) {
                            best = other;
                        }
                    }
                    mNextNode = best;
                    if (in->mAttack1Pressed || in->mAttack2Pressed) {
                        g_comboInputDelay = 5;
                    }
                    break;
                }
            }
        }
    }
    return mNextNode != 0;
}

// 0x800A9998
void PlayerController::setCritter(Critter* critter, const CritterDesc* desc)
{
    MovementController::setCritter(critter, desc);
    critter->mSpecies->mBaseCollisionRadius = g_playerRadius;
    critter->mSpecies->mCollisionAspectRatio = g_playerHeight / g_playerRadius;
    readCombatNodes();
    if (!g_bow) {
        g_bow = new Bow(critter);
    }
    if (!g_sword) {
        g_sword = new Sword(critter);
    }
    if (!g_jackArmor) {
        g_jackArmor = new JackArmor(critter);
    }
    if (!g_reticle) {
        g_reticle = new Reticle(critter);
    }
    scheduleNextFrame(this);
}

// 0x800A9B08
PlayerController::~PlayerController()
{
    // NON-MATCHING: the original inlines the movement controller's destructor and calls
    // deleteCombatNodes, which ours inlines; the original's stack frame is 0x20 bytes smaller.
    loopSound(0);
    deleteCombatNodes();
    delete g_bow;
    g_bow = 0;
    delete g_sword;
    g_sword = 0;
    delete g_jackArmor;
    g_jackArmor = 0;
    delete g_reticle;
    g_smoothedSpeed = 0.0f;
    g_reticle = 0;
    setGameSpeed(0.0f);
    setDifficultySpeed(0.0f);
}


// 0x800A9DB8
void PlayerController::readInput(PlayerInput* in)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 179 of 924 instructions differ
    // (ours has 9 fewer), starting before the call to SharedVarHandle::set.
    Critter* critter = mCritter;
    CircularIterator it(g_sim->mActivePaths.next);
    in->mOnPath = it != CircularIterator(&g_sim->mActivePaths);
    if (in->mOnPath) {
        in->mPush = static_cast<const ActivePath*>(it.mNode)->mPosition - Vec(mCritter->mPosition);
    }
    int frozen = 0;
    SimRequests* requests = g_sim->requests;
    if ((requests->mWalkTarget && !requests->mWalkTarget->mDone) || requests->unk0 || in->mOnPath || g_movieLevel || mBusy) {
        frozen = 1;
    }
    in->mNoControl = frozen;
    if (frozen == 1) {
        mIdleTime = 0.0f;
    }
    in->mCritter = critter;
    in->mFrameTime = getManager()->mScaledFrameTime;
    if (g_cheatUnattendedLotus) {
        in->unk90_31 = 0;
        in->mInCombo = 0;
        in->mJumpHeld = 0;
        in->mJumpPressed = 0;
        in->mGliding = 0;
        in->mAttack1Held = 0;
        in->mAttack1Pressed = 0;
        in->mAttack2Held = 0;
        in->mAttack2Pressed = 0;
        in->mGuardHeld = 0;
        in->mGuardPressed = 0;
        in->mFirstPersonHeld = 0;
        in->mFirstPersonPressed = 0;
        in->mVengeanceHeld = 0;
        in->mVengeancePressed = 0;
        in->mThrowHeld = 0;
        in->mThrowPressed = 0;
        in->mBowHeld = 0;
        in->mBowPressed = 0;
        in->mDPadDown = 0;
        in->unk80_11 = 0;
        in->mNoAutoOrient = 0;
        in->mSticks[PAD_CONTROL_STICK].mPosition.set(0.0f, 0.0f);
        in->mSticks[PAD_C_STICK].mPosition.set(0.0f, 0.0f);
        in->mTurnSlowly = 0;
        g_padJumpButton.set(0.0f);
        g_padAttack1Button.set(0.0f);
        g_padAttack2Button.set(0.0f);
        g_padGuardButton.set(0.0f);
        g_padFirstPersonButton.set(0.0f);
        g_padVengeanceButton.set(0.0f);
        g_padStick1X.set(0.0f);
        g_padStick1Y.set(0.0f);
        if (rand() % 10 == 0) {
            switch (rand() % 4) {
            case 0:
                in->mSticks[PAD_CONTROL_STICK].mPosition.set(1.0f, 1.0f);
                break;
            default:
                in->mThrowPressed = 1;
                in->mThrowHeld = 1;
                break;
            }
        }
        if (rand() % 100 == 0) {
            in->mDPad = 1;
        } else {
            in->mDPad = 0;
        }
    } else if (in->mNoControl) {
        in->unk90_31 = 0;
        in->mInCombo = 0;
        in->mNoAutoOrient = 0;
        in->mJumpHeld = 0;
        in->mJumpPressed = 0;
        in->mGliding = 0;
        in->mAttack1Held = 0;
        in->mAttack1Pressed = 0;
        in->mAttack2Held = 0;
        in->mAttack2Pressed = 0;
        in->mGuardHeld = 0;
        in->mGuardPressed = 0;
        in->mFirstPersonHeld = 0;
        in->mFirstPersonPressed = 0;
        in->mVengeanceHeld = 0;
        in->mVengeancePressed = 0;
        in->mThrowHeld = 0;
        in->mThrowPressed = 0;
        in->mBowHeld = 0;
        in->mBowPressed = 0;
        in->mSticks[PAD_CONTROL_STICK].mPosition.set(0.0f, 0.0f);
        in->mSticks[PAD_C_STICK].mPosition.set(0.0f, 0.0f);
        in->mTurnSlowly = 0;
        in->mDPadDown = 0;
        in->unk80_11 = 0;
        in->mDPad = 0;
        g_padJumpButton.set(0.0f);
        g_padAttack1Button.set(0.0f);
        g_padAttack2Button.set(0.0f);
        g_padGuardButton.set(0.0f);
        g_padFirstPersonButton.set(0.0f);
        g_padVengeanceButton.set(0.0f);
        g_padStick1X.set(0.0f);
        g_padStick1Y.set(0.0f);
    } else {
        PadState* pad = getPad(g_playerPad);
        in->mShootHeld = pad->isDown(PAD_A);
        in->mShootPressed = pad->isDown(PAD_A) && !pad->mLocked[PAD_A];
        in->mBowHeld = pad->isDown(PAD_Z);
        in->mBowPressed = pad->isDown(PAD_Z) && !pad->mLocked[PAD_Z];
        in->mJumpHeld = pad->isDown(PAD_B);
        in->mJumpPressed = pad->isDown(PAD_B) && !pad->mLocked[PAD_B];
        in->mAttack1Held = pad->isDown(PAD_A);
        in->mAttack1Pressed = useButton(pad, PAD_A);
        in->mAttack2Held = pad->isDown(PAD_X);
        in->mAttack2Pressed = useButton(pad, PAD_X);
        in->mGuardHeld = pad->isDown(PAD_L);
        in->mGuardPressed = pad->isDown(PAD_L) && !pad->mLocked[PAD_L];
        in->mFirstPersonHeld = 0;
        in->mFirstPersonPressed = 0;
        in->mThrowHeld = pad->isDown(PAD_Y);
        in->mThrowPressed = pad->isDown(PAD_Y) && !pad->mLocked[PAD_Y];
        in->mVengeanceHeld = pad->isDown(PAD_R);
        in->mVengeancePressed = pad->isDown(PAD_R) && !pad->mLocked[PAD_R];
        in->mDPadDown = pad->mAxes[PAD_DPAD].mY < -0.5;
        if (g_renderFadeOut.getValue() && g_sim->fader->fn_v02()->mW != 0.0f) {
            in->mVengeanceHeld = 0;
            in->mVengeancePressed = 0;
        }
        in->mGliding = 0;
        in->mInCombo = mNode != 0;
        in->mNoAutoOrient = mNode ? mNode->mNoAutoOrient != 0 : 0;
        // The sticks, unless they are still held from before
        const PadAxis& stick = pad->mAxes[PAD_CONTROL_STICK];
        if (g_leftStickHeld && fastSqrt(stick.mX * stick.mX + stick.mY * stick.mY) > 0.1) {
            in->mSticks[PAD_CONTROL_STICK].mPosition.set(0.0f, 0.0f);
        } else {
            g_leftStickHeld = 0;
            in->mSticks[PAD_CONTROL_STICK].mPosition = stick;
        }
        const PadAxis& cStick = pad->mAxes[PAD_C_STICK];
        if (g_rightStickHeld && fastSqrt(cStick.mX * cStick.mX + cStick.mY * cStick.mY) > 0.1f) {
            in->mSticks[PAD_C_STICK].mPosition.set(0.0f, 0.0f);
        } else {
            g_rightStickHeld = 0;
            in->mSticks[PAD_C_STICK].mPosition = cStick;
        }
        in->mSticks[PAD_DPAD].mPosition = pad->mAxes[PAD_DPAD];
        in->mAimingBow = mAimingBow;
        float sens = g_uiPadSensitivity;
        if (!g_dpadHeld) {
            if (pad->mAxes[PAD_DPAD].mX > sens) {
                in->mDPad = 1;
                g_dpadHeld = 1;
            } else if (pad->mAxes[PAD_DPAD].mX < -sens) {
                in->mDPad = -1;
                g_dpadHeld = 1;
            } else {
                in->mDPad = 0;
            }
        } else {
            in->mDPad = 0;
            if (pad->mAxes[PAD_DPAD].mX <= sens && pad->mAxes[PAD_DPAD].mX >= -sens) {
                g_dpadHeld = 0;
            }
            in->mDPad = 0;
        }
        if (pad->mAxes[PAD_DPAD].mY > g_uiPadSensitivity) {
            g_hud->fadeOutCounters();
        } else if (pad->mAxes[PAD_DPAD].mY < -g_uiPadSensitivity) {
            g_hud->showCountersAgain();
        }
        g_padJumpButton.set(in->mJumpHeld);
        g_padAttack1Button.set(in->mAttack1Held);
        g_padAttack2Button.set(in->mAttack2Held);
        g_padGuardButton.set(in->mGuardHeld);
        g_padFirstPersonButton.set(in->mFirstPersonHeld);
        g_padVengeanceButton.set(in->mVengeanceHeld);
        g_padStick1X.set(in->mSticks[PAD_CONTROL_STICK].mPosition.mX);
        g_padStick1Y.set(in->mSticks[PAD_CONTROL_STICK].mPosition.mY);
        in->mTurnSlowly = mState == 1 || (mState == 19 && mCritter->mAnim == 0xDB);
    }
    Thing* cam = (Thing*)g_sim->cameraStack->top();
    in->mCameraHeading = getHeading(cam->getRotation());
    in->mSticks[PAD_CONTROL_STICK].mAmount = fastSqrt(in->mSticks[PAD_CONTROL_STICK].mPosition.mX * in->mSticks[PAD_CONTROL_STICK].mPosition.mX + in->mSticks[PAD_CONTROL_STICK].mPosition.mY * in->mSticks[PAD_CONTROL_STICK].mPosition.mY);
    in->mSticks[PAD_CONTROL_STICK].mHeading = getHeadingAlt(*(const Vec*)&in->mSticks[PAD_CONTROL_STICK].mPosition.mX) + in->mCameraHeading;
    in->mSticks[PAD_C_STICK].mAmount = fastSqrt(in->mSticks[PAD_C_STICK].mPosition.mX * in->mSticks[PAD_C_STICK].mPosition.mX + in->mSticks[PAD_C_STICK].mPosition.mY * in->mSticks[PAD_C_STICK].mPosition.mY);
    in->mSticks[PAD_C_STICK].mHeading = getHeadingAlt(*(const Vec*)&in->mSticks[PAD_C_STICK].mPosition.mX) + in->mCameraHeading;
    in->mSpecies = critter->mSpecies;
    in->mTargetHeading = mTargetHeading;
    in->mOrientation = critter->getRotation();
    if (mGround.get() && (mGround->mFlags & 0x20000000)) {
        Quat cStick = mGround->getRotation();
        Quat rel = cStick * mGroundRotation.inverse();
        float stick = rel.lengthSquared();
        float norm = fastRsqrt(stick);
        if (rel.mW < 0.0f) {
            norm = -norm;
        }
        rel.mX *= norm;
        rel.mW *= norm;
        rel.mY *= norm;
        rel.mZ *= norm;
        mGroundRotation = cStick;
        in->mOrientation *= rel;
        in->mTargetHeading += getHeading(rel);
    }
    in->mHeading = getHeading(in->mOrientation);
    in->mStartPosition = critter->mPosition;
    in->mPosition = in->mStartPosition;
    moveDirection(in);
    turnCritter(in);
    in->mNewRotation.toMatrix(in->mRotation);
    aimSpineAt(in->mPitch);
    in->mWaterHeight = 0.0f;
    surfaceAt((BoxTree*)g_sim->things, critter->mPosition, critter, &in->mGround, &in->mWaterHeight, 1);
    Vec pos = critter->mPosition;
    critter->mWaterHeight = in->mWaterHeight;
    if (!(in->mGround.mFlags & 8)) {
        in->mGround.mSpeed.set(0.0f, 0.0f, 0.0f);
    }
    DamageTable::getTable()->hitPlayerNamed((const char*)in->mGround.mName);
    float rumble = 0.0f;
    if (g_hitRumbleFrames) {
        g_hitRumbleFrames--;
        if (g_hitRumbleStrength > rumble) {
            rumble = g_hitRumbleStrength;
        }
    }
    if (g_jumpRumbleFrames) {
        g_jumpRumbleFrames--;
        if (g_jumpRumbleStrength > rumble) {
            rumble = g_jumpRumbleStrength;
        }
    }
    if (g_damageRumbleFrames) {
        g_damageRumbleFrames--;
        if (g_damageRumbleStrength > rumble) {
            rumble = g_damageRumbleStrength;
        }
    }
    getPad(g_playerPad)->mRumble[0] = g_options.mRumble * rumble;
}

// 0x800AAC28
int PlayerController::placeAtStart()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 56 of 132 instructions differ
    // (ours has 1 more), starting before the call to PlayerController::sweepFrom.
    Critter* critter = mCritter;
    PlayerReset* reset = (PlayerReset*)g_sim->requests->mPlayerStart;
    if (reset) {
        Vec pos = reset->mPosition;
        g_smoothedSpeed = 0.0f;
        SweepHit hit;
        Vec down = pos + Vec(0.0f, 0.0f, -100.0f);
        int found = sweepFrom(0.0f, pos, down, &hit, 0x10);
        if (found) {
            pos = hit.mPoint;
        }
        Vec up = pos + Vec(0.0f, 0.0f, g_playerHeight);
        CellId cell;
        cell.mIndex = reset->mCell;
        critter->placeAtBone(up, 0, pos, reset->mRotation, (LevelCell*)getCellZone(g_sim, &cell));
        g_sim->requests->mPlayerStart = 0;
        g_sim->requests->mResetPoint = reset;
        mTargetHeading = getHeading(mCritter->getRotation());
        if (found) {
            mState = 0;
        } else {
            mState = 1;
            forgetGround();
        }
        return 1;
    }
    return 0;
}

// 0x800AAE34
void PlayerController::movePlayer(float gravity, MoverState* mover, PlayerInput* in, const Vec& push, int arg)
{
    // NON-MATCHING: largely different code; the original's stack frame is 0x38 bytes larger; the
    // original copies a struct field by field where ours copies words; 95 of 92 instructions differ
    // (ours has 6 fewer), starting before the call to MoverState::simulate.
    mover->unk34 = arg;
    mover->mRadius = g_playerRadius;
    mover->mHeight = mCollisionHeight;
    mover->mThing = in->mCritter;
    mover->mTime = in->mFrameTime;
    mover->mPosition = in->mStartPosition;
    mover->mVelocity = Vec(CritterController::mVelocity.mX - 0.0f, CritterController::mVelocity.mY - 0.0f,
                   CritterController::mVelocity.mZ - gravity * in->mFrameTime);
    mover->mPush = push;
    mover->mGripSlopes = 0;
    mover->mGround = 0;
    mover->mGroundPoint = Vec(0.0f, 0.0f, 0.0f);
    mover->mGroundLocal = Vec(0.0f, 0.0f, 0.0f);
    mover->mGripSlopes = mGripSlopes;
    mover->simulate();
    mGripSlopes = 0;
}


// Whether a ground normal is too steep to stand on
static inline int tooSteepToStand(const Vec& normal)
{
    return normal.mZ <= 0.7071f;
}

// Whether a ground normal is too steep to walk on
static inline int tooSteepToWalk(const Vec& normal)
{
    return normal.mZ <= 0.6f;
}

// 0x800AAFA4
void PlayerController::findGround(PlayerInput* in, MoverState* mover, SweepHit* ground)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 158 of
    // 428 instructions differ (ours has 10 fewer), starting before the call to getElapsed.
    int flag = mState & 0x100;
    int state = mState & ~0x100;
    if (!ground->mThing) {
        mState = flag | 1;
        return;
    }
    if (mover->mNewVelocity == Vec(0.0f, 0.0f, 0.0f)) {
        float velZ = mover->mVelocity.mZ;
        if (velZ < in->mFrameTime * -50.0f * 0.5f) {
            float speed = fastSqrt(mover->mVelocity.lengthSquared());
            if (velZ < -speed * 0.866f) {
                mGroundNormal.set(0.0f, 0.0f, 1.0f);
                if (state && mover->mNewVelocity.mZ - mover->mVelocity.mZ >= g_hurtingFallSpeed && getElapsed() > 0.5f) {
                    land(in, mover);
                    return;
                }
                mState = flag;
                mGripSlopes = 1;
                return;
            }
        }
    }
    if (0.0f < in->mGround.mSpeed.mZ) {
        mState = flag | 1;
        return;
    }
    mGroundNormal = ground->mNormal;
    Critter* who = (Critter*)ground->mThing->asCritter();
    if (!who && tooSteepToWalk(mGroundNormal)) {
        Critter* critter = mCritter;
        if (critter->mAnim == 0x5F) {
            SweepHit hit;
            Vec step = critter->getVelocity() * in->mFrameTime;
            Vec to = critter->mPosition + step;
            if (sweepTree((BoxTree*)g_sim->things, mCritter, in->mStartPosition, to, 0.0f, g_playerRadius, g_playerRadius, 0x20, &hit) &&
                hit.mThing && !hit.mThing->asCritter() && (hit.mThing->mFlags & 0x10)) {
                float groundHeading = getHeading(hit.mThing->getRotation());
                if (fabsf(groundHeading - in->mNewHeading) < 0.7853982f && mPrevState != 6) {
                    CritterController::mVelocity = Vec(0.0f, 0.0f, 0.0f);
                    useButton(getPad(g_playerPad), PAD_B);
                    mState = 6;
                    mLadder = hit.mThing;
                    mInJump = 0;
                    mDoubleJumped = 0;
                    mDiveAttack = 0;
                    return;
                }
            }
        }
        mState = flag | 1;
        return;
    }
    bool slip = false;
    if ((ground->mSurface.mFlags & 1) || tooSteepToStand(ground->mNormal)) {
        slip = true;
    }
    if (!slip) {
        if (state == 1) {
            float velChange = mover->mNewVelocity.mZ - mover->mVelocity.mZ;
            if (velChange < g_hurtingFallSpeed && velChange > g_hurtingFallSpeed * 0.25f) {
                if (isSand(&ground->mSurface)) {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
                } else if (isGrass(&ground->mSurface)) {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
                } else {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
                }
            }
        }
        if (state && (((mover->mNewVelocity.mZ - mover->mVelocity.mZ) >= g_hurtingFallSpeed && 0.5f < getElapsed()) || mDoubleJumped)) {
            land(in, mover);
            return;
        }
        SweepHit hit;
        Vec down(in->mPosition.mX - 0.0f, in->mPosition.mY - 0.0f, in->mPosition.mZ - (g_playerHeight + 0.3f));
        if (!sweepTree((BoxTree*)g_sim->things, mCritter, in->mPosition, down, 0.0f, 0.0f, 0.0f, 0x10, &hit)) {
            mGroundNormal = ground->mNormal;
            mState = 0;
            return;
        }
        mGroundNormal = hit.mNormal;
        if ((hit.mSurface.mFlags & 1) == 0 && 0.7071f < hit.mNormal.mZ) {
            mState = flag;
            return;
        }
    }
    if (!flag) {
        mState = 2;
    }
    unk160 = 0.0f;
}

// 0x800BDE04
void PlayerController::loadShirtless()  // loads the shirtless model
{
    if (g_jackGoneMad) {
        mShirtlessModel = findBodyResource("characters/madjack_shirtless", 0);
    } else {
        mShirtlessModel = findBodyResource("characters/jack3_shirtless", 0);
    }
}

// 0x800BDE5C
void PlayerController::setState(int state)  // sets the state
{
    mState = state;
}

// 0x800BDE64
int PlayerController::sweepFrom(float radius, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask)
{
    return sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, radius, radius, mask, hit);
}

// 0x800BDEC0
int PlayerController::groundBelow(float time, const Vec& from, const Vec& to, SweepHit* hit)  // the ground below
{
    return sweepTree((BoxTree*)g_sim->things, mCritter, from, to, time, g_playerRadius, mCollisionHeight, 0x10, hit);
}

// 0x800BDF0C
void PlayerController::punchSound()  // a punch's sound
{
    int result = rand() % 3;
    switch (result) {
    case 0:
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/att_punch0", 0);
        break;
    case 1:
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/att_punch1", 0);
        break;
    case 2:
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/att_punch2", 0);
        break;
    }
}

// 0x800BDFD0
void PlayerController::kickSound()  // a kick's sound
{
    int result = rand() % 1;
    switch (result) {
    case 0:
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/att_kick", 0);
        break;
    }
}

// 0x800BE018
void PlayerController::swordSwingSound()  // a sword swing's sound
{
    int result = rand() % 4;
    switch (result) {
    case 0:
        playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing", 0);
        break;
    case 1:
        playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing1", 0);
        break;
    case 2:
        playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing2", 0);
        break;
    case 3:
        playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing3", 0);
        break;
    }
}

// 0x800BE0F4
int getSwordElement()
{
    return !g_sword ? 0 : g_sword->mElement;
}

// 0x800BE10C
int fn_800BE10C()
{
    return 0;
}

// 0x800BE114
int fn_800BE114()
{
    return 0;
}

// 0x800BE11C
int PlayerController::pressedB(PlayerInput* in)  // B was pressed
{
    if (in->mJumpPressed) {
        useButton(getPad(g_playerPad), PAD_B);
        return 1;
    }
    return 0;
}

// 0x800BE190
int PlayerController::slash(PlayerInput* in)  // a slash
{
    if (!in->mAttack1Pressed) {
        if (!g_slashQueued) {
            return 0;
        }
    } else if (!g_slashQueued) {
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_A);
        g_slashQueued = 1;
    }
    mState = 7;
    unk19C = 1;
    mAttackDamage = g_slashDamage;
    lbl_803BEBF4 = 0;
    g_slashQueued = 0;
    return 1;
}

// 0x800BE254
int PlayerController::overhead(PlayerInput* in)  // an overhead attack
{
    if (in->mAttack2Pressed) {
        mState = 7;
        mAttackDamage = g_overheadDamage;
    }
    return in->mAttack2Pressed;
}

// 0x800BE27C
void PlayerController::attack()  // attacks
{
    mState = 7;
}

int g_idleAnimFrom = -1;  // the idle animation it came from
int g_idleFrames = 0;

// 0x800AB654
int PlayerController::idleAnim()  // the idle animation
{
    int arg = mCritter->mAnim;
    if ((unsigned int)(arg - 0xAF) < 2 || arg == 0xB) {
        if (!isAnimDone()) {
            return arg;
        }
        switch (arg) {
        case 0xAF:
            return 1;
        case 0xB:
            return 10;
        case 0xB0:
            return 9;
        }
    }
    if (arg == 1 || arg == 9 || arg == 10) {
        if (++g_idleFrames <= 0x4B0) {
            return arg;
        }
        g_idleAnimFrom = arg;
        g_idleFrames = 0;
        if (arg == 9) {
            return 9;
        }
        if (arg == 10) {
            return pickAnimVariant(0x21, 0);
        }
        if (randomInt(100) < 5) {
            return pickAnimVariant(0x1D, 0);
        }
        return pickAnimVariant(0xC, 0);
    }
    if ((unsigned int)(arg - 0xC) < 0x19) {
        if (!isAnimDone()) {
            return arg;
        }
        return g_idleAnimFrom;
    }
    if (mArmed) {
        return 0xB0;
    }
    if (isLowHealth() && g_jackArmor && g_jackArmor->mArmorType == -1) {
        return 0xB;
    }
    return 0xAF;
}

// 0x800AB7D4
void PlayerController::hitSparks(const Vec& at)  // the sparks of a hit
{
    Mat matrix;
    makeTranslation(matrix, at);
    EffectHandle effect;
    int kind = 0;
    if (g_sword) {
        kind = g_sword->mElement;
    }
    const char* name;
    switch (kind) {
    case 1:
        name = "characters/jack3/fx/fx_hit_flame";
        break;
    case 3:
        name = "characters/jack3/fx/fx_hit_ice";
        break;
    case 2:
        name = "characters/jack3/fx/fx_hit_crystal";
        break;
    case 4:
        name = "characters/jack3/fx/fx_hit_electric";
        break;
    default: {
        const char* sparks[5] = {
            "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade2",
            "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
            "characters/jack3/fx/fx_spark_blade5",
        };
        name = sparks[randomInt(0, 4)];
        break;
    }
    }
    CellId id = getThingCell(mCritter);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    effect.startNamedSim(name, &cells, 1, 0, &matrix, -1);
}

// 0x800AB9AC
void PlayerController::swingSoundAndAnim()  // the sword swing's sound
{
    PadState* pad = getPad(g_playerPad);
    if (mState != 1) {
        return;
    }
    if (!pad->isDown(PAD_A) && !pad->isDown(PAD_X)) {
        return;
    }
    swordSwingSound();
    playAnim(0x47, 4);
}


float g_ladderLookAhead = 1.0f;  // how far ahead it looks for a ladder

// Whether a phase that went from a to b (and wraps) passed t
static inline bool phasePassed(float from, float to, float phase)
{
    int between = (from < phase) != (to < phase);
    if (to < from) {
        return !between;
    }
    return between;
}

// 0x800ABAD4
void PlayerController::updateOnGround(PlayerInput* in)  // on the ground
{
    // NON-MATCHING: the original keeps the foot's height in lbl_803BFE44; also a float test the
    // original has in the bso form (cror + bso; unsolved, see CLAUDE.md), and its stack frame is
    // 0x28 bytes smaller.
    Vec vel = in->mMoveDirection * (in->mMoveAmount * in->mSpecies->mRunSpeed);
    Vec push = vel - mGroundNormal * (dotProduct(vel, mGroundNormal) / dotProduct(mGroundNormal, mGroundNormal));
    scaleToLength(push, fastSqrt(vel.lengthSquared()));
    Vec dir = push;
    SweepHit hit;
    scaleToLength(dir, g_ladderLookAhead);
    Vec from = in->mPosition + Vec(0.0f, 0.0f, -g_playerHeight * 0.5f);
    Vec to = from + dir;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.05f, 0.05f, 0x20, &hit) &&
        hit.mThing && !hit.mThing->asCritter() && ((hit.mThing->mFlags & 8) || (hit.mThing->mFlags & 0x20))) {
        float headingDiff = getHeading(hit.mThing->getRotation()) - in->mNewHeading;
        if (((hit.mThing->mFlags & 0x20) && 2.3561945f < fabsf(headingDiff)) ||
            ((hit.mThing->mFlags & 8) && fabsf(headingDiff) < 0.7853982f)) {
            mState = 6;
            mLadder = hit.mThing;
            return;
        }
    }
    MoverState mover;
    movePlayer(50.0f, &mover, in, push, 0);
    CritterController::mVelocity = mover.mNewVelocity;
    SweepHit ground;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec top = mover.mNewPosition + up;
    Vec bottom = mover.mNewPosition - up;
    Vec foot;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, top, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        foot = ((bottom - top) * ground.mTime) + top;
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
        float velZ = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < velZ) {
            velZ = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = velZ;
    } else {
        if (mover.mTouched) {
            float velZ = CritterController::mVelocity.mZ;
            if (velZ > mover.mHits.mPointVelocity.mZ) {
                velZ = mover.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        }
        foot = mover.mNewPosition;
    }
    Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
    if (isLethal(&ground.mSurface)) {
        // Lethal ground
        Critter* player = (Critter*)g_sim->playerCritter;
        player->setHealth(0);
        ((Critter*)g_sim->playerCritter)->playAnim(99, 4);
        mState = 13;
        return;
    }
    bool step = false;
    float speed = fastSqrt(push.mX * push.mX + push.mY * push.mY);
    Species* params = in->mSpecies;
    int curAnim = mCritter->mAnim;
    int busy = isAnimDone();
    if (!(curAnim == 0x7B || curAnim == 0x49 || curAnim == 0x2C || curAnim == 0x2D || curAnim == 0x2E || curAnim == 0xDC || curAnim == 0xEA || curAnim == 0xEB) || busy) {
        int next = -1;
        int mode = 2;
        if (0.5f > in->mSticks[PAD_CONTROL_STICK].mAmount && speed < (params->mWalkSpeed / 10.0f)) {
            if (curAnim != 0x2C || busy) {
            next = idleAnim();
            if (next == 1 || next == 9 || next == 10) {
                mode = 2;
            } else {
                mode = 4;
            }
        }
        } else {
            if (speed <= params->mWalkSpeed) {
                step = true;
                next = mArmed ? 0x25 : 0x28;
            } else {
                if (!(params->mRunSpeed * 0.8 < speed)) {
                    next = mArmed ? 0x26 : 0x29;
                    step = true;
                } else {
                    step = true;
                    next = mArmed ? 0x27 : 0x2A;
                }
            }
        }
        if (next != -1) {
            if (curAnim != next) {
                if (isLowHealth() && !(next != 0x28 && next != 0x25 && next != 0x29 && next != 0x26 && next != 0x2A && next != 0x27 &&
                                       next != 9)) {
                    playAnim(10, 2);
                    mCritter->mAnimPlayer->setWeight(0.5f, 0);
                    playAnim(next, mode | 8);
                    mCritter->mAnimPlayer->setWeight(0.5f, 0);
                } else {
                    playAnim(next, mode);
                }
                step = false;
                if (0x2B < curAnim) {
                    if (curAnim < 0x2F) {
                        if (!busy) {
                            mCritter->mAnimPlayer->mBlendTime = 0.5f;
                        }
                    } else {
                        if (curAnim < 0x5F && 0x5C < curAnim) {
                        mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
                    }
                    }
                }
            }
            setAnimSpeed(getAnimSpeed(speed, next));
        }
    } else {
        AnimPlayer* anim = mCritter->mAnimPlayer;
        if (curAnim == 0x49) {
            standTurnedByAnim(in, 1);
            return;
        }
        if ((unsigned int)(curAnim - 0x2D) < 2 && speed < 0.0f) {
            if (mArmed) {
                playAnim(0xB0, 4);
            } else {
                playAnim(0xAF, 4);
            }
            if (curAnim == 0x2E) {
                anim->mBlendTime = in->mFrameTime * 0.125f;
            } else {
                anim->mBlendTime = in->mFrameTime * 0.5f;
            }
            return;
        }
        if (curAnim == 0x2E) {
            setAnimSpeed(getAnimSpeed(speed, 0x2E));
            if (speed <= params->mWalkSpeed) {
                float time = anim->getProgress() * anim->getLength();
                if (0.0f < speed) {
                    playAnim(0x2D, 4);
                    setAnimSpeed(getAnimSpeed(speed, 0x2D));
                    anim->setTime(time);
                    anim->mBlendTime = 0.25f;
                }
            }
        } else if (curAnim == 0x2C && 0.0f < speed) {
            anim->setTime(anim->getLength() * 0.85f);
            playAnim(0x28, 2);
            anim->mBlendTime = 0.5f;
        }
    }
    int wet = inWater();
    if (step) {
        int which = -1;
        const char* snd = 0;
        const char* steps[8] = {
            "characters/jack3/sounds/footstep_sand02",  "characters/jack3/sounds/footstep_sand03",
            "characters/jack3/sounds/footstep_grass00", "characters/jack3/sounds/footstep_grass01",
            "characters/jack3/sounds/footstep_solid00", "characters/jack3/sounds/footstep_solid01",
            "characters/jack3/sounds/footstep_wet00",   "characters/jack3/sounds/footstep_wet01",
        };
        if (phasePassed(mPrevProgress, mProgress, 0.1f)) {
            which = 0;
            snd = "characters/jack3/sounds/footstep_sand02";
        }
        if (phasePassed(mPrevProgress, mProgress, 0.6f)) {
            which = 1;
            snd = "characters/jack3/sounds/footstep_sand03";
        }
        if (which != -1) {
            int sound;
            if (isSand(&ground.mSurface)) {
                sound = 0;
            } else if (isGrass(&ground.mSurface)) {
                sound = 1;
            } else {
                sound = 2;
            }
            SurfaceInfo unused;
            if (wet) {
                sound = 3;
            }
            snd = steps[sound * 2 + which];
        }
        if (snd) {
            playSoundRandomPitch(0.433f, snd, 0);
        }
    }
    in->mCritter->moveToBone(0.0f, foot, 0, below, in->mNewRotation);
    SweepHit* under = &ground;
    if (mover.mHits.mThing && (!ground.mThing || ground.mNormal.mZ < mover.mHits.mNormal.mZ)) {
        under = &mover.mHits;
    }
    findGround(in, &mover, under);
    if (mover.mGround) {
        groundAfterMove(in, &mover);
    } else {
        setGround(in, &ground);
    }
}


int lbl_803BEBF4 = 0;
int g_slashQueued = 0;
int g_startingCombo = 0;
int lbl_803BEC00 = 0;
int g_bowButtonTaken = 0;  // the bow's button was taken
int g_maxGuardFrames = 300;  // the longest guard, in frames

// 0x800AC850
int PlayerController::jump(PlayerInput* in)  // jumps
{
    bool thrown = (mSurface.mFlags & 4) != 0;  // thrown up by the ground
    if ((mCritter->mAnim == 0x49 && !isAnimDone()) || (!thrown && !in->mJumpPressed)) {
        return 0;
    }
    useButton(getPad(g_playerPad), PAD_B);
    float up = fastSqrt((g_jumpHeight + g_jumpHeight) * 50.0f);
    Thing* thing = mGround.get();
    if (thing) {
        bool slip = false;
        const Vec& normal = mGroundNormal;
        if ((mSurface.mFlags & 1) || tooSteepToStand(normal)) {
            slip = true;
        }
        if (slip && !thrown) {
            CritterController::mVelocity.mZ = in->mVelocity.mZ;
            CritterController::mVelocity += mGroundNormal * up;
            goto jumped;
        }
    }
    CritterController::mVelocity.mZ = in->mVelocity.mZ;
    CritterController::mVelocity += upVec() * up;
jumped:
    playAnim(0x5D, 4);
    Vec below = in->mPosition - upVec() * g_playerHeight;
    mCritter->moveToBone(0.0f, in->mPosition, 0, below, in->mNewRotation);
    mLockedRotation = in->mNewRotation;
    mState = 1;
    forgetGround();
    if (!thrown) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpstart_sand", 0);
    }
    mInJump = 1;
    unk164 = 0;
    mCanDoubleJump = 0;
    mDoubleJumped = 0;
    mDiveAttack = 0;
    return 1;
}

// 0x800ACB44
int PlayerController::startCombo(PlayerInput* in)  // starts a combo
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `lfs f0, 0x4(r9)` near the
    // call to PlayerController::broadcast.
    if (!g_startingCombo) {
        CombatNode* cur = mNode;
        g_startingCombo = 1;
        if (!cur) {
            mNode = findCombatNode(std::string("base_combat_node"));
            if (pickNextNode(in)) {
                broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                startCombatNode(in, mNextNode);
                return 1;
            }
        }
    }
    g_startingCombo = 0;
    mNode = 0;
    mPressedEarly = 0;
    return 0;
}

// 0x800ACC48
int PlayerController::updateBow(PlayerInput* in)  // the bow
{
    if (!in->mAttack1Pressed && !in->mAttack2Pressed && !g_bowButtonTaken) {
        return 0;
    }
    if (in->mAttack1Pressed && !g_bowButtonTaken) {
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_A);
        g_bowButtonTaken = 1;
    } else if (in->mAttack2Pressed && !g_bowButtonTaken) {
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_X);
        g_bowButtonTaken = 1;
    }
    unk19C = 1;
    g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
    if (-6.25f < CritterController::mVelocity.mZ) {
        if (mDoubleJumped) {
            mDiveAttack = 1;
        } else {
            // separate tests (a != 0x4B && a != 0x4C folds to one range test): perhaps the
            // first two branches held code that is compiled out
            int arg = mCritter->mAnim;
            if (arg == 0x4B) {
            } else if (arg == 0x4C) {
            } else {
                if (!mArmed) {
                    g_sword->unsheathe();
                    mArmed = 1;
                }
                if (in->mAttack1Pressed) {
                    broadcast(5.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                    playAnim(0x4B, 5);
                } else {
                    broadcast(5.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                    playAnim(0x4C, 5);
                }
            }
        }
    }
    lbl_803BEC00 = 0;
    g_bowButtonTaken = 0;
    return 1;
}

// 0x800ACEB0
int PlayerController::guard(PlayerInput* in)  // guards
{
    // NON-MATCHING: 17 of 172 instructions differ (ours has 1 fewer), starting before the call to
    // getPad.
    if (mCritter->isBlocking()) {
        if (0.25f < in->mSticks[PAD_C_STICK].mAmount) {
            mGuardFrames = 0;
        }
        mTargetHeading = in->mNewHeading;
        standTurnedByAnim(in, 0);
        mGuardFrames++;
        if (isAnimDone()) {
            playAnim(pickAnimVariant(0x52, 1), 2);
            mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 5.0f;
        }
        if (!in->mGuardHeld || (!g_disableGuardTimer.getValue() && mGuardFrames > g_maxGuardFrames)) {
            if (mCritter->mAnim == 0x56 && !isAnimDone()) {
                return 1;
            }
            mCritter->setBlocking(0);
            g_smoothedSpeed = 0.0f;
            mRecentInputs.clear();
            mState = 0;
            return 0;
        }
        return 1;
    }
    if (in->mGuardPressed || (in->mGuardHeld && mPrevState == 7)) {
        PadState* pad = getPad(g_playerPad);
        int down = pad->mButtons[PAD_L] > 0.0f;
        if (down && !pad->mLocked[PAD_L]) {
            pad->mLocked[PAD_L] = 1;
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
        mState = 12;
        if (mPrevState != 7) {
            playAnim(0x56, 5);
        } else {
            playAnim(pickAnimVariant(0x52, 1), 2);
            mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 8.0f;
        }
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/guard", 0);
        if (!mArmed) {
            g_sword->unsheathe();
            mArmed = 1;
        }
        mCritter->setBlocking(1);
        mGuardFrames = 0;
        return 1;
    }
    if (mState == 12) {
        mCritter->setBlocking(0);
        g_smoothedSpeed = 0.0f;
        mRecentInputs.clear();
        mState = 0;
    }
    return 0;
}

// 0x800AD160
BoneSphere PlayerController::getBoneSphere(const char* bone)  // a bone's sphere
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 46 of 79 instructions differ
    // (ours has 8 more), starting before the call to PSMTX44Concat.
    int index = mCritter->findBone(bone);
    BoneInfo info;
    mCritter->getBone(index, &info);
    Mat matrix;
    mCritter->getMatrix(matrix);
    PSMTX44Concat(info.mMatrix.mValues, matrix.mValues, matrix.mValues);
    Vec pos;
    transformPoint(matrix, Vec(0.0f, 0.0f, 0.0f), pos);
    BoneSphere result;
    result.mCenter = pos;
    result.mRadius = info.mRadius;
    return result;
}

// A hit with only the type, who and where (type 3)
struct SimpleHitMessage {
    SimpleHitMessage(int type, Critter* from, const Vec& at) : mType(type), mFrom(from), mPoint(at) {}

    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ Vec mPoint;
};

// 0x800AD27C
int PlayerController::swordHits(PlayerInput* in, const SweepHit* hit)  // the sword hits
{
    // NON-MATCHING: an if/else is laid out the other way round; 39 of 190 instructions differ,
    // starting before the call to DynamicMusic::combatStarted.
    unsigned int frames = (unsigned int)(g_hitRumbleDuration * 60.0f);
    g_hitRumbleFrames = g_hitRumbleFrames < frames ? frames : g_hitRumbleFrames;
    bool hurt = false;
    Critter* critter = (Critter*)hit->mThing->asCritter();
    if (critter) {
        if (!critter->mSpecies->mFriendly) {
        CombatNode* node = mNode;
        float dmg = 3.0f;
        if (node) {
            dmg = node->mDamage;
        }
        int anim = mCritter->mAnim;
        float damage = g_jumpAttackADamage;
        if (anim != 0x4B) {
            damage = dmg;
            if (anim == 0x4C) {
                damage = g_jumpAttackBDamage;
            }
        }
        if (in->mVengeanceHeld && mCritter->mHonor != 0.0f) {
            damage = damage + damage;
        }
        int elem = g_sword->mElement;
        float amount = damage * g_pMissionTracker->powerBoost();
        float knockback = 0.0f;
        if (node) {
            knockback = node->mKnockback;
        }
        int health = critter->mHealth;
        g_dynamicMusic.combatStarted();
        critter->handleMessage(tempPtr(HitMessage(mCritter, hit->mPoint, knockback, (int)amount, elem, 0)));
        hurt = critter->mHealth != health;
        if (hurt) {
            mHitLanded = 1;
        }
        if (critter->mHealth < 1) {
            mVengeanceHits++;
            if (critter->mSpecies->mCinematicDeath) {
                mVengeanceHits = g_vengeanceHits;
            }
        }
        CameraMessage landed(0x21, 0, elem);
        ((Thing*)g_sim->playerCritter)->handleMessage(&landed);
    }
    } else {
        hit->mThing->handleMessage(tempPtr(SimpleHitMessage(3, mCritter, hit->mPoint)));
    }
    return hurt;
}

static inline Mat operator*(const Mat& a, const Mat& b)
{
    Mat m;
    PSMTX44Concat(a.mValues, b.mValues, m.mValues);
    return m;
}

// 0x800AD574
void PlayerController::monsterHitEffect(const Vec& at)  // a monster hit's effect (disabled)
{
    // NON-MATCHING: the original keeps a 0x260-byte frame and isn't deferred.
    return;
    EffectHandle effect;
    Vec delta = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    Quat rot = rotationFromDirection(delta, 0.0f);
    Mat rotation;
    rot.toMatrix(rotation);
    Mat transform;
    makeTranslation(transform, at);
    CellId id = getThingCell(mCritter);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    Mat matrix = rotation * transform;
    effect.startNamed("characters/jack3/fx/fx_monster_hit", &cells, 1, 0, &matrix, getEffectScheduler(), 9);
    char unused[0x118];  // the original's frame has 0x118 more bytes of locals that no instruction uses
}

// 0x800AD580
void PlayerController::swordHitEffect(const Vec& at)  // a sword hit's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    EffectHandle effect;
    Vec toCamera = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    Quat rot = rotationFromDirection(toCamera, 0.0f);
    Mat rotMat;
    rot.toMatrix(rotMat);
    Mat transMat;
    makeTranslation(transMat, at);
    Mat scaleMat;
    PSMTX44Scale(scaleMat.mValues, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    makeAxisRotation(spin, axis, randomFloat(-360.0f, 360.0f));
    rotMat = rotMat * spin;
    Mat matrix;
    matrix = rotMat * scaleMat * transMat;
    {
        CellId id = getThingCell(mCritter);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        effect.startNamed("characters/jack3/fx/fx_sword_hit", &cells, 1, 0, &matrix, getEffectScheduler(), 9);
    }
    hitSparks(at);
}

// 0x800ADA30
void PlayerController::swordMissEffect(const Vec& at)  // a sword miss's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    EffectHandle effect;
    Vec toCamera = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    Quat rot = rotationFromDirection(toCamera, 0.0f);
    Mat rotMat;
    rot.toMatrix(rotMat);
    Mat transMat;
    makeTranslation(transMat, at);
    Mat scaleMat;
    PSMTX44Scale(scaleMat.mValues, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    makeAxisRotation(spin, axis, randomFloat(-360.0f, 360.0f));
    rotMat = rotMat * spin;
    Mat matrix;
    matrix = rotMat * scaleMat * transMat;
    {
        CellId id = getThingCell(mCritter);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        effect.startNamed("characters/jack3/fx/fx_sword_miss", &cells, 1, 0, &matrix, getEffectScheduler(), 9);
    }
    hitSparks(at);
}


// The limbs' bones (L_toe, R_toe, L_middle1, R_middle1, sword): defined at the top of the file
// (their strings come right after the header's bone names in .rodata).

// A limb's sweep from where it was to where it is: hits what is in the way, once per attack
static inline int sweepLimb(PlayerController* self, PlayerInput* in, int limb,
                                     const BoneSphere& prev, const BoneSphere& cur,
                                     SweepHit& hit)
{
    if (cur.mRadius == 0.0f) {
        return 0;
    }
    bool moved = false;
    if (cur.mCenter.mX != prev.mCenter.mX || prev.mCenter.mY != cur.mCenter.mY || prev.mCenter.mZ != cur.mCenter.mZ ||
        prev.mRadius != cur.mRadius) {
        moved = true;
    }
    if (!moved) {
        return 0;
    }
    Vec from = prev.mCenter;
    Vec to = cur.mCenter;
    if (!sweepTree((BoxTree*)g_sim->things, self->mCritter, from, to, 0.0f, cur.mRadius, cur.mRadius, 0x10, &hit) ||
        self->limbHitAlready(limb, hit.mThing)) {
        return 0;
    }
    LimbHit entry;
    entry.mThing = hit.mThing;
    entry.mLimb = limb;
    entry.mFrame = g_sim->scheduler->mFrame;
    self->mLimbHits.push_back(entry);
    if (self->swordHits(in, &hit)) {
        self->swordHitEffect(hit.mPoint);
    } else {
        self->swordMissEffect(hit.mPoint);
    }
    return 1;
}

// 0x800ADEE0
int PlayerController::limbAttacks(PlayerInput* in)  // kicks and punches
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 381 of 1158 instructions differ (ours has 8 more), starting before the call
    // to PlayerController::getBoneSphere.
    static BoneSphere s_lastLimbPositions;  // where the limbs were last frame
    static BoneSphere s_lastRightToe;
    static BoneSphere s_lastLeftHand;
    static BoneSphere s_lastRightHand;
    BoneSphere lToe;
    BoneSphere rToe;
    BoneSphere lHand;
    BoneSphere rHand;
    if (mCritter->mAnimPlayer && mNode) {
        rToe = getBoneSphere((g_playerBoneNames[1]));
        lToe = getBoneSphere(g_playerBoneNames[0]);
        rHand = getBoneSphere(g_playerBoneNames[3]);
        lHand = getBoneSphere(g_playerBoneNames[2]);
    }
    if (0.1f > mCritter->mAnimPlayer->getProgress()) {
        s_lastRightToe = rToe;
        s_lastLimbPositions = lToe;
        s_lastRightHand = rHand;
        s_lastLeftHand = lHand;
    }
    int hit = 0;
    SweepHit sweepHit;
    if (sweepLimb(this, in, 1, s_lastRightToe, rToe, sweepHit)) {
        kickSound();
        hit = 1;
    }
    if (sweepLimb(this, in, 0, s_lastLimbPositions, lToe, sweepHit)) {
        kickSound();
        hit = 1;
    }
    if (sweepLimb(this, in, 3, s_lastRightHand, rHand, sweepHit)) {
        punchSound();
        hit = 1;
    }
    if (sweepLimb(this, in, 2, s_lastLeftHand, lHand, sweepHit)) {
        punchSound();
        hit = 1;
    }
    s_lastRightHand = rHand;
    s_lastLimbPositions = lToe;
    s_lastRightToe = rToe;
    s_lastLeftHand = lHand;
    return hit;
}


// 0x800BE288
int PlayerController::limbHitAlready(int limb, Thing* thing)  // the limb has hit it in the last half second
{
    for (unsigned int i = 0; i < mLimbHits.size(); i++) {
        if (mLimbHits[i].mLimb == limb && mLimbHits[i].mThing == thing) {
            if (g_sim->scheduler->mFrame - mLimbHits[i].mFrame < 31) {
                return 1;
            }
            mLimbHits[i].mThing = 0;
        }
    }
    return 0;
}

// 0x800AF0D8
void PlayerController::forgetLimbHits(int limb)  // forgets what a limb (-1: all) has hit
{
    if (limb == -1) {
        mLimbHits.clear();
        return;
    }
    for (unsigned int i = 0; i < mLimbHits.size(); i++) {
        if (mLimbHits[i].mLimb == limb) {
            mLimbHits[i].mThing = 0;
        }
    }
}

// Sweeps a segment against the world for the character. The original keeps the radii in saved
// FPRs across the sweeps, so they were this inline's parameters.
static inline int sweepBlade(Critter* critter, float time, float radius, const Vec& from, const Vec& to,
                                     SweepHit* hit)
{
    return sweepTree((BoxTree*)g_sim->things, critter, from, to, time, radius, radius, 0x10, hit);
}

// 0x800AF188
int PlayerController::swordBlade(PlayerInput* in)  // the sword's blade
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 205 of 470 instructions differ (ours has 2 more),
    // starting before the call to AnimPlayer::getTime.
    static Vec s_lastTip;  // the tip, last frame
    int ret = 0;  // the hilt
    static Vec s_lastSwordHilt;
    AnimPlayer* anim = mCritter->mAnimPlayer;
    Vec tip;
    Vec swing;
    Vec hilt;
    if (anim) {
        anim->getBoneChannels(anim->getTime(), "m_sword_switch", mCritter->mResource, &swing.mX, 8, 11);
        tip = Vec(getBoneSphere("m_swordtip").mCenter);
        hilt = Vec(getBoneSphere("m_gun").mCenter);
    }
    if (mNewSwing || swing.mY == 0.0f) {
        s_lastTip = tip;
        s_lastSwordHilt = hilt;
        return 0;
    }
    {
        SweepHit sweepHit;
        bool moved = false;
        if (s_lastTip.mX != tip.mX || s_lastTip.mY != tip.mY || s_lastTip.mZ != tip.mZ) {
            moved = true;
        }
        if (moved) {
            Vec end = hilt + (tip - hilt).normalized();
            bool hit = false;
            if (sweepBlade(mCritter, 0.0f, 0.125f, hilt, end, &sweepHit) ||
                sweepBlade(mCritter, 0.0f, 0.125f, s_lastTip, tip, &sweepHit) ||
                sweepBlade(mCritter, 0.0f, 0.125f, s_lastSwordHilt, tip, &sweepHit) ||
                sweepBlade(mCritter, 0.0f, 0.125f, s_lastTip, hilt, &sweepHit) ||
                sweepBlade(mCritter, 0.0f, 0.125f, s_lastSwordHilt, hilt, &sweepHit)) {
                hit = true;
            }
            if (hit) {
                if (!limbHitAlready(9, sweepHit.mThing)) {
                    LimbHit entry;
                    entry.mThing = sweepHit.mThing;
                    entry.mLimb = 9;
                    entry.mFrame = g_sim->scheduler->mFrame;
                    mLimbHits.push_back(entry);
                    ret = 1;
                    if (swordHits(in, &sweepHit)) {
                        swordHitEffect(sweepHit.mPoint);
                    } else {
                        swordMissEffect(sweepHit.mPoint);
                        hitSparks(sweepHit.mPoint);
                    }
                    sweepHit.mThing->asCritter();
                }
            } else {
                forgetLimbHits(9);
            }
        }
    }
    s_lastTip = tip;
    s_lastSwordHilt = hilt;
    return ret;
}


// 0x800AF8D8
void PlayerController::updateAttacking(PlayerInput* in)  // attacking
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 305 of 496 instructions differ (ours has 11 fewer),
    // starting before the call to getPad.
    if (in->mGuardPressed && mNextNode) {
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_L);
        mNextNode = 0;
        return;
    }
    if (mNode) {
        if (!mArmed) {
            g_sword->unsheathe();
            playCritterSound("characters/jack3/sounds/sheath_out", 0);
        }
        mArmed = 1;
        mCritter->setBlocking(1);
        swordBlade(in);
        limbAttacks(in);
        mNewSwing = 0;
        if (mNextNode && pastSwordSwitch()) {
            broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 0)), 1);
            startCombatNode(in, mNextNode);
            broadcast(5.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 0)), 1);
        } else {
            if (isAnimDone()) {
                if (in->mGuardHeld) {
                    g_rightStickHeld = 1;
                    mState = 12;
                } else {
                    mCritter->setBlocking(0);
                    mState = 0;
                }
                mNode = 0;
                mNextNode = 0;
                broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
            } else {
                pickNextNode(in);
            }
        }
    }
    Quat turn;
    Vec move;
    mCritter->mAnimPlayer->getRootMotion(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = rotateByQuat(in->mNewRotation, move);
    Vec dir = move.normalized();
    // No moving off a ledge while attacking
    SweepHit hit;
    Vec from = dir + in->mStartPosition;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) != 1) {
        move *= 0.0f;
    }
    MoverState mover;
    movePlayer(50.0f, &mover, in, move, 0);
    SweepHit ground;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec bottom = mover.mNewPosition - up;
    Vec foot = mover.mNewPosition;
    CritterController::mVelocity = mover.mNewVelocity;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * ground.mTime) + foot;
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
        float velZ = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < velZ) {
            velZ = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = velZ;
    } else {
        if (mover.mTouched) {
            float velZ = CritterController::mVelocity.mZ;
            if (mover.mHits.mPointVelocity.mZ < velZ) {
                velZ = mover.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        }
    }
    if (isLethal(&ground.mSurface)) {
        mNextNode = 0;
        mNode = 0;
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->moveToBone(0.0f, foot, 0, below, in->mNewRotation);
    }
}


float g_rungSlide = 0.0f;  // how far it has slid down to the next rung
float lbl_803BEC10 = 1.5707964f;
float lbl_803BEC14 = 0.5235988f;
float lbl_803BEC18 = 8.726646f;
float lbl_803BEC1C = 3.0f;
float lbl_803BEC20 = 6.0f;
float lbl_803BEC24 = 0.1f;
float lbl_803BEC28 = 50.0f;

// Messages for the camera on a ladder (jackmain/followcamera.cpp): 0x18 turn behind the player,
// 0x1B the pitch's limits, 0x1C how far the heading may turn
struct LadderCameraMessage {
    LadderCameraMessage(int type, int arg) : mType(type), mArg(arg) {}
    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
};
struct LadderCameraMessage2 {
    LadderCameraMessage2(int type, int arg1, float lowest, float highest, int reset) : mType(type), unk4(arg1), mLowest(lowest), mHighest(highest), mReset(reset) {}
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ float mLowest;
    /* 0x0C */ float mHighest;
    /* 0x10 */ int mReset;  // back to the camera's defaults instead
};
struct LadderCameraMessage3 {
    LadderCameraMessage3(int type, int arg1, float maxOffset, int reset) : mType(type), unk4(arg1), mMaxOffset(maxOffset), mReset(reset) {}
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ float mMaxOffset;
    /* 0x0C */ int mReset;  // no limit instead
};

// The rung above (up > 0) or below a rung
static inline void findNextRung(PlayerController* self, Thing* rung, float up,
                                      Thing*& out)
{
    SweepHit hit;
    Vec off(0.0f, 0.0f, up);
    Vec center = rung->getCenter();
    const Vec end = center + off;
    if (self->findLadder(center, end, &hit)) {
        out = hit.mThing;
    }
}

// 0x800B0098
void PlayerController::updateOnLadder(PlayerInput* in)  // on a ladder
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 452 of
    // 1035 instructions differ (ours has 16 fewer), starting before the call to
    // Sword::sheathe.
    static float lbl_803BFE64 = 25.0f * Task::mManager->mScaledFrameTime;
    int curAnim = mCritter->mAnim;
    if (!mLadder) {
        mState = 0;
        return;
    }
    if (mLadderStep == 0) {
        mTargetRung = 0;
        mRung = 0;
        if (mArmed) {
            mArmed = 0;
            g_sword->sheathe();
        }
        mLadderStep++;
    }
    if (mLadderStep == 1) {
        // Gets on
        Vec ladderPos = mLadder->getCenter();
        Vec rel = ladderPos - in->mPosition;
        Vec at(0.0f, 0.0f, 0.0f);
        Quat ladderRot = mLadder->getRotation();
        Vec off = -ladderRot.getYAxis() * 0.5f;
        at = ladderPos + off;
        at.mZ = in->mPosition.mZ;
        mTargetHeading = wrapAngle(getHeading(mLadder->getRotation()), -3.1415927f, 3.1415927f);
        Quat face = rotationFromAngles(mTargetHeading, 0.0f, 0.0f);
        SweepHit ground;
        Vec from = at;
        Vec to = at - Vec(0.0f, 0.0f, 0.1f);
        if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
            to = from + (to - from) * ground.mTime;
        }
        Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        mCritter->moveToBone(0.0f, at, 0, below, face);
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage(0x18, 0)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage2(0x1B, 0, -1.2566371f, 1.2566371f, 0)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage3(0x1C, 0, 1.2566371f, 0)));
        mLadderStep++;
    }
    if (mLadderStep == 2) {
        Thing* ladder = mLadder;
        mLadderStep = 3;
        if (0x10 & ladder->mFlags) {
            playAnim(0xBA, 2);
            mLadderStep = 8;
            mRung = mLadder;
        } else {
            if (ladder->mFlags & 0x20) {
                playAnim(0xB8, 5);
                findNextRung(this, mLadder, -1.5f, mRung);
            } else {
                findNextRung(this, ladder, 1.0f, mRung);
                playAnim(0xB4, 5);
            }
        }
    }
    if (mLadderStep == 3) {
        if (!isAnimDone()) {
            movedByAnim(in, 1);
            return;
        }
        mLadderStep++;
    }
    if (mLadderStep == 4) {
        if (in->mJumpPressed) {
            PadState* pad = getPad(g_playerPad);
            useButton(pad, PAD_B);
            mLadderStep = 7;
        }
        if (mLadderStep == 4) {
            float stickY = in->mSticks[PAD_CONTROL_STICK].mPosition.mY;
            int mode = 4;
            int anim;
            if (fabsf(stickY) > fabsf(in->mSticks[PAD_CONTROL_STICK].mPosition.mX)) {
                if (!(0.0f < stickY)) {
                    if (stickY < 0.0f) {
                mLadderStep = 5;
                anim = 0xB7;
                if (!mRung) {
                    mRung = mLadder;
                }
                findNextRung(this, mRung, -1.0f, mTargetRung);
                if (!mTargetRung) {
                    anim = 0xB9;
                    mLadderStep = 6;
                }
            }
                } else {
                mLadderStep = 5;
                anim = 0xB3;
                if (!mRung) {
                    mRung = mLadder;
                }
                findNextRung(this, mRung, 1.0f, mTargetRung);
                if (!mTargetRung) {
                    anim = 0xB5;
                    mLadderStep = 6;
                }
            }
            } else {
                mode = 2;
                anim = 0xB6;
            }
            playAnim(anim, mode);
        }
    }
    if (mLadderStep == 5) {
        if (!isAnimDone()) {
            // Hangs between the two rungs
            Vec curAnim = mTargetRung->getCenter();
            Vec rungPos = mRung->getCenter();
            Quat rot = rotationFromAngles(in->mHeading, 0.0f, 0.0f);
            Vec off = -rot.getYAxis() * 0.5f;
            Vec fromPos = curAnim + off;
            Vec toPos = off + rungPos;
            float progress = mCritter->mAnimPlayer->getProgress();
            Vec pos = toPos * (1.0f - progress) + fromPos * progress;
            Vec below = pos - Vec(0.0f, 0.0f, g_playerHeight);
            Critter* critter = mCritter;
            critter->moveToBone(0.0f, pos, 0, below, critter->getRotation());
        } else {
            mLadderStep = 4;
            if (mTargetRung) {
                mRung = mTargetRung;
                mTargetRung = 0;
            }
        }
    }
    if (mLadderStep == 6) {
        if (!isAnimDone()) {
            movedByAnim(in, 1);
        } else {
            mState = 1;
            mLadderStep = 0;
            mLadder = 0;
            mTargetRung = 0;
            mRung = 0;
        }
    }
    if ((unsigned int)(mLadderStep - 7) < 2) {
        // Slides down
        if (curAnim != 0xBA) {
            playAnim(0xBA, 2);
        }
        if (0.5f < in->mSticks[PAD_CONTROL_STICK].mPosition.mX) {
            mLadderStep = 8;
        }
        if (1.0f <= g_rungSlide) {
            mRung = mTargetRung;
            mTargetRung = 0;
            g_rungSlide = 0.0f;
            if (mLadderStep == 8) {
                mLadderStep = 4;
                return;
            }
        }
        if (!mTargetRung) {
            findNextRung(this, mRung, -1.0f, mTargetRung);
            if (!mTargetRung) {
                playAnim(0xB9, 4);
                mLadderStep = 6;
                return;
            }
        }
        float rate = 8.0f;
        if (mLadderStep == 7) {
            rate = 16.0f;
        }
        g_rungSlide = clampValue(in->mFrameTime * rate + g_rungSlide, 0.0f, 1.0f);
        // Hangs between the two rungs
        Vec curAnim = mTargetRung->getCenter();
        Vec rungPos = mRung->getCenter();
        Quat rot = rotationFromAngles(in->mHeading, 0.0f, 0.0f);
        Vec off = -rot.getYAxis() * 0.5f;
        Vec fromPos = curAnim + off;
        Vec toPos = off + rungPos;
        Vec pos = toPos * (1.0f - g_rungSlide) + fromPos * g_rungSlide;
        Vec below = pos - Vec(0.0f, 0.0f, g_playerHeight);
        Critter* critter = mCritter;
        critter->moveToBone(0.0f, pos, 0, below, critter->getRotation());
    }
}


// 0x800B10C4
int PlayerController::startRoll(PlayerInput* in)  // starts a roll
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 63 of 135 instructions differ
    // (ours has 3 more), starting before the call to getPad.
    int result = 0;
    if (in->mRoll) {
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_UNUSED);
        mState = 11;
        mLockedRotation = in->mNewRotation;
        mRollVelocity = in->mMoveDirection * in->mSpecies->mRunSpeed;
        Vec along = mRollVelocity - mGroundNormal * (dotProduct(mRollVelocity, mGroundNormal) / dotProduct(mGroundNormal, mGroundNormal));
        scaleToLength(along, fastSqrt(mRollVelocity.lengthSquared()));
        mRollVelocity = along;
        playAnim(0x51, 4);
        result = 1;
    }
    return result;
}

// 0x800B12D4
void PlayerController::updateRolling(PlayerInput* in)  // rolling
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x20 bytes smaller; 137 of 211 instructions differ
    // (ours has 2 fewer), starting before the call to __15Struct_80099B2C.
    mCollisionHeight = 0.5f;
    MoverState mover;
    movePlayer(50.0f, &mover, in, mRollVelocity, 0);
    CritterController::mVelocity = mover.mNewVelocity;
    SweepHit ground;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec foot = mover.mNewPosition;
    Vec bottom = mover.mNewPosition - up;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * ground.mTime) + foot;
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
        float velZ = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < velZ) {
            velZ = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = velZ;
    } else {
        if (mover.mTouched) {
            float velZ = CritterController::mVelocity.mZ;
            if (mover.mHits.mPointVelocity.mZ < velZ) {
                velZ = mover.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        }
    }
    Vec at = bottom;
    Vec below = at - Vec(0.0f, 0.0f, mCollisionHeight);
    in->mCritter->moveToBone(0.0f, at, 0, below, mLockedRotation);
    if (mover.mGround) {
        groundAfterMove(in, &mover);
    } else {
        setGround(in, &ground);
    }
    if (0.7f < mCritter->mAnimPlayer->getProgress()) {
        mState = 0;
        mCollisionHeight = 1.0f;
    }
}

// 0x800B1620
void PlayerController::updateKnockedBack(PlayerInput* in)  // knocked back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; 257 of 369 instructions differ
    // (ours has 9 fewer), starting before the call to AnimPlayer::getRootMotion.
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->getRootMotion(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = rotateByQuat(in->mNewRotation, move);
    Vec dir = move.normalized();
    // No moving off a ledge
    SweepHit hit;
    Vec from = dir + in->mStartPosition;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) != 1) {
        move *= 0.0f;
    }
    MoverState mover;
    movePlayer(50.0f, &mover, in, move, 0);
    SweepHit ground;
    Vec up(0.0f, 0.0f, 0.1f);
    CritterController::mVelocity = mover.mNewVelocity;
    Vec bottom = mover.mNewPosition - up;
    Vec foot = mover.mNewPosition;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * ground.mTime) + foot;
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
        float velZ = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < velZ) {
            velZ = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = velZ;
    } else {
        if (mover.mTouched) {
            float velZ = CritterController::mVelocity.mZ;
            if (mover.mHits.mPointVelocity.mZ < velZ) {
                velZ = mover.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        }
    }
    Critter* critter;
    if (isLethal(&ground.mSurface)) {
        mNode = 0;
        mNextNode = 0;
        in->mCritter->setHealth(0);
        critter = in->mCritter;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->moveToBone(0.0f, foot, 0, below, in->mOrientation);
        critter = in->mCritter;
        if (0 < critter->mHealth || mState == 4) {
            int prevState = mPrevState;
            if (prevState != 1 && prevState != 23) {
                if (!isAnimDone()) {
                    return;
                }
                prevState = in->mGuardHeld;
                if (prevState) {
                    mGuardFrames = 0;
                    playAnim(0x53, 2);
                    prevState = 12;
                }
            }
            mState = prevState;
            return;
        }
    }
    critter->playAnim(99, 4);
    mState = 4;
}

// 0x800B1BE4
void PlayerController::updateInAir(PlayerInput* in)  // in the air
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 344 of 669 instructions differ
    // (ours has 1 more), starting before the call to powf.
    Vec vel = CritterController::mVelocity;
    Critter* critter = mCritter;
    bool lifted = false;
    float speed = in->mMoveAmount * critter->mSpecies->mRunSpeed;
    float wantX = in->mMoveDirection.mX * speed;
    float wantY = in->mMoveDirection.mY * speed;
    float gravity = 50.0f - vel.mZ * 0.025f;
    Vec want(wantX, wantY, vel.mZ);
    Vec wantVel;
    if (in->mGround.mFlags & 8) {
        // An updraft
        want = in->mGround.mSpeed + (want * 0.1f);
        if (in->mGround.mSpeed.mZ != 0.0f) {
            gravity = 0.0f;
            lifted = true;
        } else {
            want.mZ = vel.mZ;
        }
        float damp = powf(0.3f, in->mFrameTime);
        wantVel = want + (vel - want) * damp;
    } else {
        float damp = powf(0.05f, in->mFrameTime);
        wantVel = want + (vel - want) * damp;
    }
    if (in->mGliding) {
        // Gliding
        if (wantVel.mZ < 0.0f) {
            wantVel.mZ = 0.0f;
        }
        if (in->mJumpPressed) {
            PadState* pad = getPad(g_playerPad);
            useButton(pad, PAD_B);
            wantVel.mX = in->mMoveDirection.mX * speed * 0.5f + wantVel.mX;
            wantVel.mY = in->mMoveDirection.mY * speed * 0.5f + wantVel.mY;
            wantVel.mZ = wantVel.mZ + 20.0f;
            playAnim(0xA1, 4);
            playCritterSound("fx/sound/player/flap", 0);
        }
    }
    int anim = mCritter->mAnim;
    if (anim == 0x48) {
        wantVel.mZ = -100.0f;
    }
    CritterController::mVelocity = wantVel;
    MoverState mover;
    movePlayer(gravity, &mover, in, CritterController::mVelocity, 1);
    CritterController::mVelocity = mover.mNewVelocity;
    if (mDiveAttack && anim == 0x48) {
        // The dive attack hits what is under it
        Vec down = Vec(0.0f, 0.0f, -1.0f) * (-CritterController::mVelocity.mZ * 4.0f + critter->getRadius());
        SweepHit hit;
        Vec center = critter->getCenter();
        Vec to = critter->getCenter() + down;
        if (sweepTree((BoxTree*)g_sim->things, mCritter, center, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) &&
            hit.mThing->isPlatform()) {
            hit.mThing->handleMessage(tempPtr(SimpleHitMessage(3, (Critter*)hit.mThing, hit.mPoint)));
        }
    }
    Quat rot = in->mNewRotation;
    if (!(mState & 0x100) && anim != 0x61) {
        if ((unsigned int)(anim - 0x4B) < 2) {
            swordBlade(in);
        } else if (anim == 0xDB || anim == 0xBE || anim == 0x48) {
        } else if (anim == 0x47) {
            CritterController::mVelocity.mX = 0.0f;
            CritterController::mVelocity.mY = 0.0f;
            mover.mNewVelocity = CritterController::mVelocity;
            if (isAnimDone()) {
                playAnim(0x48, 3);
            }
        } else if (anim == 0xBD) {
            if (isAnimDone()) {
                playAnim(0xBE, 2);
            }
        } else if (anim == 0x60) {
            if (isAnimDone()) {
                playAnim(0x5F, 4);
            }
            if (0.75f <= critter->mAnimPlayer->getProgress() && mDiveAttack) {
                // The dive attack
                if (!mArmed) {
                    g_sword->unsheathe();
                    mArmed = 1;
                }
                playAnim(0x47, 5);
                setAnimSpeed(2.0f);
                playCritterSound("characters/jack3/sounds/djump_attack_begin", 0);
                Vec drop(0.0f, 0.0f, -1.0f * 20.0f);
                SweepHit hit;
                Vec to = critter->mPosition + drop;
                if (sweepTree((BoxTree*)g_sim->things, mCritter, critter->mPosition, to, 0.0f, g_shockWaveRadius, g_shockWaveRadius, 0x10, &hit)) {
                    broadcast(g_shockWaveRadius, hit.mPoint, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                }
                CritterController::mVelocity.mY = 0.0f;
                CritterController::mVelocity.mX = 0.0f;
                CritterController::mVelocity.mZ = fastSqrt(g_jumpHeight * 4.0f * 50.0f);
                mover.mNewVelocity = CritterController::mVelocity;
            }
        } else if (lifted) {
            playAnim(0x62, 2);
        } else if ((unsigned int)(anim - 0x58) <= 4) {
            if (isAnimDone()) {
                playAnim(0x61, 2);
            }
        } else if (0.0f < CritterController::mVelocity.mZ) {
            if ((unsigned int)(anim - 0x5D) >= 2) {
                playAnim(0x5D, 4);
            }
        } else if (mInJump && 0.0f > CritterController::mVelocity.mZ && mCanDoubleJump) {
            // The double jump
            mCanDoubleJump = 0;
            mDoubleJumped = 1;
            playAnim(0x60, 4);
            CritterController::mVelocity.mZ = fastSqrt((g_jumpHeight + g_jumpHeight) * 50.0f);
            mover.mNewVelocity = CritterController::mVelocity;
        } else {
            playAnim(0x5F, 2);
        }
    }
    CritterController::mVelocity = mover.mNewVelocity;
    Vec below = mover.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight);
    mFallDistance += in->mPosition.mZ - mover.mNewPosition.mZ;
    if (mState & 0x100) {
        mCritter->move(mover.mNewPosition - mover.mPosition);
    } else {
        mCritter->moveToBone(0.0f, mover.mNewPosition, 0, below, rot);
    }
    findGround(in, &mover, &mover.mHits);
    groundAfterMove(in, &mover);
}

float g_slideSpeed = 2.0f;  // how fast it slides

// 0x800B2654
void PlayerController::updateSliding(PlayerInput* in)  // sliding down a slope
{
    // NON-MATCHING: 80 of 182 instructions differ (ours has 2 more), starting before the call to
    // getAnimSpeed.
    float fall = in->mFrameTime * 50.0f;
    mState = 2;  // (unused)
    Vec delta = CritterController::mVelocity - in->mVelocity;
    float slide = in->mFrameTime * g_slideSpeed * in->mMoveAmount;
    Vec up;
    Vec push;
    Quat rot;
    push = CritterController::mVelocity + in->mMoveDirection * slide + downVec() * fall;
    up = upVec();
    int anim;
    float speed = 1.0f;
    if (in->mSticks[PAD_CONTROL_STICK].mAmount != 0.0f) {
        anim = 0x28;
        speed = getAnimSpeed(in->mMoveAmount * mCritter->mSpecies->mRunSpeed, 0x28);
    } else {
        anim = 1;
    }
    rot = in->mNewRotation;
    if (in->mJumpHeld && in->mGliding) {
        push.mZ = 30.0f;
    }
    MoverState mover;
    movePlayer(50.0f, &mover, in, push, 0);
    CritterController::mVelocity = mover.mNewVelocity;
    playAnim(anim, 2);
    setAnimSpeed(speed);
    mCritter->moveToBone(0.0f, mover.mNewPosition, 0, mover.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight), rot);
    findGround(in, &mover, &mover.mHits);
    groundAfterMove(in, &mover);
}

// 0x800BE350
void PlayerController::fn_800BE350()
{
    if (mDoubleJumped) {
        return;
    }
    mCanDoubleJump = 1;
}

// 0x800BE368
void reloadFromStart()  // loads the game again
{
    reloadGame(g_slotChosen, g_gameArgs.mStartSpot);
}

// 0x800BE394
void PlayerController::forgetGround()  // forgets what it stands on
{
    mSurface = SurfaceInfo();
    mGround = 0;
}

// 0x800BE458
void PlayerController::groundAfterMove(PlayerInput* in, MoverState* state)  // what it stands on after a move
{
    Thing* thing = state->mWallHit.mThing;
    if (thing && thing != state->mHits.mThing) {
        sendContact(thing, state->mWallHit.mPoint, (int)&state->mWallHit.mSurface);
    }
    // (a compiled-out use of these two tests; the dead stores stand in for it)
    if (state->mCeilingHit.mThing && state->mHits.mThing) {
        thing = 0;
    } else {
        thing = state->mCeilingHit.mThing;
    }
    setGround(in, &state->mHits);
}


// A camera shake (type 0x17: how long, how hard)
struct ShakeMessage {
    ShakeMessage(int type, int arg, int frames, float amount) : mType(type), unk4(arg), mFrames(frames), mAmount(amount) {}
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float mAmount;
};

// 0x800B2924
void PlayerController::land(PlayerInput* in, MoverState* mover)  // lands
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 233 of 620 instructions differ, starting before the
    // call to getSpeciesHealth.
    Vec pos = mover->mNewPosition;
    Vec below = pos - Vec(0.0f, 0.0f, g_playerHeight);
    Species* species = in->mCritter->mSpecies;
    float fell = mFallDistance;
    float low = species->mFallDamageBegin;
    float high = species->mFallDamageEnd;
    float boost = g_pMissionTracker->m_healthBoost[g_pMissionTracker->m_healthLevel] * 5.0f;
    mFallDistance = 0.0f;
    float frac = (fell - low) / ((boost + high) - low);
    if (0.0f <= frac) {
        // A fall that hurts
        int maxHealth = getSpeciesHealth(in->mCritter->mSpecies);
        in->mCritter->takeDamage((int)((float)maxHealth * g_pMissionTracker->m_healthBoost[g_pMissionTracker->m_healthLevel] *
                                     (frac > 0.0f ? (frac < 1.0 ? frac : 1.0f) : 0.0f) * 0.125));
        in->mCritter->mFlashTime = 60;
        if (((Critter*)g_sim->playerCritter)->mHealth < 1) {
            playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
            ((Critter*)g_sim->playerCritter)->playAnim(99, 4);
            mState = 13;
            return;
        }
        playCritterSound("characters/jack3/sounds/damage_01", 0);
    }
    CritterController::mVelocity = mover->mHits.mPointVelocity;
    in->mCritter->moveToBone(0.0f, mover->mNewPosition, 0, below, in->mNewRotation);
    int anim = mCritter->mAnim;
    if (anim == 0x4B || anim == 0x4C) {
        in->mCritter->playAnim(0xB0, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
        broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
    } else if (anim == 0xDB) {
        in->mCritter->playAnim(0xDC, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    } else if (anim == 0x48) {
        in->mCritter->playAnim(0x49, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
        broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
        mState = 10;
        if (mDiveAttack) {
            // The dive attack lands: a shock wave
            Vec pos = mCritter->mPosition;
            const char* effectName = "characters/jack3/fx/fx_dj_attack1";
            SweepHit hit;
            Vec from = pos + Vec(0.0f, 0.0f, g_playerHeight + 0.0f);
            Vec to = pos - Vec(0.0f, 0.0f, g_playerHeight);
            if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
                effectName = "fx/fx_splash";
            }
            if (effectName) {
                Vec at = mover->mNewPosition;
                at.mZ -= in->mCritter->getRadius() * in->mCritter->mSpecies->mCollisionAspectRatio;
                Mat matrix;
                makeTranslation(matrix, at);
                EffectHandle effect;
                CellId id = getThingCell(mCritter);
                CellList cells;
                if (id.isValid()) {
                    cells.pushBack(id);
                }
                effect.startNamedSim(effectName, &cells, 0, 0, &matrix, -1);
            }
            shockWave(g_shockWaveRadius * 0.1f, g_shockWaveHeight, g_shockWaveKnockback, in->mCritter, g_doubleJumpAttackDamage);
            shockWave(g_shockWaveRadius, g_shockWaveHeight, g_shockWaveKnockback, in->mCritter, 0);
            broadcast(g_shockWaveRadius + g_shockWaveRadius, mCritter->getCenter(), tempPtr(CameraMessage(0x1E, 0, 1)), 1);
            g_hitRumbleFrames = g_hitRumbleFrames < 60 ? 60 : g_hitRumbleFrames;
            ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x17, 0, 30, 0.5f)));
            return;
        }
    } else if (anim == 0xBE) {
        in->mCritter->playAnim(0xBF, 4);
    } else if (in->mMoveAmount != 0.0f) {
        // Lands running
        Vec vel = in->mMoveDirection * (in->mMoveAmount * (in->mSpecies->mRunSpeed + mSpeedBonus));
        Vec push = vel - mGroundNormal * (dotProduct(vel, mGroundNormal) / dotProduct(mGroundNormal, mGroundNormal));
        scaleToLength(push, fastSqrt(vel.lengthSquared()));
        int nextAnim = 0x2E;
        float speed = fastSqrt(push.mX * push.mX + push.mY * push.mY);
        if (speed < in->mSpecies->mWalkSpeed) {
            nextAnim = 0x2D;
        }
        playAnim(nextAnim, 4);
        in->mCritter->mAnimPlayer->setSpeed(getAnimSpeed(speed, nextAnim));
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    } else {
        in->mCritter->playAnim(0x2C, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    }
    mState = 0;
    if (isSand(&mover->mGroundSurface)) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
    } else if (isGrass(&mover->mGroundSurface)) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
    } else {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
    }
    unsigned int frames = (unsigned int)(g_jumpRumbleDuration * 60.0f);
    g_jumpRumbleFrames = g_jumpRumbleFrames < frames ? frames : g_jumpRumbleFrames;
    mInJump = 0;
    mDoubleJumped = 0;
    mDiveAttack = 0;
}

// 0x800B32D4
void PlayerController::setGround(PlayerInput* in, SweepHit* ground)  // what it stands on
{
    // NON-MATCHING: 19 of 154 instructions differ (ours has 1 more), starting before the call to
    // MovementController::sendContact.
    if (!ground->mThing) {
        mSurface = SurfaceInfo();
        mGround = 0;
        return;
    }
    sendContact(ground->mThing, ground->mPoint, (int)&ground->mSurface);
    mGround = ground->mThing;
    mGroundPoint = ground->mPoint;
    mGroundLocal = mGround.get()->worldToLocal(ground->mPoint);
    mGroundRotation = mGround.get()->getRotation();
    mSurface = ground->mSurface;
}

// 0x800B3538
void PlayerController::padIdleTime()  // how long the pad has been left alone
{
    PadState* pad = getPad(g_playerPad);
    if (pad->isDown(PAD_B) || pad->isDown(PAD_L) || pad->isDown(PAD_A) || pad->isDown(PAD_X) ||
        pad->isDown(PAD_UNUSED) || pad->isDown(PAD_R) || pad->isDown(PAD_R) ||
        fastSqrt(pad->mAxes[PAD_CONTROL_STICK].mX * pad->mAxes[PAD_CONTROL_STICK].mX + pad->mAxes[PAD_CONTROL_STICK].mY * pad->mAxes[PAD_CONTROL_STICK].mY) != 0.0f) {
        mIdleTime = 0.0f;
    } else {
        mIdleTime = mIdleTime + Task::mManager->mScaledFrameTime;
    }
}

// Freezes the game for a few frames when a hit lands
// The globals the static initializer builds, in its order
SettingHandle g_controlType("control type", 0, 0, 2, 0);
SharedVarHandle g_swordHandle("sword_handle", 0.0f);
SharedVarHandle g_sakaiMode("sakai_mode", 0.0f);
SettingHandle g_disableGuardTimer("control/disableGuardTimer", 0, 0, 2, 0);
SettingHandle g_freezeFrame("control/freezeFrame", 1, 0, 2, 0);
SettingHandle g_freezeFrameTweak("control/freezeFrameTweak", 5, 0, 0x3D, 0);
SettingHandle g_noPassiveReticle("control/noPassiveReticle", 0, 0, 2, 0);
SettingHandle g_renderHitzones("render/hitzones", 0, 0, 2, 0);
SettingHandle g_renderCombatStuff("render/combatstuff", 0, 0, 2, 0);
float g_hurtingFallSpeed = fastSqrt(250.0f);
EffectHandle lbl_802D3A18;
SharedVarHandle g_padJumpButton("PadJumpButton", 0.0f);
SharedVarHandle g_padAttack1Button("PadAttack1Button", 0.0f);
SharedVarHandle g_padAttack2Button("PadAttack2Button", 0.0f);
SharedVarHandle g_padGuardButton("PadGuardButton", 0.0f);
SharedVarHandle g_padFirstPersonButton("PadFirstPersonButton", 0.0f);
SharedVarHandle g_padVengeanceButton("PadVengeanceButton", 0.0f);
SharedVarHandle g_padStick1X("PadStick1X", 0.0f);
SharedVarHandle g_padStick1Y("PadStick1Y", 0.0f);

class HitFreeze : public Task {
public:
    HitFreeze() : Task(getTaskManager(), 7) {}
    virtual ~HitFreeze();
    virtual void update();

    /* 0x18 */ int mOn;
    /* 0x1C */ float mGameSpeed;  // the speeds to put back
    /* 0x20 */ float mDifficultySpeed;
    /* 0x24 */ int mFramesLeft;
};

HitFreeze g_hitFreeze;

// 0x800B3628
int PlayerController::freezeOnHit()  // a hit landed: freezes the game
{
    int arg = mHitLanded;
    if (arg == 1 && (mHitLanded = 0, g_freezeFrame.getValue())) {
        g_hitFreeze.mFramesLeft = g_freezeFrameTweak.getValue();
        g_hitFreeze.mOn = arg;
        if (!g_hitFreeze.isScheduled()) {
            g_hitFreeze.mGameSpeed = getGameSpeed();
            g_hitFreeze.mDifficultySpeed = getDifficultySpeed();
            setGameSpeed(0.0f);
            setDifficultySpeed(0.0f);
            TaskManager* manager = g_hitFreeze.getManager();
            g_hitFreeze.mFrame = manager->mFrame + 1;
            g_hitFreeze.linkBefore(&manager->mFrameLists[g_hitFreeze.mFrame & 63]);
        }
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x17, 0, 2, 0.0625f)));
        return 1;
    }
    int result = 1;
    if (!g_hitFreeze.mOn) {
        result = 0;
    }
    return result;
}

// 0x800B376C
void PlayerController::update()  // update
{
    // NON-MATCHING: 131 of 262 instructions differ (ours has 13 fewer), starting before the call to
    // __15Struct_800A4FAC.
    padIdleTime();
    if (300.0f < mIdleTime && mHatEffect.isEmpty() && g_jackArmor->mArmorType == -1) {
        mState = 24;
    }
    int was = mState;
    PlayerInput in;
    if (mState == 23) {
        in.mNoControl = 1;
    }
    readInput(&in);
    if (in.mNoControl) {
        g_aiPauseFlags |= 1;
    } else {
        g_aiPauseFlags &= ~1;
    }
    scheduleNextFrame(this);
    mCritter->mAnimPlayer->updateChannelTimes();
    if (g_renderHitzones.getValue()) {
        // Shows the sword and the limbs
        Vec tip = getBoneSphere("m_swordtip").mCenter;
        Vec hilt = getBoneSphere("m_gun").mCenter;
        BoneSphere rToe = getBoneSphere((g_playerBoneNames[1]));
        BoneSphere lToe = getBoneSphere(g_playerBoneNames[0]);
        BoneSphere rHand = getBoneSphere(g_playerBoneNames[3]);
        BoneSphere lHand = getBoneSphere(g_playerBoneNames[2]);
        Vec dir = (tip - hilt).normalized();
        queueSphere(0.125f, hilt, g_greenF);
        queueSphere(0.125f, hilt + dir, g_greenF);
        queueSphere(rToe.mRadius, Vec(rToe.mCenter), g_yellowF);
        queueSphere(lToe.mRadius, lToe.mCenter, g_yellowF);
        queueSphere(rHand.mRadius, rHand.mCenter, g_yellowF);
        queueSphere(lHand.mRadius, lHand.mCenter, g_yellowF);
    }
    mProgress = mCritter->mAnimPlayer->getProgress();
    updateState(&in);
    mPrevProgress = mCritter->mAnimPlayer->getProgress();
    touchSurroundings();
    waterLoopSound(&in);
    mPrevState = was;
    float time = 0.0f;
    if (mState == was) {
        time = Task::mManager->mScaledFrameTime + mStateTime;
    }
    mStateTime = time;
    mLevelTime += Task::mManager->mScaledFrameTime;
    mCritter->mInvulnerable = 0 < mCritter->mFlashTime;
}

// A character's position, by value: the copy is filled frame-relative with its address passed
// straight on, where a `Vec(c->unk7C)` temporary at the frame base goes through the copy
// constructor's `this` register
static inline Vec positionOf(const Critter* critter)
{
    return critter->mPosition;
}

// 0x800B3B84
void PlayerController::touchSurroundings()  // touches what it stands in
{
    Vec pos = positionOf(mCritter);
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, pos, pos, 0.0f, 1.5f, 1.5f, 0x80, &hit)) {
        hit.mThing->handleMessage(tempPtr(ContactMessage(mCritter, pos, &hit.mSurface)));
    }
}

// 0x800B3C94
void PlayerController::updateCarried(PlayerInput* in)  // carried
{
    MoverState state;
    movePlayer(50.0f, &state, in, Vec(0.0f, 0.0f, 0.0f), 0);
    CritterController::mVelocity = state.mNewVelocity;
    in->mCritter->move(state.mNewPosition - state.mPosition);
    groundAfterMove(in, &state);
}

int g_lookingForPole = 0;

// 0x800B3DA8
int PlayerController::grabPole(PlayerInput* in)  // grabs a pole
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes larger; 59 of 193 instructions differ,
    // starting before the call to getYAxis.
    if (in->mAttack1Pressed) {
        SweepHit hit;
        g_lookingForPole = 1;
        Vec from = Vec(mCritter->mPosition) - in->mNewRotation.getYAxis() * 0.5f;
        Vec to = Vec(mCritter->mPosition) + in->mNewRotation.getYAxis() * 0.5f;
        if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 1.0f, 1.0f, 0x20, &hit) &&
            hit.mThing && !hit.mThing->asCritter() && (hit.mThing->mFlags & 0x80)) {
            Vec pos(hit.mThing->getCenter().mX, hit.mThing->getCenter().mY, mCritter->getCenter().mZ);
            mCritter->moveTo(0.0f, pos, hit.mThing->getRotation());
            mTargetHeading = getHeading(hit.mThing->getRotation());
            playAnim(0xDD, 4);
            mState = 20;
            return 1;
        }
        g_lookingForPole = 0;
    }
    return 0;
}

// 0x800BE4D4
void PlayerController::waterLoopSound(PlayerInput* in)  // in water: the looped sound
{
    if (in->mWaterHeight != 0.0f) {
        if (mInWater != 1) {
        mInWater = 1;
    }
    } else {
        if (mInWater) {
            mInWater = 0;
            loopSound(0);
        }
    }
}


// A bone of an animation player (its matrix and whether it is overridden)
void reloadGame(int slot, const char* spot);  // loads the game again
extern int g_godMode;  // jackmain/debugmenu.cpp
extern int g_slotChosen;  // the save slot (jackmain/frontend.cpp)
extern Vec4 g_whiteF;  // colours
extern Vec4 g_blackF;

int g_swordTrailOn = 0;  // the sword's trail is on
int g_fadingOut = 0;
int g_swordSwitched = 0;
int g_hatWeavingStep = 0;

// Scales a bone's first three rows
static inline void scaleBoneRows(Mat& matrix, float scale)
{
    matrix.mValues[0][0] *= scale;
    matrix.mValues[0][1] *= scale;
    matrix.mValues[0][2] = matrix.mValues[0][2] * scale;
    matrix.mValues[0][3] *= scale;
    matrix.mValues[1][0] *= scale;
    matrix.mValues[1][1] *= scale;
    matrix.mValues[1][2] *= scale;
    matrix.mValues[1][3] *= scale;
    matrix.mValues[2][0] *= scale;
    matrix.mValues[2][1] *= scale;
    matrix.mValues[2][2] *= scale;
    matrix.mValues[2][3] *= scale;
}

// An effect on the character, in its cell
static inline void startEffectOnCritter(PlayerController* self, EffectHandle& effect, const char* name, const Mat* matrix)
{
    CellList cells;
    const CellId id = getThingCell(self->mCritter);
    if (id.isValid()) {
        cells.pushBack(id);
    }
    EffectHost* parent = 0;
    if (self->mCritter) {
        parent = self->mCritter;
    }
    effect.startNamedSim(name, &cells, 0, parent, matrix, -1);
}

// A colour scaled
static inline Vec4 scaleColor(const Vec4& color, float scale)
{
    return Vec4(scale * color.mX, color.mY * scale, color.mZ * scale, color.mW * scale);
}

// 0x800B40AC
void PlayerController::updateState(PlayerInput* in)  // the states
{
    // NON-MATCHING: the original inlines the reticle's setters; its stack frame is 0x18 bytes
    // larger and an if/else is laid out the other way round (579 of 2276 instructions differ).
    Critter* critter = mCritter;
    // Mad Jack
    if (!mMadJack) {
        void* body;
        if (g_jackGoneMad && (body = findBodyResource("characters/madjack_body", 0))) {
            float factor = 0.75f;
            g_sim->fader->fn_v01(0.0f, Vec4(scaleColor(g_redF, factor)));
            g_sim->fader->fn_v00(2.0f, Vec4(scaleColor(g_redF, factor)));
            loadShirtless();
            mCritter->setModel(body);
            g_jackArmor->hideBones();
            mMadJack = 1;
        }
    } else {
        void* body;
        if (!g_jackGoneMad && (body = findBodyResource("characters/jack3", 0))) {
            g_sim->fader->fn_v01(0.0f, g_whiteF);
            g_sim->fader->fn_v00(2.0f, g_whiteF);
            loadShirtless();
            mCritter->setModel(body);
            g_jackArmor->hideBones();
            mMadJack = 0;
        }
    }
    if (mState != 20 && !mKeyEffect.isEmpty()) {
        mKeyEffect.stop(0);
        mKeyEffect.release();
    }
    if (mAimingBow) {
        mState = 18;
    }
    // The reticle
    int frames;
    if (mState == 18) {
        if (g_noPassiveReticle.getValue()) {
            g_reticle->mHidden = 0;
        }
        g_reticle->setMode(0);
        g_reticle->setAngles(0.19634955f, 0.19634955f);
        g_reticle->setRadius(50.0f);
        frames = 15;
    } else {
        if (g_noPassiveReticle.getValue()) {
            g_reticle->mHidden = 1;
        }
        g_reticle->setMode(0);
        g_reticle->setAngles(3.1415927f, 0.7853982f);
        g_reticle->setRadius(25.0f);
        frames = 30;
    }
    g_reticle->mLookInterval = frames;
    g_reticle->mHeading = rotationFromAngles(in->mNewHeading, in->mPitch, 0.0f);
    // A fall that is too long kills it
    if (in->mTurnSlowly && !in->mGliding) {
        mFallTime += in->mFrameTime;
        if (mFallTime > g_maxFallDuration && critter->mHealth) {
            critter->handleMessage(tempPtr(LadderCameraMessage(0x2F, 0)));
        }
    } else {
        mFallTime = 0.0f;
    }
    mVengeanceDecay += 0.016666668f;
    if (mVengeanceDecay >= g_vengeanceDecayTime) {
        mVengeanceDecay = 0.0f;
        mVengeanceHits--;
        if (mVengeanceHits < 0) {
            mVengeanceHits = 0;
        }
    }
    // Shirtless when hurt
    if (g_jackArmor->mArmorType == -1) {
        if (mCritter->mHealth < 50) {
            if (!mShirtless && mShirtlessModel) {
                mCritter->setModel(mShirtlessModel);
                mShirtless = 1;
            }
        } else if (mShirtless) {
            putShirtOn();
            mShirtless = 0;
        }
    }
    if (!freezeOnHit()) {
        if (continueVengeance(in)) {
            startVengeance();
        } else {
            endVengeance();
        }
        if (canStartVengeance(in)) {
            startSakai();
            if (!g_godMode && !g_pMissionTracker->m_permaZen) {
                mCritter->addHonor(-((float)mCritter->mSpecies->mMaxHonor / g_maxVengeanceTime) * 0.016666668f *
                                   g_pMissionTracker->m_zenCost[g_pMissionTracker->m_zenLevel]);
            }
        } else {
            endSakai();
        }
    }
    // The d-pad picks a sword
    if (in->mDPad == 1) {
        for (int i = 1; i < 6; i++) {
            int factor;
            if (g_sword && ((factor = (g_sword->mElement + i) % 5) == 0 || 0 < g_pMissionTracker->m_swordLevels[factor])) {
                g_sword->pickElement(factor);
                break;
            }
        }
    } else if (in->mDPad == -1) {
        for (int i = 1; i < 6; i++) {
            int factor;
            if (g_sword &&
                ((factor = (g_sword->mElement - (i - 5)) % 5) == 0 || 0 < g_pMissionTracker->m_swordLevels[factor])) {
                g_sword->pickElement(factor);
                break;
            }
        }
    }
    if (mCritter->mHonor == 0.0 && g_sword) {
        g_sword->pickElement(0);
    }
    // Riding what it stands on
    Thing* ground = mGround.get();
    if (ground && ground->mFlags & 0x20000000) {
        Vec old = mGroundPoint;
        mGroundPoint = ground->localToWorld(mGroundLocal);
        in->mGroundMove = mGroundPoint - old;
        in->mVelocity = ground->getPointVelocity(mGroundPoint) * (ground->Task::mManager->mScaledFrameTime / in->mFrameTime);
        in->mPosition += in->mGroundMove;
        if (mHadGround) {
            CritterController::mVelocity += (in->mVelocity - mGroundVelocity);
        }
        mGroundVelocity = in->mVelocity;
        mHadGround = 1;
    } else {
        in->mGroundMove.mX = 0.0f;
        in->mGroundMove.mY = 0.0f;
        in->mGroundMove.mZ = 0.0f;
        in->mVelocity.set(0.0f, 0.0f, 0.0f);
        mHadGround = 0;
    }
    if (placeAtStart()) {
        return;
    }
    if ((mState & 0x100) && (isAnimDone() || mStateTime >= mStateTimeLimit)) {
        mState &= ~0x100;
        mStateTimeLimit = 3.4028235e+38f;
    }
    // The sword's trail
    BoneSphere tip = getBoneSphere("m_swordtip");
    AnimPlayer* anim = mCritter->mAnimPlayer;
    bool stop;
    if (!g_swordTrailOn) {
        stop = !mArmed;
        if (mArmed && tip.mRadius != 0.0f) {
            g_sword->startTrail();
            g_swordTrailOn = 1;
        }
    } else {
        stop = !mArmed || tip.mRadius == 0.0f;
    }
    if (stop) {
        if (mState != 7 && mNode) {
            mNode = 0;
            mNextNode = 0;
        }
        g_sword->hideTrail();
        g_swordTrailOn = 0;
    }
    if (mArmed && 10.0f < mIdleTime && mState != 16) {
        playAnim(0xB1, 4);
        mState = 16;
    }
    updateWater(in);
    if (mState != 6) {
        mLadderStep = 0;
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage2(0x1B, 0, 0.0f, 0.0f, 1)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage3(0x1C, 0, 0.0f, 1)));
    }
    for (;;) {
        switch (mState) {
        case 4:  // dying
            movedByAnim(in, 0);
            if (!isAnimDone()) {
                return;
            }
            mState = 5;
            return;
        case 5:  // dead: fades out and loads again
            if (!g_fadingOut) {
                g_sim->fader->fn_v01(0.25f, g_blackF);
                g_fadingOut = 1;
                return;
            }
            if (g_sim->fader->fn_v02()->mW >= 1.0f) {
                g_fadingOut = 0;
                g_sim->requests->mReload = 1;
                reloadGame(g_slotChosen, g_gameArgs.mStartSpot);
                return;
            }
            return;
        case 23:
            if (mLevelTime > 1.8f) {
                mState = 1;
                return;
            }
            return;
        case 0:  // on the ground
            mTargetHeading = in->mTargetHeading;
            if (aimBow(in) || guard(in) || jump(in) || startCombo(in) || throwShuriken(in) ||
                fn_800BEEF4(in)) {
                return;
            }
            updateOnGround(in);
            return;
        case 19:
            updatePushedBack(in);
            return;
        case 6:  // on a ladder
            updateOnLadder(in);
            return;
        case 22:
            if (readComboButtons(in)) {
                return;
            }
            updateSidestep(in);
            return;
        case 11:  // rolling
            mTargetHeading = in->mTargetHeading;
            updateRolling(in);
            return;
        case 12:  // guarding
            standTurnedByAnim(in, 1);
            if (startSidestep(in) || readComboButtons(in)) {
                return;
            }
            guard(in);
            return;
        case 7:  // attacking
            mTargetHeading = in->mTargetHeading;
            updateAttacking(in);
            return;
        case 2:  // sliding
            mTargetHeading = in->mTargetHeading;
            if (jump(in)) {
                return;
            }
            updateSliding(in);
            return;
        case 1:
        case 0x101: {  // in the air
            mTargetHeading = in->mTargetHeading;
            bool jump;
            if (in->mJumpPressed) {
                PadState* pad = getPad(g_playerPad);
                useButton(pad, PAD_B);
                jump = true;
            } else {
                jump = false;
            }
            if (jump && !mDoubleJumped) {
                mCanDoubleJump = 1;
            }
            updateBow(in);
            updateInAir(in);
            return;
        }
        case 0x100:  // carried
            updateCarried(in);
            return;
        case 13:  // knocked back
            updateKnockedBack(in);
            return;
        case 15:
            standTurnedByAnim(in, 1);
            if (!isAnimDone()) {
                return;
            }
            if (in->mGuardHeld != 0) {
                mGuardFrames = 0;
                mState = 12;
                return;
            }
            mState = 0;
            return;
        case 16: {  // puts the sword away
            if (isAnimDone()) {
                mState = 0;
                return;
            }
            if (!anim) {
                return;
            }
            Vec swing;
            anim->getBoneChannels(anim->getTime(), "m_sword_switch", mCritter->mResource, &swing.mX, 8, 11);
            if (swing.mY != 0.0f) {
                mArmed = 0;
                g_sword->sheathe();
            }
            movedByAnim(in, 0);
            return;
        }
        case 18: {  // holds the sword up
            standTurnedByAnim(in, 1);
            if (aimBow(in)) {
                return;
            }
            Critter* jack = mCritter;
            Vec below = jack->mPosition - Vec(0.0f, 0.0f, g_playerHeight);
            jack->moveToBone(0.0f, jack->mPosition, 0, below, in->mNewRotation);
            mTargetHeading = in->mNewHeading;
            int animNum = mCritter->mAnim;
            int flag = in->mBowHeld;
            if (!flag && animNum != 0xC5) {
                playAnim(0xC5, 4);
                mAimingBow = 0;
                g_bow->hideArrow();
                aimSpineAt(0.0f);
                ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, flag, flag)));
            }
            if (!isAnimDone()) {
                return;
            }
            if (animNum == 0xC5) {
                mState = 0;
                g_bow->hideBow();
                return;
            }
            if (animNum == 0xC1 || animNum == 0xC4) {
                playAnim(0xC0, 2);
            }
            return;
        }
        case 17: {  // draws the sword
            movedByAnim(in, 0);
            if (g_swordSwitched && (throwShuriken(in) || startCombo(in) || jump(in))) {
                g_swordSwitched = 0;
                return;
            }
            if (mPrevState == 1) {
                updateShuriken(in);
                mState = 1;
                return;
            }
            Vec swing;
            anim->getBoneChannels(anim->getTime(), "m_sword_switch", mCritter->mResource, &swing.mX, 8, 11);
            if (isAnimDone()) {
                mState = 0;
                g_swordSwitched = 0;
                return;
            }
            if (g_swordSwitched) {
                return;
            }
            if (swing.mY == 0.0f) {
                return;
            }
            updateShuriken(in);
            g_swordSwitched = 1;
            return;
        }
        case 20:
            standTurnedByAnim(in, 1);
            if (!isAnimDone()) {
                return;
            }
            if (mCritter->mAnim == 0xDE) {
                mKeyEffect.stop(1);
                mKeyEffect.release();
            }
            g_aiPauseFlags &= ~1;
            mState = 0;
            return;
        case 21: {  // a shrine's gift
            standTurnedByAnim(in, 1);
            mGiftTime += Task::mManager->mScaledFrameTime;
            if (!isAnimDone()) {
                return;
            }
            switch (mCritter->mAnim) {
            case 0xDF: {
                playAnim(0xE0, 2);
                Mat matrix;
                PSMTX44Identity(matrix.mValues);
                char name[256];
                switch (mGiftType) {
                case 0:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light_red");
                    break;
                case 1:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light");
                    break;
                case 2:
                    sprintf(name, "hub_effect/heavenly_light/fx_heavenly_light_yellow");
                    break;
                }
                startEffectOnCritter(this, mGiftEffect, name, &matrix);
                mGiftEffect.setParentBone("m_anchor");
                mGiftTime = 0.0f;
                return;
            }
            case 0xE0:
                if (mGiftTime <= 3.0f) {
                    return;
                }
                mGiftEffect.stop(1);
                mGiftEffect.release();
                playAnim(0xE1, 4);
                return;
            case 0xE1: {
                int factor = mGiftType;
                g_aiPauseFlags &= ~1;
                mState = 0;
                switch (factor) {
                case 0:
                    g_pMissionTracker->setHealthLevel(g_pMissionTracker->m_healthLevel + 1);
                    mCritter->resetHealth();
                    break;
                case 1:
                    g_pMissionTracker->setZenLevel(g_pMissionTracker->m_zenLevel + 1);
                    mCritter->resetHonor();
                    break;
                case 2:
                    g_pMissionTracker->setPowerLevel(g_pMissionTracker->m_powerLevel + 1);
                    break;
                }
                return;
            }
            }
            return;
        }
        case 10:
            standTurnedByAnim(in, 1);
            if (isAnimDone()) {
                mState = 0;
            }
            return;
        case 14:
            if (isAnimDone()) {
                mState = 0;
            }
            return;
        case 24: {  // weaves a hat while idle
            static FrameTimer s_hatWeavingTimer(mCritter->Task::mManager, 8);
            static EffectHandle s_hatWeavingEffect;
            if (mArmed) {
                g_sword->sheathe();
                mArmed = 0;
            }
            PadState* pad = getPad(g_playerPad);
            bool touched;
            if (pad->isDown(PAD_B) || pad->isDown(PAD_L) || 0.0f < pad->mButtons[PAD_A] || pad->isDown(PAD_X) ||
                pad->isDown(PAD_UNUSED) || pad->isDown(PAD_R) || pad->isDown(PAD_R)) {
                touched = true;
            } else {
                touched = fastSqrt(pad->mAxes[PAD_CONTROL_STICK].mX * pad->mAxes[PAD_CONTROL_STICK].mX +
                                              pad->mAxes[PAD_CONTROL_STICK].mY * pad->mAxes[PAD_CONTROL_STICK].mY) != 0.0f;
            }
            if (touched) {
                s_hatWeavingTimer.stopTimer();
                g_hatWeavingStep = 0;
                if (!s_hatWeavingEffect.isEmpty()) {
                    s_hatWeavingEffect.stop(1);
                    s_hatWeavingEffect.release();
                    mState = 0;
                    return;
                }
            }
            standTurnedByAnim(in, 1);
            switch (g_hatWeavingStep) {
            case 0:
                critter->playAnim(0xE3, 4);
                startEffectOnCritter(this, s_hatWeavingEffect, "characters/jack3/fx/fx_hatweaving", 0);
                g_hatWeavingStep++;
                return;
            case 1:
                if (!isAnimDone()) {
                    return;
                }
                g_hatWeavingStep++;
                return;
            case 2:
                s_hatWeavingTimer.startTimer(10.0f);
                critter->playAnim(0xE4, 3);
                g_hatWeavingStep++;
                return;
            case 3:
                if (s_hatWeavingTimer.mState != 3) {
                    return;
                }
                s_hatWeavingEffect.stop(1);
                startEffectOnCritter(this, s_hatWeavingEffect, "characters/jack3/fx/fx_hat", 0);
                critter->playAnim(0xE5, 5);
                g_hatWeavingStep++;
                s_hatWeavingTimer.stopTimer();
                return;
            case 4:
                if (!isAnimDone()) {
                    return;
                }
                g_hatWeavingStep++;
                return;
            case 5: {
                s_hatWeavingEffect.stop(1);
                startEffectOnCritter(this, mHatEffect, "characters/jack3/fx/fx_armor_hat", 0);
                AnimPlayer* anims = mCritter->mAnimPlayer;
                JointState* hair = anims->findJointState("hair");
                if (hair) {
                    scaleBoneRows(hair->mLocal, 0.0f);
                    hair->mSetOutside = 1;
                }
                hair = anims->findJointState("pony1");
                if (hair) {
                    scaleBoneRows(hair->mLocal, 0.0f);
                    hair->mLocal.mValues[3][0] = 0.0f;
                    hair->mLocal.mValues[3][1] = 0.0f;
                    hair->mLocal.mValues[3][2] = 0.0f;
                    hair->mLocal.mValues[3][3] = 1.0f;
                    hair->mSetOutside = 1;
                }
                mState = 0;
                g_hatWeavingStep = 0;
                return;
            }
            }
            break;
        }
        }
    }
}


extern Mat g_identity;
class CritterAI;
CritterAI* newStandInAI(MovementController* old);  // an AI controller in its place (jackmain/aistandin.cpp)

int g_busyCount = 0;  // things that keep it busy

// Takes the woven hat off
static inline void takeHatOff(PlayerController* self)
{
    if (!(!self->mHatEffect.isEmpty())) {
        return;
    }
    AnimPlayer* anim = self->mCritter->mAnimPlayer;
    JointState* hair = anim->findJointState("hair");
    if (hair) {
            hair->mLocal.setRow(0, g_identity.getRow(0));
            hair->mLocal.setRow(1, g_identity.getRow(1));
            hair->mLocal.setRow(2, g_identity.getRow(2));
            hair->mSetOutside = 0;
        }
    hair = anim->findJointState("pony1");
    if (hair != 0) {
            hair->mSetOutside = 0;
        }
    self->mHatEffect.stop(0);
    self->mHatEffect.release();
}

// Puts its shirt back on
static inline void shirtBackOn(PlayerController* self)
{
    if (self->mShirtless) {
        self->putShirtOn();
        self->mShirtless = 0;
    }
}

// Takes its shirt off when it is hurt, and puts it back on when it isn't (without armor)
static inline void shirtByHealth(PlayerController* self)
{
    if (g_jackArmor->mArmorType != -1) {
        return;
    }
    Critter* critter = self->mCritter;
    if (critter->mHealth < 50) {
        if (self->mShirtless) {
            return;
        }
        if (!self->mShirtlessModel) {
            return;
        }
        critter->setModel(self->mShirtlessModel);
        self->mShirtless = 1;
    } else {
        shirtBackOn(self);
    }
}

// The messages the player reads (their senders build them with types of their own)

// May the enemy block? (0x2D, jackmain/aicombat.cpp)
struct MayBlockQuestion {
    /* 0x00 */ int mType;
    /* 0x04 */ Critter* mFrom;
    /* 0x08 */ int* mAnswer;  // set if the player's target is the asker
};

// A type, a sender and a value: 0x20 the sword's element, 0x25 a key or switch used (the
// animation), 0x26 a shrine (the gift; all from jackmain/gameplatforms.cpp), 0x12 and 0x14 set the
// stars and the arrows (jackmain/game.cpp), 0x21 a hit landed, 0x23 a bite (its damage)
struct ValueMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ int mValue;
};

// A pickup asks whether it may be taken (0xF, jackmain/pickup.cpp)
struct PickupQuestion {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mKind;
    /* 0x0C */ int* mAnswer;
    /* 0x10 */ const char* mSpotName;  // the start spot (a 0x1C pickup)
};

// A debug menu toggle (0x10, jackmain/debugmenu.cpp)
struct DebugToggleMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ MenuItem* mItem;  // the item, by name
    /* 0x0C */ int* mFlag;  // the cheat flag it toggles
};

// Questions with one answer (jackmain/ui.cpp: 0x15 the keys, 0x22 the sword's element)
struct HudQuestion1 {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int* mAnswer;
};

// Questions with a value and its most (0x11 the stars, 0x13 the arrows)
struct HudQuestion2 {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int* mAnswer;
    /* 0x10 */ int* mMost;
};

// 0x800B643C
void PlayerController::onMessage(const int* msg)  // a message
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 413 of
    // 1907 instructions differ (ours has 9 more), starting before the call to
    // Sword::sheathe.
    Critter* critter;
    int health;
    switch (msg[0]) {
    case 0x2D: {
        const MayBlockQuestion* ask = (const MayBlockQuestion*)msg;
        int targeted = g_reticle->mTarget.get() == ask->mFrom;
        *ask->mAnswer = targeted;
        return;
    }
    case 0x26: {  // a shrine
        if (mState == 21) {
            return;
        }
        g_aiPauseFlags |= 1;
        if (mArmed) {
            g_sword->sheathe();
            mArmed = 0;
        }
        const ValueMessage* shrine = (const ValueMessage*)msg;
        mGiftType = shrine->mValue;
        Quat rot = shrine->mFrom->getRotation();
        float norm = fastRsqrt(rot.lengthSquared());
        if (rot.mW < 0.0f) {
            norm = -norm;
        }
        rot.mX *= norm;
        rot.mY *= norm;
        rot.mZ *= norm;
        rot.mW *= norm;
        Vec at = shrine->mFrom->getCenter();
        Vec to(at.mX, at.mY, mCritter->mPosition.mZ);
        SweepHit hit;
        if (sweepTree((BoxTree*)g_sim->things, mCritter, at, to, 0.0f, 0.01f, 0.01f, 0x10, &hit)) {
            to = hit.mPoint;
        }
        Vec up = to + Vec(0.0f, 0.0f, g_playerHeight);
        mCritter->placeAtBone(up, 0, to, rot, mCritter->mZone);
        mTargetHeading = getHeading(rot);
        playAnim(0xDF, 5);
        mState = 21;
        return;
    }
    case 0x25: {  // uses a key
        if (mState == 20) {
            return;
        }
        g_aiPauseFlags |= 1;
        if (mArmed) {
            g_sword->sheathe();
            mArmed = 0;
        }
        const ValueMessage* key = (const ValueMessage*)msg;
        Quat rot = key->mFrom->getRotation();
        Vec pos = key->mFrom->getCenter() - rot.getYAxis();
        pos.mZ = mCritter->getCenter().mZ;
        mCritter->moveTo(0.0f, pos, rot);
        mTargetHeading = getHeading(rot);
        playAnim(key->mValue, 5);
        if (key->mValue == 0xDE) {
            startEffectOnCritter(this, mKeyEffect, "characters/jack3/fx/fx_key", 0);
            mKeyEffect.setParentBone("m_gun");
        }
        mState = 20;
        return;
    }
    case 0x2A:
        mIdleTime = 0.0f;
        if (!mCritter->isBlocking()) {
            return;
        }
        mCritter->setBlocking(0);
        playAnim(0xAC, 4);
        mState = 15;
        return;
    case 0x2B: {
        int state = mState;
        if (state == 4) {
            return;
        }
        if (state == 13 && mCritter->mHealth < 1) {
            return;
        }
        if (state == 20) {
            return;
        }
        mState = 23;
        mLevelTime = 0.0f;
        return;
    }
    case 0x29: {  // knocked back
        if ((unsigned int)(mState - 4) < 2) {
            return;
        }
        critter = mCritter;
        if (critter->mInvulnerable) {
            return;
        }
        if ((unsigned int)(critter->mAnim - 0xDB) < 2) {
            return;
        }
        mIdleTime = 0.0f;
        critter->setBlocking(0);
        Vec vel = ((const KnockbackMessage*)msg)->mPush;
        mTargetHeading = getHeading(-vel);
        CritterController::mVelocity = vel;
        playAnim(0xDB, 4);
        mState = 19;
        mCritter->mFlashTime = 150;
        return;
    }
    case 3: {  // a hit
        int state = mState;
        if (state == 20 || state == 4 || state == 5) {
            return;
        }
        if (mCritter->mInvulnerable) {
            return;
        }
        mIdleTime = 0.0f;
        g_dynamicMusic.combatStarted();
        const HitMessage* hitMsg = (const HitMessage*)msg;
        const Vec* at = &hitMsg->mPoint;
        if (hitMsg->mFrom) {
            at = &hitMsg->mFrom->mPosition;
        }
        Vec from = *at;
        float rel = wrapAngle(getHeading(from - mCritter->mPosition) - getHeading(mCritter->getRotation()),
                                       -3.1415927f, 3.1415927f);
        if (mNode && hitMsg->mFrom && hitMsg->mFrom->asCritter()) {
            mCritter->setBlocking(0);
            if (fabsf(rel) < 1.5707964) {
                // Parries it
                mNode = 0;
                mNextNode = 0;
                playAnim(0xAC, 4);
                mState = 15;
                return;
            }
        }
        if (mCritter->isBlocking()) {
            // Blocks it
            if (hitMsg->mFrom && hitMsg->mFrom->asCritter()) {
                Vec push = (mCritter->mPosition - from).normalized() * 10.0f;
                CritterController::mVelocity = push;
                CritterController::mVelocity.mZ = fastSqrt(25.0f);
            }
            hitSparks(hitMsg->mPoint);
            g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
            if (fabsf(rel) < 0.7853982f) {
                if ((int)randomInt(100) < 50) {
                    playAnim(0xD5, 5);
                } else {
                    playAnim(0xD4, 5);
                }
            } else if (!(fabsf(rel) >= 2.3561945)) {
                if (0.0f < rel) {
                    playAnim(0xD6, 5);
                } else {
                    playAnim(0xD7, 5);
                }
            } else {
                if (0.0f < rel) {
                playAnim(0xD8, 5);
            } else {
                playAnim(0xD9, 5);
            }
            }
            mGuardFrames = 0;
            return;
        }
        SharedVarHandle vel("game_camera_vulnerable_player");
        if (!g_sim->cameraStack->topIsUsable() && vel.get() == 0.0f) {
            return;
        }
        takeHatOff(this);
        takeHit(hitMsg, 1);
        return;
    }
    case 0x23: {  // loses honor
        mIdleTime = 0.0f;
        g_dynamicMusic.combatStarted();
        if (!g_godMode && !g_pMissionTracker->m_permaZen && 0.0f < mCritter->mHonor) {
            mCritter->addHonor((float)-((const ValueMessage*)msg)->mValue);
        }
        Mat matrix;
        PSMTX44Identity(matrix.mValues);
        EffectHandle effect;
        startEffectOnCritter(this, effect, "fx/fx_honor_hit", &matrix);
        CellList cells(getThingCell(mCritter));
        effect.setCells(cells);
        return;
    }
    case 0xE:
        g_busyCount++;
        mIdleTime = 0.0f;
        if (g_busyCount != 1) {
            return;
        }
        mBusy = 1;
        return;
    case 0xD:
        g_busyCount--;
        mIdleTime = 0.0f;
        if (g_busyCount < 0) {
            g_busyCount = 0;
        }
        if (g_busyCount) {
            return;
        }
        mBusy = 0;
        return;
    case 0xF: {  // a pickup
        const PickupQuestion* pickup = (const PickupQuestion*)msg;
        switch (pickup->mKind) {
        case 0:
            mCritter->addHonor((float)g_coinHonor);
            return;
        case 1:
            mCritter->resetHonor();
            return;
        case 11:
            mCritter->takeDamage(-g_smallSushiValue);
            shirtByHealth(this);
            return;
        case 2:
            mCritter->resetHealth();
            shirtByHealth(this);
            return;
        case 7:
            mStars += g_smallStarsValue;
            health = mStars;
            if (health > mMaxStars) {
                health = mMaxStars;
            }
            mStars = health;
            return;
        case 8:
            mStars += g_largeStarsValue;
            health = mStars;
            if (health > mMaxStars) {
                health = mMaxStars;
            }
            mStars = health;
            return;
        case 9:
            mArrows += g_smallArrowValue;
            health = mArrows;
            if (health > mMaxArrows) {
                health = mMaxArrows;
            }
            mArrows = health;
            return;
        case 10:
            mArrows += g_largeArrowValue;
            health = mArrows;
            if (health > mMaxArrows) {
                health = mMaxArrows;
            }
            mArrows = health;
            return;
        case 4:
            shirtBackOn(this);
            takeHatOff(this);
            g_jackArmor->putOn(0);
            return;
        case 5:
            shirtBackOn(this);
            takeHatOff(this);
            g_jackArmor->putOn(1);
            return;
        case 6:
            shirtBackOn(this);
            takeHatOff(this);
            g_jackArmor->putOn(3);
            return;
        case 3:
            shirtBackOn(this);
            takeHatOff(this);
            g_jackArmor->putOn(2);
            return;
        case 15:
            mCritter->addKeys(1);
            return;
        case 12:
            g_pMissionTracker->m_relicsFoundHere += 1;
            return;
        case 13:
            g_pMissionTracker->m_relicsFoundHere += 5;
            return;
        case 14:
            g_pMissionTracker->m_relicsFoundHere += 25;
            return;
        case 0x1C:
            g_gameArgs.mStartSpot = pickup->mSpotName;
            return;
        default:
            return;
        }
    }
    case 0x10: {  // a cheat
        const DebugToggleMessage* toggle = (const DebugToggleMessage*)msg;
        const char* shurikens = "Infinite Shurikens";
        const char* arrows = "Infinite Arrows";
        const char* lotus = "Unattended Lotus";
        size_t shurikenLen = strlen(shurikens);
        size_t arrowLen = strlen(arrows);
        size_t lotusLen = strlen(lotus);
        if (!strncmp(toggle->mItem->mName.mText, shurikens, shurikenLen)) {
            g_cheatInfiniteShurikens = *toggle->mFlag;
            return;
        }
        if (!strncmp(toggle->mItem->mName.mText, arrows, arrowLen)) {
            g_cheatInfiniteArrows = *toggle->mFlag;
            return;
        }
        if (!strncmp(toggle->mItem->mName.mText, lotus, lotusLen)) {
            g_cheatUnattendedLotus = *toggle->mFlag;
            g_cheatInfiniteShurikens = g_cheatUnattendedLotus;
            g_cheatInfiniteArrows = g_cheatUnattendedLotus;
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Sword : Default")) {
            if (g_sword) {
                g_sword->pickElement(0);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Sword : Fire")) {
            if (g_sword) {
                g_pMissionTracker->m_swordLevels[1] = (g_pMissionTracker->m_swordLevels[1] + 1) % 3;
                if (g_pMissionTracker->m_swordLevels[1] != 0) {
                    g_sword->pickElement(1);
                } else {
                    g_sword->pickElement(0);
                }
            }
            mCritter->resetHonor();
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Sword : Crystal")) {
            if (g_sword) {
                g_pMissionTracker->m_swordLevels[2] = (g_pMissionTracker->m_swordLevels[2] + 1) % 3;
                if (g_pMissionTracker->m_swordLevels[2] != 0) {
                    g_sword->pickElement(2);
                } else {
                    g_sword->pickElement(0);
                }
            }
            mCritter->resetHonor();
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Sword : Ice")) {
            if (g_sword) {
                g_pMissionTracker->m_swordLevels[3] = (g_pMissionTracker->m_swordLevels[3] + 1) % 3;
                if (g_pMissionTracker->m_swordLevels[3] != 0) {
                    g_sword->pickElement(3);
                } else {
                    g_sword->pickElement(0);
                }
            }
            mCritter->resetHonor();
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Sword : Electric")) {
            if (g_sword) {
                g_pMissionTracker->m_swordLevels[4] = (g_pMissionTracker->m_swordLevels[4] + 1) % 3;
                if (g_pMissionTracker->m_swordLevels[4] != 0) {
                    g_sword->pickElement(4);
                } else {
                    g_sword->pickElement(0);
                }
            }
            mCritter->resetHonor();
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Armor : Default")) {
            shirtBackOn(this);
            if (g_jackArmor) {
                g_jackArmor->putOn(-1);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Armor : Bamboo")) {
            shirtBackOn(this);
            if (g_jackArmor) {
                g_jackArmor->putOn(0);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Armor : Rock")) {
            shirtBackOn(this);
            if (g_jackArmor) {
                g_jackArmor->putOn(1);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Armor : Leather")) {
            shirtBackOn(this);
            if (g_jackArmor) {
                g_jackArmor->putOn(2);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Armor : Urban")) {
            shirtBackOn(this);
            if (g_jackArmor) {
                g_jackArmor->putOn(3);
            }
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Body : Default")) {
            shirtBackOn(this);
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Body : Shirtless")) {
            if (g_jackArmor->mArmorType != -1 || mShirtless || !mShirtlessModel) {
                return;
            }
            mCritter->setModel(mShirtlessModel);
            mShirtless = 1;
            return;
        }
        if (!strcmp(toggle->mItem->mName.mText, "Unlock Scroll Combos")) {
            g_pMissionTracker->pickupSeen(9, 0);
            g_pMissionTracker->pickupSeen(10, 0);
            g_pMissionTracker->pickupSeen(11, 0);
            g_pMissionTracker->pickupSeen(12, 0);
            g_pMissionTracker->pickupSeen(13, 0);
            g_pMissionTracker->pickupSeen(14, 0);
            g_pMissionTracker->pickupSeen(15, 0);
            g_pMissionTracker->pickupSeen(16, 0);
            g_pMissionTracker->pickupSeen(17, 0);
            g_pMissionTracker->pickupSeen(18, 0);
            g_pMissionTracker->pickupSeen(19, 0);
            g_pMissionTracker->pickupSeen(20, 0);
        }
        return;
    }
    case 0x11: {
        const HudQuestion2* ask = (const HudQuestion2*)msg;
        *ask->mAnswer = mStars;
        *ask->mMost = mMaxStars;
        return;
    }
    case 0x12:
        mStars = ((const ValueMessage*)msg)->mValue;
        return;
    case 0x13: {
        const HudQuestion2* ask = (const HudQuestion2*)msg;
        *ask->mAnswer = mArrows;
        *ask->mMost = mMaxArrows;
        return;
    }
    case 0x14:
        mArrows = ((const ValueMessage*)msg)->mValue;
        return;
    case 0x15:
        *((const HudQuestion1*)msg)->mAnswer = mCritter->getKeys();
        return;
    case 0x20:
        g_sword->pickElement(((const ValueMessage*)msg)->mValue);
        return;
    case 0x21:  // a hit landed
        if (!g_godMode && !g_pMissionTracker->m_permaZen && ((const ValueMessage*)msg)->mValue) {
            mCritter->addHonor(-((float)mCritter->mSpecies->mMaxHonor / g_maxVengeanceTime) * g_perHitHonorCost);
        }
        if (mCritter->mHonor != 0.0f) {
            return;
        }
        g_sword->pickElement(0);
        return;
    case 0x22: {
        const HudQuestion1* ask = (const HudQuestion1*)msg;
        if (g_sword) {
            *ask->mAnswer = g_sword->mElement;
            return;
        }
        *ask->mAnswer = 0;
        return;
    }
    case 0x27:  // an AI takes over
        if (isScheduled()) {
            unlink();
        }
        mCritter->setController((CritterController*)newStandInAI(this), 1);
        mCritter->handleMessage(msg);
        return;
    case 0x2C:  // its health changed
        shirtByHealth(this);
        return;
    case 0x2F:
        mState = 5;
        return;
    default:
        return;
    }
}

// 0x800B81E4
int PlayerController::landingSound()  // the landing sound
{
    float factor = 0.433f;
    void* data = findSoundResource("characters/jack3/sounds/jumpland_sand", 0);
    if (data) {
        Sound* sound = createSound((const SoundData*)data, 0, 0);
        if (sound) {
            if (sound->is3D()) {
                sound->setPosition(positionOf(mCritter));
            }
            sound->setPitch(randomFloat(-factor, factor));
            sound->play();
            sound->releaseWhenDone();
        }
    }
    return 0;
}

void findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box

// 0x800B8304
void PlayerController::shockWave(float radius, float height, float knockback, Critter* critter, int damage)  // a shock wave
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 194 of 392 instructions differ (ours has 16 fewer),
    // starting before the call to __14Class_80191A44Ul.
    BoxTreeLeafVector found(0);
    AABox box;
    box.addPoint(critter->getCenter());
    box.grow(Vec(radius, radius, height));
    findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (found.mSize != 0) {
        Sweep seg;
        seg.mMover = critter;
        seg.mOnPlatforms = 0.0f;
        Vec center = critter->getCenter();
        seg.mTo = seg.mFrom = center;
        seg.mRadius = radius;
        seg.mHeight = height;
        if (radius == 0.0f || height == 0.0f) {
        seg.mRadiusRatio = 1.0f;
        seg.mHeightRatio = 1.0f;
    } else {
        seg.mRadiusRatio = radius / height;
        seg.mHeightRatio = height / radius;
    }
        seg.mMask = 0x10;
        seg.mScaledFrom.set(center.mX, center.mY, center.mZ * seg.mRadiusRatio);
        seg.mScaledTo.set(center.mX, center.mY, center.mZ * seg.mRadiusRatio);
        for (unsigned long i = 0; i < found.mSize; i++) {
        Thing* thing = (Thing*)found[i];
        if (thing == critter) {
            continue;
        }
        SweepHit hit;
        if (!thing->testSweep(&seg, &hit) || 1.0f < hit.mTime) {
            continue;
        }
        Critter* target = (Critter*)thing->asCritter();
        if (!target) {
            continue;
        }
        if (target->mFlags & 0x200) {  // it bounces the player off
            Vec forward = mCritter->getRotation().getYAxis();
            Vec pushVel(-forward.mX * 16.0f, -forward.mY * 16.0f, fastSqrt(g_jumpHeight * 8.0f * 50.0f));
            KnockbackMessage push(target, pushVel, 0);
            onMessage((const int*)&push);
            return;
        }
        if (target->mSpecies && !target->mSpecies->mFriendly) {
            float dmg = (float)damage;
            Vec from = critter->getCenter();
            Vec to = thing->getCenter();
            float deltaX = from.mX - to.mX;
            float deltaY = from.mY - to.mY;
            float dist = fastSqrt(deltaX * deltaX + deltaY * deltaY);
            float forward = (1.0f / g_shockWaveRadius) * (g_shockWaveRadius - dist);
            float amount = 0.0f;
            if (forward != 0.0f) {
                amount = dmg / forward;
            }
            int health = target->mHealth;
            target->handleMessage(tempPtr(HitMessage(mCritter, hit.mPoint, knockback, (int)amount, g_sword->mElement,
                                    "double_jump_attack")));
            if (health != target->mHealth) {
                swordHitEffect(hit.mPoint);
                mHitLanded = 1;
            }
            if (target->mHealth < 1) {
                mVengeanceHits++;
                if (target->mSpecies->mCinematicDeath) {
                    mVengeanceHits = g_vengeanceHits;
                }
            }
        }
    }
    }
}

// 0x800B8924
void PlayerController::movedByAnim(PlayerInput* in, int noSweep)  // moved by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 38 of 333 instructions differ (ours has 3 fewer), starting before the call to
    // __15Struct_80099B2C.
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->getRootMotion(in->mFrameTime, &move, &turn, 0);
    move = rotateByQuat(in->mNewRotation, move);
    Vec to;
    Vec below;
    if (!noSweep) {
        SweepHit ground;
        MoverState mover;
        movePlayer(50.0f, &mover, in, move, 0);
        CritterController::mVelocity = mover.mNewVelocity;
        Vec foot = mover.mNewPosition;
        Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
        if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
            float inv = 1.0f / in->mFrameTime;
            bottom = foot + ((bottom - foot) * ground.mTime);
            CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
            float velZ = CritterController::mVelocity.mZ;
            if (in->mVelocity.mZ < velZ) {
                velZ = in->mVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        } else {
            if (mover.mTouched) {
                float velZ = CritterController::mVelocity.mZ;
                if (mover.mHits.mPointVelocity.mZ < velZ) {
                    velZ = mover.mHits.mPointVelocity.mZ;
                }
                CritterController::mVelocity.mZ = velZ;
            }
        }
        to = bottom;
        below = to - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->moveToBone(0.0f, to, 0, below, in->mOrientation * turn);
        if (mover.mGround) {
            groundAfterMove(in, &mover);
        } else {
            setGround(in, &ground);
        }
        return;
    }
    to = mCritter->getCenter() + move;
    below = to - Vec(0.0f, 0.0f, g_playerHeight);
    in->mCritter->moveToBone(0.0f, to, 0, below, mCritter->getRotation() * turn);
}

// 0x800B8E58
// Where a projectile starts: a point and its cell
void PlayerController::updateShuriken(PlayerInput* in)  // throws a shuriken
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 175 of 512 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Critter* target = g_reticle->mTarget.get();
    if (!g_cheatInfiniteShurikens) {
        mStars--;
    } else {
        mStars = 50;
    }
    Vec dir;
    if (target) {
        int bone = target->findBone("m_target");
        BoneInfo info;
        target->getBone(bone, &info);
        Mat matrix;
        target->getMatrix(matrix);
        PSMTX44Concat(info.mMatrix.mValues, matrix.mValues, matrix.mValues);
        dir = Vec(g_reticle->mPosition) - mCritter->getCenter();
        scaleToLength(dir, 50.0f);
        Vec at = in->mStartPosition;
        const Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        float heading = getHeading(dir);
        in->mCritter->moveToBone(in->mFrameTime, at, 0, below, rotationFromAngles(heading, 0.0f, 0.0f));
        mTargetHeading = heading;
    } else {
        Quat rot = mCritter->getRotation();
        dir = rotateByQuat(rot, Vec(0.0f, 50.0f, 0.0f));
    }
    static ProjectileDesc s_shurikenDescs[5] = {
        {"characters/jack3/fx/fx_throwing_star", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", 0, (float)g_shurikenDamage, 0, 0, "star"},
        {"characters/jack3/fx/fx_throwing_star_fire", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", 0, (float)g_shurikenDamage, 0, 0, "flame_star"},
        {"characters/jack3/fx/fx_throwing_star_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", 0, (float)g_shurikenDamage, 0, 0, "crystal_star"},
        {"characters/jack3/fx/fx_throwing_star_ice", "characters/jack3/fx/fx_hit_ice",
         "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice",
         0, (float)g_shurikenDamage, 0, 0, "ice_star"},
        {"characters/jack3/fx/fx_throwing_star_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", 0, (float)g_shurikenDamage, 0, 0, "electric_star"},
    };
    int index = 0;
    if (g_sword) {
        index = g_sword->mElement;
    }
    const ProjectileDesc* desc = &s_shurikenDescs[index];
    CellPosition at;
    at.mPosition = Vec(getBoneSphere(mArmed ? "m_gun_L" : "m_gun").mCenter);
    at.mCell = getThingCell(mCritter).mIndex;
    if (mState == 1) {
        at.mPosition += -in->mNewRotation.getYAxis() * 4.0f;
    }
    Critter* critter = mCritter;
    Vec off(randomFloat(0.0f, 2.0f), 0.0f, randomFloat(0.0f, 1.0f));
    Vec vel = dir + off;
    Projectile* proj = fireProjectile(desc, critter, &at, &vel, tempPtr(Vec(0.0f, 0.0f, getManager()->mScaledFrameTime * -100.0f)), 0, 0.0f);
    if (proj) {
        proj->launch(desc->mEffect, 1, 0);
        if (target) {
            target->handleMessage(tempPtr(CameraMessage(0x1F, 0, (int)"shuriken")));
        }
    }
}

// 0x800B9650
void PlayerController::shootArrow(PlayerInput* in)  // shoots an arrow
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 129 of 492 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Critter* target = g_reticle->mTarget.get();
    if (!g_cheatInfiniteArrows) {
        mArrows--;
    } else {
        mArrows = 50;
    }
    Vec dir;
    if (target) {
        int bone = target->findBone("m_target");
        BoneInfo info;
        target->getBone(bone, &info);
        Mat matrix;
        target->getMatrix(matrix);
        PSMTX44Concat(info.mMatrix.mValues, matrix.mValues, matrix.mValues);
        dir = Vec(g_reticle->mPosition) - mCritter->getCenter();
        scaleToLength(dir, 80.0f);
        Vec at = in->mStartPosition;
        const Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        float heading = getHeading(dir);
        in->mCritter->moveToBone(in->mFrameTime, at, 0, below, rotationFromAngles(heading, 0.0f, 0.0f));
        mTargetHeading = heading;
    } else {
        Quat rot = mCritter->getRotation() * rotationFromAngles(0.0f, in->mPitch, 0.0f);
        dir = rotateByQuat(rot, Vec(0.0f, 80.0f, 0.0f));
    }
    static ProjectileDesc s_arrowDescs[5] = {
        {"characters/jack3/fx/fx_arrow", "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade",
         "characters/jack3/fx/fx_spark_blade", "characters/jack3/fx/fx_spark_blade", 0, (float)g_arrowDamage, 0, 0,
         "arrow"},
        {"characters/jack3/fx/fx_arrow_fire", "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame",
         "characters/jack3/fx/fx_hit_flame", "characters/jack3/fx/fx_hit_flame", 0, (float)g_arrowDamage, 0, 0,
         "flame_arrow"},
        {"characters/jack3/fx/fx_arrow_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", "characters/jack3/fx/fx_hit_crystal",
         "characters/jack3/fx/fx_hit_crystal", 0, (float)g_arrowDamage, 0, 0, "crystal_arrow"},
        {"characters/jack3/fx/fx_arrow_ice", "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice",
         "characters/jack3/fx/fx_hit_ice", "characters/jack3/fx/fx_hit_ice", 0, (float)g_arrowDamage, 0, 0,
         "ice_arrow"},
        {"characters/jack3/fx/fx_arrow_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", "characters/jack3/fx/fx_hit_electric",
         "characters/jack3/fx/fx_hit_electric", 0, (float)g_arrowDamage, 0, 0, "electric_arrow"},
    };
    int index = 0;
    if (g_sword) {
        index = g_sword->mElement;
    }
    const ProjectileDesc* desc = &s_arrowDescs[index];
    CellPosition at;
    at.mPosition = Vec(getBoneSphere(mArmed ? "m_gun_L" : "m_gun").mCenter);
    at.mCell = getThingCell(mCritter).mIndex;
    if (mState == 1) {
        at.mPosition += -in->mNewRotation.getYAxis() * 4.0f;
    }
    Projectile* proj = fireProjectile(desc, mCritter, &at, &dir, tempPtr(Vec(0.0f, 0.0f, getManager()->mScaledFrameTime * -50.0f)), 0, 0.0f);
    if (proj) {
        proj->launch(desc->mEffect, 1, 0);
        if (target) {
            target->handleMessage(tempPtr(CameraMessage(0x1F, 0, (int)s_arrowDescs[0].mKind)));
        }
    }
}

static inline void playSoundHere(PlayerController* self, const char* name)  // plays a sound where it is
{
    void* data = findSoundResource(name, 0);
    if (data) {
        Sound* sound = createSound((const SoundData*)data, 0, 0);
        if (sound) {
            if (sound->is3D() != 0) {
                sound->setPosition(positionOf(self->mCritter));
            }
            sound->play();
            sound->releaseWhenDone();
        }
    }
}

// 0x800B9DF8
void PlayerController::startCombatNode(PlayerInput* in, CombatNode* node)  // starts a combat node
{
    if (!node) {
        return;
    }
    mNode = node;
    mNextNode = 0;
    if (mLimbHits.size()) {
        forgetLimbHits(-1);
    }
    if (!mArmed) {
        g_sword->unsheathe();
        mArmed = 1;
    }
    CritterController::mVelocity = Vec(0.0f, 0.0f, 0.0f);
    mCritter->playAnimWithSound((int)mNode->mAnimResource, mNode->mSound, 4);
    mCritter->mAnimPlayer->mBlendTime = in->mFrameTime;
    setAnimSpeed(mNode->mAnimRate);
    if (!mNode->mSound) {
        switch (rand() % 4) {
        case 0:
            playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing", 0);
            break;
        case 1:
            playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing1", 0);
            break;
        case 2:
            playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing2", 0);
            break;
        case 3:
            playSoundRandomPitch(0.1f, "characters/jack3/sounds/sword_swing3", 0);
            break;
        }
    }
    mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 0.1f;
    mNode->unk5C = g_sim->scheduler->mFrame;
    mState = 7;
    mRecentInputs.clear();
    if (mNode->mUseAutoSakai) {
        mVengeanceHits = g_vengeanceHits;
    }
    mNewSwing = 1;
    switch (mAttackButton) {
    case 0:
        if (mNode->mEmote.size()) {
            playSoundHere(this, mNode->mEmote.c_str());
        } else {
            shout();
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
        break;
    case 2:
        if (mNode->mEmote.size()) {
            playSoundHere(this, mNode->mEmote.c_str());
        } else {
            otherShout();
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel + 4;
        break;
    }
}

int g_arrowElement = 0;  // the arrows' element

// 0x800BA1D4
int PlayerController::aimBow(PlayerInput* in)  // the bow
{
    unsigned int anim = mCritter->mAnim;
    if (in->mBowPressed || in->mBowHeld) {
        if ((in->mDPad || g_arrowElement != g_sword->mElement) && (g_cheatInfiniteArrows || mArrows)) {
            g_bow->hideArrow();
            g_bow->showArrow(g_sword->mElement);
            g_arrowElement = g_sword->mElement;
        }
        if (mPrevState != 18 || in->mShootPressed) {
            PadState* pad = getPad(g_playerPad);
            useButton(pad, PAD_A);
            if (g_cheatInfiniteArrows || mArrows) {
                g_bow->showArrow(g_sword->mElement);
            }
            if (!mAimingBow) {
                if (mArmed) {
                    g_sword->sheathe();
                    mArmed = 0;
                }
                playAnim(0xC1, 5);
                mAimingBow = 1;
                g_leftStickHeld = 1;
                ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, 0, 4)));
            } else if (anim == 0xC0) {
                playAnim(0xC2, 5);
            }
            mState = 18;
            g_bow->showBow();
            return 1;
        }
        bool fire = false;
        // The original tests 0xC4 (shot) where the drawing state 0xC0 belongs, so its last branch
        // never runs.
        if (anim == 0xC4) {  // drawing
            if (in->mShootHeld && 0.8f < mCritter->mAnimPlayer->getProgress()) {
                playAnim(0xC2, 4);
            }
        } else if (anim == 0xC1) {
        } else if (anim == 0xC2) {  // drawn
            if (isAnimDone()) {
                if (!in->mAttack1Held) {
                    fire = true;
                } else {
                    playAnim(0xC3, 2);
                }
            }
        } else if (anim == 0xC3) {
            if (!in->mShootHeld) {
                fire = true;
            }
        } else if (anim == 0xC4) {  // shot
            if (isAnimDone() && !in->mShootHeld) {
                playAnim(0xC0, 2);
            }
        }
        if (fire) {
            playAnim(0xC4, 5);
            if (g_cheatInfiniteArrows || mArrows) {
                shootArrow(in);
                if (!mArrows) {
                    g_bow->hideArrow();
                }
            }
        }
    }
    return 0;
}

// 0x800BA4CC
void PlayerController::standTurnedByAnim(PlayerInput* in, int arg)  // stands, turned by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 122 of 267 instructions differ (ours has 2 fewer),
    // starting before the call to __15Struct_80099B2C.
    MoverState mover;
    movePlayer(50.0f, &mover, in, Vec(0.0f, 0.0f, 0.0f), 0);
    Vec foot = mover.mNewPosition;
    SweepHit ground;
    CritterController::mVelocity = mover.mNewVelocity;
    Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
    if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = foot + ((bottom - foot) * ground.mTime);
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
        float velZ = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < velZ) {
            velZ = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = velZ;
    } else {
        if (mover.mTouched) {
            float velZ = CritterController::mVelocity.mZ;
            if (mover.mHits.mPointVelocity.mZ < velZ) {
                velZ = mover.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = velZ;
        }
    }
    if (isLethal(&ground.mSurface)) {  // lethal
        if (mCritter->isBlocking()) {
            onMessage((const int*)tempPtr(CameraMessage(0x2A, (int)ground.mThing, 0)));
        }
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
        return;
    }
    Vec below = bottom - Vec(0.0f, 0.0f, g_playerHeight);
    Quat rot = in->mNewRotation;
    if (arg) {
        rot = in->mOrientation;
    }
    in->mCritter->moveToBone(0.0f, bottom, 0, below, rot);
    if (mover.mGround) {
        groundAfterMove(in, &mover);
    } else {
        setGround(in, &ground);
    }
}

// 0x800BA8F8
void PlayerController::updatePushedBack(PlayerInput* in)  // pushed back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 95 of 181 instructions differ (ours has 17 fewer), starting before the call to
    // __15Struct_80099B2C.
    Critter* critter = mCritter;
    if (critter->mAnim == 0xDB) {
        CritterController::mVelocity = CritterController::mVelocity;
        MoverState mover;
        movePlayer(100.0f, &mover, in, CritterController::mVelocity, 1);
        Vec below = mover.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight);
        CritterController::mVelocity = mover.mNewVelocity;
        Vec back(-CritterController::mVelocity.mX, -CritterController::mVelocity.mY, 0.0f);
        mCritter->moveToBone(0.0f, Vec(mover.mNewPosition), 0, below, rotationFromAngles(getHeadingAlt(back), 0.0f, 0.0f));
        if (mover.mWallHit.mThing && mover.mWallHit.mThing != mover.mHits.mThing) {
            sendContact(mover.mWallHit.mThing, mover.mWallHit.mPoint, (int)&mover.mWallHit.mSurface);
        }
        setGround(in, &mover.mHits);
        bool wall = false;
        if (mover.mTouched && 0.7071f < mover.mHits.mNormal.mZ) {
            wall = true;
        }
        if ((wall || mover.mGround) && 0.6f < mover.mHits.mNormal.mZ) {
            CritterController::mVelocity = mover.mHits.mPointVelocity;
            in->mCritter->moveToBone(0.0f, mover.mNewPosition, 0, below, in->mOrientation);
            playAnim(0xDC, 4);
        }
    } else if (critter->mAnim == 0xDC) {
        if (!isAnimDone()) {
            movedByAnim(in, 0);
            return;
        }
        int state;
        if (mCritter->mHealth < 1) {
            playAnim(99, 4);
            state = 4;
        } else {
            state = in->mGuardHeld;
            if (state) {
                state = 12;
            }
        }
        mState = state;
    }
}


int g_wasInWater = 0;  // it was in water last frame
int g_framesSinceRipple = 0;  // frames since the last ripple

static inline Mat matProduct(const Mat& left, const Mat& right)  // a product
{
    Mat result;
    PSMTX44Concat(left.mValues, right.mValues, result.mValues);
    return result;
}

// 0x800BABCC
void PlayerController::updateWater(PlayerInput* in)  // ripples and splashes in water
{
    // NON-MATCHING: 135 of 597 instructions differ (ours has 1 more), starting before the call to
    // PlayerController::getBoneSphere.
    Critter* critter = mCritter;
    int wet = 0;
    Vec at;
    Vec feet = Vec(critter->mPosition) - Vec(0.0f, 0.0f, g_playerHeight);
    Vec knee = feet;
    knee.mZ += 0.5f;
    Vec head = feet;
    head.mZ += g_playerHeight * 2.5f;
    Vec root = getBoneSphere("root").mCenter;
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, root + Vec(0.0f, 0.0f, g_playerHeight + 1.0f), root - Vec(0.0f, 0.0f, g_playerHeight), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        at = hit.mPoint;
        float speed = fastSqrt(CritterController::mVelocity.mX * CritterController::mVelocity.mX +
                                          CritterController::mVelocity.mY * CritterController::mVelocity.mY);
        g_framesSinceRipple++;
        float max = mCritter->mSpecies->mRunSpeed;
        float strength = clampValue(speed, 0.0f, max) / max;
        if ((float)g_framesSinceRipple > (strength * 5.0f) + ((1.0f - strength) * 30.0f)) {
            g_framesSinceRipple = 0;
            Mat matrix;
            makeTranslation(matrix, at);
            Mat rotMat;
            makeAxisRotation(rotMat, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            matrix = matProduct(rotMat, matrix);
            EffectHandle effect;
            {
                CellList cells(getThingCell(mCritter));
                effect.startNamedSim("fx/fx_ripple", &cells, 1, 0, &matrix, -1);
            }
            effect.stop(0);
            CellList cells(getThingCell(mCritter));
            effect.setCells(cells);
        }
        wet = 1;
        if (!g_wasInWater && 4.0f < CritterController::mVelocity.lengthSquared()) {  // it just went in
            Vec step = Vec(CritterController::mVelocity.mX, CritterController::mVelocity.mY, 0.0f) * in->mFrameTime * 10.0f;
            Mat matrix;
            makeTranslation(matrix, at + step);
            Mat rotMat;
            makeAxisRotation(rotMat, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            matrix = matProduct(rotMat, matrix);
            EffectHandle effect;
            {
                CellList cells(getThingCell(mCritter));
                effect.startNamedSim("fx/fx_splash", &cells, 1, 0, &matrix, -1);
            }
            effect.stop(0);
            CellList cells(getThingCell(mCritter));
            effect.setCells(cells);
        }
    }
    g_wasInWater = wet;
}

// 0x800BE598
void PlayerController::playSoundRandomPitch(float factor, const char* sound, int arg)  // plays a sound at a random pitch
{
    void* data = findSoundResource(sound, 0);
    if (data) {
        unsigned long flags = 0;
        if (arg) {
            flags = 0x20;
        }
        Sound* sound2 = createSound((const SoundData*)data, flags, 0);
        if (sound2) {
            if (sound2->is3D()) {
                sound2->setPosition(positionOf(mCritter));
            }
            sound2->setPitch(randomFloat(-factor, factor));
            sound2->play();
            sound2->releaseWhenDone();
        }
    }
}

// 0x800BE6BC
void PlayerController::playCritterSound(const char* sound, int arg)  // plays a sound
{
    void* data = findSoundResource(sound, 0);
    if (data) {
        unsigned long flags = 0;
        if (arg) {
            flags = 0x20;
        }
        Sound* sound2 = createSound((const SoundData*)data, flags, 0);
        if (sound2) {
            if (sound2->is3D()) {
                sound2->setPosition(positionOf(mCritter));
            }
            sound2->play();
            sound2->releaseWhenDone();
        }
    }
}

// 0x800BE7A8
void PlayerController::loopSound(const char* sound)  // the looped sound
{
    if (mLoopedSound) {
        mLoopedSound->stop();
        mLoopedSound->releaseWhenDone();
        mLoopedSound = 0;
    }
    if (sound) {
        void* data = findSoundResource(sound, 0);
        if (data) {
            mLoopedSound = createSound((const SoundData*)data, 0x10, 0);
            mLoopedSound->play();
        }
    }
}

// 0x800BE860
void PlayerController::hitReaction(float angle)  // a hit reaction, by where the hit came from
{
    // NON-MATCHING: 19 of 52 instructions differ (ours has 4 fewer), starting before the call to
    // MovementController::playAnim.
    int anim;
    if (fabsf(angle) < 0.7853982f) {
        anim = !(randomInt(100) < 50) ? 0xD4 : 0xD5;
    } else if (fabsf(angle) < 2.3561945f) {
        anim = angle <= 0.0f ? 0xD7 : 0xD6;
    } else {
        if (angle <= 0.0f) {
            playAnim(0xD9, 5);
            return;
        }
        anim = 0xD8;
    }
    playAnim(anim, 5);
}

// 0x800BE930
void PlayerController::shirtlessWhenHurt()  // shirtless when it is hurt
{
    if (g_jackArmor->mArmorType != -1) {
        return;
    }
    if (mCritter->mHealth < 50) {
        if (mShirtless || !mShirtlessModel) {
            return;
        }
        mCritter->setModel(mShirtlessModel);
        mShirtless = 1;
    } else {
        if (!mShirtless) {
            return;
        }
        putShirtOn();
        mShirtless = 0;
    }
}

// 0x800BE9B8
void PlayerController::canPause(ThingState* state)  // whether it can be paused
{
    int value = 0;
    if (!(mState & 0x100)) {
        SimRequests* simRequests = g_sim->requests;
        if ((!simRequests->mWalkTarget || simRequests->mWalkTarget->mDone) && !g_sim->requests->unk0 && !mBusy) {
            value = 1;
        }
    }
    state->mPlayerControl = value;
}

// 0x800BEA0C
CritterController* newPlayerController()  // the player's controller
{
    return new PlayerController;
}

// 0x800BEA34
int PlayerController::throwShuriken(PlayerInput* in)  // throws a shuriken
{
    if (!((!g_cheatInfiniteShurikens && !mStars) || !in->mThrowPressed)) {
        if (mState != 1) {
            if (mArmed) {
                playAnim(0xBC, 4);
            } else {
                playAnim(0xBB, 4);
            }
            mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 0.1f;
        }
        mState = 17;
        PadState* pad = getPad(g_playerPad);
        useButton(pad, PAD_Y);
        return 1;
    }
    return 0;
}

// 0x800BEB30
int PlayerController::pastSwordSwitch()  // the animation has passed the sword switch
{
    AnimPlayer* player = mCritter->mAnimPlayer;
    if (!player || !mNode) {
        return 1;
    }
    void* anim = mNode->mAnimResource;
    float value[4];
    float* floats = value;
    player->getBoneChannels(player->getTime(), "m_sword_switch", (int)anim, floats, 8, 11);
    return floats[2] != 0.0f;
}

// 0x800BEBC4
void PlayerController::broadcast(float radius, Vec pos, const void* msg, int arg)  // tells everything around
{
    Vec point = pos;
    mCritter->broadcast(radius, point, msg, arg);
}

// 0x800BEC0C
int fn_800BEC0C()
{
    return 0;
}

// 0x800BEC14
void PlayerController::putShirtOn()  // puts its shirt back on
{
    void* mem;
    if (g_jackGoneMad) {
        mem = findBodyResource("characters/madjack", 0);
    } else {
        mem = findBodyResource("characters/jack3", 0);
    }
    if (mem) {
        mCritter->setModel(mem);
    }
}

// 0x800BEC7C
int PlayerController::canStartVengeance(PlayerInput* in)  // vengeance can start
{
    if (mInVengeance || in->mNoControl) {
        return 0;
    }
    if (in->mVengeanceHeld && mCritter->mHonor != 0.0f) {
        return 1;
    }
    return 0;
}

// 0x800BECCC
int PlayerController::continueVengeance(PlayerInput* in)  // vengeance goes on
{
    if (g_sakaiMode.get() == 0.0f && !mBusy) {
        if (mVengeanceHits >= g_vengeanceHits) {
            mVengeanceHits = 0;
            return 1;
        }
        if (mInVengeance && mState != 19 && mState != 13 && mState != 15) {
            if (mVengeanceTime <= 0.0f) {
                mVengeanceTime = 0.0f;
            } else {
                mVengeanceTime -= 0.016666668f;
                return 1;
            }
        }
    }
    return 0;
}

// 0x800BED8C
void PlayerController::startVengeance()  // vengeance starts
{
    // NON-MATCHING: the original has an extra `lis r9, lbl_80232898@ha`; ours has an extra `lis r9,
    // [.rodata]+0x1818@ha` near the call to CameraStack::top.
    if (mInVengeance) {
        return;
    }
    AnimPlayer* anim = mCritter->mAnimPlayer;
    float length = anim->getLength();
    float left = length - length * anim->getProgress();
    left = left + left;
    if (3.0f > left) {
        mVengeanceTime = 3.0f;
    } else {
        mVengeanceTime = left;
    }
    ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, 0, 3)));
    slowMotion(0.5f, 0.5f);
    mInVengeance = 1;
}

// 0x800BEE6C
void PlayerController::endVengeance()  // vengeance ends
{
    if (!mInVengeance) {
        return;
    }
    normalSpeed();
    mInVengeance = 0;
    if (!mAimingBow) {
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, 0, 0)));
    }
}

// 0x800BEEF4
int PlayerController::fn_800BEEF4(PlayerInput* in)
{
    return 0;
}

// 0x800BEEFC
int PlayerController::isLowHealth()  // it is down to a quarter of its health
{
    return mCritter->mHealth < (int)((float)mCritter->mSpecies->mHitPoints * 0.25f);
}

// 0x800BEF68
void PlayerController::fn_800BEF68()
{
}

// 0x800BB51C
void PlayerController::startSakai()  // the Sakai starts
{
    if (g_sakaiMode.get() == 1.0f) {
        return;
    }
    playCritterSound("characters/jack3/sounds/sakai_start", 0);
    loopSound("characters/jack3/sounds/sakai_loop1");
    g_sakaiMode.set(1.0f);
    slowMotion(0.5f, 0.0625f);
}

// 0x800BB6D0
void PlayerController::endSakai()  // the Sakai ends
{
    if (g_sakaiMode.get() == 0.0f) {
        return;
    }
    g_sakaiMode.set(0.0f);
    playCritterSound("characters/jack3/sounds/sakai_end", 0);
    loopSound(0);
    normalSpeed();
}

// The player sidesteps (0x2E, broadcast to the enemies around; jackmain/aicombat.cpp)
struct SidestepMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
};

// 0x800BB824
int PlayerController::startSidestep(PlayerInput* in)  // a sidestep
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 85 of 179 instructions differ
    // (ours has 16 fewer), starting before the call to getPad.
    if (!in->mGuardHeld) {
        return 0;
    }
    if (!in->mJumpPressed) {
        return 0;
    }
    int anim = -1;
    PadState* pad = getPad(g_playerPad);
    useButton(pad, PAD_B);
    Vec stick(in->mSticks[PAD_CONTROL_STICK].mPosition.mX, in->mSticks[PAD_CONTROL_STICK].mPosition.mY, 0.0f);
    Vec want;
    ((Thing*)g_sim->cameraStack->top())->getRotation().rotate(stick, want);
    stick.mX = want.mX;
    stick.mY = want.mY;
    stick.mZ = want.mZ;
    in->mNewRotation.inverse().rotate(stick, want);
    stick = want;
    if (fabsf(stick.mY) < fabsf(stick.mX)) {
        if (stick.mX < -0.5f) {
            anim = 200;
        } else if (0.5f < stick.mX) {
            anim = 199;
        }
    } else if (fabsf(stick.mX) < fabsf(stick.mY)) {
        if (stick.mY < -0.5f) {
            anim = 0xC6;
        } else if (0.5f < stick.mY) {
            anim = 0xC9;
        }
    }
    if (anim != -1) {
        playAnim(anim, 4);
        mState = 22;
        Vec center = in->mCritter->getCenter();
        SidestepMessage sidestep = {0x2E, 0};
        mCritter->broadcast(10.0f, center, &sidestep, 1);
        mRecentInputs.clear();
        return 1;
    }
    return 0;
}

// 0x800BBAF0
void PlayerController::updateSidestep(PlayerInput* in)  // sidestepping
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 239 of 401 instructions differ (ours has 6 fewer),
    // starting before the call to isAnimDone.
    if (isAnimDone()) {
        int side = in->mGuardHeld;
        if (side) {
            g_rightStickHeld = 1;
            mState = 12;
            mGuardFrames = 0;
            return;
        }
        mState = side;
        return;
    }
    Quat face = in->mOrientation;
    Critter* target = g_reticle->mTarget.get();
    if (target) {
        Vec delta = target->getCenter() - mCritter->getCenter();
        mTargetHeading = getHeading(delta);
        face = rotationFromAngles(getHeading(delta), 0.0f, 0.0f);
    }
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->getRootMotion(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = rotateByQuat(face, move);
    Vec delta = move.normalized();
    // No moving off a ledge
    SweepHit hit;
    Vec from = delta + in->mPosition;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (sweepTree((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) != 1) {
        move *= 0.0f;
    }
    MoverState mover;
    movePlayer(50.0f, &mover, in, move, 0);
    Vec up(0.0f, 0.0f, 0.1f);
    SweepHit ground;
    Vec foot = mover.mNewPosition;
    CritterController::mVelocity = mover.mNewVelocity;
    Vec bottom = mover.mNewPosition - up;
    if (sweepTree((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, mCollisionHeight, 0x10, &ground)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * ground.mTime) + foot;
        CritterController::mVelocity = (bottom - in->mStartPosition) * inv;
    }
    if (isLethal(&ground.mSurface)) {
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->moveToBone(0.0f, foot, 0, below, face);
    }
}

// 0x800BC134
void PlayerController::turnNeck()  // turns the neck towards the target
{
    // NON-MATCHING: 76 of 349 instructions differ (ours has 1 more), starting before the call to
    // lookAlong.
    AnimPlayer* anim = 0;
    if (mCritter) {
        anim = mCritter->mAnimPlayer;
    }
    if (!anim || !g_reticle) {
        return;
    }
    Critter* target = g_reticle->mTarget.get();
    JointState* neck = anim->findJointState("neck1");
    if (!neck) {
        return;
    }
    if (mState) {
        neck->mSetOutside = 0;
        return;
    }
    Quat inv = mCritter->getRotation().inverse();
    Vec cur(neck->mLocal.getRow(1).mX, neck->mLocal.getRow(1).mY,
            neck->mLocal.getRow(1).mZ);
    Quat rot;
    Vec look;
    if (target) {
        look = rotateByQuat(inv, target->getCenter() - mCritter->getCenter());
    } else {
        look = forwardVec();
    }
    rot = lookAlong(cur + (look - cur) * 0.016666668f * 4.0f, upVec());
    if (0.19634955f < fabsf((float)(wrapAngle(getHeading(look) - getHeading(forwardVec()), -3.1415927f,
                                 3.1415927f)))) {
        neck->mSetOutside = 1;
    } else if ((look - cur).lengthSquared() < 0.1f) {
        neck->mSetOutside = 0;
    }
    if (fabsf(getHeading(look - Vec(0.0f, 1.0f, 0.0f))) < 1.4137167f) {
        float lenSq = rot.lengthSquared();
        float norm = fastRsqrt(lenSq);
        if (rot.mW < 0.0f) {
            norm = -norm;
        }
        rot.mW *= norm;
        rot.mX *= norm;
        rot.mZ *= norm;
        rot.mY *= norm;
        Mat matrix;
        rot.toMatrix(matrix);
        *(Vec4*)neck->mLocal.mValues[0] = *(const Vec4*)matrix.mValues[0];
        *(Vec4*)neck->mLocal.mValues[1] = *(const Vec4*)matrix.mValues[1];
        *(Vec4*)neck->mLocal.mValues[2] = *(const Vec4*)matrix.mValues[2];
    }
}

// 0x800BC6A4
void PlayerController::turnHead()  // turns the head towards the target
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 164 of 231 instructions differ (ours has 9 fewer),
    // starting before the call to AnimPlayer::findJointState.
    AnimPlayer* anim = 0;
    if (mCritter) {
        anim = mCritter->mAnimPlayer;
    }
    if (!anim || !g_reticle) {
        return;
    }
    Critter* target = g_reticle->mTarget.get();
    JointState* head = anim->findJointState("head");
    if (!head) {
        return;
    }
    Quat inv = mCritter->getRotation().inverse();
    Vec4 row1 = *(const Vec4*)head->mLocal.mValues[1];
    Vec4 row2 = row1;
    Vec4 row3 = row1;
    Vec cur(row1.mX, row1.mY, row1.mZ);
    head->mSetOutside = 1;
    Vec look;
    if (!(!target || 1.5707964f <= fabsf(getHeading(*(const Quat*)&row1)))) {
        Vec delta = target->getCenter() - mCritter->getCenter();
        inv.rotate(delta, look);
    } else {
        inv.rotate(Vec(0.0f, 1.0f, 0.0f), look);
    }
    // The original turns towards the bone's own direction here; the target's is dropped
    Vec lookAt = cur + (Vec(row2.mX, row2.mY, row2.mZ) - cur) * 0.016666668f;
    *(Vec*)&row3 = look;
    Quat rot = lookAlong(lookAt, Vec(0.0f, 0.0f, 1.0f));
    Mat matrix;
    rot.toMatrix(matrix);
    *(Vec4*)head->mLocal.mValues[0] = *(const Vec4*)matrix.mValues[0];
    *(Vec4*)head->mLocal.mValues[1] = *(const Vec4*)matrix.mValues[1];
    *(Vec4*)head->mLocal.mValues[2] = *(const Vec4*)matrix.mValues[2];
}

// 0x800BCA40
int PlayerController::inWater()  // in water
{
    Critter* critter = mCritter;
    int wet = 0;
    // The same points as the ripples' (unused here)
    Vec feet = Vec(critter->mPosition) - Vec(0.0f, 0.0f, g_playerHeight);
    Vec knee = feet;
    knee.mZ += 0.5f;
    Vec head = feet;
    head.mZ += g_playerHeight * 2.5f;
    Vec root = critter->mPosition;
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, critter, root + Vec(0.0f, 0.0f, g_playerHeight + 1.0f), root - Vec(0.0f, 0.0f, g_playerHeight), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        wet = 1;
    }
    return wet;
}

// 0x800BCC10
void PlayerController::aimSpineAt(float pitch)  // bends the spine to aim the bow
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 31 of 102 instructions differ
    // (ours has 1 more), starting before the call to AnimPlayer::findJointState.
    AnimPlayer* anim = 0;
    if (mCritter) {
        anim = mCritter->mAnimPlayer;
    }
    if (!anim) {
        return;
    }
    JointState* spine = anim->findJointState("spine1");
    if (mAimingBow) {
        static Mat lbl_802D39D8 = spine->mLocal;
        spine->mSetOutside = 1;
        Mat matrix;
        rotationFromAngles(0.0f, 0.0f, pitch).toMatrix(matrix);
        spine->mLocal = matrix;
    } else {
        spine->mSetOutside = 0;
    }
}

// 0x800BCDA4
Vec PlayerController::aimSpine()  // which way the spine faces, aiming the bow
{
    AnimPlayer* player;
    if (!mAimingBow || !(player = mCritter ? mCritter->mAnimPlayer : 0)) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    JointState* joint = player->findJointState("spine1");
    Quat rot = *(const Quat*)joint->mLocal.mValues[1];
    Vec delta = -rot.getZAxis();
    return delta;
}

const char* g_shoutSounds[] = {"characters/jack3/sounds/jack_attack02"};
const char* g_otherShoutSounds[] = {"characters/jack3/sounds/jack_attack01", "characters/jack3/sounds/jack_attack10"};

// 0x800BCE84
void PlayerController::shout()  // a shout
{
    playSoundRandomPitch(0.1f, g_shoutSounds[randomInt(1) % 1], 0);
}

// 0x800BCFA4
void PlayerController::otherShout()  // another shout
{
    playSoundRandomPitch(0.1f, g_otherShoutSounds[randomInt(2) % 2], 0);
}

// 0x800BEF6C
void PlayerController::slowMotion(float valueA, float valueB)  // slow motion
{
    if (mSlowMotion) {
        return;
    }
    setGameSpeed(valueA);
    setDifficultySpeed(valueB);
    if (mMusicVolume) {
        delete mMusicVolume;
        mMusicVolume = 0;
    }
    mMusicVolume = new VolumeControl(getSoundBus(0));
    mMusicVolume->setPitch(-0.8f);
    mSlowMotion = 1;
}

// 0x800BF00C
void PlayerController::normalSpeed()  // back to normal speed
{
    if (!mSlowMotion) {
        return;
    }
    setGameSpeed(1.0f);
    setDifficultySpeed(1.0f);
    if (mMusicVolume) {
        delete mMusicVolume;
        mMusicVolume = 0;
    }
    mSlowMotion = 0;
}

// 0x800BF078
void endSpecialModes(Critter* player)  // the level ends: no more special modes
{
    // NON-MATCHING: too big to be deferred here; the original's is.
    PlayerController* playerController = (PlayerController*)player->mController;
    playerController->endSakai();
    playerController->endVengeance();
    playerController->normalSpeed();
}

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

// 0x800BF22C (the first copy)
inline void* findBodyResource(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('b', 'o', 'd', 'y'), files);
}

// 0x800BF2B8
inline HitFreeze::~HitFreeze()
{
    if (isScheduled()) {
        if (isScheduled()) {  // the original tests it twice
            unlink();
        }
    }
}

// 0x800BF334
inline void HitFreeze::update()  // counts down, then puts the speeds back
{
    if (--mFramesLeft >= 1) {
        scheduleNextFrame(this);
    } else {
        setGameSpeed(mGameSpeed);
        setDifficultySpeed(mDifficultySpeed);
        mOn = 0;
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
