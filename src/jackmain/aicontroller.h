#ifndef JACKMAIN_AICONTROLLER_H
#define JACKMAIN_AICONTROLLER_H
// The file name is made up (the original's isn't known).
// The enemies' AI controller (jackmain/aicontroller.cpp, jackmain/airegistry.cpp): a movement
// controller with a scheduler of behaviour tasks, and the registry of behaviours by name. Only what
// other files use is declared so far; the signatures come from the callers. The names are made up.
#include <vector>
#include "elem/twig/restype.h"
#include "elem/bent/behaviorscheduler.h"
#include "jackmain/movement.h"

class Path;

Quat turnTowards(float rate, const Quat& from, const Vec& dir, int* done);
Quat turnAndPitchTowards(float rate, const Quat& from, const Vec& dir, int* done);

// The behaviour tasks' scheduler (at 0x84) is a second base, not a member: the destructor calls
// its destructor with in-charge 0, as GCC does for a base (2 for a member).
class CritterAI : public MovementController, public BehaviorScheduler {
public:
    CritterAI();
    virtual ~CritterAI();
    virtual void setCritter(Critter* critter, const CritterDesc* desc);
    virtual void onMessage(const int* msg);
    virtual void update();

    void startScript(const char* script);  // its behaviours
    void fadeInSpawned();
    void setPauseFlags(unsigned long flags);  // what pauses it
    int isPaused();
    int getLastMessage();
    void ignoreAllMessages();
    void takeAllMessages();
    void takeMessage(int type);  // again
    void ignoreMessage(int type);
    void setBehaviorState(int* state);
    int* getBehaviorState();
    void addTaskNode(BehaviorTask* task);  // in a node of its own
    void pounce(int jitter);
    void waitUntilGrounded();  // until it stands on something
    void fn_800479B8();  // the same as playIdleAndWait (unused)
    void playIdle(int noWait);
    void waitPlayerAwayFrom(float radius, const Vec& pos);
    void waitWhilePlayerNear(float radius);
    void walkHome();
    void guardSpot(float near, float far);
    void playEffects(Critter* critter, const char* effect, const char* effect2, const char* bone, const char* bone2,
                     int arg, int frames);
    void facePlayerAhead(float rate, float ahead, int counted);  // where the player will be
    void startBreakApart();
    void playAnimAndWait(int anim);
    void playIdleAndWait();
    void waitSeconds(float secs, int tell);  // tell: a "WaitSecondMission" event when suspended
    void wait(int frames, int tell);
    void waitRandom(int lo, int hi);  // frames
    void waitPlayerAway(float radius);
    void shootAtPlayer(int anim, int gun);
    void runAtPlayer(int frames, int anim, float near, int dir, float speed);
    void fightInMelee(int anim, int arg);
    void chaseAndAttack();
    void startShootNowAndThen(float radius, int anim);
    void startRunAtPlayer(float near, int anim, int dir);
    void circlePlayer(float radius, int bob, int fly);
    void flyNextToPlayer(float speed, float near, const Vec& off);
    void fadeIn(float rate, float to);
    void fadeOut(float rate, float to);
    void punch(int anim, int mode);
    void runTo(float speed, float near, const Vec& to, int give_up);
    void facePoint(const Vec& pos);
    void facePlayerAndPitch(float rate, int frames);
    void patrolPath(Path* path);  // round and round
    void walkPath(Path* path);  // once
    void flyAndShoot(Path* path, int glued);
    void facePlayer(float rate, int frames);
    void windUpGun(int gun);
    void shootTarget(Critter* target, int anim, int mode, int gun, int lob, int arg);
    void strafe(float shotsPerSecond, float time, float sweep, Critter* target, int gun);
    void waitAnim();
    void walkTo(float speed, float near, const Vec& to, int stop);  // stop: when stuck
    void flyTo(float speed, float near, const Vec& to, int level);
    void rootMotion(int anim, int mode, float scale);
    void sidestep();
    void fadeBetween(float rate, float hi, float lo);
    void shootAir();
    void waitFramesLoop(float time, int frames);
    void stopBlocking(int arg);
    void waitRescueCall(int id);
    void answerRescue();
    void callForRescue();
    void answerRescueCalls();
    void addTask(BehaviorTask* task);
    void waitWhileRiding();  // jackmain/ailocator.cpp
    // jackmain/aifactory.cpp
    void gasPlantDeath();
    void shootNowAndThen(float radius);
    void rideOutAndShoot(float time);
    void blink();
    void flyAtPlayer(int* out);
    void droneFall();
    void droneDive();
    void chickenWander();
    void waitForChickenHit();

