#line 2 "c:/ad/jack/src/jackmain/playercontroller.cpp"
// The file name is made up (the original's isn't known).
// The player's controller: Jack's moves, combos (the "combatScripts" nodes), weapons, pickups and
// cheats, driven by the pad. The names are made up, and the unmatched functions keep their address
// names.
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
void fn_801948A8(Mat& m, const Vec& axis, float angle);  // a rotation about an axis
TaskManager* getEffectScheduler();  // jackmain/game.cpp
extern DynamicMusic g_dynamicMusic;  // the music
extern SettingHandle g_disableGuardTimer;  // settings (defined before the freeze task)
extern SettingHandle g_freezeFrame;
extern SettingHandle g_freezeFrameTweak;
extern SettingHandle g_renderHitzones;
extern unsigned long g_aiPauseFlags;  // what the AI is paused for (jackmain/airegistry.cpp)
unsigned long getSpeciesHealth(Species* p);  // its full health
float getGameSpeed();  // jackmain/game.cpp
float getDifficultySpeed();
class ResourceSet;
void* findResource(const char* name, unsigned long type, ResourceSet* s);
inline void* findSoundResource(const char* name, ResourceSet* a);  // a 'wave' resource (defined at the end)
inline void* findBodyResource(const char* name, ResourceSet* a);  // a 'body' resource (defined at the end)
void reloadGame(int slot, const char* spot);  // loads the game again
extern int g_slotChosen;  // the save slot (jackmain/frontend.cpp)
extern int lbl_803BEBF4;  // (defined with the jump's tunables)
extern int g_slashQueued;

extern lua_State* g_luaState;
extern int g_maxSurrounding;  // how many critters may surround the player

std::string toLowerCase(const std::string& s);
float getHeadingAlt(const Vec& v);  // heading
void moveTowards(float* v, float to, float dt, float rate);  // moves a value towards another
void* fn_800D408C(Species* p, const char* name);  // an animation by name
int fn_800D4114(Species* p, const char* name);  // a sound by name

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
    void fn_8008ACAC();  // starts its trail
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
void* fn_80143410(Sim* sim, const CellId* cell);  // a cell's zone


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
    void fn_80085C40(const char* name);  // hits the player with a named amount
    static DamageTable* getTable();
};

// What is under a point (elem/thing.cpp)
void fn_80149A1C(BoxTree* tree, const Vec& p, Thing* self, SurfaceInfo* out, float* water,
                 int a);

// A three-word message (0x1A: a camera mode; 0x1D: a noise; 0x21: a hit landed)
struct CameraMessage {
    CameraMessage() {}
    CameraMessage(int a, int b, int c) : unk0(a), unk4(b), unk8(c) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// What the pad and the character say this frame
// A stick: where it is, how far it is pushed and which way
struct StickState {
    /* 0x00 */ PadAxis unk0;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

struct PlayerInput {
    // 0x800BDD68: the implicit constructor
    /* 0x000 */ Mat mRotation;
    /* 0x040 */ Critter* mCritter;  // the character
    /* 0x044 */ float mFrameTime;
    /* 0x048 */ StickState mSticks[PAD_AXIS_COUNT];
    /* 0x078 */ float mCameraHeading;
    /* 0x07C */ float mHeading;  // the character's heading
    // The buttons: held and pressed this frame (31/30 B, 28/27 A, 26/25 X, 24/23 A, 22/21 L,
    // 18/17 R, 16/15 Y, 14/13 Z)
    bool unk80_31 : 1;
    bool unk80_30 : 1;
    bool unk80_29 : 1;
    bool unk80_28 : 1;
    bool unk80_27 : 1;
    bool unk80_26 : 1;
    bool unk80_25 : 1;
    bool unk80_24 : 1;
    bool unk80_23 : 1;
    bool unk80_22 : 1;
    bool unk80_21 : 1;
    bool unk80_20 : 1;
    bool unk80_19 : 1;
    bool unk80_18 : 1;
    bool unk80_17 : 1;
    bool unk80_16 : 1;
    bool unk80_15 : 1;
    bool unk80_14 : 1;
    bool unk80_13 : 1;
    bool unk80_12 : 1;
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
    unsigned int unk88_31 : 1;
    unsigned int unk88_30 : 1;  // moved by a path
    unsigned int unk88_29 : 1;  // locked on
    unsigned int unk88_0 : 29;
    /* 0x08C */ int unk8C;
    unsigned int unk90_31 : 1;
    unsigned int unk90_0 : 31;
    /* 0x094 */ int mNoControl;
    /* 0x098 */ Species* mSpecies;  // the character's parameters
    /* 0x09C */ float mTargetHeading;  // the heading it turns to
    /* 0x0A0 */ Vec unkA0;
    /* 0x0AC */ Vec mPosition;  // the character's position
    /* 0x0B8 */ Vec mGroundMove;  // how far what it stands on moved
    /* 0x0C4 */ Vec mVelocity;  // how fast it moves
    /* 0x0D0 */ Vec mPush;  // how it is being moved
    /* 0x0DC */ float mNewHeading;
    /* 0x0E0 */ Quat unkE0;
    /* 0x0F0 */ Quat mOrientation;  // the character's rotation
    /* 0x100 */ float mMoveHeading;  // the heading it moves along
    /* 0x104 */ float mMoveAmount;  // how fast, 0 to 1
    /* 0x108 */ Vec unk108;
    /* 0x114 */ SurfaceInfo mGround;
    /* 0x128 */ float mWaterHeight;
    /* 0x12C */ int unk12C;
    /* 0x130 */ int mDPad;  // left/right
    /* 0x134 */ std::vector<int> unk134;
    /* 0x144 */ int unk144;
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
    /* 0x68 */ std::vector<ComboLink> unk68;
};

// Something a limb has hit (each is hit once per attack)
struct LimbHit {
    /* 0x00 */ Thing* unk0;
    /* 0x04 */ int mLimb;
    /* 0x08 */ int mFrame;
};

// A bone's sphere
struct BoneSphere {
    BoneSphere() : unk0(0.0f, 0.0f, 0.0f), mRadius(0.0f) {}
    BoneSphere& operator=(const BoneSphere& o)
    {
        unk0.mX = o.unk0.mX;
        unk0.mY = o.unk0.mY;
        unk0.mZ = o.unk0.mZ;
        mRadius = o.mRadius;
        return *this;
    }

    /* 0x00 */ Vec unk0;
    /* 0x0C */ float mRadius;  // 0: none
};

// The player's controller
class PlayerController : public MovementController {
public:
    PlayerController();
    virtual ~PlayerController();
    virtual void setCritter(Critter* c, const CritterDesc* desc);
    virtual void fn_8006A7FC(const int* msg);
    virtual void canPause(ThingState* s);
    virtual int landingSound();
    virtual void update();

    int fn_800A4E94(const Vec& from, const Vec& to, SweepHit* hit);  // finds a ladder on the way
    void fn_800A60B8(const HitMessage* m, int armored);  // it is hit
    CombatNode* findCombatNode(std::string name);  // a combat node
    void fn_800A6868();  // reads the combat nodes
    void fn_800A7BC4();
    void monsterHitEffect(const Vec& at);
    void loadShirtless();
    void playCritterSound(const char* sound, int a);  // plays a sound
    void shirtlessWhenHurt();
    int fn_800A7C54(PlayerInput* in);  // reads the buttons into the combo history
    int fn_800A84F4(PlayerInput* in);  // picks the next combat node
    void startCombatNode(PlayerInput* in, CombatNode* n);
    int fn_800BDE64(float r, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask);
    void loopSound(const char* sound);  // the looped sound
    void fn_800A9DB8(PlayerInput* in);  // reads the pad and the character
    int fn_800AAC28();  // puts the player back where the sim asks
    void fn_800AAE34(float g, MoverState* m, PlayerInput* in, const Vec& push, int a);  // moves it
    void fn_800BCC10(float pitch);
    void forgetGround();
    void fn_800AAFA4(PlayerInput* in, MoverState* m, SweepHit* g);  // what it stands on
    int idleAnim();
    void hitSparks(const Vec& at);
    void fn_800AB9AC();
    void fn_800B2924(PlayerInput* in, MoverState* m);  // lands
    void playSoundRandomPitch(float volume, const char* sound, int a);
    int isLowHealth();
    void fn_800ABAD4(PlayerInput* in);  // on the ground
    void fn_800BA4CC(PlayerInput* in, int a);
    int inWater();
    void fn_800B32D4(PlayerInput* in, SweepHit* g);
    void groundAfterMove(PlayerInput* in, MoverState* m);
    int jump(PlayerInput* in);
    int fn_800ACB44(PlayerInput* in);  // starts a combo
    int fn_800ACC48(PlayerInput* in);  // the bow
    int fn_800ACEB0(PlayerInput* in);  // guards
    BoneSphere fn_800AD160(const char* bone);  // a bone's sphere
    int fn_800AD27C(PlayerInput* in, const SweepHit* h);  // the sword hits
    void fn_800AD580(const Vec& at);
    void fn_800ADA30(const Vec& at);
    void broadcast(float r, Vec p, const void* msg, int a);  // tells everything around
    int fn_800ADEE0(PlayerInput* in);  // kicks and punches
    int limbHitAlready(int limb, Thing* o);  // the limb has hit it already
    void punchSound();
    void kickSound();
    void swordSwingSound();
    void forgetLimbHits(int limb);  // forgets what a limb has hit
    int fn_800AF188(PlayerInput* in);  // the sword's blade
    void fn_800AF8D8(PlayerInput* in);  // attacking
    int pastSwordSwitch();
    void fn_800B0098(PlayerInput* in);  // on a ladder
    void fn_800B8924(PlayerInput* in, int a);
    int fn_800B10C4(PlayerInput* in);  // starts a roll
    void fn_800B12D4(PlayerInput* in);  // rolling
    void fn_800B1620(PlayerInput* in);  // knocked back
    void fn_800B1BE4(PlayerInput* in);  // in the air
    void fn_800B2654(PlayerInput* in);  // sliding down a slope
    void fn_800B8304(float r, float a, float b, Critter* c, int damage);  // a shock wave
    void padIdleTime();  // how long the pad has been left alone
    int freezeOnHit();  // a hit landed: freezes the game
    void fn_800B40AC(PlayerInput* in);  // the states
    void touchSurroundings();  // touches what it stands in
    void waterLoopSound(PlayerInput* in);
    void updateCarried(PlayerInput* in);  // carried
    int fn_800B3DA8(PlayerInput* in);  // grabs a pole
    void putShirtOn();  // puts its shirt back on
    int continueVengeance(PlayerInput* in);
    void fn_800BED8C();
    void endVengeance();
    int canStartVengeance(PlayerInput* in);
    void endSakai();
    void startSakai();
    void fn_800BABCC(PlayerInput* in);
    int fn_800BA1D4(PlayerInput* in);
    int throwShuriken(PlayerInput* in);
    int fn_800BEEF4(PlayerInput* in);
    int fn_800BB824(PlayerInput* in);
    void fn_800BBAF0(PlayerInput* in);
    void fn_800B8E58(PlayerInput* in);
    void fn_800BA8F8(PlayerInput* in);
    void fn_800B9650(PlayerInput* in);  // shoots an arrow
    void shout();
    void otherShout();
    void fn_800BC134();
    void fn_800BC6A4();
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
    void fn_800BE860(float a);
    void fn_800BEF68();
    // --- members ---

    /* 0x084 */ VolumeControl* mMusicVolume;  // used in slow motion
    /* 0x088 */ int mSlowMotion;
    /* 0x08C */ EffectHandle unk8C;
    /* 0x098 */ int mLadderStep;
    /* 0x09C */ int unk9C;
    /* 0x0A0 */ int unkA0;
    /* 0x0A4 */ int unkA4;
    /* 0x0A8 */ float unkA8;
    /* 0x0AC */ std::vector<LimbHit> mLimbHits;  // what the limbs have hit
    /* 0x0BC */ std::list<CombatNode*> mCombatNodes;
    /* 0x0C4 */ CombatNode* mNode;  // the node it is in
    /* 0x0C8 */ CombatNode* mNextNode;  // the next one
    /* 0x0CC */ int unkCC;
    /* 0x0D0 */ int unkD0;
    /* 0x0D4 */ std::vector<int> mRecentInputs;  // the inputs of the last frames
    /* 0x0E4 */ int unkE4;
    /* 0x0E8 */ int unkE8;
    /* 0x0EC */ int unkEC;
    /* 0x0F0 */ int unkF0;
    /* 0x0F4 */ int unkF4;
    /* 0x0F8 */ EffectHandle unkF8;
    /* 0x104 */ EffectHandle unk104;
    /* 0x110 */ Thing* mLadder;
    /* 0x114 */ Thing* mTargetRung;  // the rung it climbs to
    /* 0x118 */ Thing* mRung;  // the rung it is on
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ int mState;
    /* 0x130 */ int unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float mLevelTime;  // time in the level
    /* 0x13C */ char unk13C[0x4];
    /* 0x140 */ float unk140;
    /* 0x144 */ Vec mGroundNormal;
    /* 0x150 */ Vec mGroundVelocity;  // the velocity of what it stood on, last frame
    /* 0x15C */ int unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ int unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ int unk16C;
    /* 0x170 */ char unk170[0xC];
    /* 0x17C */ Quat unk17C;
    /* 0x18C */ Vec mRollVelocity;
    /* 0x198 */ int unk198;
    /* 0x19C */ int unk19C;
    /* 0x1A0 */ int unk1A0;
    /* 0x1A4 */ int mArmed;
    /* 0x1A8 */ int unk1A8;
    /* 0x1AC */ int unk1AC;
    /* 0x1B0 */ int unk1B0;
    /* 0x1B4 */ int unk1B4;
    /* 0x1B8 */ char unk1B8[0x4];
    /* 0x1BC */ int unk1BC;
    /* 0x1C0 */ Quat mGroundRotation;  // the rotation of what it stands on, last frame
    /* 0x1D0 */ float unk1D0;
    unsigned int unk1D4_0 : 1;
    unsigned int unk1D4_1 : 31;
    /* 0x1D8 */ int unk1D8;
    /* 0x1DC */ Sound* mLoopedSound;
    /* 0x1E0 */ int unk1E0;
    /* 0x1E4 */ float unk1E4;
    /* 0x1E8 */ float unk1E8;
    /* 0x1EC */ char unk1EC[0x4];
    /* 0x1F0 */ float unk1F0;
    /* 0x1F4 */ float unk1F4;
    /* 0x1F8 */ int mAttackDamage;
    /* 0x1FC */ void* mShirtlessModel;
    /* 0x200 */ int unk200;
    /* 0x204 */ float unk204;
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
int lbl_803BEB80 = 4;
float lbl_803BEB84 = 4.0f;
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
int g_wasLockedOn = 0;  // it was locked on
int g_hitsWhileDown = 0;  // hits in a row while down
int g_inComboInput = 0;
int g_comboInputTimeout = 0;

// Rotates a vector by a quaternion
static inline Vec fn_800A4E94_inline3(const Quat& q, const Vec& v)
{
    Vec r;
    q.rotate(v, r);
    return r;
}

static inline Vec fn_800A4E94_inline4() { return Vec(0.0f, 0.0f, -1.0f); }  // down (as followcamera.cpp's)

static inline Vec fn_800A4E94_inline5() { return Vec(0.0f, 0.0f, 1.0f); }  // up
static inline Vec fn_800A4E94_inline6() { return Vec(0.0f, 1.0f, 0.0f); }  // forward

static inline float fn_800A4E94_inline(float a, float lo, float hi)  // wraps an angle
{
    float r = fmodf(a - lo, hi - lo);
    if (r < 0.0f) {
        r += hi - lo;
    }
    return r + lo;
}

static inline float fn_800A4E94_inline2(float x, float lo, float hi)  // clamps
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

int PlayerController::fn_800A4E94(const Vec& from, const Vec& to, SweepHit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 26 of 70 instructions differ
    // (ours has 1 fewer), starting before the call to fn_80149624.
    float r = 0.0f;
    int n = 0;
    int h = fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, r, r, r, 0x20, hit);
    do {
        if (!h || (hit->mThing->mFlags & 0x10)) {
            break;
        }
        Vec p = from + (to - from) * hit->mTime;
        Vec q = to;
        n++;
        h = fn_80149624((BoxTree*)g_sim->things, hit->mThing, p, q, r, r, r, 0x20, hit);
    } while (n <= 15);
    return h;
}

void fn_800A4FAC(PlayerInput* in)  // turns the character
{
    // NON-MATCHING: 22 of 406 instructions differ (ours has 1 fewer), starting before the call to
    // fmodf.
    float most = in->mFrameTime * 13.08997f;
    float turn;
    if (in->unk88_30) {
        in->mTargetHeading = in->mMoveHeading;
        turn = fn_800A4E94_inline(in->mMoveHeading - in->mHeading, -3.1415927f, 3.1415927f);
    } else {
        if (!in->unk88_29 && in->mCritter->fn_8006B860()) {
            if (0.25f < in->mSticks[PAD_C_STICK].unk8) {
                in->mTargetHeading = fn_800A4E94_inline(in->mSticks[PAD_C_STICK].unkC + 3.1415927f, -3.1415927f, 3.1415927f);
                most = in->mSticks[PAD_C_STICK].unk8 * 2.6179938f * in->mFrameTime;
            }
        } else if (!in->unk88_29 && in->mSticks[PAD_CONTROL_STICK].unk8 > 0.25f) {
            in->mTargetHeading = in->mSticks[PAD_CONTROL_STICK].unkC;
        } else {
            static WeakRef<Critter> target;
            bool find = false;
            if (in->unk88_29) {
                if (!g_wasLockedOn || !target.get()) {
                    find = true;
                }
            }
            g_wasLockedOn = in->unk88_29;
            Critter* boss = 0;
            if (!in->unk8C && find) {
                boss = g_reticle->mTarget.get();
                bool near = false;
                float h;
                if (boss) {
                    Vec d = boss->getCenter() - in->mCritter->getCenter();
                    if (d.lengthSquared() < 225.0f) {
                        near = true;
                        h = getHeading(d);
                    }
                }
                if (near) {
                    in->mTargetHeading = h;
                } else {
                    in->mTargetHeading = getHeading(in->mCritter->getRotation());
                }
            }
            target.attach(boss);
        }
        if (in->unk144) {
            float ax = fabsf(in->mSticks[PAD_CONTROL_STICK].unk0.mX);
            float ay = fabsf(in->mSticks[PAD_CONTROL_STICK].unk0.mY);
            float fx;
            if (ax > 0.25f) {
                fx = (ax - 0.25f) / 0.75f;
            } else {
                fx = 0.0f;
            }
            float fy;
            if (ay > 0.25f) {
                fy = (ay - 0.25f) / 0.75f;
            } else {
                fy = 0.0f;
            }
            float s;
            if (ay != 0.0f) {
                s = in->mSticks[PAD_CONTROL_STICK].unk0.mY / ay;
            } else {
                s = 0.0f;
            }
            Critter* boss = g_reticle->mTarget.get();
            if (boss && fx + fy < 0.125f) {
                Vec d = boss->getCenter() - in->mCritter->getCenter();
                g_lookPitch = (getPitch(d) - g_lookPitch) * 10.0 * in->mFrameTime + g_lookPitch;
                in->mTargetHeading = getHeading(d);
                most = in->mFrameTime * 10.0f;
            } else {
                float p = g_lookPitch + (-s * fy * 100.0 * 0.01745329238474369 * in->mFrameTime);
                g_lookPitch = fn_800A4E94_inline2(p, -1.0470928f, 1.0470928f);
                most = fx * 100.0 * 0.01745329238474369 * in->mFrameTime;
            }
        } else {
            g_lookPitch = 0.0f;
        }
        float t = fn_800A4E94_inline(in->mTargetHeading - in->mHeading, -3.1415927f, 3.1415927f) * most;
        in->mPitch = g_lookPitch;
        if (in->unk12C) {
            t *= 0.25f;
        }
        turn = fn_800A4E94_inline2(t, -most, most);
    }
    in->mNewHeading = turn + in->mHeading;
    in->unkE0 = rotationFromAngles(in->mNewHeading, 0.0f, 0.0f);
}

// 0x800A5604
void moveDirection(PlayerInput* in)  // which way and how fast it moves
{
    if (in->unk88_30) {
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
        if (0.5f < in->mSticks[PAD_CONTROL_STICK].unk8) {
            speed = (in->mSticks[PAD_CONTROL_STICK].unk8 - 0.5f) * 2.0f;
        } else {
            speed = 0.0f;
        }
        in->mMoveHeading = !(speed == 0.0f) ? in->mSticks[PAD_CONTROL_STICK].unkC : in->mHeading;
        moveTowards(&g_smoothedSpeed, speed, in->mFrameTime, 2.0f);
        in->mMoveAmount = fn_800A4E94_inline2(g_smoothedSpeed, 0.0f, 1.0f);
    }
    in->unk108 = directionFromAngles(in->mMoveHeading, 0.0f);
}

PlayerController::PlayerController() : mMusicVolume(0), mSlowMotion(0), unk9C(0), unkA0(0), unkA8(0.0f), unkA4(0), mNode(0), mNextNode(0), unkCC(0), unkD0(0), unkE4(0), unk140(3.4028235e38f), unk11C(0.0f), unk120(0.0f), unk124(0.0f), unk128(0.0f), unk134(0.0f), unk130(1), mLadder(0), mTargetRung(0), mRung(0), mState(1)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 222 of 585 instructions differ
    // (ours has 13 fewer), starting before the call to __14Class_80004D5C.
    
