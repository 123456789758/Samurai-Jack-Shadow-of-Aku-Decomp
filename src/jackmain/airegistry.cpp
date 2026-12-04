#line 2 "c:/ad/jack/src/jackmain/airegistry.cpp"
// The file name is made up (the original's isn't known).
// The enemies' AI controller (CritterAI): the registry of behaviours by name, the scripts that
// start them ("name arg;name arg"), the messages it passes to its handler, the scheduler update
// (and the pause while "suspendCritterAI" or the game says so), and the spawn-in effect. The names
// are made up.
#include "elem/macros.h"
#include <new>
#include "elem/fixedstring.h"
#include <map>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/sound.h"
#include "elem/settings.h"
#include "elem/bent/scratch.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/aishared.h"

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

class ResourceSet;
inline void* findNodeResource(const char* name, ResourceSet* set);  // a 'node' resource
inline void* findSoundResource(const char* name, ResourceSet* set);  // a 'wave' resource
void pushOnCurrent(BehaviorScheduler* s, BehaviorTask* chain);  // elem/bent/behaviorstacks.cpp
BehaviorStack* addStack(BehaviorScheduler* s, BehaviorTask* chain);

// Gives a scheduler a current node while it lives, if it has none (elem/bent/behaviorstacks.cpp)
class CurrentStackScope {
public:
    CurrentStackScope(BehaviorScheduler* s);
    ~CurrentStackScope();

    /* 0x00 */ BehaviorScheduler* mScheduler;
    /* 0x04 */ BehaviorStack* mMadeStack;  // the one it made, if any
};

typedef void (*BehaviorFactory)(CritterAI* ai, const char* arg);
typedef void (*MessageHandler)(CritterAI* ai, const int* msg);

extern SettingHandle g_suspendCritterAI;  // "suspendCritterAI"
unsigned long g_aiPauseFlags = 0;      // what the AI is paused for
Sound* g_spawnVortexSound = 0;
void* g_spawnVortexSoundData = 0;
int g_crittersSetUp;  // how many critters were set up
int g_levelFrames;

// 0x8004AA10
// The factories by name
std::map<std::string, BehaviorFactory>& getFactories()
{
    static std::map<std::string, BehaviorFactory> table;
    return table;
}

// 0x8004AB18
// The message handlers by name
std::map<std::string, MessageHandler>& getMessageHandlers()
{
    static std::map<std::string, MessageHandler> table;
    return table;
}

// 0x8004ABA4
void registerBehavior(const char* name, BehaviorFactory make)
{
    getFactories()[name] = make;
}

// 0x8004AD9C
void registerMessageHandler(const char* name, MessageHandler handle)
{
    getMessageHandlers()[name] = handle;
}

// 0x8004AF94
// Starts the behaviours of a script, "name arg;name arg;...". A species with a prefix gets
// "prefix_name" if there is one.
void CritterAI::startScript(const char* script)
{
    // NON-MATCHING: an if/else is laid out the other way round; 54 of 339 instructions differ (ours
    // has 6 fewer), starting before the call to BehaviorScheduler::dropOthers.
    BehaviorFactory make = 0;
    dropOthers();
    const char* arg = "";
    char buf[264];
    buf[0] = 0;
    CurrentStackScope lock(this);
    const char* src = script;
    if (script) {
        do {
            const char* semi = strchr(src, ';');
            if (!semi) {
                if (src) {
                    strlcpy(buf, src, 0x104);
                } else {
                    buf[0] = 0;
                }
            } else {
                unsigned long left = 0x104;
                if ((unsigned long)(semi + 1 - src) < 0x104) {
                    left = semi + 1 - src;
                }
                strlcpy(buf, src, left);
            }
            char* space = strchr(buf, ' ');
            if (space) {
                unsigned long left = 0x104;
                if ((unsigned long)(space + 1 - buf) < 0x104) {
                    left = space + 1 - buf;
                }
                strlcpy(buf, buf, left);
                arg = space + 1;
                script = buf;
            }
            const char* prefix = mCritter->mSpecies->mSpecialAI;
            if (prefix) {
                char full[264];
                strlcpy(full, prefix, 0x104);
                size_t len = strlen(full);
                if ((int)(len + 1) < 0x104) {
                    full[len] = '_';
                    full[len + 1] = 0;
                }
                if (script) {
                    strlcat(full, script, 0x104);
                }
                make = getFactories()[full];
            }
            if (make || (make = getFactories()[script]) != 0) {
                make(this, arg);
            }
            if (!semi) {
                break;
            }
            src = semi + 1;
        } while (src);
    }
}

// 0x8004E160
void CritterAI::setPauseFlags(unsigned long flags)
{
    mPauseFlags = flags | 0x1000;
}

// 0x8004E16C
void pauseAI(unsigned long flags)
{
    g_aiPauseFlags |= flags;
}

// 0x8004E17C
void unpauseAI(unsigned long flags)
{
    g_aiPauseFlags &= ~flags;
}