    // Turns its character at the character's turning rate. The rate is read after the other
    // arguments are computed, so the calls went through an inline.
    Quat turnAtSpeed(const Quat& from, const Vec& dir, int* done)
    {
        return turnTowards(mCritter->mSpecies->mTurnSpeed, from, dir, done);
    }
    Quat turnAndPitchAtSpeed(const Quat& from, const Vec& dir, int* done)
    {
        return turnAndPitchTowards(mCritter->mSpecies->mTurnSpeed, from, dir, done);
    }
    Quat turnAtScaledSpeed(float scale, const Quat& from, const Vec& dir, int* done)
    {
        return turnAndPitchTowards(mCritter->mSpecies->mTurnSpeed * scale, from, dir, done);
    }

    /* 0x90 */ std::vector<int> mIgnoredMessages;  // the messages it ignores (just -1: all of them)
    /* 0xA0 */ int mLastMessage;  // the last message it took
    /* 0xA4 */ int mPaused;
    /* 0xA8 */ int* mBehaviorState;  // a behaviour's state that its tasks share (the bosses')
    /* 0xAC */ unsigned long mPauseFlags;  // what pauses it
};

// Makes the controller ignore a message (its ignoreMessage, written out)
static inline void ignoreMessageInline(CritterAI* ai, int msg)
{
    unsigned long i;
    for (i = 0; i < ai->mIgnoredMessages.size(); i++) {
        if (ai->mIgnoredMessages[i] == msg) {
            return;
        }
    }
    ai->mIgnoredMessages.push_back(msg);
}

void pauseAI(unsigned long flags);  // pauses the AI for these
void unpauseAI(unsigned long flags);

// A behaviour task of an AI controller
class AITask : public BehaviorTask {
public:
    AITask() : mAI(0), mStep(0) {}
    // 0x8000E4D0
    virtual ~AITask() {}

    /* 0x0C */ CritterAI* mAI;  // its controller
    /* 0x10 */ int mStep;  // the step counter of most behaviour tasks
};

// Messages the handlers read (their senders build them with types of their own; the hits and
// knockbacks are in jackmain/aishared.h)

// The player's attacks, broadcast to the characters around it (jackmain/playercontroller.cpp):
// 0x1D an attack starts (mValue 1; 0 for the combo's next swing), 0x1E it ends (mValue 1 when the
// combo is over, 0 when another swing follows)
struct AttackMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mValue;
};

// Something is thrown or shot at it (0x1F)
struct ThrownAtMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ const char* mWeapon;  // "shuriken", or the arrow's kind
};

// Play an animation, facing the player (0x24)
struct AnimMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ int mAnim;
    /* 0x0C */ int mMode;
};

// Pushed back by someone (0x28)
struct PushMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ float mKnockback;
    /* 0x0C */ Critter* mFrom;
};

// A script for the character (0x27, jackmain/luacritters.cpp's tell_critter)
struct ScriptMessage {
    /* 0x00 */ int mType;
    /* 0x04 */ int unk4;
    /* 0x08 */ const char* mText;
};

// The behaviours by name: a factory makes the tasks from an argument string, a handler takes the
// messages
void registerBehavior(const char* name, void (*make)(CritterAI* ai, const char* arg));
void registerMessageHandler(const char* name, void (*handle)(CritterAI* ai, const int* msg));

// Registers a behaviour factory or message handler by name in the static initializer
class BehaviorRegistration {
public:
    BehaviorRegistration(const char* name, void (*make)(CritterAI* ai, const char* arg)) { registerBehavior(name, make); }
    BehaviorRegistration(const char* name, void (*handle)(CritterAI* ai, const int* msg)) { registerMessageHandler(name, handle); }
};

#define JACK_BEHAVIOUR(name, fn) static BehaviorRegistration ELEM_RESTYPE_CAT(lbl_behaviour_, __LINE__)(name, fn)

// jackmain/aicombat.cpp
void startAnimTowardsPlayer(CritterAI* ai, int anim, int mode, float speed);
void startComboAttack(float speed, CritterAI* ai, const char* name, int count, int arg);

// jackmain/aicontroller.cpp
void defaultMessageHandler(CritterAI* ai, const int* msg);
Quat turnToHeading(float heading, float rate, const Quat& from, int* done);
int sweepCritter(Critter* critter, float radius, const Vec& from, const Vec& to, SweepHit* hit,
                unsigned long mask);
int sweepSphere(const Vec& from, float radius, const Vec& to, SweepHit* hit);
int fistHitsPlayer(CritterAI* ai);  // went through the player this frame
void startPushedBack(CritterAI* ai, Critter* from);
void makeOuch(CritterAI* ai, const char* arg);  // "ouch"

#endif