    Vec& r = mGroundNormal;
    r.mX = 0.0f;
    r.mY = 0.0f;
    r.mZ = 1.0f;
    Vec& ref = mGroundVelocity;
    ref.mX = 0.0f;
    ref[2] = 0.0f;
    ref.mY = 0.0f;
    unk168 = 0.0f;
    unk15C = 0;
    unk164 = 0;
    unk16C = 0;
    unk17C = rotationFromAngles(0.0f, 0.0f, 0.0f);
    mGroundRotation.mX = 0.0f;
    unk198 = 0;
    unk19C = 0;
    unk1A0 = 0;
    mArmed = 0;
    unk1AC = 0;
    unk1B0 = 0;
    unk1B4 = 0;
    unk1BC = 0;
    __typeof__(mGroundRotation)& q = mGroundRotation;
    q.mY = 0.0f;
    q.mZ = 0.0f;
    q.mW = 1.0f;
    unk204 = 0.0f;
    unk1D0 = 0.0f;
    unk1E4 = 0.0f;
    unk1E8 = 0.0f;
    unk1F4 = 0.0f;
    unk1F0 = 1.0f;
    unk200 = 0;
    unk1D8 = 0;
    mLoopedSound = 0;
    unk1E0 = 0;
    mShirtlessModel = 0;
    unk1D4_0 = 0;
    ConfigTable t("controlSettings");
    lbl_803BEB14 = 0.25f;
    g_jumpAttackADamage = t.getInt("jumpAttackADamage", g_jumpAttackADamage);
    g_jumpAttackBDamage = t.getInt("jumpAttackBDamage", g_jumpAttackBDamage);
    g_slashDamage = t.getInt("slashDamage", g_slashDamage);
    g_overheadDamage = t.getInt("overheadDamage", g_overheadDamage);
    g_coinHonor = t.getInt("coinHonor", g_coinHonor);
    g_maxVengeanceTime = t.getFloat("maxVengeanceTime", g_maxVengeanceTime);
    g_smallSushiValue = t.getInt("smallSushiValue", g_smallSushiValue);
    g_largeSushiValue = t.getInt("largeSushiValue", g_largeSushiValue);
    const char* key;
    if (g_pMissionTracker->mMission != 0) {
        if (g_pMissionTracker->mMission != 1) {
        g_smallStarsValue = t.getInt("smallStarsValue_H", g_smallStarsValue);
        g_largeStarsValue = t.getInt("largeStarsValue_H", g_largeStarsValue);
        g_smallArrowValue = t.getInt("smallArrowValue_H", g_smallArrowValue);
        key = "largeArrowValue_H";
    } else {
        g_smallStarsValue = t.getInt("smallStarsValue", g_smallStarsValue);
        g_largeStarsValue = t.getInt("largeStarsValue", g_largeStarsValue);
        g_smallArrowValue = t.getInt("smallArrowValue", g_smallArrowValue);
        key = "largeArrowValue";
    }
    } else {
        g_smallStarsValue = t.getInt("smallStarsValue_E", g_smallStarsValue);
        g_largeStarsValue = t.getInt("largeStarsValue_E", g_largeStarsValue);
        g_smallArrowValue = t.getInt("smallArrowValue_E", g_smallArrowValue);
        key = "largeArrowValue_E";
    }
    g_largeArrowValue = t.getInt(key, g_largeArrowValue);
    g_airAkuSpeedBoost = t.getFloat("airAkuSpeedBoost", g_airAkuSpeedBoost);
    g_uiPadSensitivity = t.getFloat("uiPadSensitivity", g_uiPadSensitivity);
    g_hitRumbleDuration = t.getFloat("hitRumbleDuration", g_hitRumbleDuration);
    g_hitRumbleStrength = t.getFloat("hitRumbleStrength", g_hitRumbleStrength);
    g_jumpRumbleDuration = t.getFloat("jumpRumbleDuration", g_jumpRumbleDuration);
    g_jumpRumbleStrength = t.getFloat("jumpRumbleStrength", g_jumpRumbleStrength);
    g_damageRumbleDuration = t.getFloat("damageRumbleDuration", g_damageRumbleDuration);
    g_damageRumbleStrength = t.getFloat("damageRumbleStrength", g_damageRumbleStrength);
    g_doubleJumpAttackDamage = t.getInt("doubleJumpAttackDamage", g_doubleJumpAttackDamage);
    g_shurikenDamage = t.getInt("shurikenDamage", g_shurikenDamage);
    g_arrowDamage = t.getInt("arrowDamage", g_arrowDamage);
    g_perHitHonorCost = t.getFloat("perHitHonorCost", g_perHitHonorCost);
    g_maxFallDuration = t.getFloat("maxFallDuration", g_maxFallDuration);
    unkF0 = 0;
    unkE8 = 0;
    unkF4 = 50;
    unkEC = 50;
    loadShirtless();
    g_maxSurrounding = (int)t.getFloat("maxSurroundingCritter", 10.0f);
}

// Knocks it away from a point
static inline void fn_800A60B8_inline(PlayerController* self, const Vec& from)
{
    self->CritterController::mVelocity = Vec(0.0f, 0.0f, 0.0f);
    Vec d = self->mCritter->getCenter() - from;
    float l = d.lengthSquared();
    if (l != 0.0f) {
        float s = fastRsqrt(l);
        d.mX *= s;
        d.mY = d.mY * s;
    }
    float up = fastSqrt(g_jumpHeight * 4.0f * 50.0f) + 0.0f;
    Vec v(d.mX * 4.0f, d.mY * 4.0f, up);
    KnockbackMessage push(self->mCritter, v, 0);
    self->fn_8006A7FC((const int*)&push);
}

void PlayerController::fn_800A60B8(const HitMessage* m, int armored)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 231 of 436 instructions differ (ours has 19 fewer),
    // starting before the call to JackArmor::takeHit.
    int damage = armored ? g_jackArmor->takeHit(m->mKind) : m->mKind;
    Vec at = m->mPoint;
    const Vec* p = &m->mPoint;
    if (m->mFrom) {
        p = &m->mFrom->mPosition;
    }
    Vec src = *p;
    Critter* c = mCritter;
    Vec d = src - c->mPosition;
    float rel = fn_800A4E94_inline(getHeading(d) - getHeading(mCritter->getRotation()), -3.1415927f,
                                   3.1415927f);
    if (c->unk1B8) {
        return;
    }
    c->mFlashTime = 60;
    c->takeDamage(damage);
    shirtlessWhenHurt();
    monsterHitEffect(at);
    if (mState == 18) {
        unk1A0 = 0;
        g_bow->hideArrow();
        g_bow->hideBow();
    }
    if (c->mHealth < 1 && c->mAnim != 99) {
        mState = 4;
        c->playAnim(99, 4);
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
        int a = mCritter->mAnim;
        if ((a - 0xEA) < 2) {
            return;
        }
        int anim = 0;
        if ((unsigned int)(a - 0x28) < 3) {
            anim = 0xEA;
        } else if ((unsigned int)(a - 0x25) < 3) {
            anim = 0xEB;
        }
        if (anim) {
            playAnim(anim, 0xD);
            c->mAnimPlayer->setSpeed(1.5f);
            c->mAnimPlayer->fn_800F4ED8(1.0f, 0);
            c->mAnimPlayer->mBlendTime = c->getManager()->mScaledFrameTime * 2.0f;
            return;
        }
    }
    if (mState == 1) {
        fn_800A60B8_inline(this, src);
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
            fn_800A60B8_inline(this, src);
            g_hitsWhileDown = 0;
            return;
        }
    }
    if (fabsf(rel) < 1.5707964f) {
        if (mArmed) {
            c->playAnim(0xE7, 5);
        } else {
            c->playAnim(0xE6, 5);
        }
    } else {
        if (mArmed) {
            c->playAnim(0xE9, 5);
        } else {
            c->playAnim(0xE8, 5);
        }
    }
    c->mAnimPlayer->mBlendTime = c->getManager()->mScaledFrameTime * 10.0f;
}

CombatNode* PlayerController::findCombatNode(std::string name)
{
    std::list<CombatNode*>::iterator it;
    for (it = mCombatNodes.begin(); it != mCombatNodes.end(); ++it) {
        CombatNode* e = *it;
        if (e->mName == name) {
            return e;
        }
    }
    return 0;
}

void PlayerController::fn_800A6868()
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
        ConfigTable t("combatScripts.combatNodes");
        t.descend(name);
        CombatNode* n = new CombatNode;
        n->mName = toLowerCase(std::string(name));
        n->mAnim = toLowerCase(std::string(t.getString("anim", "")));
        n->mEmote = toLowerCase(std::string(t.getString("emote", "")));
        n->mAnimResource = fn_800D408C(params, n->mAnim.c_str());
        std::string sound(t.getString("sound", ""));
        n->mSound = fn_800D4114(params, sound.empty() ? n->mAnim.c_str() : sound.c_str());
        n->mAnimRate = t.getFloat("animrate", 1.0f);
        n->mDamage = (int)t.getFloat("damage", 1.0);
        n->mKnockback = t.getFloat("knockback", 0.0f);
        n->mNoAutoOrient = t.getBool("noAutoOrient", 0);
        n->mNotifyTag = (int)t.getFloat("notifytag", 0.0) == 1;
        n->mUseAutoSakai = t.getBool("useAutoSakai", 0);
        n->mScrollId = t.getInt("scrollId", 0x7FFFFFFF);
        for (int i = 0;; i++) {
            ConfigTable lt("combatScripts.combatNodes");
            char buf[256];
            sprintf(buf, "%s.link%d", name, i);
            if (!lt.descend(buf)) {
                break;
            }
            ComboLink link;
            link.mCondition = (int)lt.getFloat("if_condition", 0.0);
            if (link.mCondition == 0) {
                ConfigTable seq(lt, "callupSequence");
                for (int k = 0; k < seq.getSize(); k++) {
                    if (seq.getType(k) == 2) {
                        link.mCallupSequence.push_back((int)seq.getFloatAt(k, 0.0));
                    }
                }
            }
            strcpy(buf, lt.getString("then_goto", 0));
            char* tok = strtok(buf, " \t\r\n");
            while (tok) {
                if (!strcmp(tok, "or")) {
                    tok = strtok(0, " \t\r\n");
                    continue;
                }
                std::string s(tok);
                s = toLowerCase(s);
                link.mThenGoto.push_back(s);
                tok = strtok(0, " \t\r\n");
            }
            n->unk68.push_back(link);
        }
        mCombatNodes.push_back(n);
        lua_settop(L, -2);
    }
    lua_settop(L, 0);
}

// 0x800A7BC4
void PlayerController::fn_800A7BC4()
{
    std::list<CombatNode*>::iterator it;
    for (it = mCombatNodes.begin(); it != mCombatNodes.end(); ++it) {
        delete *it;
    }
    mCombatNodes.clear();
}


// A button with the stick's direction
static inline int fn_800A7C54_inline(int b, float x, float y)
{
    int v = b;
    if (fabsf(x) <= fabsf(y)) {
        if (fabsf(x) < fabsf(y)) {
            if (-0.5f > y) {
                v = b | 0x10000;
            } else if (0.5f < y) {
                v = 0x8000 | b;
            }
        }
    } else if (x < -0.5f) {
        v = b | 0x2000;
    } else if (0.5f < x) {
        v = b | 0x4000;
    }
    return v;
}

// A button press that is used up (it doesn't count again until it is let go)
static inline bool fn_800A9DB8_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return true;
    }
    return false;
}