// 0x8004E18C
int CritterAI::isPaused()
{
    return (mPauseFlags & ~g_aiPauseFlags) != mPauseFlags;
}

// 0x8004E1AC
int CritterAI::getLastMessage()
{
    return mLastMessage;
}

// 0x8004E1B4
// Ignores all messages
inline void CritterAI::ignoreAllMessages()
{
    mIgnoredMessages.clear();
    mIgnoredMessages.push_back(-1);
}

// 0x8004E318
// Takes all messages
void CritterAI::takeAllMessages()
{
    mIgnoredMessages.clear();
}

// 0x8004E324
// Takes a message again
void CritterAI::takeMessage(int type)
{
    for (int* ints = mIgnoredMessages.begin(); ints != mIgnoredMessages.end(); ints++) {
        if (*ints == type) {
            mIgnoredMessages.erase(ints);
            return;
        }
    }
}

// 0x8004E3B0
// Ignores a message
void CritterAI::ignoreMessage(int type)
{
    int* ints = mIgnoredMessages.begin();
    for (unsigned long i = 0; i < (unsigned long)(mIgnoredMessages.size()); i++) {
        if (*ints++ == type) {
            return;
        }
    }
    mIgnoredMessages.push_back(type);
}

// 0x8004E548
void CritterAI::setBehaviorState(int* values)
{
    mBehaviorState = values;
}

// 0x8004E550
int* CritterAI::getBehaviorState()
{
    return mBehaviorState;
}

// 0x8004E558
void CritterAI::addTask(BehaviorTask* task)
{
    if (task) {
        ((AITask*)task)->mAI = this;
        pushOnCurrent(this, task);
    }
}

// 0x8004E590
// Adds a behaviour task in a node of its own
void CritterAI::addTaskNode(BehaviorTask* task)
{
    if (task) {
        ((AITask*)task)->mAI = this;
        addStack(this, task);
    }
}

// 0x8004E5C8
CritterAI::CritterAI() : mPaused(0), mBehaviorState(0)
{
}

// Waits while the AI is paused, idling
class PausedTask : public AITask {
public:
    // 0x8004E634: the implicit destructor
    virtual int step();
};

// 0x8004E664
int PausedTask::step()
{
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    if (mStep == 0) {
        critter->playAnim(ai->pickAnimVariant(1, 1), 2);
        mStep++;
    }
    return ai->isPaused() ? 3 : 1;
}

// 0x8004B4E0
CritterAI::~CritterAI()
{
}

// 0x8004B5C8
// Runs a step of the behaviours, unless the AI is paused, then runs again next frame
void CritterAI::update()
{
    if (g_suspendCritterAI.getValue() != 0) {
        if (!(g_aiPauseFlags & 0x1000)) {
        g_aiPauseFlags |= 0x1000;
    }
    } else {
        if (g_aiPauseFlags & 0x1000) {
            g_aiPauseFlags &= ~0x1000;
        }
    }
    if (isPaused() && mPaused == 0) {
        CurrentStackScope lock(this);
        suspendOthers();
        addTask(new PausedTask);
        mPaused = 1;
    } else if (!isPaused() && mPaused) {
        mPaused = 0;
    }
    step();
    scheduleNextFrame(this);
}

// 0x8004B744
// Passes a message to the species' handler ("prefix_message") or the default one ("message"),
// unless it is one it ignores; message 0x27 starts a script
void CritterAI::onMessage(const int* msg)
{
    // NON-MATCHING: 23 of 329 instructions differ (ours has 4 fewer), starting before the call to
    // CritterAI::startScript.
    int* ignored = mIgnoredMessages.begin();
    unsigned long count = mIgnoredMessages.size();
    if (count == 1 && *ignored == -1) {
        return;
    }
    int type = *msg;
    for (unsigned long i = 0; i < count; i++) {
        if (type == ignored[i]) {
            return;
        }
    }
    if (type == 3 && mCritter->mSpecies->mFriendly) {
        return;
    }
    if (type == 0x27) {
        startScript(((const ScriptMessage*)msg)->mText);
        return;
    }
    MessageHandler handle = 0;
    const char* prefix = mCritter->mSpecies->mSpecialAI;
    if (prefix) {
        FixedString<0x104> name(prefix);
        size_t len = strlen(name.mText);
        if ((int)(len + 1) < 0x104) {
            name.mText[len] = '_';
            name.mText[len + 1] = 0;
        }
        name += "message";
        handle = getMessageHandlers()[name.mText];
    }
    if (!handle) {
        FixedString<0x104> name("message");
        handle = getMessageHandlers()[name.mText];
        if (!handle) {
            return;
        }
    }
    mLastMessage = *msg;
    CurrentStackScope lock(this);
    suspendOthers();
    handle(this, msg);
}

// Fades a new character in (with its birth effect, or the spawn vortex and its sound)
class SpawnFadeInTask : public AITask {
public:
    ~SpawnFadeInTask();
    virtual int step();

    /* 0x14 */ float mFadePerFrame;
    /* 0x18 */ int mBirthEffect;    // has a birth effect
};

