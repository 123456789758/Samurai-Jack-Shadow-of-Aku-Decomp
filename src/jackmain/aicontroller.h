#ifndef JACKMAIN_AICONTROLLER_H
#define JACKMAIN_AICONTROLLER_H
// The file name is made up (the original's isn't known).
// The enemies' AI controller (jackmain/aicontroller.cpp, jackmain/airegistry.cpp): a movement
// controller with a scheduler of behaviour tasks, and the registry of behaviours by name. Only what
// other files use is declared so far; the signatures come from the callers. The names are made up,
// and the unmatched functions keep their address names.
#include <vector>
#include "elem/twig/restype.h"
#include "elem/bent/behaviorscheduler.h"
#include "jackmain/movement.h"

class Path;

Quat turnTowards(float rate, const Quat& from, const Vec& dir, int* done);
Quat fn_8003F4E4(float rate, const Quat& from, const Vec& dir, int* done);  // and pitches

// The behaviour tasks' scheduler (at 0x84) is a second base, not a member: the destructor calls
// its destructor with in-charge 0, as GCC does for a base (2 for a member).
class CritterAI : public MovementController, public BehaviorScheduler {
public:
    CritterAI();
    virtual ~CritterAI();
    virtual void setCritter(Critter* c, const CritterDesc* desc);  // sets the character
    virtual void fn_8006A7FC(const int* msg);  // takes a message
    virtual void update();

    void fn_8004AF94(const char* script);  // starts the behaviours of a script
    void fn_8004BC68();                    // fades it in
    void setPauseFlags(unsigned long flags);  // what pauses it
    int isPaused();
    int getLastMessage();
    void ignoreAllMessages();                     // ignores all messages
    void takeAllMessages();                     // takes all messages
    void takeMessage(int type);             // takes a message again
    void ignoreMessage(int type);             // ignores a message
    void fn_8004E548(int* a);
    int* fn_8004E550();
    void addTaskNode(BehaviorTask* task);  // adds a behaviour task in a node of its own
    void fn_800416E4(int a);
    void waitUntilGrounded();                   // waits until it stands on something
    void fn_800479B8();
    void fn_80047A2C(int now);
    void waitPlayerAwayFrom(float r, const Vec& p);
    void waitWhilePlayerNear(float r);
    void walkHome();                   // walks back home
    void guardSpot(float near, float far);
    void fn_800432F8(Critter* c, const char* fx, const char* fx2, const char* bone, const char* bone2,
                     int a, int frames);  // plays effects on a character
    void fn_80044144(float a, float b, int c);
    void startBreakApart();
    void playAnimAndWait(int anim);
    void fn_80047944();
    void waitSeconds(float t, int a);
    void wait(int frames, int a);
    void waitRandom(int lo, int hi);     // waits a random time
    void waitPlayerAway(float t);
    void shootAtPlayer(int anim, int gun);
    void runAtPlayer(int frames, int anim, float near, int dir, float speed);
    void fightInMelee(int anim, int a);
    void chaseAndAttack();
    void startShootNowAndThen(float t, int anim);
    void startRunAtPlayer(float near, int anim, int dir);
    void circlePlayer(float r, int bob, int fly);  // circles the player
    void flyNextToPlayer(float speed, float near, const Vec& off);
    void fadeIn(float rate, float to);  // fades in
    void fadeOut(float rate, float to);  // fades out
    void punch(int anim, int mode);
    void runTo(float speed, float near, const Vec& to, int give_up);
    void facePoint(const Vec& p);
    void fn_80049798(float rate, int frames);
    void patrolPath(Path* path);  // walks a path round and round
    void walkPath(Path* path);  // walks a path once
    void flyAndShoot(Path* path, int glued);
    void facePlayer(float rate, int frames);
    void windUpGun(int a);
    void fn_80049944(Critter* target, int anim, int mode, int gun, int a, int b);
    void fn_80049B38(float a, float b, float c, Critter* target, int d);
    void waitAnim();
    void walkTo(float speed, float a, const Vec& to, int b);
    void fn_8004A098(float speed, float a, const Vec& to, int b);  // flies to
    void rootMotion(int anim, int mode, float t);
    void fn_80046CA0();  // sidesteps
    void fadeBetween(float rate, float hi, float lo);
    void shootAir();
    void waitFramesLoop(float t, int frames);
    void stopBlocking(int a);
    void waitRescueCall(int id);
    void answerRescue();
    void callForRescue();
    void answerRescueCalls();
    void addTask(BehaviorTask* task);  // adds a behaviour task
    void waitWhileRiding();  // waits while the character rides something (jackmain/ailocator.cpp)
    // jackmain/aifactory.cpp
    void gasPlantDeath();          // the gas plant dies
    void shootNowAndThen(float t);
    void rideOutAndShoot(float t);
    void blink();
    void flyAtPlayer(int* out);
    void droneFall();
    void droneDive();          // the drone dives
    void chickenWander();
    void waitForChickenHit();          // waits until the chicken is hit

    // Turns its character at the character's turning rate. The rate is read after the other
    // arguments are computed, so the calls went through an inline.
    Quat fn_80044144_inline(const Quat& from, const Vec& dir, int* done)
    {
        return turnTowards(mCritter->mSpecies->mTurnSpeed, from, dir, done);
    }
    Quat fn_80044144_inline2(const Quat& from, const Vec& dir, int* done)
    {
        return fn_8003F4E4(mCritter->mSpecies->mTurnSpeed, from, dir, done);
    }
    Quat fn_80044144_inline3(float s, const Quat& from, const Vec& dir, int* done)
    {
        return fn_8003F4E4(mCritter->mSpecies->mTurnSpeed * s, from, dir, done);
    }

    /* 0x90 */ std::vector<int> mIgnoredMessages;  // the messages it ignores (just -1: all of them)
    /* 0xA0 */ int mLastMessage;  // the last message it took
    /* 0xA4 */ int mPaused;
    /* 0xA8 */ int* unkA8;
    /* 0xAC */ unsigned long mPauseFlags;  // what pauses it
};

// Makes the controller answer a message (if it doesn't already)
static inline void fn_80022380_inline(CritterAI* ai, int msg)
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
    AITask() : mAI(0), unk10(0) {}
    // 0x8000E4D0
    virtual ~AITask() {}

    /* 0x0C */ CritterAI* mAI;  // its controller
    /* 0x10 */ int unk10;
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
void startAnimTowardsPlayer(CritterAI* ai, int anim, int a, float t);
void startComboAttack(float t, CritterAI* ai, const char* name, int n, int a);

// jackmain/aicontroller.cpp
void defaultMessageHandler(CritterAI* ai, const int* msg);
Quat turnToHeading(float heading, float rate, const Quat& from, int* done);
int sweepCritter(Critter* c, float r, const Vec& from, const Vec& to, SweepHit* hit,
                unsigned long mask);  // sweeps the character
int sweepSphere(const Vec& from, float r, const Vec& to, SweepHit* hit);
int fn_80042154(CritterAI* ai);  // whether its fist went through the player this frame
void startPushedBack(CritterAI* ai, Critter* from);  // is knocked back
void makeOuch(CritterAI* ai, const char* arg);  // "ouch"

#endif