int PlayerController::fn_800A7C54(PlayerInput* in)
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
        float x = in->mSticks[PAD_CONTROL_STICK].unk0.mX;
        float y = in->mSticks[PAD_CONTROL_STICK].unk0.mY;
        if (in->unk80_27) {
            unsigned int v = fn_800A7C54_inline(1, x, y);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(v);
        }
        if (in->unk80_25) {
            unkCC = 2;
            int v = fn_800A7C54_inline(2, x, y);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(v);
        }
        if (in->unk80_30) {
            PadState* pad = getPad(g_playerPad);
            fn_800A9DB8_inline(pad, PAD_B);
            int v = fn_800A7C54_inline(4, x, y);
            g_comboInputTimeout = 30;
            mRecentInputs.push_back(v);
        }
        mNode = findCombatNode(std::string("base_combat_node"));
        ComboLink* found = 0;
        for (unsigned int i = 0; mNode->unk68.size() > i; i++) {
            ComboLink& l = mNode->unk68[i];
            if (l.mCondition == 0) {
                unsigned int n = l.mCallupSequence.size();
                if (n && mRecentInputs.size() >= n) {
                    const unsigned int* a = (const unsigned int*)l.mCallupSequence.begin();
                    const unsigned int* b = (const unsigned int*)mRecentInputs.begin() + (mRecentInputs.size() - n);
                    unsigned int k;
                    for (k = 0; k < n; k++) {
                        unsigned int u = a[k];
                        unsigned int v = b[k];
                        if (u != v && ((u & 0x1E000) || !(v & 0x1E000) || (v & 0xFFFE1FFF) != u)) {
                            break;
                        }
                    }
                    if (k >= l.mCallupSequence.size()) {
                        found = &l;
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
            unk9C = 0;
            CombatNode* n = findCombatNode(std::string(found->mThenGoto[0].c_str()));
            if (n->mScrollId == -1 || ((int*)((char*)g_pMissionTracker + 0x1DB4))[n->mScrollId + 8]) {
                startCombatNode(in, n);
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

int PlayerController::fn_800A84F4(PlayerInput* in)
{
    // NON-MATCHING: 284 of 1337 instructions differ (ours has 16 more), starting before the call to
    // getPad.
    if (!in->unk80_22) {
        if (g_comboInputDelay) {
            if (in->unk80_27 || in->unk80_25) {
                unkE4 = 1;
            }
            g_comboInputDelay--;
        }
        if (unkE4) {
            return 0;
        }
    }
    if ((in->unk80_22 || (!g_comboInputDelay && mNode)) && !mNextNode) {
        for (unsigned int i = 0; i < mNode->unk68.size(); i++) {
            ComboLink& l = mNode->unk68[i];
            unsigned long c = l.mCondition;
            if (!c) {
                continue;
            }
            if ((c & 0x200000) && !mArmed) {
                c &= ~0x200000;
            }
            if ((c & 1) && in->unk80_27) {
                unkCC = 0;
                int k = in->unk80_27;
                PadState* pad = getPad(g_playerPad);
                fn_800A9DB8_inline(pad, k);
                c &= ~1;
            }
            if ((c & 2) && in->unk80_25) {
                unkCC = 2;
                int k = in->unk80_25;
                PadState* pad = getPad(g_playerPad);
                fn_800A9DB8_inline(pad, k);
                c &= ~2;
            }
            if ((c & 4) && in->unk80_30) {
                c &= ~4;
            }
            if ((c & 8) && in->unk80_15) {
                c &= ~8;
            }
            if ((c & 0x10) && in->unk80_21) {
                c &= ~0x10;
            }
            PadAxis st(in->mSticks[PAD_CONTROL_STICK].unk0);
            if (c & 0x2000) {
                if (fabsf(st.mX) > fabsf(st.mY) && st.mX < -0.5f) {
                    c &= ~0x2000;
                }
            } else if (c & 0x4000) {
                if (fabsf(st.mX) > fabsf(st.mY) && st.mX > 0.5f) {
                    c &= ~0x4000;
                }
            } else if (c & 0x8000) {
                if (fabsf(st.mY) > fabsf(st.mX) && st.mY > 0.5f) {
                    c &= ~0x8000;
                }
            } else if ((c & 0x10000) && fabsf(st.mY) > fabsf(st.mX) && st.mY < -0.5f) {
                c &= ~0x10000;
            }
            if (g_renderCombatStuff.getValue()) {
                queueSphere(1.5f, in->mPosition, g_yellowF);
            }
            int r = 0;
            if (c & 0x20) {
                Vec d = in->unkE0.getYAxis() * 1.5f;
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x20;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x40) {
                Vec d = -in->unkE0.getYAxis() * 1.5f;
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x40;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x100) {
                Vec d = in->unkE0.getXAxis() * 1.5f;
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        unk128 = fn_800A4E94_inline(getHeading(d) + 1.5707964f, -3.1415927f, 3.1415927f);
                        c &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x80) {
                Vec d = -in->unkE0.getXAxis() * 1.5f;
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        unk128 = fn_800A4E94_inline(getHeading(d) - 1.5707964f, -3.1415927f, 3.1415927f);
                        c &= ~0x80;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            // The diagonals clear the right-hand bit (0x100), not their own
            if (c & 0x200) {
                Vec d = in->unkE0.getYAxis() + -in->unkE0.getXAxis();
                fn_vecops_inline2(d, 1.5f);
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x800) {
                Vec d = in->unkE0.getYAxis() + in->unkE0.getXAxis();
                fn_vecops_inline2(d, 1.5f);
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x400) {
                Vec d = -in->unkE0.getYAxis() + -in->unkE0.getXAxis();
                fn_vecops_inline2(d, 1.5f);
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c & 0x1000) {
                Vec d = -in->unkE0.getYAxis() + in->unkE0.getXAxis();
                fn_vecops_inline2(d, 1.5f);
                SweepHit h;
                r = fn_800BDE64(0.125f, in->mPosition, in->mPosition + d, &h, 0x10);
                if (r) {
                    Critter* o = (Critter*)h.mThing->asCritter();
                    if (o && o->mSpecies->mFriendly == 0) {
                        c &= ~0x100;
                    }
                }
                if (g_renderCombatStuff.getValue()) {
                    queueLine(in->mPosition, in->mPosition + d, r ? g_redF : g_greenF, 1);
                    queueSphere(0.125f, in->mPosition + d, r ? g_redF : g_greenF);
                }
            }
            if (c == 0) {
                CombatNode* best = findCombatNode(std::string(l.mThenGoto[0].c_str()));
                if (best) {
                    for (unsigned int k = 1; l.mThenGoto.size() > k; k++) {
                        CombatNode* o = findCombatNode(std::string(l.mThenGoto[k].c_str()));
                        if (o->unk5C < best->unk5C) {
                            best = o;
                        }
                    }
                    mNextNode = best;
                    if (in->unk80_27 || in->unk80_25) {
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
    fn_800A6868();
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

PlayerController::~PlayerController()
{
    // NON-MATCHING: the original inlines the movement controller's destructor and calls
    // fn_800A7BC4, which ours inlines; the original's stack frame is 0x20 bytes smaller.
    loopSound(0);
    fn_800A7BC4();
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


void PlayerController::fn_800A9DB8(PlayerInput* in)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 179 of 924 instructions differ
    // (ours has 9 fewer), starting before the call to SharedVarHandle::set.
    Critter* c = mCritter;
    CircularIterator it(g_sim->unkCC.next);
    in->unk88_30 = it != CircularIterator(&g_sim->unkCC);
    if (in->unk88_30) {
        in->mPush = *(const Vec*)((char*)it.mNode + 8) - Vec(mCritter->mPosition);
    }
    int frozen = 0;
    SimRequests* s = g_sim->requests;
    if ((s->unk14 && !((int*)s->unk14)[3]) || s->unk0 || in->unk88_30 || g_movieLevel || unk1D8) {
        frozen = 1;
    }
    in->mNoControl = frozen;
    if (frozen == 1) {
        unk11C = 0.0f;
    }
    in->mCritter = c;
    in->mFrameTime = getManager()->mScaledFrameTime;
    if (g_cheatUnattendedLotus) {
        in->unk90_31 = 0;
        in->unk88_29 = 0;
        in->unk80_31 = 0;
        in->unk80_30 = 0;
        in->unk80_29 = 0;
        in->unk80_28 = 0;
        in->unk80_27 = 0;
        in->unk80_26 = 0;
        in->unk80_25 = 0;
        in->unk80_22 = 0;
        in->unk80_21 = 0;
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_18 = 0;
        in->unk80_17 = 0;
        in->unk80_16 = 0;
        in->unk80_15 = 0;
        in->unk80_14 = 0;
        in->unk80_13 = 0;
        in->unk80_12 = 0;
        in->unk80_11 = 0;
        in->unk8C = 0;
        in->mSticks[PAD_CONTROL_STICK].unk0.set(0.0f, 0.0f);
        in->mSticks[PAD_C_STICK].unk0.set(0.0f, 0.0f);
        in->unk12C = 0;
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
                in->mSticks[PAD_CONTROL_STICK].unk0.set(1.0f, 1.0f);
                break;
            default:
                in->unk80_15 = 1;
                in->unk80_16 = 1;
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
        in->unk88_29 = 0;
        in->unk8C = 0;
        in->unk80_31 = 0;
        in->unk80_30 = 0;
        in->unk80_29 = 0;
        in->unk80_28 = 0;
        in->unk80_27 = 0;
        in->unk80_26 = 0;
        in->unk80_25 = 0;
        in->unk80_22 = 0;
        in->unk80_21 = 0;
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_18 = 0;
        in->unk80_17 = 0;
        in->unk80_16 = 0;
        in->unk80_15 = 0;
        in->unk80_14 = 0;
        in->unk80_13 = 0;
        in->mSticks[PAD_CONTROL_STICK].unk0.set(0.0f, 0.0f);
        in->mSticks[PAD_C_STICK].unk0.set(0.0f, 0.0f);
        in->unk12C = 0;
        in->unk80_12 = 0;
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
        in->unk80_24 = pad->isDown(PAD_A);
        in->unk80_23 = pad->isDown(PAD_A) && !pad->mLocked[PAD_A];
        in->unk80_14 = pad->isDown(PAD_Z);
        in->unk80_13 = pad->isDown(PAD_Z) && !pad->mLocked[PAD_Z];
        in->unk80_31 = pad->isDown(PAD_B);
        in->unk80_30 = pad->isDown(PAD_B) && !pad->mLocked[PAD_B];
        in->unk80_28 = pad->isDown(PAD_A);
        in->unk80_27 = fn_800A9DB8_inline(pad, PAD_A);
        in->unk80_26 = pad->isDown(PAD_X);
        in->unk80_25 = fn_800A9DB8_inline(pad, PAD_X);
        in->unk80_22 = pad->isDown(PAD_L);
        in->unk80_21 = pad->isDown(PAD_L) && !pad->mLocked[PAD_L];
        in->unk80_20 = 0;
        in->unk80_19 = 0;
        in->unk80_16 = pad->isDown(PAD_Y);
        in->unk80_15 = pad->isDown(PAD_Y) && !pad->mLocked[PAD_Y];
        in->unk80_18 = pad->isDown(PAD_R);
        in->unk80_17 = pad->isDown(PAD_R) && !pad->mLocked[PAD_R];
        in->unk80_12 = pad->mAxes[PAD_DPAD].mY < -0.5;
        if (g_renderFadeOut.getValue() && g_sim->fader->fn_v02()->mW != 0.0f) {
            in->unk80_18 = 0;
            in->unk80_17 = 0;
        }
        in->unk80_29 = 0;
        in->unk88_29 = mNode != 0;
        in->unk8C = mNode ? mNode->mNoAutoOrient != 0 : 0;
        // The sticks, unless they are still held from before
        const PadAxis& l = pad->mAxes[PAD_CONTROL_STICK];
        if (g_leftStickHeld && fastSqrt(l.mX * l.mX + l.mY * l.mY) > 0.1) {
            in->mSticks[PAD_CONTROL_STICK].unk0.set(0.0f, 0.0f);
        } else {
            g_leftStickHeld = 0;
            in->mSticks[PAD_CONTROL_STICK].unk0 = l;
        }
        const PadAxis& r = pad->mAxes[PAD_C_STICK];
        if (g_rightStickHeld && fastSqrt(r.mX * r.mX + r.mY * r.mY) > 0.1f) {
            in->mSticks[PAD_C_STICK].unk0.set(0.0f, 0.0f);
        } else {
            g_rightStickHeld = 0;
            in->mSticks[PAD_C_STICK].unk0 = r;
        }
        in->mSticks[PAD_DPAD].unk0 = pad->mAxes[PAD_DPAD];
        in->unk144 = unk1A0;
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
        g_padJumpButton.set(in->unk80_31);
        g_padAttack1Button.set(in->unk80_28);
        g_padAttack2Button.set(in->unk80_26);
        g_padGuardButton.set(in->unk80_22);
        g_padFirstPersonButton.set(in->unk80_20);
        g_padVengeanceButton.set(in->unk80_18);
        g_padStick1X.set(in->mSticks[PAD_CONTROL_STICK].unk0.mX);
        g_padStick1Y.set(in->mSticks[PAD_CONTROL_STICK].unk0.mY);
        in->unk12C = mState == 1 || (mState == 19 && mCritter->mAnim == 0xDB);
    }
    Thing* cam = (Thing*)g_sim->cameraStack->top();
    in->mCameraHeading = getHeading(cam->getRotation());
    in->mSticks[PAD_CONTROL_STICK].unk8 = fastSqrt(in->mSticks[PAD_CONTROL_STICK].unk0.mX * in->mSticks[PAD_CONTROL_STICK].unk0.mX + in->mSticks[PAD_CONTROL_STICK].unk0.mY * in->mSticks[PAD_CONTROL_STICK].unk0.mY);
    in->mSticks[PAD_CONTROL_STICK].unkC = getHeadingAlt(*(const Vec*)&in->mSticks[PAD_CONTROL_STICK].unk0.mX) + in->mCameraHeading;
    in->mSticks[PAD_C_STICK].unk8 = fastSqrt(in->mSticks[PAD_C_STICK].unk0.mX * in->mSticks[PAD_C_STICK].unk0.mX + in->mSticks[PAD_C_STICK].unk0.mY * in->mSticks[PAD_C_STICK].unk0.mY);
    in->mSticks[PAD_C_STICK].unkC = getHeadingAlt(*(const Vec*)&in->mSticks[PAD_C_STICK].unk0.mX) + in->mCameraHeading;
    in->mSpecies = c->mSpecies;
    in->mTargetHeading = unk128;
    in->mOrientation = c->getRotation();
    if (mGround.get() && (mGround->mFlags & 0x20000000)) {
        Quat r = mGround->getRotation();
        Quat d = r * mGroundRotation.inverse();
        float l = d.lengthSquared();
        float k = fastRsqrt(l);
        if (d.mW < 0.0f) {
            k = -k;
        }
        d.mX *= k;
        d.mW *= k;
        d.mY *= k;
        d.mZ *= k;
        mGroundRotation = r;
        in->mOrientation *= d;
        in->mTargetHeading += getHeading(d);
    }
    in->mHeading = getHeading(in->mOrientation);
    in->unkA0 = c->mPosition;
    in->mPosition = in->unkA0;
    moveDirection(in);
    fn_800A4FAC(in);
    in->unkE0.toMatrix(in->mRotation);
    fn_800BCC10(in->mPitch);
    in->mWaterHeight = 0.0f;
    fn_80149A1C((BoxTree*)g_sim->things, c->mPosition, c, &in->mGround, &in->mWaterHeight, 1);
    Vec p = c->mPosition;
    c->mWaterHeight = in->mWaterHeight;
    if (!(in->mGround.mFlags & 8)) {
        in->mGround.mSpeed.set(0.0f, 0.0f, 0.0f);
    }
    DamageTable::getTable()->fn_80085C40((const char*)in->mGround.mName);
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

// A place to put the player back (the sim's request)
struct PlayerReset {
    /* 0x00 */ Vec unk0;
    /* 0x0C */ Quat unkC;
    /* 0x1C */ unsigned short mCell;
};

int PlayerController::fn_800AAC28()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 56 of 132 instructions differ
    // (ours has 1 more), starting before the call to PlayerController::fn_800BDE64.
    Critter* c = mCritter;
    PlayerReset* r = (PlayerReset*)g_sim->requests->mPlayerStart;
    if (r) {
        Vec p = r->unk0;
        g_smoothedSpeed = 0.0f;
        SweepHit hit;
        Vec down = p + Vec(0.0f, 0.0f, -100.0f);
        int h = fn_800BDE64(0.0f, p, down, &hit, 0x10);
        if (h) {
            p = hit.mPoint;
        }
        Vec up = p + Vec(0.0f, 0.0f, g_playerHeight);
        CellId cell;
        cell.mIndex = r->mCell;
        c->fn_8006B0C8(up, 0, p, r->unkC, (LevelCell*)fn_80143410(g_sim, &cell));
        g_sim->requests->mPlayerStart = 0;
        g_sim->requests->unkC = (int)r;
        unk128 = getHeading(mCritter->getRotation());
        if (h) {
            mState = 0;
        } else {
            mState = 1;
            forgetGround();
        }
        return 1;
    }
    return 0;
}

void PlayerController::fn_800AAE34(float g, MoverState* m, PlayerInput* in, const Vec& push, int a)
{
    // NON-MATCHING: largely different code; the original's stack frame is 0x38 bytes larger; the
    // original copies a struct field by field where ours copies words; 95 of 92 instructions differ
    // (ours has 6 fewer), starting before the call to MoverState::fn_80099B2C.
    m->unk34 = a;
    m->mRadius = g_playerRadius;
    m->mHeight = unk1F0;
    m->mThing = in->mCritter;
    m->mTime = in->mFrameTime;
    m->mPosition = in->unkA0;
    m->mVelocity = Vec(CritterController::mVelocity.mX - 0.0f, CritterController::mVelocity.mY - 0.0f,
                   CritterController::mVelocity.mZ - g * in->mFrameTime);
    m->unk28 = push;
    m->unk38 = 0;
    m->mGround = 0;
    m->mGroundPoint = Vec(0.0f, 0.0f, 0.0f);
    m->mGroundLocal = Vec(0.0f, 0.0f, 0.0f);
    m->unk38 = unk1D4_0;
    m->fn_80099B2C();
    unk1D4_0 = 0;
}


// Whether a ground normal is too steep to stand on
static inline int fn_800AC850_inline(const Vec& n)
{
    return n.mZ <= 0.7071f;
}

// Whether a ground normal is too steep to walk on
static inline int fn_800AAFA4_inline(const Vec& n)
{
    return n.mZ <= 0.6f;
}

void PlayerController::fn_800AAFA4(PlayerInput* in, MoverState* m, SweepHit* g)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 158 of
    // 428 instructions differ (ours has 10 fewer), starting before the call to getElapsed.
    int flag = mState & 0x100;
    int state = mState & ~0x100;
    if (!g->mThing) {
        mState = flag | 1;
        return;
    }
    if (m->mNewVelocity == Vec(0.0f, 0.0f, 0.0f)) {
        float vz = m->mVelocity.mZ;
        if (vz < in->mFrameTime * -50.0f * 0.5f) {
            float speed = fastSqrt(m->mVelocity.lengthSquared());
            if (vz < -speed * 0.866f) {
                mGroundNormal.set(0.0f, 0.0f, 1.0f);
                if (state && m->mNewVelocity.mZ - m->mVelocity.mZ >= g_hurtingFallSpeed && getElapsed() > 0.5f) {
                    fn_800B2924(in, m);
                    return;
                }
                mState = flag;
                unk1D4_0 = 1;
                return;
            }
        }
    }
    if (0.0f < in->mGround.mSpeed.mZ) {
        mState = flag | 1;
        return;
    }
    mGroundNormal = g->mNormal;
    Critter* who = (Critter*)g->mThing->asCritter();
    if (!who && fn_800AAFA4_inline(mGroundNormal)) {
        Critter* c = mCritter;
        if (c->mAnim == 0x5F) {
            SweepHit h;
            Vec v = c->getVelocity() * in->mFrameTime;
            Vec to = c->mPosition + v;
            if (fn_80149624((BoxTree*)g_sim->things, mCritter, in->unkA0, to, 0.0f, g_playerRadius, g_playerRadius, 0x20, &h) &&
                h.mThing && !h.mThing->asCritter() && (h.mThing->mFlags & 0x10)) {
                float hd = getHeading(h.mThing->getRotation());
                if (fabsf(hd - in->mNewHeading) < 0.7853982f && unk130 != 6) {
                    CritterController::mVelocity = Vec(0.0f, 0.0f, 0.0f);
                    fn_800A9DB8_inline(getPad(g_playerPad), PAD_B);
                    mState = 6;
                    mLadder = h.mThing;
                    unk1A8 = 0;
                    unk1B0 = 0;
                    unk1B4 = 0;
                    return;
                }
            }
        }
        mState = flag | 1;
        return;
    }
    bool slip = false;
    if ((g->mSurface.mFlags & 1) || fn_800AC850_inline(g->mNormal)) {
        slip = true;
    }
    if (!slip) {
        if (state == 1) {
            float d = m->mNewVelocity.mZ - m->mVelocity.mZ;
            if (d < g_hurtingFallSpeed && d > g_hurtingFallSpeed * 0.25f) {
                if (isSand(&g->mSurface)) {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
                } else if (isGrass(&g->mSurface)) {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
                } else {
                    playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
                }
            }
        }
        if (state && (((m->mNewVelocity.mZ - m->mVelocity.mZ) >= g_hurtingFallSpeed && 0.5f < getElapsed()) || unk1B0)) {
            fn_800B2924(in, m);
            return;
        }
        SweepHit h;
        Vec down(in->mPosition.mX - 0.0f, in->mPosition.mY - 0.0f, in->mPosition.mZ - (g_playerHeight + 0.3f));
        if (!fn_80149624((BoxTree*)g_sim->things, mCritter, in->mPosition, down, 0.0f, 0.0f, 0.0f, 0x10, &h)) {
            mGroundNormal = g->mNormal;
            mState = 0;
            return;
        }
        mGroundNormal = h.mNormal;
        if ((h.mSurface.mFlags & 1) == 0 && 0.7071f < h.mNormal.mZ) {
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
int PlayerController::fn_800BDE64(float radius, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask)
{
    return fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, radius, radius, mask, hit);
}

// 0x800BDEC0
int PlayerController::groundBelow(float time, const Vec& from, const Vec& to, SweepHit* hit)  // the ground below
{
    return fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, time, g_playerRadius, unk1F0, 0x10, hit);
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
    if (in->unk80_30) {
        fn_800A9DB8_inline(getPad(g_playerPad), PAD_B);
        return 1;
    }
    return 0;
}

// 0x800BE190
int PlayerController::slash(PlayerInput* in)  // a slash
{
    if (!in->unk80_27) {
        if (!g_slashQueued) {
            return 0;
        }
    } else if (!g_slashQueued) {
        PadState* pad = getPad(g_playerPad);
        fn_800A9DB8_inline(pad, PAD_A);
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
    if (in->unk80_25) {
        mState = 7;
        mAttackDamage = g_overheadDamage;
    }
    return in->unk80_25;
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
        if (!fn_800063C4()) {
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
            return fn_80005A98(0x21, 0);
        }
        if (randomInt(100) < 5) {
            return fn_80005A98(0x1D, 0);
        }
        return fn_80005A98(0xC, 0);
    }
    if ((unsigned int)(arg - 0xC) < 0x19) {
        if (!fn_800063C4()) {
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
    EffectHandle fx;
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
    fx.fn_800FE2E8(name, &cells, 1, 0, &matrix, -1);
}

// 0x800AB9AC
void PlayerController::fn_800AB9AC()  // the sword swing's sound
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
static inline bool fn_800ABAD4_inline(float a, float b, float t)
{
    int between = (a < t) != (b < t);
    if (b < a) {
        return !between;
    }
    return between;
}

void PlayerController::fn_800ABAD4(PlayerInput* in)  // on the ground
{
    // NON-MATCHING: the original keeps the foot's height in lbl_803BFE44; also a float test the
    // original has in the bso form (cror + bso; unsolved, see CLAUDE.md), and its stack frame is
    // 0x28 bytes smaller.
    Vec v = in->unk108 * (in->mMoveAmount * in->mSpecies->mRunSpeed);
    Vec push = v - mGroundNormal * (fn_vecops_inline(v, mGroundNormal) / fn_vecops_inline(mGroundNormal, mGroundNormal));
    fn_vecops_inline2(push, fastSqrt(v.lengthSquared()));
    Vec dir = push;
    SweepHit h;
    fn_vecops_inline2(dir, g_ladderLookAhead);
    Vec from = in->mPosition + Vec(0.0f, 0.0f, -g_playerHeight * 0.5f);
    Vec to = from + dir;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.05f, 0.05f, 0x20, &h) &&
        h.mThing && !h.mThing->asCritter() && ((h.mThing->mFlags & 8) || (h.mThing->mFlags & 0x20))) {
        float d = getHeading(h.mThing->getRotation()) - in->mNewHeading;
        if (((h.mThing->mFlags & 0x20) && 2.3561945f < fabsf(d)) ||
            ((h.mThing->mFlags & 8) && fabsf(d) < 0.7853982f)) {
            mState = 6;
            mLadder = h.mThing;
            return;
        }
    }
    MoverState m;
    fn_800AAE34(50.0f, &m, in, push, 0);
    CritterController::mVelocity = m.mNewVelocity;
    SweepHit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec top = m.mNewPosition + up;
    Vec bottom = m.mNewPosition - up;
    Vec foot;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, top, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        foot = ((bottom - top) * g.mTime) + top;
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
        float z = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < z) {
            z = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = z;
    } else {
        if (m.unk168) {
            float z = CritterController::mVelocity.mZ;
            if (z > m.mHits.mPointVelocity.mZ) {
                z = m.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        }
        foot = m.mNewPosition;
    }
    Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
    if (isLethal(&g.mSurface)) {
        // Lethal ground
        Critter* p = (Critter*)g_sim->playerCritter;
        p->setHealth(0);
        ((Critter*)g_sim->playerCritter)->playAnim(99, 4);
        mState = 13;
        return;
    }
    bool step = false;
    float speed = fastSqrt(push.mX * push.mX + push.mY * push.mY);
    Species* params = in->mSpecies;
    int a = mCritter->mAnim;
    int busy = fn_800063C4();
    if (!(a == 0x7B || a == 0x49 || a == 0x2C || a == 0x2D || a == 0x2E || a == 0xDC || a == 0xEA || a == 0xEB) || busy) {
        int n = -1;
        int mode = 2;
        if (0.5f > in->mSticks[PAD_CONTROL_STICK].unk8 && speed < (params->mWalkSpeed / 10.0f)) {
            if (a != 0x2C || busy) {
            n = idleAnim();
            if (n == 1 || n == 9 || n == 10) {
                mode = 2;
            } else {
                mode = 4;
            }
        }
        } else {
            if (speed <= params->mWalkSpeed) {
                step = true;
                n = mArmed ? 0x25 : 0x28;
            } else {
                if (!(params->mRunSpeed * 0.8 < speed)) {
                    n = mArmed ? 0x26 : 0x29;
                    step = true;
                } else {
                    step = true;
                    n = mArmed ? 0x27 : 0x2A;
                }
            }
        }
        if (n != -1) {
            if (a != n) {
                if (isLowHealth() && !(n != 0x28 && n != 0x25 && n != 0x29 && n != 0x26 && n != 0x2A && n != 0x27 &&
                                       n != 9)) {
                    playAnim(10, 2);
                    mCritter->mAnimPlayer->fn_800F4ED8(0.5f, 0);
                    playAnim(n, mode | 8);
                    mCritter->mAnimPlayer->fn_800F4ED8(0.5f, 0);
                } else {
                    playAnim(n, mode);
                }
                step = false;
                if (0x2B < a) {
                    if (a < 0x2F) {
                        if (!busy) {
                            mCritter->mAnimPlayer->mBlendTime = 0.5f;
                        }
                    } else {
                        if (a < 0x5F && 0x5C < a) {
                        mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
                    }
                    }
                }
            }
            setAnimSpeed(getAnimSpeed(speed, n));
        }
    } else {
        AnimPlayer* anim = mCritter->mAnimPlayer;
        if (a == 0x49) {
            fn_800BA4CC(in, 1);
            return;
        }
        if ((unsigned int)(a - 0x2D) < 2 && speed < 0.0f) {
            if (mArmed) {
                playAnim(0xB0, 4);
            } else {
                playAnim(0xAF, 4);
            }
            if (a == 0x2E) {
                anim->mBlendTime = in->mFrameTime * 0.125f;
            } else {
                anim->mBlendTime = in->mFrameTime * 0.5f;
            }
            return;
        }
        if (a == 0x2E) {
            setAnimSpeed(getAnimSpeed(speed, 0x2E));
            if (speed <= params->mWalkSpeed) {
                float t = anim->getProgress() * anim->getLength();
                if (0.0f < speed) {
                    playAnim(0x2D, 4);
                    setAnimSpeed(getAnimSpeed(speed, 0x2D));
                    anim->setTime(t);
                    anim->mBlendTime = 0.25f;
                }
            }
        } else if (a == 0x2C && 0.0f < speed) {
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
        if (fn_800ABAD4_inline(unk1E4, unk1E8, 0.1f)) {
            which = 0;
            snd = "characters/jack3/sounds/footstep_sand02";
        }
        if (fn_800ABAD4_inline(unk1E4, unk1E8, 0.6f)) {
            which = 1;
            snd = "characters/jack3/sounds/footstep_sand03";
        }
        if (which != -1) {
            int s;
            if (isSand(&g.mSurface)) {
                s = 0;
            } else if (isGrass(&g.mSurface)) {
                s = 1;
            } else {
                s = 2;
            }
            SurfaceInfo unused;
            if (wet) {
                s = 3;
            }
            snd = steps[s * 2 + which];
        }
        if (snd) {
            playSoundRandomPitch(0.433f, snd, 0);
        }
    }
    in->mCritter->fn_8006B21C(0.0f, foot, 0, below, in->unkE0);
    SweepHit* under = &g;
    if (m.mHits.mThing && (!g.mThing || g.mNormal.mZ < m.mHits.mNormal.mZ)) {
        under = &m.mHits;
    }
    fn_800AAFA4(in, &m, under);
    if (m.mGround) {
        groundAfterMove(in, &m);
    } else {
        fn_800B32D4(in, &g);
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
    if ((mCritter->mAnim == 0x49 && !fn_800063C4()) || (!thrown && !in->unk80_30)) {
        return 0;
    }
    fn_800A9DB8_inline(getPad(g_playerPad), PAD_B);
    float up = fastSqrt((g_jumpHeight + g_jumpHeight) * 50.0f);
    Thing* thing = mGround.get();
    if (thing) {
        bool slip = false;
        const Vec& normal = mGroundNormal;
        if ((mSurface.mFlags & 1) || fn_800AC850_inline(normal)) {
            slip = true;
        }
        if (slip && !thrown) {
            CritterController::mVelocity.mZ = in->mVelocity.mZ;
            CritterController::mVelocity += mGroundNormal * up;
            goto jumped;
        }
    }
    CritterController::mVelocity.mZ = in->mVelocity.mZ;
    CritterController::mVelocity += fn_800A4E94_inline5() * up;
jumped:
    playAnim(0x5D, 4);
    Vec below = in->mPosition - fn_800A4E94_inline5() * g_playerHeight;
    mCritter->fn_8006B21C(0.0f, in->mPosition, 0, below, in->unkE0);
    unk17C = in->unkE0;
    mState = 1;
    forgetGround();
    if (!thrown) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpstart_sand", 0);
    }
    unk1A8 = 1;
    unk164 = 0;
    unk1AC = 0;
    unk1B0 = 0;
    unk1B4 = 0;
    return 1;
}

int PlayerController::fn_800ACB44(PlayerInput* in)  // starts a combo
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `lfs f0, 0x4(r9)` near the
    // call to PlayerController::broadcast.
    if (!g_startingCombo) {
        CombatNode* cur = mNode;
        g_startingCombo = 1;
        if (!cur) {
            mNode = findCombatNode(std::string("base_combat_node"));
            if (fn_800A84F4(in)) {
                broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                startCombatNode(in, mNextNode);
                return 1;
            }
        }
    }
    g_startingCombo = 0;
    mNode = 0;
    unkE4 = 0;
    return 0;
}

// 0x800ACC48
int PlayerController::fn_800ACC48(PlayerInput* in)  // the bow
{
    if (!in->unk80_27 && !in->unk80_25 && !g_bowButtonTaken) {
        return 0;
    }
    if (in->unk80_27 && !g_bowButtonTaken) {
        PadState* pad = getPad(g_playerPad);
        fn_800A9DB8_inline(pad, PAD_A);
        g_bowButtonTaken = 1;
    } else if (in->unk80_25 && !g_bowButtonTaken) {
        PadState* pad = getPad(g_playerPad);
        fn_800A9DB8_inline(pad, PAD_X);
        g_bowButtonTaken = 1;
    }
    unk19C = 1;
    g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
    if (-6.25f < CritterController::mVelocity.mZ) {
        if (unk1B0) {
            unk1B4 = 1;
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
                if (in->unk80_27) {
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

int PlayerController::fn_800ACEB0(PlayerInput* in)  // guards
{
    // NON-MATCHING: 17 of 172 instructions differ (ours has 1 fewer), starting before the call to
    // getPad.
    if (mCritter->fn_8006B860()) {
        if (0.25f < in->mSticks[PAD_C_STICK].unk8) {
            unk9C = 0;
        }
        unk128 = in->mNewHeading;
        fn_800BA4CC(in, 0);
        unk9C++;
        if (fn_800063C4()) {
            playAnim(fn_80005A98(0x52, 1), 2);
            mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 5.0f;
        }
        if (!in->unk80_22 || (!g_disableGuardTimer.getValue() && unk9C > g_maxGuardFrames)) {
            if (mCritter->mAnim == 0x56 && !fn_800063C4()) {
                return 1;
            }
            mCritter->fn_8006B858(0);
            g_smoothedSpeed = 0.0f;
            mRecentInputs.clear();
            mState = 0;
            return 0;
        }
        return 1;
    }
    if (in->unk80_21 || (in->unk80_22 && unk130 == 7)) {
        PadState* pad = getPad(g_playerPad);
        int down = pad->mButtons[PAD_L] > 0.0f;
        if (down && !pad->mLocked[PAD_L]) {
            pad->mLocked[PAD_L] = 1;
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
        mState = 12;
        if (unk130 != 7) {
            playAnim(0x56, 5);
        } else {
            playAnim(fn_80005A98(0x52, 1), 2);
            mCritter->mAnimPlayer->mBlendTime = in->mFrameTime * 8.0f;
        }
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/guard", 0);
        if (!mArmed) {
            g_sword->unsheathe();
            mArmed = 1;
        }
        mCritter->fn_8006B858(1);
        unk9C = 0;
        return 1;
    }
    if (mState == 12) {
        mCritter->fn_8006B858(0);
        g_smoothedSpeed = 0.0f;
        mRecentInputs.clear();
        mState = 0;
    }
    return 0;
}

BoneSphere PlayerController::fn_800AD160(const char* bone)  // a bone's sphere
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 46 of 79 instructions differ
    // (ours has 8 more), starting before the call to PSMTX44Concat.
    int b = mCritter->findBone(bone);
    BoneInfo bm;
    mCritter->getBone(b, &bm);
    Mat m;
    mCritter->getMatrix(m);
    PSMTX44Concat(bm.mMatrix.mValues, m.mValues, m.mValues);
    Vec p;
    transformPoint(m, Vec(0.0f, 0.0f, 0.0f), p);
    BoneSphere r;
    r.unk0 = p;
    r.mRadius = bm.mRadius;
    return r;
}

// A hit with only the type, who and where (type 3)
struct SimpleHitMessage {
    SimpleHitMessage(int type, Critter* by, const Vec& at) : unk0(type), unk4(by), unk8(at) {}

    /* 0x00 */ int unk0;
    /* 0x04 */ Critter* unk4;
    /* 0x08 */ Vec unk8;
};

int PlayerController::fn_800AD27C(PlayerInput* in, const SweepHit* h)  // the sword hits
{
    // NON-MATCHING: an if/else is laid out the other way round; 39 of 190 instructions differ,
    // starting before the call to DynamicMusic::combatStarted.
    unsigned int frames = (unsigned int)(g_hitRumbleDuration * 60.0f);
    g_hitRumbleFrames = g_hitRumbleFrames < frames ? frames : g_hitRumbleFrames;
    bool hurt = false;
    Critter* c = (Critter*)h->mThing->asCritter();
    if (c) {
        if (!c->mSpecies->mFriendly) {
        CombatNode* n = mNode;
        float dmg = 3.0f;
        if (n) {
            dmg = n->mDamage;
        }
        int a = mCritter->mAnim;
        float d = g_jumpAttackADamage;
        if (a != 0x4B) {
            d = dmg;
            if (a == 0x4C) {
                d = g_jumpAttackBDamage;
            }
        }
        if (in->unk80_18 && mCritter->mHonor != 0.0f) {
            d = d + d;
        }
        int elem = g_sword->mElement;
        float amount = d * g_pMissionTracker->fn_80093A94_inline3();
        float kb = 0.0f;
        if (n) {
            kb = n->mKnockback;
        }
        int health = c->mHealth;
        g_dynamicMusic.combatStarted();
        c->handleMessage(tempPtr(HitMessage(mCritter, h->mPoint, kb, (int)amount, elem, 0)));
        hurt = c->mHealth != health;
        if (hurt) {
            unkA0 = 1;
        }
        if (c->mHealth < 1) {
            unkA4++;
            if (c->mSpecies->mCinematicDeath) {
                unkA4 = lbl_803BEB80;
            }
        }
        CameraMessage landed(0x21, 0, elem);
        ((Thing*)g_sim->playerCritter)->handleMessage(&landed);
    }
    } else {
        h->mThing->handleMessage(tempPtr(SimpleHitMessage(3, mCritter, h->mPoint)));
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
    EffectHandle fx;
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
    fx.fn_800FE22C("characters/jack3/fx/fx_monster_hit", &cells, 1, 0, &matrix, getEffectScheduler(), 9);
    char unused[0x118];  // the original's frame has 0x118 more bytes of locals that no instruction uses
}

void PlayerController::fn_800AD580(const Vec& at)  // a sword hit's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    EffectHandle fx;
    Vec d = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    Quat q = rotationFromDirection(d, 0.0f);
    Mat r;
    q.toMatrix(r);
    Mat t;
    makeTranslation(t, at);
    Mat s;
    PSMTX44Scale(s.mValues, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    fn_801948A8(spin, axis, randomFloat(-360.0f, 360.0f));
    r = r * spin;
    Mat m;
    m = r * s * t;
    {
        CellId id = getThingCell(mCritter);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        fx.fn_800FE22C("characters/jack3/fx/fx_sword_hit", &cells, 1, 0, &m, getEffectScheduler(), 9);
    }
    hitSparks(at);
}

void PlayerController::fn_800ADA30(const Vec& at)  // a sword miss's effect
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 86 of 300 instructions differ
    // (ours has 2 fewer), starting before the call to __14Class_800FE1A0.
    EffectHandle fx;
    Vec d = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    Quat q = rotationFromDirection(d, 0.0f);
    Mat r;
    q.toMatrix(r);
    Mat t;
    makeTranslation(t, at);
    Mat s;
    PSMTX44Scale(s.mValues, 2.0f, 2.0f, 2.0f);
    Mat spin;
    Vec axis = ((Thing*)g_sim->cameraStack->top())->getCenter() - at;
    fn_801948A8(spin, axis, randomFloat(-360.0f, 360.0f));
    r = r * spin;
    Mat m;
    m = r * s * t;
    {
        CellId id = getThingCell(mCritter);
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        fx.fn_800FE22C("characters/jack3/fx/fx_sword_miss", &cells, 1, 0, &m, getEffectScheduler(), 9);
    }
    hitSparks(at);
}


// The limbs' bones (L_toe, R_toe, L_middle1, R_middle1, sword): defined at the top of the file
// (their strings come right after the header's bone names in .rodata).

// A limb's sweep from where it was to where it is: hits what is in the way, once per attack
static inline int fn_800ADEE0_inline(PlayerController* self, PlayerInput* in, int limb,
                                     const BoneSphere& prev, const BoneSphere& cur,
                                     SweepHit& h)
{
    if (cur.mRadius == 0.0f) {
        return 0;
    }
    bool moved = false;
    if (cur.unk0.mX != prev.unk0.mX || prev.unk0.mY != cur.unk0.mY || prev.unk0.mZ != cur.unk0.mZ ||
        prev.mRadius != cur.mRadius) {
        moved = true;
    }
    if (!moved) {
        return 0;
    }
    Vec from = prev.unk0;
    Vec to = cur.unk0;
    if (!fn_80149624((BoxTree*)g_sim->things, self->mCritter, from, to, 0.0f, cur.mRadius, cur.mRadius, 0x10, &h) ||
        self->limbHitAlready(limb, h.mThing)) {
        return 0;
    }
    LimbHit e;
    e.unk0 = h.mThing;
    e.mLimb = limb;
    e.mFrame = g_sim->scheduler->mFrame;
    self->mLimbHits.push_back(e);
    if (self->fn_800AD27C(in, &h)) {
        self->fn_800AD580(h.mPoint);
    } else {
        self->fn_800ADA30(h.mPoint);
    }
    return 1;
}

int PlayerController::fn_800ADEE0(PlayerInput* in)  // kicks and punches
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 381 of 1158 instructions differ (ours has 8 more), starting before the call
    // to PlayerController::fn_800AD160.
    static BoneSphere s_lastLimbPositions;  // where the limbs were last frame
    static BoneSphere s_lastRightToe;
    static BoneSphere s_lastLeftHand;
    static BoneSphere s_lastRightHand;
    BoneSphere lToe;
    BoneSphere rToe;
    BoneSphere lHand;
    BoneSphere rHand;
    if (mCritter->mAnimPlayer && mNode) {
        rToe = fn_800AD160((g_playerBoneNames[1]));
        lToe = fn_800AD160(g_playerBoneNames[0]);
        rHand = fn_800AD160(g_playerBoneNames[3]);
        lHand = fn_800AD160(g_playerBoneNames[2]);
    }
    if (0.1f > mCritter->mAnimPlayer->getProgress()) {
        s_lastRightToe = rToe;
        s_lastLimbPositions = lToe;
        s_lastRightHand = rHand;
        s_lastLeftHand = lHand;
    }
    int hit = 0;
    SweepHit h;
    if (fn_800ADEE0_inline(this, in, 1, s_lastRightToe, rToe, h)) {
        kickSound();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 0, s_lastLimbPositions, lToe, h)) {
        kickSound();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 3, s_lastRightHand, rHand, h)) {
        punchSound();
        hit = 1;
    }
    if (fn_800ADEE0_inline(this, in, 2, s_lastLeftHand, lHand, h)) {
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
        if (mLimbHits[i].mLimb == limb && mLimbHits[i].unk0 == thing) {
            if (g_sim->scheduler->mFrame - mLimbHits[i].mFrame < 31) {
                return 1;
            }
            mLimbHits[i].unk0 = 0;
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
            mLimbHits[i].unk0 = 0;
        }
    }
}

// Sweeps a segment against the world for the character. The original keeps the radii in saved
// FPRs across the sweeps, so they were this inline's parameters.
static inline int fn_800AF188_inline(Critter* c, float t, float r, const Vec& a, const Vec& b,
                                     SweepHit* h)
{
    return fn_80149624((BoxTree*)g_sim->things, c, a, b, t, r, r, 0x10, h);
}

int PlayerController::fn_800AF188(PlayerInput* in)  // the sword's blade
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 205 of 470 instructions differ (ours has 2 more),
    // starting before the call to AnimPlayer::getTime.
    static Vec s_lastTip;  // the tip, last frame
    int ret = 0;  // the hilt
    static Vec s_lastSwordHilt;
    AnimPlayer* a = mCritter->mAnimPlayer;
    Vec tip;
    Vec sw;
    Vec hilt;
    if (a) {
        a->fn_800F4CA0(a->getTime(), "m_sword_switch", mCritter->mResource, &sw.mX, 8, 11);
        tip = Vec(fn_800AD160("m_swordtip").unk0);
        hilt = Vec(fn_800AD160("m_gun").unk0);
    }
    if (unkD0 || sw.mY == 0.0f) {
        s_lastTip = tip;
        s_lastSwordHilt = hilt;
        return 0;
    }
    {
        SweepHit h;
        bool moved = false;
        if (s_lastTip.mX != tip.mX || s_lastTip.mY != tip.mY || s_lastTip.mZ != tip.mZ) {
            moved = true;
        }
        if (moved) {
            Vec end = hilt + (tip - hilt).normalized();
            bool hit = false;
            if (fn_800AF188_inline(mCritter, 0.0f, 0.125f, hilt, end, &h) ||
                fn_800AF188_inline(mCritter, 0.0f, 0.125f, s_lastTip, tip, &h) ||
                fn_800AF188_inline(mCritter, 0.0f, 0.125f, s_lastSwordHilt, tip, &h) ||
                fn_800AF188_inline(mCritter, 0.0f, 0.125f, s_lastTip, hilt, &h) ||
                fn_800AF188_inline(mCritter, 0.0f, 0.125f, s_lastSwordHilt, hilt, &h)) {
                hit = true;
            }
            if (hit) {
                if (!limbHitAlready(9, h.mThing)) {
                    LimbHit e;
                    e.unk0 = h.mThing;
                    e.mLimb = 9;
                    e.mFrame = g_sim->scheduler->mFrame;
                    mLimbHits.push_back(e);
                    ret = 1;
                    if (fn_800AD27C(in, &h)) {
                        fn_800AD580(h.mPoint);
                    } else {
                        fn_800ADA30(h.mPoint);
                        hitSparks(h.mPoint);
                    }
                    h.mThing->asCritter();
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


void PlayerController::fn_800AF8D8(PlayerInput* in)  // attacking
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 305 of 496 instructions differ (ours has 11 fewer),
    // starting before the call to getPad.
    if (in->unk80_21 && mNextNode) {
        PadState* pad = getPad(g_playerPad);
        fn_800A9DB8_inline(pad, PAD_L);
        mNextNode = 0;
        return;
    }
    if (mNode) {
        if (!mArmed) {
            g_sword->unsheathe();
            playCritterSound("characters/jack3/sounds/sheath_out", 0);
        }
        mArmed = 1;
        mCritter->fn_8006B858(1);
        fn_800AF188(in);
        fn_800ADEE0(in);
        unkD0 = 0;
        if (mNextNode && pastSwordSwitch()) {
            broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 0)), 1);
            startCombatNode(in, mNextNode);
            broadcast(5.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1D, 0, 0)), 1);
        } else {
            if (fn_800063C4()) {
                if (in->unk80_22) {
                    g_rightStickHeld = 1;
                    mState = 12;
                } else {
                    mCritter->fn_8006B858(0);
                    mState = 0;
                }
                mNode = 0;
                mNextNode = 0;
                broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
            } else {
                fn_800A84F4(in);
            }
        }
    }
    Quat turn;
    Vec move;
    mCritter->mAnimPlayer->fn_800F109C(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec d = move.normalized();
    // No moving off a ledge while attacking
    SweepHit h;
    Vec from = d + in->unkA0;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    MoverState m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    SweepHit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec bottom = m.mNewPosition - up;
    Vec foot = m.mNewPosition;
    CritterController::mVelocity = m.mNewVelocity;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * g.mTime) + foot;
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
        float z = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < z) {
            z = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = z;
    } else {
        if (m.unk168) {
            float z = CritterController::mVelocity.mZ;
            if (m.mHits.mPointVelocity.mZ < z) {
                z = m.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        }
    }
    if (isLethal(&g.mSurface)) {
        mNextNode = 0;
        mNode = 0;
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->fn_8006B21C(0.0f, foot, 0, below, in->unkE0);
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

// Messages for the camera on a ladder (0x18: let go of the player's heading; 0x1B: the heading's
// limits; 0x1C: the pitch)
struct LadderCameraMessage {
    LadderCameraMessage(int a, int b) : unk0(a), unk4(b) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};
struct Struct_800B0098_Cam2 {
    Struct_800B0098_Cam2(int a, int b, float c, float d, int e) : unk0(a), unk4(b), unk8(c), unkC(d), unk10(e) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ int unk10;
};
struct Struct_800B0098_Cam3 {
    Struct_800B0098_Cam3(int a, int b, float c, int d) : unk0(a), unk4(b), unk8(c), unkC(d) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ int unkC;
};

// The rung above (up > 0) or below a rung
static inline void fn_800B0098_inline(PlayerController* self, Thing* rung, float up,
                                      Thing*& out)
{
    SweepHit h;
    Vec off(0.0f, 0.0f, up);
    Vec p = rung->getCenter();
    const Vec q = p + off;
    if (self->fn_800A4E94(p, q, &h)) {
        out = h.mThing;
    }
}

void PlayerController::fn_800B0098(PlayerInput* in)  // on a ladder
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 452 of
    // 1035 instructions differ (ours has 16 fewer), starting before the call to
    // Sword::sheathe.
    static float lbl_803BFE64 = 25.0f * Task::mManager->mScaledFrameTime;
    int a = mCritter->mAnim;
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
        Vec lp = mLadder->getCenter();
        Vec rel = lp - in->mPosition;
        Vec at(0.0f, 0.0f, 0.0f);
        Quat r = mLadder->getRotation();
        Vec off = -r.getYAxis() * 0.5f;
        at = lp + off;
        at.mZ = in->mPosition.mZ;
        unk128 = fn_800A4E94_inline(getHeading(mLadder->getRotation()), -3.1415927f, 3.1415927f);
        Quat face = rotationFromAngles(unk128, 0.0f, 0.0f);
        SweepHit g;
        Vec from = at;
        Vec to = at - Vec(0.0f, 0.0f, 0.1f);
        if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
            to = from + (to - from) * g.mTime;
        }
        Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        mCritter->fn_8006B21C(0.0f, at, 0, below, face);
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(LadderCameraMessage(0x18, 0)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(Struct_800B0098_Cam2(0x1B, 0, -1.2566371f, 1.2566371f, 0)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(Struct_800B0098_Cam3(0x1C, 0, 1.2566371f, 0)));
        mLadderStep++;
    }
    if (mLadderStep == 2) {
        Thing* l = mLadder;
        mLadderStep = 3;
        if (0x10 & l->mFlags) {
            playAnim(0xBA, 2);
            mLadderStep = 8;
            mRung = mLadder;
        } else {
            if (l->mFlags & 0x20) {
                playAnim(0xB8, 5);
                fn_800B0098_inline(this, mLadder, -1.5f, mRung);
            } else {
                fn_800B0098_inline(this, l, 1.0f, mRung);
                playAnim(0xB4, 5);
            }
        }
    }
    if (mLadderStep == 3) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 1);
            return;
        }
        mLadderStep++;
    }
    if (mLadderStep == 4) {
        if (in->unk80_30) {
            PadState* pad = getPad(g_playerPad);
            fn_800A9DB8_inline(pad, PAD_B);
            mLadderStep = 7;
        }
        if (mLadderStep == 4) {
            float y = in->mSticks[PAD_CONTROL_STICK].unk0.mY;
            int mode = 4;
            int anim;
            if (fabsf(y) > fabsf(in->mSticks[PAD_CONTROL_STICK].unk0.mX)) {
                if (!(0.0f < y)) {
                    if (y < 0.0f) {
                mLadderStep = 5;
                anim = 0xB7;
                if (!mRung) {
                    mRung = mLadder;
                }
                fn_800B0098_inline(this, mRung, -1.0f, mTargetRung);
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
                fn_800B0098_inline(this, mRung, 1.0f, mTargetRung);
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
        if (!fn_800063C4()) {
            // Hangs between the two rungs
            Vec a = mTargetRung->getCenter();
            Vec b = mRung->getCenter();
            Quat q = rotationFromAngles(in->mHeading, 0.0f, 0.0f);
            Vec off = -q.getYAxis() * 0.5f;
            Vec pa = a + off;
            Vec pb = off + b;
            float t = mCritter->mAnimPlayer->getProgress();
            Vec p = pb * (1.0f - t) + pa * t;
            Vec below = p - Vec(0.0f, 0.0f, g_playerHeight);
            Critter* c = mCritter;
            c->fn_8006B21C(0.0f, p, 0, below, c->getRotation());
        } else {
            mLadderStep = 4;
            if (mTargetRung) {
                mRung = mTargetRung;
                mTargetRung = 0;
            }
        }
    }
    if (mLadderStep == 6) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 1);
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
        if (a != 0xBA) {
            playAnim(0xBA, 2);
        }
        if (0.5f < in->mSticks[PAD_CONTROL_STICK].unk0.mX) {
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
            fn_800B0098_inline(this, mRung, -1.0f, mTargetRung);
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
        g_rungSlide = fn_800A4E94_inline2(in->mFrameTime * rate + g_rungSlide, 0.0f, 1.0f);
        // Hangs between the two rungs
        Vec a = mTargetRung->getCenter();
        Vec b = mRung->getCenter();
        Quat q = rotationFromAngles(in->mHeading, 0.0f, 0.0f);
        Vec off = -q.getYAxis() * 0.5f;
        Vec pa = a + off;
        Vec pb = off + b;
        Vec p = pb * (1.0f - g_rungSlide) + pa * g_rungSlide;
        Vec below = p - Vec(0.0f, 0.0f, g_playerHeight);
        Critter* c = mCritter;
        c->fn_8006B21C(0.0f, p, 0, below, c->getRotation());
    }
}


int PlayerController::fn_800B10C4(PlayerInput* in)  // starts a roll
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 63 of 135 instructions differ
    // (ours has 3 more), starting before the call to getPad.
    int r = 0;
    if (in->unk88_31) {
        PadState* pad = getPad(g_playerPad);
        fn_800A9DB8_inline(pad, PAD_UNUSED);
        mState = 11;
        unk17C = in->unkE0;
        mRollVelocity = in->unk108 * in->mSpecies->mRunSpeed;
        Vec p = mRollVelocity - mGroundNormal * (fn_vecops_inline(mRollVelocity, mGroundNormal) / fn_vecops_inline(mGroundNormal, mGroundNormal));
        fn_vecops_inline2(p, fastSqrt(mRollVelocity.lengthSquared()));
        mRollVelocity = p;
        playAnim(0x51, 4);
        r = 1;
    }
    return r;
}

void PlayerController::fn_800B12D4(PlayerInput* in)  // rolling
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x20 bytes smaller; 137 of 211 instructions differ
    // (ours has 2 fewer), starting before the call to __15Struct_80099B2C.
    unk1F0 = 0.5f;
    MoverState m;
    fn_800AAE34(50.0f, &m, in, mRollVelocity, 0);
    CritterController::mVelocity = m.mNewVelocity;
    SweepHit g;
    Vec up(0.0f, 0.0f, 0.1f);
    Vec foot = m.mNewPosition;
    Vec bottom = m.mNewPosition - up;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * g.mTime) + foot;
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
        float z = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < z) {
            z = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = z;
    } else {
        if (m.unk168) {
            float z = CritterController::mVelocity.mZ;
            if (m.mHits.mPointVelocity.mZ < z) {
                z = m.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        }
    }
    Vec at = bottom;
    Vec below = at - Vec(0.0f, 0.0f, unk1F0);
    in->mCritter->fn_8006B21C(0.0f, at, 0, below, unk17C);
    if (m.mGround) {
        groundAfterMove(in, &m);
    } else {
        fn_800B32D4(in, &g);
    }
    if (0.7f < mCritter->mAnimPlayer->getProgress()) {
        mState = 0;
        unk1F0 = 1.0f;
    }
}

void PlayerController::fn_800B1620(PlayerInput* in)  // knocked back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x28 bytes smaller; 257 of 369 instructions differ
    // (ours has 9 fewer), starting before the call to AnimPlayer::fn_800F109C.
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->fn_800F109C(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec d = move.normalized();
    // No moving off a ledge
    SweepHit h;
    Vec from = d + in->unkA0;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    MoverState m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    SweepHit g;
    Vec up(0.0f, 0.0f, 0.1f);
    CritterController::mVelocity = m.mNewVelocity;
    Vec bottom = m.mNewPosition - up;
    Vec foot = m.mNewPosition;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * g.mTime) + foot;
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
        float z = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < z) {
            z = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = z;
    } else {
        if (m.unk168) {
            float z = CritterController::mVelocity.mZ;
            if (m.mHits.mPointVelocity.mZ < z) {
                z = m.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        }
    }
    Critter* c;
    if (isLethal(&g.mSurface)) {
        mNode = 0;
        mNextNode = 0;
        in->mCritter->setHealth(0);
        c = in->mCritter;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->fn_8006B21C(0.0f, foot, 0, below, in->mOrientation);
        c = in->mCritter;
        if (0 < c->mHealth || mState == 4) {
            int s = unk130;
            if (s != 1 && s != 23) {
                if (!fn_800063C4()) {
                    return;
                }
                s = in->unk80_22;
                if (s) {
                    unk9C = 0;
                    playAnim(0x53, 2);
                    s = 12;
                }
            }
            mState = s;
            return;
        }
    }
    c->playAnim(99, 4);
    mState = 4;
}

void PlayerController::fn_800B1BE4(PlayerInput* in)  // in the air
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; 344 of 669 instructions differ
    // (ours has 1 more), starting before the call to powf.
    Vec vel = CritterController::mVelocity;
    Critter* c = mCritter;
    bool lifted = false;
    float s = in->mMoveAmount * c->mSpecies->mRunSpeed;
    float wx = in->unk108.mX * s;
    float wy = in->unk108.mY * s;
    float g = 50.0f - vel.mZ * 0.025f;
    Vec want(wx, wy, vel.mZ);
    Vec v;
    if (in->mGround.mFlags & 8) {
        // An updraft
        want = in->mGround.mSpeed + (want * 0.1f);
        if (in->mGround.mSpeed.mZ != 0.0f) {
            g = 0.0f;
            lifted = true;
        } else {
            want.mZ = vel.mZ;
        }
        float k = powf(0.3f, in->mFrameTime);
        v = want + (vel - want) * k;
    } else {
        float k = powf(0.05f, in->mFrameTime);
        v = want + (vel - want) * k;
    }
    if (in->unk80_29) {
        // Gliding
        if (v.mZ < 0.0f) {
            v.mZ = 0.0f;
        }
        if (in->unk80_30) {
            PadState* pad = getPad(g_playerPad);
            fn_800A9DB8_inline(pad, PAD_B);
            v.mX = in->unk108.mX * s * 0.5f + v.mX;
            v.mY = in->unk108.mY * s * 0.5f + v.mY;
            v.mZ = v.mZ + 20.0f;
            playAnim(0xA1, 4);
            playCritterSound("fx/sound/player/flap", 0);
        }
    }
    int a = mCritter->mAnim;
    if (a == 0x48) {
        v.mZ = -100.0f;
    }
    CritterController::mVelocity = v;
    MoverState m;
    fn_800AAE34(g, &m, in, CritterController::mVelocity, 1);
    CritterController::mVelocity = m.mNewVelocity;
    if (unk1B4 && a == 0x48) {
        // The dive attack hits what is under it
        Vec down = Vec(0.0f, 0.0f, -1.0f) * (-CritterController::mVelocity.mZ * 4.0f + c->getRadius());
        SweepHit h;
        Vec p = c->getCenter();
        Vec to = c->getCenter() + down;
        if (fn_80149624((BoxTree*)g_sim->things, mCritter, p, to, 0.0f, 0.0f, 0.0f, 0x10, &h) &&
            h.mThing->isPlatform()) {
            h.mThing->handleMessage(tempPtr(SimpleHitMessage(3, (Critter*)h.mThing, h.mPoint)));
        }
    }
    Quat rot = in->unkE0;
    if (!(mState & 0x100) && a != 0x61) {
        if ((unsigned int)(a - 0x4B) < 2) {
            fn_800AF188(in);
        } else if (a == 0xDB || a == 0xBE || a == 0x48) {
        } else if (a == 0x47) {
            CritterController::mVelocity.mX = 0.0f;
            CritterController::mVelocity.mY = 0.0f;
            m.mNewVelocity = CritterController::mVelocity;
            if (fn_800063C4()) {
                playAnim(0x48, 3);
            }
        } else if (a == 0xBD) {
            if (fn_800063C4()) {
                playAnim(0xBE, 2);
            }
        } else if (a == 0x60) {
            if (fn_800063C4()) {
                playAnim(0x5F, 4);
            }
            if (0.75f <= c->mAnimPlayer->getProgress() && unk1B4) {
                // The dive attack
                if (!mArmed) {
                    g_sword->unsheathe();
                    mArmed = 1;
                }
                playAnim(0x47, 5);
                setAnimSpeed(2.0f);
                playCritterSound("characters/jack3/sounds/djump_attack_begin", 0);
                Vec drop(0.0f, 0.0f, -1.0f * 20.0f);
                SweepHit h;
                Vec to = c->mPosition + drop;
                if (fn_80149624((BoxTree*)g_sim->things, mCritter, c->mPosition, to, 0.0f, g_shockWaveRadius, g_shockWaveRadius, 0x10, &h)) {
                    broadcast(g_shockWaveRadius, h.mPoint, tempPtr(CameraMessage(0x1D, 0, 1)), 1);
                }
                CritterController::mVelocity.mY = 0.0f;
                CritterController::mVelocity.mX = 0.0f;
                CritterController::mVelocity.mZ = fastSqrt(g_jumpHeight * 4.0f * 50.0f);
                m.mNewVelocity = CritterController::mVelocity;
            }
        } else if (lifted) {
            playAnim(0x62, 2);
        } else if ((unsigned int)(a - 0x58) <= 4) {
            if (fn_800063C4()) {
                playAnim(0x61, 2);
            }
        } else if (0.0f < CritterController::mVelocity.mZ) {
            if ((unsigned int)(a - 0x5D) >= 2) {
                playAnim(0x5D, 4);
            }
        } else if (unk1A8 && 0.0f > CritterController::mVelocity.mZ && unk1AC) {
            // The double jump
            unk1AC = 0;
            unk1B0 = 1;
            playAnim(0x60, 4);
            CritterController::mVelocity.mZ = fastSqrt((g_jumpHeight + g_jumpHeight) * 50.0f);
            m.mNewVelocity = CritterController::mVelocity;
        } else {
            playAnim(0x5F, 2);
        }
    }
    CritterController::mVelocity = m.mNewVelocity;
    Vec below = m.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight);
    unk204 += in->mPosition.mZ - m.mNewPosition.mZ;
    if (mState & 0x100) {
        mCritter->move(m.mNewPosition - m.mPosition);
    } else {
        mCritter->fn_8006B21C(0.0f, m.mNewPosition, 0, below, rot);
    }
    fn_800AAFA4(in, &m, &m.mHits);
    groundAfterMove(in, &m);
}

float g_slideSpeed = 2.0f;  // how fast it slides

void PlayerController::fn_800B2654(PlayerInput* in)  // sliding down a slope
{
    // NON-MATCHING: 80 of 182 instructions differ (ours has 2 more), starting before the call to
    // getAnimSpeed.
    float fall = in->mFrameTime * 50.0f;
    mState = 2;  // (unused)
    Vec d = CritterController::mVelocity - in->mVelocity;
    float s = in->mFrameTime * g_slideSpeed * in->mMoveAmount;
    Vec up;
    Vec push;
    Quat rot;
    push = CritterController::mVelocity + in->unk108 * s + fn_800A4E94_inline4() * fall;
    up = fn_800A4E94_inline5();
    int anim;
    float speed = 1.0f;
    if (in->mSticks[PAD_CONTROL_STICK].unk8 != 0.0f) {
        anim = 0x28;
        speed = getAnimSpeed(in->mMoveAmount * mCritter->mSpecies->mRunSpeed, 0x28);
    } else {
        anim = 1;
    }
    rot = in->unkE0;
    if (in->unk80_31 && in->unk80_29) {
        push.mZ = 30.0f;
    }
    MoverState m;
    fn_800AAE34(50.0f, &m, in, push, 0);
    CritterController::mVelocity = m.mNewVelocity;
    playAnim(anim, 2);
    setAnimSpeed(speed);
    mCritter->fn_8006B21C(0.0f, m.mNewPosition, 0, m.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight), rot);
    fn_800AAFA4(in, &m, &m.mHits);
    groundAfterMove(in, &m);
}

// 0x800BE350
void PlayerController::fn_800BE350()
{
    if (unk1B0) {
        return;
    }
    unk1AC = 1;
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
    Thing* thing = state->unkD0.mThing;
    if (thing && thing != state->mHits.mThing) {
        sendContact(thing, state->unkD0.mPoint, (int)&state->unkD0.mSurface);
    }
    // (a compiled-out use of these two tests; the dead stores stand in for it)
    if (state->unk11C.mThing && state->mHits.mThing) {
        thing = 0;
    } else {
        thing = state->unk11C.mThing;
    }
    fn_800B32D4(in, &state->mHits);
}


// A camera shake (type 0x17: how long, how hard)
struct ShakeMessage {
    ShakeMessage(int a, int b, int c, float d) : unk0(a), unk4(b), mFrames(c), unkC(d) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mFrames;
    /* 0x0C */ float unkC;
};

void PlayerController::fn_800B2924(PlayerInput* in, MoverState* m)  // lands
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; the original copies a struct
    // field by field where ours copies words; 233 of 620 instructions differ, starting before the
    // call to getSpeciesHealth.
    Vec pos = m->mNewPosition;
    Vec below = pos - Vec(0.0f, 0.0f, g_playerHeight);
    Species* p = in->mCritter->mSpecies;
    float fell = unk204;
    float lo = p->mFallDamageBegin;
    float hi = p->mFallDamageEnd;
    float boost = g_pMissionTracker->m_healthBoost[g_pMissionTracker->m_healthLevel] * 5.0f;
    unk204 = 0.0f;
    float t = (fell - lo) / ((boost + hi) - lo);
    if (0.0f <= t) {
        // A fall that hurts
        int hp = getSpeciesHealth(in->mCritter->mSpecies);
        in->mCritter->takeDamage((int)((float)hp * g_pMissionTracker->m_healthBoost[g_pMissionTracker->m_healthLevel] *
                                     (t > 0.0f ? (t < 1.0 ? t : 1.0f) : 0.0f) * 0.125));
        in->mCritter->mFlashTime = 60;
        if (((Critter*)g_sim->playerCritter)->mHealth < 1) {
            playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
            ((Critter*)g_sim->playerCritter)->playAnim(99, 4);
            mState = 13;
            return;
        }
        playCritterSound("characters/jack3/sounds/damage_01", 0);
    }
    CritterController::mVelocity = m->mHits.mPointVelocity;
    in->mCritter->fn_8006B21C(0.0f, m->mNewPosition, 0, below, in->unkE0);
    int a = mCritter->mAnim;
    if (a == 0x4B || a == 0x4C) {
        in->mCritter->playAnim(0xB0, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
        broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
    } else if (a == 0xDB) {
        in->mCritter->playAnim(0xDC, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    } else if (a == 0x48) {
        in->mCritter->playAnim(0x49, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
        broadcast(10.0f, mCritter->mPosition, tempPtr(CameraMessage(0x1E, 0, 1)), 1);
        mState = 10;
        if (unk1B4) {
            // The dive attack lands: a shock wave
            Vec pos = mCritter->mPosition;
            const char* fx = "characters/jack3/fx/fx_dj_attack1";
            SweepHit h;
            Vec from = pos + Vec(0.0f, 0.0f, g_playerHeight + 0.0f);
            Vec to = pos - Vec(0.0f, 0.0f, g_playerHeight);
            if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x100, &h)) {
                fx = "fx/fx_splash";
            }
            if (fx) {
                Vec at = m->mNewPosition;
                at.mZ -= in->mCritter->getRadius() * in->mCritter->mSpecies->mCollisionAspectRatio;
                Mat mt;
                makeTranslation(mt, at);
                EffectHandle e;
                CellId id = getThingCell(mCritter);
                CellList cells;
                if (id.isValid()) {
                    cells.pushBack(id);
                }
                e.fn_800FE2E8(fx, &cells, 0, 0, &mt, -1);
            }
            fn_800B8304(g_shockWaveRadius * 0.1f, g_shockWaveHeight, g_shockWaveKnockback, in->mCritter, g_doubleJumpAttackDamage);
            fn_800B8304(g_shockWaveRadius, g_shockWaveHeight, g_shockWaveKnockback, in->mCritter, 0);
            broadcast(g_shockWaveRadius + g_shockWaveRadius, mCritter->getCenter(), tempPtr(CameraMessage(0x1E, 0, 1)), 1);
            g_hitRumbleFrames = g_hitRumbleFrames < 60 ? 60 : g_hitRumbleFrames;
            ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(ShakeMessage(0x17, 0, 30, 0.5f)));
            return;
        }
    } else if (a == 0xBE) {
        in->mCritter->playAnim(0xBF, 4);
    } else if (in->mMoveAmount != 0.0f) {
        // Lands running
        Vec v = in->unk108 * (in->mMoveAmount * (in->mSpecies->mRunSpeed + unk1F4));
        Vec push = v - mGroundNormal * (fn_vecops_inline(v, mGroundNormal) / fn_vecops_inline(mGroundNormal, mGroundNormal));
        fn_vecops_inline2(push, fastSqrt(v.lengthSquared()));
        int n = 0x2E;
        float speed = fastSqrt(push.mX * push.mX + push.mY * push.mY);
        if (speed < in->mSpecies->mWalkSpeed) {
            n = 0x2D;
        }
        playAnim(n, 4);
        in->mCritter->mAnimPlayer->setSpeed(getAnimSpeed(speed, n));
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    } else {
        in->mCritter->playAnim(0x2C, 4);
        in->mCritter->mAnimPlayer->mBlendTime = in->mFrameTime + in->mFrameTime;
    }
    mState = 0;
    if (isSand(&m->unk70)) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_sand", 0);
    } else if (isGrass(&m->unk70)) {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_grass", 0);
    } else {
        playSoundRandomPitch(0.433f, "characters/jack3/sounds/jumpland_solid", 0);
    }
    unsigned int frames = (unsigned int)(g_jumpRumbleDuration * 60.0f);
    g_jumpRumbleFrames = g_jumpRumbleFrames < frames ? frames : g_jumpRumbleFrames;
    unk1A8 = 0;
    unk1B0 = 0;
    unk1B4 = 0;
}

void PlayerController::fn_800B32D4(PlayerInput* in, SweepHit* g)  // what it stands on
{
    // NON-MATCHING: 19 of 154 instructions differ (ours has 1 more), starting before the call to
    // MovementController::sendContact.
    if (!g->mThing) {
        mSurface = SurfaceInfo();
        mGround = 0;
        return;
    }
    sendContact(g->mThing, g->mPoint, (int)&g->mSurface);
    mGround = g->mThing;
    mGroundPoint = g->mPoint;
    mGroundLocal = mGround.get()->worldToLocal(g->mPoint);
    mGroundRotation = mGround.get()->getRotation();
    mSurface = g->mSurface;
}

// 0x800B3538
void PlayerController::padIdleTime()  // how long the pad has been left alone
{
    PadState* pad = getPad(g_playerPad);
    if (pad->isDown(PAD_B) || pad->isDown(PAD_L) || pad->isDown(PAD_A) || pad->isDown(PAD_X) ||
        pad->isDown(PAD_UNUSED) || pad->isDown(PAD_R) || pad->isDown(PAD_R) ||
        fastSqrt(pad->mAxes[PAD_CONTROL_STICK].mX * pad->mAxes[PAD_CONTROL_STICK].mX + pad->mAxes[PAD_CONTROL_STICK].mY * pad->mAxes[PAD_CONTROL_STICK].mY) != 0.0f) {
        unk11C = 0.0f;
    } else {
        unk11C = unk11C + Task::mManager->mScaledFrameTime;
    }
}

// Freezes the game for a few frames when a hit lands
// The globals the static initializer builds, in its order
SettingHandle lbl_803BFE90("control type", 0, 0, 2, 0);
SharedVarHandle lbl_803BFE94("sword_handle", 0.0f);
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
    int arg = unkA0;
    if (arg == 1 && (unkA0 = 0, g_freezeFrame.getValue())) {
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

void PlayerController::update()  // update
{
    // NON-MATCHING: 131 of 262 instructions differ (ours has 13 fewer), starting before the call to
    // __15Struct_800A4FAC.
    padIdleTime();
    if (300.0f < unk11C && unk8C.isEmpty() && g_jackArmor->mArmorType == -1) {
        mState = 24;
    }
    int was = mState;
    PlayerInput in;
    if (mState == 23) {
        in.mNoControl = 1;
    }
    fn_800A9DB8(&in);
    if (in.mNoControl) {
        g_aiPauseFlags |= 1;
    } else {
        g_aiPauseFlags &= ~1;
    }
    scheduleNextFrame(this);
    mCritter->mAnimPlayer->fn_800F5384();
    if (g_renderHitzones.getValue()) {
        // Shows the sword and the limbs
        Vec tip = fn_800AD160("m_swordtip").unk0;
        Vec hilt = fn_800AD160("m_gun").unk0;
        BoneSphere rToe = fn_800AD160((g_playerBoneNames[1]));
        BoneSphere lToe = fn_800AD160(g_playerBoneNames[0]);
        BoneSphere rHand = fn_800AD160(g_playerBoneNames[3]);
        BoneSphere lHand = fn_800AD160(g_playerBoneNames[2]);
        Vec d = (tip - hilt).normalized();
        queueSphere(0.125f, hilt, g_greenF);
        queueSphere(0.125f, hilt + d, g_greenF);
        queueSphere(rToe.mRadius, Vec(rToe.unk0), g_yellowF);
        queueSphere(lToe.mRadius, lToe.unk0, g_yellowF);
        queueSphere(rHand.mRadius, rHand.unk0, g_yellowF);
        queueSphere(lHand.mRadius, lHand.unk0, g_yellowF);
    }
    unk1E8 = mCritter->mAnimPlayer->getProgress();
    fn_800B40AC(&in);
    unk1E4 = mCritter->mAnimPlayer->getProgress();
    touchSurroundings();
    waterLoopSound(&in);
    unk130 = was;
    float t = 0.0f;
    if (mState == was) {
        t = Task::mManager->mScaledFrameTime + unk134;
    }
    unk134 = t;
    mLevelTime += Task::mManager->mScaledFrameTime;
    mCritter->unk1B8 = 0 < mCritter->mFlashTime;
}

// A character's position, by value: the copy is filled frame-relative with its address passed
// straight on, where a `Vec(c->unk7C)` temporary at the frame base goes through the copy
// constructor's `this` register
static inline Vec fn_800BE6BC_inline(const Critter* c)
{
    return c->mPosition;
}

// 0x800B3B84
void PlayerController::touchSurroundings()  // touches what it stands in
{
    Vec pos = fn_800BE6BC_inline(mCritter);
    SweepHit hit;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, pos, pos, 0.0f, 1.5f, 1.5f, 0x80, &hit)) {
        hit.mThing->handleMessage(tempPtr(ContactMessage(mCritter, pos, &hit.mSurface)));
    }
}

// 0x800B3C94
void PlayerController::updateCarried(PlayerInput* in)  // carried
{
    MoverState state;
    fn_800AAE34(50.0f, &state, in, Vec(0.0f, 0.0f, 0.0f), 0);
    CritterController::mVelocity = state.mNewVelocity;
    in->mCritter->move(state.mNewPosition - state.mPosition);
    groundAfterMove(in, &state);
}

int g_lookingForPole = 0;

int PlayerController::fn_800B3DA8(PlayerInput* in)  // grabs a pole
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes larger; 59 of 193 instructions differ,
    // starting before the call to getYAxis.
    if (in->unk80_27) {
        SweepHit h;
        g_lookingForPole = 1;
        Vec from = Vec(mCritter->mPosition) - in->unkE0.getYAxis() * 0.5f;
        Vec to = Vec(mCritter->mPosition) + in->unkE0.getYAxis() * 0.5f;
        if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 1.0f, 1.0f, 0x20, &h) &&
            h.mThing && !h.mThing->asCritter() && (h.mThing->mFlags & 0x80)) {
            Vec p(h.mThing->getCenter().mX, h.mThing->getCenter().mY, mCritter->getCenter().mZ);
            mCritter->fn_800683D4(0.0f, p, h.mThing->getRotation());
            unk128 = getHeading(h.mThing->getRotation());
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
        if (unk1E0 != 1) {
        unk1E0 = 1;
    }
    } else {
        if (unk1E0) {
            unk1E0 = 0;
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
static inline void fn_800B40AC_inline(Mat& m, float s)
{
    m.mValues[0][0] *= s;
    m.mValues[0][1] *= s;
    m.mValues[0][2] = m.mValues[0][2] * s;
    m.mValues[0][3] *= s;
    m.mValues[1][0] *= s;
    m.mValues[1][1] *= s;
    m.mValues[1][2] *= s;
    m.mValues[1][3] *= s;
    m.mValues[2][0] *= s;
    m.mValues[2][1] *= s;
    m.mValues[2][2] *= s;
    m.mValues[2][3] *= s;
}

// An effect on the character, in its cell
static inline void fn_800B40AC_inline2(PlayerController* self, EffectHandle& fx, const char* name, const Mat* m)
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
    fx.fn_800FE2E8(name, &cells, 0, parent, m, -1);
}

// A colour scaled
static inline Vec4 fn_800B40AC_inline3(const Vec4& c, float k)
{
    return Vec4(k * c.mX, c.mY * k, c.mZ * k, c.mW * k);
}

void PlayerController::fn_800B40AC(PlayerInput* in)  // the states
{
    // NON-MATCHING: the original inlines the reticle's setters; its stack frame is 0x18 bytes
    // larger and an if/else is laid out the other way round (579 of 2276 instructions differ).
    Critter* c = mCritter;
    // Mad Jack
    if (!unk200) {
        void* body;
        if (g_jackGoneMad && (body = findBodyResource("characters/madjack_body", 0))) {
            float k = 0.75f;
            g_sim->fader->fn_v01(0.0f, Vec4(fn_800B40AC_inline3(g_redF, k)));
            g_sim->fader->fn_v00(2.0f, Vec4(fn_800B40AC_inline3(g_redF, k)));
            loadShirtless();
            mCritter->setModel(body);
            g_jackArmor->hideBones();
            unk200 = 1;
        }
    } else {
        void* body;
        if (!g_jackGoneMad && (body = findBodyResource("characters/jack3", 0))) {
            g_sim->fader->fn_v01(0.0f, g_whiteF);
            g_sim->fader->fn_v00(2.0f, g_whiteF);
            loadShirtless();
            mCritter->setModel(body);
            g_jackArmor->hideBones();
            unk200 = 0;
        }
    }
    if (mState != 20 && !unkF8.isEmpty()) {
        unkF8.stop(0);
        unkF8.release();
    }
    if (unk1A0) {
        mState = 18;
    }
    // The reticle
    int frames;
    if (mState == 18) {
        if (g_noPassiveReticle.getValue()) {
            g_reticle->mHidden = 0;
        }
        g_reticle->fn_8008F3DC(0);
        g_reticle->fn_8008F64C(0.19634955f, 0.19634955f);
        g_reticle->fn_8008F514(50.0f);
        frames = 15;
    } else {
        if (g_noPassiveReticle.getValue()) {
            g_reticle->mHidden = 1;
        }
        g_reticle->fn_8008F3DC(0);
        g_reticle->fn_8008F64C(3.1415927f, 0.7853982f);
        g_reticle->fn_8008F514(25.0f);
        frames = 30;
    }
    g_reticle->mLookInterval = frames;
    g_reticle->mHeading = rotationFromAngles(in->mNewHeading, in->mPitch, 0.0f);
    // A fall that is too long kills it
    if (in->unk12C && !in->unk80_29) {
        unk120 += in->mFrameTime;
        if (unk120 > g_maxFallDuration && c->mHealth) {
            c->handleMessage(tempPtr(LadderCameraMessage(0x2F, 0)));
        }
    } else {
        unk120 = 0.0f;
    }
    unkA8 += 0.016666668f;
    if (unkA8 >= lbl_803BEB84) {
        unkA8 = 0.0f;
        unkA4--;
        if (unkA4 < 0) {
            unkA4 = 0;
        }
    }
    // Shirtless when hurt
    if (g_jackArmor->mArmorType == -1) {
        if (mCritter->mHealth < 50) {
            if (!unk198 && mShirtlessModel) {
                mCritter->setModel(mShirtlessModel);
                unk198 = 1;
            }
        } else if (unk198) {
            putShirtOn();
            unk198 = 0;
        }
    }
    if (!freezeOnHit()) {
        if (continueVengeance(in)) {
            fn_800BED8C();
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
            int k;
            if (g_sword && ((k = (g_sword->mElement + i) % 5) == 0 || 0 < g_pMissionTracker->m_swordLevels[k])) {
                g_sword->pickElement(k);
                break;
            }
        }
    } else if (in->mDPad == -1) {
        for (int i = 1; i < 6; i++) {
            int k;
            if (g_sword &&
                ((k = (g_sword->mElement - (i - 5)) % 5) == 0 || 0 < g_pMissionTracker->m_swordLevels[k])) {
                g_sword->pickElement(k);
                break;
            }
        }
    }
    if (mCritter->mHonor == 0.0 && g_sword) {
        g_sword->pickElement(0);
    }
    // Riding what it stands on
    Thing* o = mGround.get();
    if (o && o->mFlags & 0x20000000) {
        Vec old = mGroundPoint;
        mGroundPoint = o->localToWorld(mGroundLocal);
        in->mGroundMove = mGroundPoint - old;
        in->mVelocity = o->getPointVelocity(mGroundPoint) * (o->Task::mManager->mScaledFrameTime / in->mFrameTime);
        in->mPosition += in->mGroundMove;
        if (unk15C) {
            CritterController::mVelocity += (in->mVelocity - mGroundVelocity);
        }
        mGroundVelocity = in->mVelocity;
        unk15C = 1;
    } else {
        in->mGroundMove.mX = 0.0f;
        in->mGroundMove.mY = 0.0f;
        in->mGroundMove.mZ = 0.0f;
        in->mVelocity.set(0.0f, 0.0f, 0.0f);
        unk15C = 0;
    }
    if (fn_800AAC28()) {
        return;
    }
    if ((mState & 0x100) && (fn_800063C4() || unk134 >= unk140)) {
        mState &= ~0x100;
        unk140 = 3.4028235e+38f;
    }
    // The sword's trail
    BoneSphere tip = fn_800AD160("m_swordtip");
    AnimPlayer* anim = mCritter->mAnimPlayer;
    bool stop;
    if (!g_swordTrailOn) {
        stop = !mArmed;
        if (mArmed && tip.mRadius != 0.0f) {
            g_sword->fn_8008ACAC();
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
    if (mArmed && 10.0f < unk11C && mState != 16) {
        playAnim(0xB1, 4);
        mState = 16;
    }
    fn_800BABCC(in);
    if (mState != 6) {
        mLadderStep = 0;
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(Struct_800B0098_Cam2(0x1B, 0, 0.0f, 0.0f, 1)));
        ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(Struct_800B0098_Cam3(0x1C, 0, 0.0f, 1)));
    }
    for (;;) {
        switch (mState) {
        case 4:  // dying
            fn_800B8924(in, 0);
            if (!fn_800063C4()) {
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
                g_sim->requests->unk4 = 1;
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
            unk128 = in->mTargetHeading;
            if (fn_800BA1D4(in) || fn_800ACEB0(in) || jump(in) || fn_800ACB44(in) || throwShuriken(in) ||
                fn_800BEEF4(in)) {
                return;
            }
            fn_800ABAD4(in);
            return;
        case 19:
            fn_800BA8F8(in);
            return;
        case 6:  // on a ladder
            fn_800B0098(in);
            return;
        case 22:
            if (fn_800A7C54(in)) {
                return;
            }
            fn_800BBAF0(in);
            return;
        case 11:  // rolling
            unk128 = in->mTargetHeading;
            fn_800B12D4(in);
            return;
        case 12:  // guarding
            fn_800BA4CC(in, 1);
            if (fn_800BB824(in) || fn_800A7C54(in)) {
                return;
            }
            fn_800ACEB0(in);
            return;
        case 7:  // attacking
            unk128 = in->mTargetHeading;
            fn_800AF8D8(in);
            return;
        case 2:  // sliding
            unk128 = in->mTargetHeading;
            if (jump(in)) {
                return;
            }
            fn_800B2654(in);
            return;
        case 1:
        case 0x101: {  // in the air
            unk128 = in->mTargetHeading;
            bool jump;
            if (in->unk80_30) {
                PadState* pad = getPad(g_playerPad);
                fn_800A9DB8_inline(pad, PAD_B);
                jump = true;
            } else {
                jump = false;
            }
            if (jump && !unk1B0) {
                unk1AC = 1;
            }
            fn_800ACC48(in);
            fn_800B1BE4(in);
            return;
        }
        case 0x100:  // carried
            updateCarried(in);
            return;
        case 13:  // knocked back
            fn_800B1620(in);
            return;
        case 15:
            fn_800BA4CC(in, 1);
            if (!fn_800063C4()) {
                return;
            }
            if (in->unk80_22 != 0) {
                unk9C = 0;
                mState = 12;
                return;
            }
            mState = 0;
            return;
        case 16: {  // puts the sword away
            if (fn_800063C4()) {
                mState = 0;
                return;
            }
            if (!anim) {
                return;
            }
            Vec sw;
            anim->fn_800F4CA0(anim->getTime(), "m_sword_switch", mCritter->mResource, &sw.mX, 8, 11);
            if (sw.mY != 0.0f) {
                mArmed = 0;
                g_sword->sheathe();
            }
            fn_800B8924(in, 0);
            return;
        }
        case 18: {  // holds the sword up
            fn_800BA4CC(in, 1);
            if (fn_800BA1D4(in)) {
                return;
            }
            Critter* j = mCritter;
            Vec below = j->mPosition - Vec(0.0f, 0.0f, g_playerHeight);
            j->fn_8006B21C(0.0f, j->mPosition, 0, below, in->unkE0);
            unk128 = in->mNewHeading;
            int a = mCritter->mAnim;
            int z = in->unk80_14;
            if (!z && a != 0xC5) {
                playAnim(0xC5, 4);
                unk1A0 = 0;
                g_bow->hideArrow();
                fn_800BCC10(0.0f);
                ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, z, z)));
            }
            if (!fn_800063C4()) {
                return;
            }
            if (a == 0xC5) {
                mState = 0;
                g_bow->hideBow();
                return;
            }
            if (a == 0xC1 || a == 0xC4) {
                playAnim(0xC0, 2);
            }
            return;
        }
        case 17: {  // draws the sword
            fn_800B8924(in, 0);
            if (g_swordSwitched && (throwShuriken(in) || fn_800ACB44(in) || jump(in))) {
                g_swordSwitched = 0;
                return;
            }
            if (unk130 == 1) {
                fn_800B8E58(in);
                mState = 1;
                return;
            }
            Vec sw;
            anim->fn_800F4CA0(anim->getTime(), "m_sword_switch", mCritter->mResource, &sw.mX, 8, 11);
            if (fn_800063C4()) {
                mState = 0;
                g_swordSwitched = 0;
                return;
            }
            if (g_swordSwitched) {
                return;
            }
            if (sw.mY == 0.0f) {
                return;
            }
            fn_800B8E58(in);
            g_swordSwitched = 1;
            return;
        }
        case 20:
            fn_800BA4CC(in, 1);
            if (!fn_800063C4()) {
                return;
            }
            if (mCritter->mAnim == 0xDE) {
                unkF8.stop(1);
                unkF8.release();
            }
            g_aiPauseFlags &= ~1;
            mState = 0;
            return;
        case 21: {  // a shrine's gift
            fn_800BA4CC(in, 1);
            unk168 += Task::mManager->mScaledFrameTime;
            if (!fn_800063C4()) {
                return;
            }
            switch (mCritter->mAnim) {
            case 0xDF: {
                playAnim(0xE0, 2);
                Mat m;
                PSMTX44Identity(m.mValues);
                char name[256];
                switch (unk16C) {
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
                fn_800B40AC_inline2(this, unk104, name, &m);
                unk104.setParentBone("m_anchor");
                unk168 = 0.0f;
                return;
            }
            case 0xE0:
                if (unk168 <= 3.0f) {
                    return;
                }
                unk104.stop(1);
                unk104.release();
                playAnim(0xE1, 4);
                return;
            case 0xE1: {
                int k = unk16C;
                g_aiPauseFlags &= ~1;
                mState = 0;
                switch (k) {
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
            fn_800BA4CC(in, 1);
            if (fn_800063C4()) {
                mState = 0;
            }
            return;
        case 14:
            if (fn_800063C4()) {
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
            fn_800BA4CC(in, 1);
            switch (g_hatWeavingStep) {
            case 0:
                c->playAnim(0xE3, 4);
                fn_800B40AC_inline2(this, s_hatWeavingEffect, "characters/jack3/fx/fx_hatweaving", 0);
                g_hatWeavingStep++;
                return;
            case 1:
                if (!fn_800063C4()) {
                    return;
                }
                g_hatWeavingStep++;
                return;
            case 2:
                s_hatWeavingTimer.startTimer(10.0f);
                c->playAnim(0xE4, 3);
                g_hatWeavingStep++;
                return;
            case 3:
                if (s_hatWeavingTimer.mState != 3) {
                    return;
                }
                s_hatWeavingEffect.stop(1);
                fn_800B40AC_inline2(this, s_hatWeavingEffect, "characters/jack3/fx/fx_hat", 0);
                c->playAnim(0xE5, 5);
                g_hatWeavingStep++;
                s_hatWeavingTimer.stopTimer();
                return;
            case 4:
                if (!fn_800063C4()) {
                    return;
                }
                g_hatWeavingStep++;
                return;
            case 5: {
                s_hatWeavingEffect.stop(1);
                fn_800B40AC_inline2(this, unk8C, "characters/jack3/fx/fx_armor_hat", 0);
                AnimPlayer* a = mCritter->mAnimPlayer;
                JointState* b = a->fn_800F4AFC("hair");
                if (b) {
                    fn_800B40AC_inline(b->mLocal, 0.0f);
                    b->mSetOutside = 1;
                }
                b = a->fn_800F4AFC("pony1");
                if (b) {
                    fn_800B40AC_inline(b->mLocal, 0.0f);
                    b->mLocal.mValues[3][0] = 0.0f;
                    b->mLocal.mValues[3][1] = 0.0f;
                    b->mLocal.mValues[3][2] = 0.0f;
                    b->mLocal.mValues[3][3] = 1.0f;
                    b->mSetOutside = 1;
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
static inline void fn_8006A7FC_inline(PlayerController* self)
{
    if (!(!self->unk8C.isEmpty())) {
        return;
    }
    AnimPlayer* a = self->mCritter->mAnimPlayer;
    JointState* b = a->fn_800F4AFC("hair");
    if (b) {
            b->mLocal.setRow(0, g_identity.getRow(0));
            b->mLocal.setRow(1, g_identity.getRow(1));
            b->mLocal.setRow(2, g_identity.getRow(2));
            b->mSetOutside = 0;
        }
    b = a->fn_800F4AFC("pony1");
    if (b != 0) {
            b->mSetOutside = 0;
        }
    self->unk8C.stop(0);
    self->unk8C.release();
}

// Puts its shirt back on
static inline void fn_8006A7FC_inline2(PlayerController* self)
{
    if (self->unk198) {
        self->putShirtOn();
        self->unk198 = 0;
    }
}

// Takes its shirt off when it is hurt, and puts it back on when it isn't (without armor)
static inline void fn_8006A7FC_inline4(PlayerController* self)
{
    if (g_jackArmor->mArmorType != -1) {
        return;
    }
    Critter* c = self->mCritter;
    if (c->mHealth < 50) {
        if (self->unk198) {
            return;
        }
        if (!self->mShirtlessModel) {
            return;
        }
        c->setModel(self->mShirtlessModel);
        self->unk198 = 1;
    } else {
        fn_8006A7FC_inline2(self);
    }
}

void PlayerController::fn_8006A7FC(const int* msg)  // a message
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 413 of
    // 1907 instructions differ (ours has 9 more), starting before the call to
    // Sword::sheathe.
    Critter* c;
    int hp;
    switch (msg[0]) {
    case 0x2D:
        *(int*)msg[2] = g_reticle->mTarget.get() == (Critter*)msg[1];
        return;
    case 0x26: {  // a shrine
        if (mState == 21) {
            return;
        }
        g_aiPauseFlags |= 1;
        if (mArmed) {
            g_sword->sheathe();
            mArmed = 0;
        }
        unk16C = msg[2];
        Quat q = ((Thing*)msg[1])->getRotation();
        float k = fastRsqrt(q.lengthSquared());
        if (q.mW < 0.0f) {
            k = -k;
        }
        q.mX *= k;
        q.mY *= k;
        q.mZ *= k;
        q.mW *= k;
        Vec at = ((Thing*)msg[1])->getCenter();
        Vec to(at.mX, at.mY, mCritter->mPosition.mZ);
        SweepHit h;
        if (fn_80149624((BoxTree*)g_sim->things, mCritter, at, to, 0.0f, 0.01f, 0.01f, 0x10, &h)) {
            to = h.mPoint;
        }
        Vec up = to + Vec(0.0f, 0.0f, g_playerHeight);
        mCritter->fn_8006B0C8(up, 0, to, q, mCritter->mZone);
        unk128 = getHeading(q);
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
        Quat q = ((Thing*)msg[1])->getRotation();
        Vec p = ((Thing*)msg[1])->getCenter() - q.getYAxis();
        p.mZ = mCritter->getCenter().mZ;
        mCritter->fn_800683D4(0.0f, p, q);
        unk128 = getHeading(q);
        playAnim(msg[2], 5);
        if (msg[2] == 0xDE) {
            fn_800B40AC_inline2(this, unkF8, "characters/jack3/fx/fx_key", 0);
            unkF8.setParentBone("m_gun");
        }
        mState = 20;
        return;
    }
    case 0x2A:
        unk11C = 0.0f;
        if (!mCritter->fn_8006B860()) {
            return;
        }
        mCritter->fn_8006B858(0);
        playAnim(0xAC, 4);
        mState = 15;
        return;
    case 0x2B: {
        int s = mState;
        if (s == 4) {
            return;
        }
        if (s == 13 && mCritter->mHealth < 1) {
            return;
        }
        if (s == 20) {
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
        c = mCritter;
        if (c->unk1B8) {
            return;
        }
        if ((unsigned int)(c->mAnim - 0xDB) < 2) {
            return;
        }
        unk11C = 0.0f;
        c->fn_8006B858(0);
        Vec v = *(const Vec*)&msg[2];
        unk128 = getHeading(-v);
        CritterController::mVelocity = v;
        playAnim(0xDB, 4);
        mState = 19;
        mCritter->mFlashTime = 150;
        return;
    }
    case 3: {  // a hit
        int s = mState;
        if (s == 20 || s == 4 || s == 5) {
            return;
        }
        if (mCritter->unk1B8) {
            return;
        }
        unk11C = 0.0f;
        g_dynamicMusic.combatStarted();
        const HitMessage* m = (const HitMessage*)msg;
        const Vec* at = &m->mPoint;
        if (m->mFrom) {
            at = &m->mFrom->mPosition;
        }
        Vec from = *at;
        float rel = fn_800A4E94_inline(getHeading(from - mCritter->mPosition) - getHeading(mCritter->getRotation()),
                                       -3.1415927f, 3.1415927f);
        if (mNode && m->mFrom && m->mFrom->asCritter()) {
            mCritter->fn_8006B858(0);
            if (fabsf(rel) < 1.5707964) {
                // Parries it
                mNode = 0;
                mNextNode = 0;
                playAnim(0xAC, 4);
                mState = 15;
                return;
            }
        }
        if (mCritter->fn_8006B860()) {
            // Blocks it
            if (m->mFrom && m->mFrom->asCritter()) {
                Vec d = (mCritter->mPosition - from).normalized() * 10.0f;
                CritterController::mVelocity = d;
                CritterController::mVelocity.mZ = fastSqrt(25.0f);
            }
            hitSparks(m->mPoint);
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
            unk9C = 0;
            return;
        }
        SharedVarHandle v("game_camera_vulnerable_player");
        if (!g_sim->cameraStack->topIsUsable() && v.get() == 0.0f) {
            return;
        }
        fn_8006A7FC_inline(this);
        fn_800A60B8(m, 1);
        return;
    }
    case 0x23: {  // loses honor
        unk11C = 0.0f;
        g_dynamicMusic.combatStarted();
        if (!g_godMode && !g_pMissionTracker->m_permaZen && 0.0f < mCritter->mHonor) {
            mCritter->addHonor((float)-msg[2]);
        }
        Mat m;
        PSMTX44Identity(m.mValues);
        EffectHandle fx;
        fn_800B40AC_inline2(this, fx, "fx/fx_honor_hit", &m);
        CellList cells(getThingCell(mCritter));
        fx.setCells(cells);
        return;
    }
    case 0xE:
        g_busyCount++;
        unk11C = 0.0f;
        if (g_busyCount != 1) {
            return;
        }
        unk1D8 = 1;
        return;
    case 0xD:
        g_busyCount--;
        unk11C = 0.0f;
        if (g_busyCount < 0) {
            g_busyCount = 0;
        }
        if (g_busyCount) {
            return;
        }
        unk1D8 = 0;
        return;
    case 0xF:  // a pickup
        switch (msg[2]) {
        case 0:
            mCritter->addHonor((float)g_coinHonor);
            return;
        case 1:
            mCritter->resetHonor();
            return;
        case 11:
            mCritter->takeDamage(-g_smallSushiValue);
            fn_8006A7FC_inline4(this);
            return;
        case 2:
            mCritter->resetHealth();
            fn_8006A7FC_inline4(this);
            return;
        case 7:
            unkE8 += g_smallStarsValue;
            hp = unkE8;
            if (hp > unkEC) {
                hp = unkEC;
            }
            unkE8 = hp;
            return;
        case 8:
            unkE8 += g_largeStarsValue;
            hp = unkE8;
            if (hp > unkEC) {
                hp = unkEC;
            }
            unkE8 = hp;
            return;
        case 9:
            unkF0 += g_smallArrowValue;
            hp = unkF0;
            if (hp > unkF4) {
                hp = unkF4;
            }
            unkF0 = hp;
            return;
        case 10:
            unkF0 += g_largeArrowValue;
            hp = unkF0;
            if (hp > unkF4) {
                hp = unkF4;
            }
            unkF0 = hp;
            return;
        case 4:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            g_jackArmor->fn_80088784(0);
            return;
        case 5:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            g_jackArmor->fn_80088784(1);
            return;
        case 6:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            g_jackArmor->fn_80088784(3);
            return;
        case 3:
            fn_8006A7FC_inline2(this);
            fn_8006A7FC_inline(this);
            g_jackArmor->fn_80088784(2);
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
            g_gameArgs.mStartSpot = (const char*)msg[4];
            return;
        default:
            return;
        }
    case 0x10: {  // a cheat
        const char* shurikens = "Infinite Shurikens";
        const char* arrows = "Infinite Arrows";
        const char* lotus = "Unattended Lotus";
        size_t n1 = strlen(shurikens);
        size_t n2 = strlen(arrows);
        size_t n3 = strlen(lotus);
        if (!strncmp((const char*)msg[2] + 0x20, shurikens, n1)) {
            g_cheatInfiniteShurikens = *(const int*)msg[3];
            return;
        }
        if (!strncmp((const char*)msg[2] + 0x20, arrows, n2)) {
            g_cheatInfiniteArrows = *(const int*)msg[3];
            return;
        }
        if (!strncmp((const char*)msg[2] + 0x20, lotus, n3)) {
            g_cheatUnattendedLotus = *(const int*)msg[3];
            g_cheatInfiniteShurikens = g_cheatUnattendedLotus;
            g_cheatInfiniteArrows = g_cheatUnattendedLotus;
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Default")) {
            if (g_sword) {
                g_sword->pickElement(0);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Fire")) {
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
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Crystal")) {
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
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Ice")) {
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
        if (!strcmp((const char*)msg[2] + 0x20, "Sword : Electric")) {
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
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Default")) {
            fn_8006A7FC_inline2(this);
            if (g_jackArmor) {
                g_jackArmor->fn_80088784(-1);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Bamboo")) {
            fn_8006A7FC_inline2(this);
            if (g_jackArmor) {
                g_jackArmor->fn_80088784(0);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Rock")) {
            fn_8006A7FC_inline2(this);
            if (g_jackArmor) {
                g_jackArmor->fn_80088784(1);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Leather")) {
            fn_8006A7FC_inline2(this);
            if (g_jackArmor) {
                g_jackArmor->fn_80088784(2);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Armor : Urban")) {
            fn_8006A7FC_inline2(this);
            if (g_jackArmor) {
                g_jackArmor->fn_80088784(3);
            }
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Body : Default")) {
            fn_8006A7FC_inline2(this);
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Body : Shirtless")) {
            if (g_jackArmor->mArmorType != -1 || unk198 || !mShirtlessModel) {
                return;
            }
            mCritter->setModel(mShirtlessModel);
            unk198 = 1;
            return;
        }
        if (!strcmp((const char*)msg[2] + 0x20, "Unlock Scroll Combos")) {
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
    case 0x11:
        *(int*)msg[3] = unkE8;
        *(int*)msg[4] = unkEC;
        return;
    case 0x12:
        unkE8 = msg[2];
        return;
    case 0x13:
        *(int*)msg[3] = unkF0;
        *(int*)msg[4] = unkF4;
        return;
    case 0x14:
        unkF0 = msg[2];
        return;
    case 0x15:
        *(int*)msg[2] = mCritter->getKeys();
        return;
    case 0x20:
        g_sword->pickElement(msg[2]);
        return;
    case 0x21:  // a hit landed
        if (!g_godMode && !g_pMissionTracker->m_permaZen && msg[2]) {
            mCritter->addHonor(-((float)mCritter->mSpecies->mMaxHonor / g_maxVengeanceTime) * g_perHitHonorCost);
        }
        if (mCritter->mHonor != 0.0f) {
            return;
        }
        g_sword->pickElement(0);
        return;
    case 0x22:
        if (g_sword) {
            *(int*)msg[2] = g_sword->mElement;
            return;
        }
        *(int*)msg[2] = 0;
        return;
    case 0x27:  // an AI takes over
        if (isScheduled()) {
            unlink();
        }
        mCritter->setController((CritterController*)newStandInAI(this), 1);
        mCritter->handleMessage(msg);
        return;
    case 0x2C:  // its health changed
        fn_8006A7FC_inline4(this);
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
                sound->setPosition(fn_800BE6BC_inline(mCritter));
            }
            sound->setPitch(randomFloat(-factor, factor));
            sound->play();
            sound->releaseWhenDone();
        }
    }
    return 0;
}

void findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out);  // what is in the box

void PlayerController::fn_800B8304(float r, float h, float kb, Critter* c, int damage)  // a shock wave
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 194 of 392 instructions differ (ours has 16 fewer),
    // starting before the call to __14Class_80191A44Ul.
    BoxTreeLeafVector found(0);
    AABox box;
    box.fn_8017EA60(c->getCenter());
    box.grow(Vec(r, r, h));
    findThingsInBox((BoxTree*)g_sim->things, box, found);
    if (found.mSize != 0) {
        Sweep seg;
        seg.mMover = c;
        seg.mOnPlatforms = 0.0f;
        Vec p = c->getCenter();
        seg.mTo = seg.mFrom = p;
        seg.mRadius = r;
        seg.mHeight = h;
        if (r == 0.0f || h == 0.0f) {
        seg.mRadiusRatio = 1.0f;
        seg.mHeightRatio = 1.0f;
    } else {
        seg.mRadiusRatio = r / h;
        seg.mHeightRatio = h / r;
    }
        seg.mMask = 0x10;
        seg.mScaledFrom.set(p.mX, p.mY, p.mZ * seg.mRadiusRatio);
        seg.mScaledTo.set(p.mX, p.mY, p.mZ * seg.mRadiusRatio);
        for (unsigned long i = 0; i < found.mSize; i++) {
        Thing* o = (Thing*)found[i];
        if (o == c) {
            continue;
        }
        SweepHit hit;
        if (!o->testSweep(&seg, &hit) || 1.0f < hit.mTime) {
            continue;
        }
        Critter* t = (Critter*)o->asCritter();
        if (!t) {
            continue;
        }
        if (t->mFlags & 0x200) {  // it bounces the player off
            Vec f = mCritter->getRotation().getYAxis();
            Vec v(-f.mX * 16.0f, -f.mY * 16.0f, fastSqrt(g_jumpHeight * 8.0f * 50.0f));
            KnockbackMessage push(t, v, 0);
            fn_8006A7FC((const int*)&push);
            return;
        }
        if (t->mSpecies && !t->mSpecies->mFriendly) {
            float d = (float)damage;
            Vec a = c->getCenter();
            Vec b = o->getCenter();
            float dx = a.mX - b.mX;
            float dy = a.mY - b.mY;
            float l = fastSqrt(dx * dx + dy * dy);
            float f = (1.0f / g_shockWaveRadius) * (g_shockWaveRadius - l);
            float amount = 0.0f;
            if (f != 0.0f) {
                amount = d / f;
            }
            int hp = t->mHealth;
            t->handleMessage(tempPtr(HitMessage(mCritter, hit.mPoint, kb, (int)amount, g_sword->mElement,
                                    (int)"double_jump_attack")));
            if (hp != t->mHealth) {
                fn_800AD580(hit.mPoint);
                unkA0 = 1;
            }
            if (t->mHealth < 1) {
                unkA4++;
                if (t->mSpecies->mCinematicDeath) {
                    unkA4 = lbl_803BEB80;
                }
            }
        }
    }
    }
}

void PlayerController::fn_800B8924(PlayerInput* in, int a)  // moved by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 38 of 333 instructions differ (ours has 3 fewer), starting before the call to
    // __15Struct_80099B2C.
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->fn_800F109C(in->mFrameTime, &move, &turn, 0);
    move = fn_800A4E94_inline3(in->unkE0, move);
    Vec to;
    Vec below;
    if (!a) {
        SweepHit g;
        MoverState m;
        fn_800AAE34(50.0f, &m, in, move, 0);
        CritterController::mVelocity = m.mNewVelocity;
        Vec foot = m.mNewPosition;
        Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
        if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
            float inv = 1.0f / in->mFrameTime;
            bottom = foot + ((bottom - foot) * g.mTime);
            CritterController::mVelocity = (bottom - in->unkA0) * inv;
            float z = CritterController::mVelocity.mZ;
            if (in->mVelocity.mZ < z) {
                z = in->mVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        } else {
            if (m.unk168) {
                float z = CritterController::mVelocity.mZ;
                if (m.mHits.mPointVelocity.mZ < z) {
                    z = m.mHits.mPointVelocity.mZ;
                }
                CritterController::mVelocity.mZ = z;
            }
        }
        to = bottom;
        below = to - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->fn_8006B21C(0.0f, to, 0, below, in->mOrientation * turn);
        if (m.mGround) {
            groundAfterMove(in, &m);
        } else {
            fn_800B32D4(in, &g);
        }
        return;
    }
    to = mCritter->getCenter() + move;
    below = to - Vec(0.0f, 0.0f, g_playerHeight);
    in->mCritter->fn_8006B21C(0.0f, to, 0, below, mCritter->getRotation() * turn);
}

// Where a projectile starts: a point and its cell
void PlayerController::fn_800B8E58(PlayerInput* in)  // throws a shuriken
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 175 of 512 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Critter* t = g_reticle->mTarget.get();
    if (!g_cheatInfiniteShurikens) {
        unkE8--;
    } else {
        unkE8 = 50;
    }
    Vec dir;
    if (t) {
        int b = t->findBone("m_target");
        BoneInfo bm;
        t->getBone(b, &bm);
        Mat m;
        t->getMatrix(m);
        PSMTX44Concat(bm.mMatrix.mValues, m.mValues, m.mValues);
        dir = Vec(g_reticle->mPosition) - mCritter->getCenter();
        fn_vecops_inline2(dir, 50.0f);
        Vec at = in->unkA0;
        const Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        float h = getHeading(dir);
        in->mCritter->fn_8006B21C(in->mFrameTime, at, 0, below, rotationFromAngles(h, 0.0f, 0.0f));
        unk128 = h;
    } else {
        Quat q = mCritter->getRotation();
        dir = fn_800A4E94_inline3(q, Vec(0.0f, 50.0f, 0.0f));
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
    int e = 0;
    if (g_sword) {
        e = g_sword->mElement;
    }
    const ProjectileDesc* d = &s_shurikenDescs[e];
    CellPosition at;
    at.mPosition = Vec(fn_800AD160(mArmed ? "m_gun_L" : "m_gun").unk0);
    at.mCell = getThingCell(mCritter).mIndex;
    if (mState == 1) {
        at.mPosition += -in->unkE0.getYAxis() * 4.0f;
    }
    Critter* c = mCritter;
    Vec off(randomFloat(0.0f, 2.0f), 0.0f, randomFloat(0.0f, 1.0f));
    Vec v = dir + off;
    Projectile* p = fireProjectile(d, c, &at, &v, tempPtr(Vec(0.0f, 0.0f, getManager()->mScaledFrameTime * -100.0f)), 0, 0.0f);
    if (p) {
        p->fn_800C1644(d->mEffect, 1, 0);
        if (t) {
            t->handleMessage(tempPtr(CameraMessage(0x1F, 0, (int)"shuriken")));
        }
    }
}

void PlayerController::fn_800B9650(PlayerInput* in)  // shoots an arrow
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 129 of 492 instructions differ
    // (ours has 2 more), starting before the call to PSMTX44Concat.
    Critter* t = g_reticle->mTarget.get();
    if (!g_cheatInfiniteArrows) {
        unkF0--;
    } else {
        unkF0 = 50;
    }
    Vec dir;
    if (t) {
        int b = t->findBone("m_target");
        BoneInfo bm;
        t->getBone(b, &bm);
        Mat m;
        t->getMatrix(m);
        PSMTX44Concat(bm.mMatrix.mValues, m.mValues, m.mValues);
        dir = Vec(g_reticle->mPosition) - mCritter->getCenter();
        fn_vecops_inline2(dir, 80.0f);
        Vec at = in->unkA0;
        const Vec below = at - Vec(0.0f, 0.0f, g_playerHeight);
        float h = getHeading(dir);
        in->mCritter->fn_8006B21C(in->mFrameTime, at, 0, below, rotationFromAngles(h, 0.0f, 0.0f));
        unk128 = h;
    } else {
        Quat q = mCritter->getRotation() * rotationFromAngles(0.0f, in->mPitch, 0.0f);
        dir = fn_800A4E94_inline3(q, Vec(0.0f, 80.0f, 0.0f));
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
    int e = 0;
    if (g_sword) {
        e = g_sword->mElement;
    }
    const ProjectileDesc* d = &s_arrowDescs[e];
    CellPosition at;
    at.mPosition = Vec(fn_800AD160(mArmed ? "m_gun_L" : "m_gun").unk0);
    at.mCell = getThingCell(mCritter).mIndex;
    if (mState == 1) {
        at.mPosition += -in->unkE0.getYAxis() * 4.0f;
    }
    Projectile* p = fireProjectile(d, mCritter, &at, &dir, tempPtr(Vec(0.0f, 0.0f, getManager()->mScaledFrameTime * -50.0f)), 0, 0.0f);
    if (p) {
        p->fn_800C1644(d->mEffect, 1, 0);
        if (t) {
            t->handleMessage(tempPtr(CameraMessage(0x1F, 0, (int)s_arrowDescs[0].mKind)));
        }
    }
}

static inline void fn_800B9DF8_inline(PlayerController* self, const char* name)  // plays a sound where it is
{
    void* d = findSoundResource(name, 0);
    if (d) {
        Sound* s = createSound((const SoundData*)d, 0, 0);
        if (s) {
            if (s->is3D() != 0) {
                s->setPosition(fn_800BE6BC_inline(self->mCritter));
            }
            s->play();
            s->releaseWhenDone();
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
        unkA4 = lbl_803BEB80;
    }
    unkD0 = 1;
    switch (unkCC) {
    case 0:
        if (mNode->mEmote.size()) {
            fn_800B9DF8_inline(this, mNode->mEmote.c_str());
        } else {
            shout();
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel;
        break;
    case 2:
        if (mNode->mEmote.size()) {
            fn_800B9DF8_inline(this, mNode->mEmote.c_str());
        } else {
            otherShout();
        }
        g_sword->mUpgrade = g_pMissionTracker->m_powerLevel + 4;
        break;
    }
}

int g_arrowElement = 0;  // the arrows' element

// 0x800BA1D4
int PlayerController::fn_800BA1D4(PlayerInput* in)  // the bow
{
    unsigned int anim = mCritter->mAnim;
    if (in->unk80_13 || in->unk80_14) {
        if ((in->mDPad || g_arrowElement != g_sword->mElement) && (g_cheatInfiniteArrows || unkF0)) {
            g_bow->hideArrow();
            g_bow->showArrow(g_sword->mElement);
            g_arrowElement = g_sword->mElement;
        }
        if (unk130 != 18 || in->unk80_23) {
            PadState* pad = getPad(g_playerPad);
            fn_800A9DB8_inline(pad, PAD_A);
            if (g_cheatInfiniteArrows || unkF0) {
                g_bow->showArrow(g_sword->mElement);
            }
            if (!unk1A0) {
                if (mArmed) {
                    g_sword->sheathe();
                    mArmed = 0;
                }
                playAnim(0xC1, 5);
                unk1A0 = 1;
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
            if (in->unk80_24 && 0.8f < mCritter->mAnimPlayer->getProgress()) {
                playAnim(0xC2, 4);
            }
        } else if (anim == 0xC1) {
        } else if (anim == 0xC2) {  // drawn
            if (fn_800063C4()) {
                if (!in->unk80_28) {
                    fire = true;
                } else {
                    playAnim(0xC3, 2);
                }
            }
        } else if (anim == 0xC3) {
            if (!in->unk80_24) {
                fire = true;
            }
        } else if (anim == 0xC4) {  // shot
            if (fn_800063C4() && !in->unk80_24) {
                playAnim(0xC0, 2);
            }
        }
        if (fire) {
            playAnim(0xC4, 5);
            if (g_cheatInfiniteArrows || unkF0) {
                fn_800B9650(in);
                if (!unkF0) {
                    g_bow->hideArrow();
                }
            }
        }
    }
    return 0;
}

void PlayerController::fn_800BA4CC(PlayerInput* in, int a)  // stands, turned by the animation
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 122 of 267 instructions differ (ours has 2 fewer),
    // starting before the call to __15Struct_80099B2C.
    MoverState m;
    fn_800AAE34(50.0f, &m, in, Vec(0.0f, 0.0f, 0.0f), 0);
    Vec foot = m.mNewPosition;
    SweepHit g;
    CritterController::mVelocity = m.mNewVelocity;
    Vec bottom = foot - Vec(0.0f, 0.0f, 0.1f);
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = foot + ((bottom - foot) * g.mTime);
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
        float z = CritterController::mVelocity.mZ;
        if (in->mVelocity.mZ < z) {
            z = in->mVelocity.mZ;
        }
        CritterController::mVelocity.mZ = z;
    } else {
        if (m.unk168) {
            float z = CritterController::mVelocity.mZ;
            if (m.mHits.mPointVelocity.mZ < z) {
                z = m.mHits.mPointVelocity.mZ;
            }
            CritterController::mVelocity.mZ = z;
        }
    }
    if (isLethal(&g.mSurface)) {  // lethal
        if (mCritter->fn_8006B860()) {
            fn_8006A7FC((const int*)tempPtr(CameraMessage(0x2A, (int)g.mThing, 0)));
        }
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
        return;
    }
    Vec below = bottom - Vec(0.0f, 0.0f, g_playerHeight);
    Quat q = in->unkE0;
    if (a) {
        q = in->mOrientation;
    }
    in->mCritter->fn_8006B21C(0.0f, bottom, 0, below, q);
    if (m.mGround) {
        groundAfterMove(in, &m);
    } else {
        fn_800B32D4(in, &g);
    }
}

void PlayerController::fn_800BA8F8(PlayerInput* in)  // pushed back
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 95 of 181 instructions differ (ours has 17 fewer), starting before the call to
    // __15Struct_80099B2C.
    Critter* c = mCritter;
    if (c->mAnim == 0xDB) {
        CritterController::mVelocity = CritterController::mVelocity;
        MoverState m;
        fn_800AAE34(100.0f, &m, in, CritterController::mVelocity, 1);
        Vec below = m.mNewPosition - Vec(0.0f, 0.0f, g_playerHeight);
        CritterController::mVelocity = m.mNewVelocity;
        Vec back(-CritterController::mVelocity.mX, -CritterController::mVelocity.mY, 0.0f);
        mCritter->fn_8006B21C(0.0f, Vec(m.mNewPosition), 0, below, rotationFromAngles(getHeadingAlt(back), 0.0f, 0.0f));
        if (m.unkD0.mThing && m.unkD0.mThing != m.mHits.mThing) {
            sendContact(m.unkD0.mThing, m.unkD0.mPoint, (int)&m.unkD0.mSurface);
        }
        fn_800B32D4(in, &m.mHits);
        bool wall = false;
        if (m.unk168 && 0.7071f < m.mHits.mNormal.mZ) {
            wall = true;
        }
        if ((wall || m.mGround) && 0.6f < m.mHits.mNormal.mZ) {
            CritterController::mVelocity = m.mHits.mPointVelocity;
            in->mCritter->fn_8006B21C(0.0f, m.mNewPosition, 0, below, in->mOrientation);
            playAnim(0xDC, 4);
        }
    } else if (c->mAnim == 0xDC) {
        if (!fn_800063C4()) {
            fn_800B8924(in, 0);
            return;
        }
        int s;
        if (mCritter->mHealth < 1) {
            playAnim(99, 4);
            s = 4;
        } else {
            s = in->unk80_22;
            if (s) {
                s = 12;
            }
        }
        mState = s;
    }
}


int g_wasInWater = 0;  // it was in water last frame
int g_framesSinceRipple = 0;  // frames since the last ripple

static inline Mat fn_800BABCC_inline(const Mat& a, const Mat& b)  // a product
{
    Mat r;
    PSMTX44Concat(a.mValues, b.mValues, r.mValues);
    return r;
}

void PlayerController::fn_800BABCC(PlayerInput* in)  // ripples and splashes in water
{
    // NON-MATCHING: 135 of 597 instructions differ (ours has 1 more), starting before the call to
    // PlayerController::fn_800AD160.
    Critter* c = mCritter;
    int wet = 0;
    Vec at;
    Vec feet = Vec(c->mPosition) - Vec(0.0f, 0.0f, g_playerHeight);
    Vec knee = feet;
    knee.mZ += 0.5f;
    Vec head = feet;
    head.mZ += g_playerHeight * 2.5f;
    Vec root = fn_800AD160("root").unk0;
    SweepHit h;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, root + Vec(0.0f, 0.0f, g_playerHeight + 1.0f), root - Vec(0.0f, 0.0f, g_playerHeight), 0.0f, 0.0f, 0.0f, 0x100, &h)) {
        at = h.mPoint;
        float speed = fastSqrt(CritterController::mVelocity.mX * CritterController::mVelocity.mX +
                                          CritterController::mVelocity.mY * CritterController::mVelocity.mY);
        g_framesSinceRipple++;
        float max = mCritter->mSpecies->mRunSpeed;
        float s = fn_800A4E94_inline2(speed, 0.0f, max) / max;
        if ((float)g_framesSinceRipple > (s * 5.0f) + ((1.0f - s) * 30.0f)) {
            g_framesSinceRipple = 0;
            Mat m;
            makeTranslation(m, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            m = fn_800BABCC_inline(r, m);
            EffectHandle fx;
            {
                CellList cells(getThingCell(mCritter));
                fx.fn_800FE2E8("fx/fx_ripple", &cells, 1, 0, &m, -1);
            }
            fx.stop(0);
            CellList cells(getThingCell(mCritter));
            fx.setCells(cells);
        }
        wet = 1;
        if (!g_wasInWater && 4.0f < CritterController::mVelocity.lengthSquared()) {  // it just went in
            Vec step = Vec(CritterController::mVelocity.mX, CritterController::mVelocity.mY, 0.0f) * in->mFrameTime * 10.0f;
            Mat m;
            makeTranslation(m, at + step);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), (float)rand());
            m = fn_800BABCC_inline(r, m);
            EffectHandle fx;
            {
                CellList cells(getThingCell(mCritter));
                fx.fn_800FE2E8("fx/fx_splash", &cells, 1, 0, &m, -1);
            }
            fx.stop(0);
            CellList cells(getThingCell(mCritter));
            fx.setCells(cells);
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
                sound2->setPosition(fn_800BE6BC_inline(mCritter));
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
                sound2->setPosition(fn_800BE6BC_inline(mCritter));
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

void PlayerController::fn_800BE860(float a)  // a hit reaction, by where the hit came from
{
    // NON-MATCHING: 19 of 52 instructions differ (ours has 4 fewer), starting before the call to
    // MovementController::playAnim.
    int n;
    if (fabsf(a) < 0.7853982f) {
        n = !(randomInt(100) < 50) ? 0xD4 : 0xD5;
    } else if (fabsf(a) < 2.3561945f) {
        n = a <= 0.0f ? 0xD7 : 0xD6;
    } else {
        if (a <= 0.0f) {
            playAnim(0xD9, 5);
            return;
        }
        n = 0xD8;
    }
    playAnim(n, 5);
}

// 0x800BE930
void PlayerController::shirtlessWhenHurt()  // shirtless when it is hurt
{
    if (g_jackArmor->mArmorType != -1) {
        return;
    }
    if (mCritter->mHealth < 50) {
        if (unk198 || !mShirtlessModel) {
            return;
        }
        mCritter->setModel(mShirtlessModel);
        unk198 = 1;
    } else {
        if (!unk198) {
            return;
        }
        putShirtOn();
        unk198 = 0;
    }
}

// 0x800BE9B8
void PlayerController::canPause(ThingState* state)  // whether it can be paused
{
    int value = 0;
    if (!(mState & 0x100)) {
        SimRequests* simRequests = g_sim->requests;
        if ((!simRequests->unk14 || ((const int*)simRequests->unk14)[3]) && !g_sim->requests->unk0 && !unk1D8) {
            value = 1;
        }
    }
    ((int*)state)[7] = value;
}

// 0x800BEA0C
CritterController* newPlayerController()  // the player's controller
{
    return new PlayerController;
}

// 0x800BEA34
int PlayerController::throwShuriken(PlayerInput* in)  // throws a shuriken
{
    if (!((!g_cheatInfiniteShurikens && !unkE8) || !in->unk80_15)) {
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
        fn_800A9DB8_inline(pad, PAD_Y);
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
    player->fn_800F4CA0(player->getTime(), "m_sword_switch", (int)anim, floats, 8, 11);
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
    if (unk1BC || in->mNoControl) {
        return 0;
    }
    if (in->unk80_18 && mCritter->mHonor != 0.0f) {
        return 1;
    }
    return 0;
}

// 0x800BECCC
int PlayerController::continueVengeance(PlayerInput* in)  // vengeance goes on
{
    if (g_sakaiMode.get() == 0.0f && !unk1D8) {
        if (unkA4 >= lbl_803BEB80) {
            unkA4 = 0;
            return 1;
        }
        if (unk1BC && mState != 19 && mState != 13 && mState != 15) {
            if (unk124 <= 0.0f) {
                unk124 = 0.0f;
            } else {
                unk124 -= 0.016666668f;
                return 1;
            }
        }
    }
    return 0;
}

void PlayerController::fn_800BED8C()  // vengeance starts
{
    // NON-MATCHING: the original has an extra `lis r9, lbl_80232898@ha`; ours has an extra `lis r9,
    // [.rodata]+0x1818@ha` near the call to CameraStack::top.
    if (unk1BC) {
        return;
    }
    AnimPlayer* a = mCritter->mAnimPlayer;
    float sp = a->getLength();
    float t = sp - sp * a->getProgress();
    t = t + t;
    if (3.0f > t) {
        unk124 = 3.0f;
    } else {
        unk124 = t;
    }
    ((Thing*)g_sim->cameraStack->top())->handleMessage(tempPtr(CameraMessage(0x1A, 0, 3)));
    slowMotion(0.5f, 0.5f);
    unk1BC = 1;
}

// 0x800BEE6C
void PlayerController::endVengeance()  // vengeance ends
{
    if (!unk1BC) {
        return;
    }
    normalSpeed();
    unk1BC = 0;
    if (!unk1A0) {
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

int PlayerController::fn_800BB824(PlayerInput* in)  // a sidestep
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 85 of 179 instructions differ
    // (ours has 16 fewer), starting before the call to getPad.
    if (!in->unk80_22) {
        return 0;
    }
    if (!in->unk80_30) {
        return 0;
    }
    int anim = -1;
    PadState* pad = getPad(g_playerPad);
    fn_800A9DB8_inline(pad, PAD_B);
    Vec s(in->mSticks[PAD_CONTROL_STICK].unk0.mX, in->mSticks[PAD_CONTROL_STICK].unk0.mY, 0.0f);
    Vec w;
    ((Thing*)g_sim->cameraStack->top())->getRotation().rotate(s, w);
    s.mX = w.mX;
    s.mY = w.mY;
    s.mZ = w.mZ;
    in->unkE0.inverse().rotate(s, w);
    s = w;
    if (fabsf(s.mY) < fabsf(s.mX)) {
        if (s.mX < -0.5f) {
            anim = 200;
        } else if (0.5f < s.mX) {
            anim = 199;
        }
    } else if (fabsf(s.mX) < fabsf(s.mY)) {
        if (s.mY < -0.5f) {
            anim = 0xC6;
        } else if (0.5f < s.mY) {
            anim = 0xC9;
        }
    }
    if (anim != -1) {
        playAnim(anim, 4);
        mState = 22;
        Vec p = in->mCritter->getCenter();
        int msg[2] = {0x2E, 0};
        mCritter->broadcast(10.0f, p, msg, 1);
        mRecentInputs.clear();
        return 1;
    }
    return 0;
}

void PlayerController::fn_800BBAF0(PlayerInput* in)  // sidestepping
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; the original copies a struct
    // field by field where ours copies words; 239 of 401 instructions differ (ours has 6 fewer),
    // starting before the call to fn_800063C4.
    if (fn_800063C4()) {
        int s = in->unk80_22;
        if (s) {
            g_rightStickHeld = 1;
            mState = 12;
            unk9C = 0;
            return;
        }
        mState = s;
        return;
    }
    Quat face = in->mOrientation;
    Critter* t = g_reticle->mTarget.get();
    if (t) {
        Vec d = t->getCenter() - mCritter->getCenter();
        unk128 = getHeading(d);
        face = rotationFromAngles(getHeading(d), 0.0f, 0.0f);
    }
    Vec move;
    Quat turn;
    mCritter->mAnimPlayer->fn_800F109C(in->mFrameTime, &move, &turn, 0);
    move *= 0.016666668f / in->mFrameTime * 60.0f;
    move = fn_800A4E94_inline3(face, move);
    Vec d = move.normalized();
    // No moving off a ledge
    SweepHit h;
    Vec from = d + in->mPosition;
    Vec down(0.0f, 0.0f, -1.0f);
    Vec to = from + (down + down);
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, from, to, 0.0f, 0.0f, 0.0f, 0x10, &h) != 1) {
        move *= 0.0f;
    }
    MoverState m;
    fn_800AAE34(50.0f, &m, in, move, 0);
    Vec up(0.0f, 0.0f, 0.1f);
    SweepHit g;
    Vec foot = m.mNewPosition;
    CritterController::mVelocity = m.mNewVelocity;
    Vec bottom = m.mNewPosition - up;
    if (fn_80149624((BoxTree*)g_sim->things, mCritter, foot, bottom, 0.0f, g_playerRadius, unk1F0, 0x10, &g)) {
        float inv = 1.0f / in->mFrameTime;
        bottom = ((bottom - foot) * g.mTime) + foot;
        CritterController::mVelocity = (bottom - in->unkA0) * inv;
    }
    if (isLethal(&g.mSurface)) {
        in->mCritter->setHealth(0);
        in->mCritter->playAnim(99, 4);
        mState = 13;
    } else {
        Vec below = foot - Vec(0.0f, 0.0f, g_playerHeight);
        in->mCritter->fn_8006B21C(0.0f, foot, 0, below, face);
    }
}

void PlayerController::fn_800BC134()  // turns the neck towards the target
{
    // NON-MATCHING: 76 of 349 instructions differ (ours has 1 more), starting before the call to
    // fn_800FC738.
    AnimPlayer* a = 0;
    if (mCritter) {
        a = mCritter->mAnimPlayer;
    }
    if (!a || !g_reticle) {
        return;
    }
    Critter* t = g_reticle->mTarget.get();
    JointState* b = a->fn_800F4AFC("neck1");
    if (!b) {
        return;
    }
    if (mState) {
        b->mSetOutside = 0;
        return;
    }
    Quat inv = mCritter->getRotation().inverse();
    Vec cur(b->mLocal.getRow(1).mX, b->mLocal.getRow(1).mY,
            b->mLocal.getRow(1).mZ);
    Quat q;
    Vec look;
    if (t) {
        look = fn_800A4E94_inline3(inv, t->getCenter() - mCritter->getCenter());
    } else {
        look = fn_800A4E94_inline6();
    }
    q = fn_800FC738(cur + (look - cur) * 0.016666668f * 4.0f, fn_800A4E94_inline5());
    if (0.19634955f < fabsf((float)(fn_800A4E94_inline(getHeading(look) - getHeading(fn_800A4E94_inline6()), -3.1415927f,
                                 3.1415927f)))) {
        b->mSetOutside = 1;
    } else if ((look - cur).lengthSquared() < 0.1f) {
        b->mSetOutside = 0;
    }
    if (fabsf(getHeading(look - Vec(0.0f, 1.0f, 0.0f))) < 1.4137167f) {
        float l = q.lengthSquared();
        float k = fastRsqrt(l);
        if (q.mW < 0.0f) {
            k = -k;
        }
        q.mW *= k;
        q.mX *= k;
        q.mZ *= k;
        q.mY *= k;
        Mat m;
        q.toMatrix(m);
        *(Vec4*)b->mLocal.mValues[0] = *(const Vec4*)m.mValues[0];
        *(Vec4*)b->mLocal.mValues[1] = *(const Vec4*)m.mValues[1];
        *(Vec4*)b->mLocal.mValues[2] = *(const Vec4*)m.mValues[2];
    }
}

void PlayerController::fn_800BC6A4()  // turns the head towards the target
{
    // NON-MATCHING: the original's stack frame is 0x50 bytes smaller; the original copies a struct
    // field by field where ours copies words; 164 of 231 instructions differ (ours has 9 fewer),
    // starting before the call to AnimPlayer::fn_800F4AFC.
    AnimPlayer* a = 0;
    if (mCritter) {
        a = mCritter->mAnimPlayer;
    }
    if (!a || !g_reticle) {
        return;
    }
    Critter* t = g_reticle->mTarget.get();
    JointState* b = a->fn_800F4AFC("head");
    if (!b) {
        return;
    }
    Quat inv = mCritter->getRotation().inverse();
    Vec4 r1 = *(const Vec4*)b->mLocal.mValues[1];
    Vec4 r2 = r1;
    Vec4 r3 = r1;
    Vec cur(r1.mX, r1.mY, r1.mZ);
    b->mSetOutside = 1;
    Vec look;
    if (!(!t || 1.5707964f <= fabsf(getHeading(*(const Quat*)&r1)))) {
        Vec d = t->getCenter() - mCritter->getCenter();
        inv.rotate(d, look);
    } else {
        inv.rotate(Vec(0.0f, 1.0f, 0.0f), look);
    }
    // The original turns towards the bone's own direction here; the target's is dropped
    Vec v = cur + (Vec(r2.mX, r2.mY, r2.mZ) - cur) * 0.016666668f;
    *(Vec*)&r3 = look;
    Quat q = fn_800FC738(v, Vec(0.0f, 0.0f, 1.0f));
    Mat m;
    q.toMatrix(m);
    *(Vec4*)b->mLocal.mValues[0] = *(const Vec4*)m.mValues[0];
    *(Vec4*)b->mLocal.mValues[1] = *(const Vec4*)m.mValues[1];
    *(Vec4*)b->mLocal.mValues[2] = *(const Vec4*)m.mValues[2];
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
    if (fn_80149624((BoxTree*)g_sim->things, critter, root + Vec(0.0f, 0.0f, g_playerHeight + 1.0f), root - Vec(0.0f, 0.0f, g_playerHeight), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        wet = 1;
    }
    return wet;
}

void PlayerController::fn_800BCC10(float pitch)  // bends the spine to aim the bow
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 31 of 102 instructions differ
    // (ours has 1 more), starting before the call to AnimPlayer::fn_800F4AFC.
    AnimPlayer* a = 0;
    if (mCritter) {
        a = mCritter->mAnimPlayer;
    }
    if (!a) {
        return;
    }
    JointState* b = a->fn_800F4AFC("spine1");
    if (unk1A0) {
        static Mat lbl_802D39D8 = b->mLocal;
        b->mSetOutside = 1;
        Mat m;
        rotationFromAngles(0.0f, 0.0f, pitch).toMatrix(m);
        b->mLocal = m;
    } else {
        b->mSetOutside = 0;
    }
}

// 0x800BCDA4
Vec PlayerController::aimSpine()  // which way the spine faces, aiming the bow
{
    AnimPlayer* player;
    if (!unk1A0 || !(player = mCritter ? mCritter->mAnimPlayer : 0)) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    JointState* joint = player->fn_800F4AFC("spine1");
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
    mMusicVolume = new VolumeControl(fn_800F03EC(0));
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

inline void* findSoundResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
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