inline void formatFilePath(char* buf, const char* fmt, ...);

// 0x8004BC68
void CritterAI::fadeInSpawned()
{
    // NON-MATCHING: the original has `addi r30, r1, 0x8` where ours has `addi r23, r1, 0x8`; the
    // original has an extra `mr r23, r30` near the call to __builtin_new.
    SpawnFadeInTask* task = new SpawnFadeInTask;
    FixedString<0x104> name;
    char* cursor = name.mText;
    task->mFadePerFrame = 1.0f / 60.0f;
    formatFilePath(name.mText, "characters/%s/fx/fx_birth", mCritter->mSpecies->mResourceName);
    task->mBirthEffect = 1;
    if (!findNodeResource(name.mText, 0)) {
        formatFilePath(cursor, "fx/spawn_effects/fx_spawn_vortex");
        if (mCritter->mSpawnEffect && 2 < g_levelFrames && mCritter->mSpecies->mFriendly == 0 && g_spawnVortexSound == 0) {
            std::string str;
            str = "fx/sounds/fx_spawn_vortex_sfx";
            g_spawnVortexSoundData = findSoundResource(str.c_str(), 0);
            if (g_spawnVortexSoundData) {
                g_spawnVortexSound = createSound((const SoundData*)g_spawnVortexSoundData, 0, 0);
            }
        }
        task->mBirthEffect = 0;
    }
    ignoreAllMessages();
    mCritter->mOpacity = 0.0f;
    mCritter->mBeingBorn = 1;
    mCritter->startEffect(cursor);
    mCritter->playAnim(0x38, 5);
    mCritter->setFlags(mCritter->mFlags | 0x1000);
    addTask(task);
}

// 0x8004C17C
int SpawnFadeInTask::step()
{
    Critter* critter = mAI->mCritter;
    mStep++;
    if (critter->mSpawnEffect != 0) {
        if (g_spawnVortexSound) {
            if (g_spawnVortexSound->is3D()) {
                g_spawnVortexSound->setPosition(critter->mPosition);
            }
            if (!g_spawnVortexSound->isPlaying()) {
                g_spawnVortexSound->play();
                g_spawnVortexSound->releaseWhenDone();
            }
            g_spawnVortexSound = 0;
        }
        if (mBirthEffect == 0) {
            critter->mOpacity = (float)mStep * mFadePerFrame;
            critter->setScale((float)mStep * mFadePerFrame * mAI->mCritter->mSpecies->mDefaultScale);
        } else {
            critter->mOpacity = 1.0f;
            critter->setScale(mAI->mCritter->mSpecies->mDefaultScale);
        }
    } else {
        critter->mOpacity = 1.0f;
        critter->setScale(mAI->mCritter->mSpecies->mDefaultScale);
    }
    int flag = mBirthEffect;
    if (flag != 0) {
        if (mAI->isAnimDone()) {
            if (critter->mSpecies->mFriendly == 0) {
                mAI->mPauseFlags = 0x1001;
            }
            Critter* self = mAI->mCritter;
            self->setFlags(self->mFlags & ~0x1000);
            critter->mBeingBorn = 0;
            return 1;
        }
    } else if (mStep > 59) {
        if (critter->mSpecies->mFriendly == 0) {
            mAI->mPauseFlags = 0x1001;
        }
        Critter* self = mAI->mCritter;
        self->setFlags(self->mFlags & ~0x1000);
        critter->mBeingBorn = 0;
        return 1;
    }
    return 3;
}

SettingHandle g_suspendCritterAI("suspendCritterAI", 0, 0, 2, 0);


// 0x8004E6F8
// Sets the character up: starts its script (from the spawn, or its species'), fades it in if it
// was born, and starts running this frame or the next
void CritterAI::setCritter(Critter* critter, const CritterDesc* desc)
{
    MovementController::setCritter(critter, desc);
    mPauseFlags = 0x1002;
    if (critter->mSpecies->mFriendly == 0 && desc->mSpawnEffect == 0) {
        mPauseFlags = 0x1001;
    }
    const char* script = desc->mName;
    if (!script || !*script) {
        script = critter->mSpecies->mDefaultScript;
    }
    if (script) {
        startScript(script);
        if (critter->mForceSpawned == 0) {
            g_crittersSetUp++;
        }
        if (desc->mSpawnEffect) {
            CurrentStackScope lock(this);
            suspendOthers();
            fadeInSpawned();
        }
        start();
    }
}

// 0x8004E810
SpawnFadeInTask::~SpawnFadeInTask()
{
    if (g_spawnVortexSound) {
        g_spawnVortexSound->stop();
        g_spawnVortexSound->releaseWhenDone();
        g_spawnVortexSound = 0;
        g_spawnVortexSoundData = 0;
    }
    mAI->takeAllMessages();
}

// 0x8004E8B8
inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

// The resource lookups' copies (the calls go to the first ones)
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

inline void* findNodeResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), set);
}

inline void* findSoundResource(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

#include "elem/unk_static88.h"
