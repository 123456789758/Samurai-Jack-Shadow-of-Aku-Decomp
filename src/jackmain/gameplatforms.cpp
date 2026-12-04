#line 2 "c:/ad/jack/src/jackmain/gameplatforms.cpp"
// The file name is made up (the original's isn't known).
// The game's platform types, made by name from the level's surfaces: shrines (buying health, zen,
// power and sword levels with essence), essence locks and locks (opened with a key), switches,
// ladders, relics, traps, respawn points and water. The names are made up.
// NON-MATCHING: the original also has a copy of the overlay map's erase (first copy
// fn_8004C604, this one at 8008C258) from a header not identified yet, and 0x68 more .sbss bytes
// after g_playerInteraction.
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/platform.h"
#include "elem/mud/sharedvar.h"
#include "elem/twig/restype.h"
#include "elem/fixedstring.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/interaction.h"
#include "jackmain/timertask.h"
#include "jackmain/missiontracker.h"
#include "jackmain/overlays.h"
#include "elem/unk_basicstring.h"


extern SharedVarHandle g_healthBoost;  // health bought (jackmain/missiontracker.cpp)
extern SharedVarHandle g_powerBoost;  // power bought
extern SharedVarHandle g_zenBoost;  // zen bought

// A message with a type, a sender and a value (0x20: the sword got better, 0x25: a switch or lock
// was used, 0x26: a shrine was used)
struct ValueMessage {
    ValueMessage(int type, Thing* from, const int& value)
    {
        unk0 = type;
        unk4 = from;
        unk8 = value;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Thing* unk4;
    /* 0x08 */ int unk8;
};

// A message with only a type and a sender (0x2F: a respawn point was reached)
struct SenderMessage {
    SenderMessage(int type, Thing* from)
    {
        mType = type;
        mFrom = from;
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
};

// A hit message (type 3)
struct HitMessage {
    HitMessage(Thing* from, const Vec& point, float knockback, int damage, int damageType, const char* weapon)
        : mType(3), mFrom(from), mPoint(point), mKnockback(knockback), mDamage(damage), mDamageType(damageType), mWeapon(weapon)
    {
    }

    /* 0x00 */ int mType;
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ float mKnockback;
    /* 0x18 */ int mDamage;
    /* 0x1C */ int mDamageType;
    /* 0x20 */ const char* mWeapon;  // the attack's name ("arrow", "double_jump_attack"), or 0
};

static inline Critter* getPlayer()  // the player
{
    return (Critter*)g_sim->playerCritter;
}

// An essence lock: opened with a key by the player
class EssenceLock : public Platform {
public:
    // 0x8008C584
    virtual ~EssenceLock() {}
    // 0x8008C5B4
    virtual void setKind(int kind) { mEssence = kind; }
    // 0x8008C5BC
    int getKind() { return mEssence; }
    EssenceLock(const PlatformDesc* p);
    virtual void handleMessage(const void* e);

    /* 0x1D0 */ int mEssence;  // which essence
    /* 0x1D4 */ int mLocked;
};

// A shrine: sells a health, zen, power or sword level for essence
class Shrine : public Platform {
public:
    // 0x8008C5C4
    virtual ~Shrine() {}
    // 0x8008C5F4
    int getKind() { return mKind; }
    // 0x8008C5FC
    void setKind(int kind) { mKind = kind; }
    // 0x8008C604
    void setNoEssenceShown(int arg) { mNoEssenceShown = arg; }
    // 0x8008C60C
    int isNoEssenceShown() { return mNoEssenceShown; }
    Shrine(const PlatformDesc* p);
    virtual void handleMessage(const void* e);
    int askPlayer();

    /* 0x1D0 */ int mKind;  // 0 health, 1 zen, 2 power, 3 sword
    /* 0x1D4 */ int mNoEssenceShown;  // the "not enough essence" message is up
};

// A switch: used once, or again after a delay
class SwitchPlatform : public Platform {
public:
    // 0x8008C614
    virtual ~SwitchPlatform() {}
    // 0x8008C664
    SwitchPlatform(const PlatformDesc* desc) : Platform(desc), mUsed(0), unk1D8(mManager, 5) {}
    // 0x8008C6B8
    void setDelay(float delay) { mReuseDelay = delay; }
    // 0x8008C6C0
    void setUsed(int arg) { mUsed = arg; }
    // 0x8008C6C8
    int isUsed() { return mUsed; }
    virtual void handleMessage(const void* e);

    /* 0x1D0 */ float mReuseDelay;  // delay before it can be used again (0: never)
    /* 0x1D4 */ int mUsed;
    /* 0x1D8 */ FrameTimer unk1D8;
    /* 0x1FC */ char unk1FC[4];  // the allocation is 0x200 (sim objects are sized to a multiple of 8)
};

// A lock: opened with a key
class LockPlatform : public Platform {
public:
    // 0x8008C6D0
    virtual ~LockPlatform() {}
    // 0x8008C700
    LockPlatform(const PlatformDesc* desc) : Platform(desc), mOpen(0) {}
    // 0x8008C744
    void setOpen(int arg) { mOpen = arg; }
    // 0x8008C74C
    int isOpen() { return mOpen; }
    virtual void handleMessage(const void* e);

    /* 0x1D0 */ int mOpen;
    /* 0x1D4 */ char unk1D4[4];  // the allocation is 0x1D8 (sim objects are sized to a multiple of 8)
};

// Hurts the player once when touched
class HurtPlatform : public Platform {
public:
    // 0x8008C754
    virtual ~HurtPlatform() {}
    // 0x8008C784
    HurtPlatform(const PlatformDesc* desc) : Platform(desc), mDone(0) {}
    // 0x8008C7C8
    void setHurt(int arg) { mDone = arg; }
    // 0x8008C7D0
    int hasHurt() { return mDone; }
    virtual void handleMessage(const void* e);

    /* 0x1D0 */ int mDone;
};

// A respawn point
class RespawnPoint : public Platform {
public:
    // 0x8008C7D8
    virtual ~RespawnPoint() {}
    // 0x8008C808
    RespawnPoint(const PlatformDesc* desc) : Platform(desc) {}
    virtual void handleMessage(const void* e);
};

// Water
class WaterPlatform : public Platform {
public:
    WaterPlatform(const PlatformDesc* desc) : Platform(desc) {}
    // 0x8008D944
    virtual ~WaterPlatform() {}
    // 0x8008D974
    virtual void setSurface(const SurfaceInfo* surface)
    {
        mSurface = SurfaceInfo(0x8100);
    }
};

PlayerInteraction* g_playerInteraction;  // the player's input
int g_shrineAsking = 0;  // a shrine is asking
Shrine* g_askingShrine = 0;  // the shrine that asked

void healthShrineAnswer(int yes);
void zenShrineAnswer(int yes);
void powerShrineAnswer(int yes);

// 0x8008C844
Platform* makeWater(const PlatformDesc* desc)
{
    return allocThing<WaterPlatform, PlatformDesc>(desc->mAllocator, desc);
}

// 0x8008C86C
Platform* makePlatform(const PlatformDesc* desc)
{
    Platform* platform = allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
    if (platform) {
        platform->markReflections();
    }
    return platform;
}

// 0x8008C8B0
Platform* makeTrap(const PlatformDesc* desc)
{
    Platform* platform = allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
    if (platform) {
        platform->setFlags(platform->mFlags | 0x400);
    }
    return platform;
}

// 0x8008C8FC
Platform* makeLock(const PlatformDesc* desc)
{
    LockPlatform* lockPlatform = allocThing<LockPlatform, PlatformDesc>(desc->mAllocator, desc);
    if (lockPlatform) {
        lockPlatform->setFlags(lockPlatform->mFlags | 0x100);
        lockPlatform->mFlags2 |= 1;
    }
    return lockPlatform;
}

// 0x8008C954
Platform* makeSwitch(const PlatformDesc* desc)
{
    SwitchPlatform* switchPlatform = allocThing<SwitchPlatform, PlatformDesc>(desc->mAllocator, desc);
    if (switchPlatform) {
        switchPlatform->setFlags(switchPlatform->mFlags | 0x80);
        switchPlatform->mFlags2 |= 1;
        switchPlatform->setDelay(0.0f);
    }
    return switchPlatform;
}

// 0x8008C9B8
Platform* makeReusableSwitch(const PlatformDesc* desc)  // switch_reusable
{
    SwitchPlatform* switchPlatform = allocThing<SwitchPlatform, PlatformDesc>(desc->mAllocator, desc);
    if (switchPlatform) {
        switchPlatform->setFlags(switchPlatform->mFlags | 0x80);
        switchPlatform->mFlags2 |= 1;
        switchPlatform->setDelay(3.0f);
    }
    return switchPlatform;
}

// 0x8008CA1C
Platform* makeRespawn(const PlatformDesc* desc)
{
    RespawnPoint* respawnPoint = allocThing<RespawnPoint, PlatformDesc>(desc->mAllocator, desc);
    if (respawnPoint) {
        respawnPoint->setFlags(respawnPoint->mFlags | 0x800);
    }
    return respawnPoint;
}

// 0x8008CA68
Platform* makeLadderTop(const PlatformDesc* desc)
{
    Platform* platform = allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
    if (platform) {
        platform->setFlags(platform->mFlags | 0x20);
    }
    return platform;
}

// 0x8008CAB4
Platform* makeLadderBottom(const PlatformDesc* desc)
{
    Platform* platform = allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
    if (platform) {
        platform->setFlags(platform->mFlags | 8);
    }
    return platform;
}

// 0x8008CB00
Platform* makeLadderRung(const PlatformDesc* desc)
{
    Platform* platform = allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
    if (platform) {
        platform->setFlags(platform->mFlags | 0x10);
    }
    return platform;
}

#define JACK_ESSENCE_LOCK(name, kind)                                                      \
    Platform* name(const PlatformDesc* desc)                                               \
    {                                                                                      \
        EssenceLock* lock = allocThing<EssenceLock, PlatformDesc>(desc->mAllocator, desc); \
        if (lock) {                                                                        \
            lock->setKind(kind);                                                           \
        }                                                                                  \
        return lock;                                                                       \
    }

// 0x8008CB4C
JACK_ESSENCE_LOCK(makeWoodLock, 2)  // essence_lock_wood
// 0x8008CBA4
JACK_ESSENCE_LOCK(makeWaterLock, 1)  // essence_lock_water
// 0x8008CBFC
JACK_ESSENCE_LOCK(makeLeafLock, 0)  // essence_lock_leaf
// 0x8008CC54
JACK_ESSENCE_LOCK(makeZombieLock, 4)  // essence_lock_zombie
// 0x8008CCAC
JACK_ESSENCE_LOCK(makeShadeLock, 5)  // essence_lock_shade
// 0x8008CD04
JACK_ESSENCE_LOCK(makeMinionLock, 6)  // essence_lock_minion
// 0x8008CD5C
JACK_ESSENCE_LOCK(makeBountyHunterLock, 7)  // essence_lock_bounty_hunter
// 0x8008CDB4
JACK_ESSENCE_LOCK(makeSlaveDriverLock, 3)  // essence_lock_slave_driver

#define JACK_SHRINE(name, kind)                                                    \
    Platform* name(const PlatformDesc* desc)                                       \
    {                                                                              \
        Shrine* shrine = allocThing<Shrine, PlatformDesc>(desc->mAllocator, desc); \
        if (shrine) {                                                              \
            shrine->setKind(kind);                                                 \
            shrine->mFlags2 |= 1;                                                  \
        }                                                                          \
        return shrine;                                                             \
    }

// 0x8008CE0C
JACK_SHRINE(makeHealthShrine, 0)  // relic_boost_health
// 0x8008CE50
JACK_SHRINE(makeZenShrine, 1)  // relic_boost_zen
// 0x8008CE94
JACK_SHRINE(makePowerShrine, 2)  // relic_boost_power
// 0x8008CED8
JACK_SHRINE(makeSwordShrine, 3)  // sword_boost_power

// 0x8008CF1C
EssenceLock::EssenceLock(const PlatformDesc* desc) : Platform(desc)
{
    mLocked = 1;
}

// 0x8008CF60
void EssenceLock::handleMessage(const void* entry)
{
    const ButtonMessage* msg = (const ButtonMessage*)entry;
    if (msg->mType == 0) {
        if (mLocked) {
            Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
            if (critter == getPlayer() && critter->getKeys() > 0) {
                critter->addKeys(-1);
                mLocked = 0;
                Platform::handleMessage(entry);
            }
        }
    } else {
        Platform::handleMessage(entry);
    }
}

// 0x8008D024
Shrine::Shrine(const PlatformDesc* desc) : Platform(desc)
{
    mNoEssenceShown = 0;
}

// 0x8008D068
// The health shrine's answer
void healthShrineAnswer(int yes)
{
    g_shrineAsking = 0;
    g_playerInteraction->mEnabled = 1;
    g_playerInteraction->mState = 1;
    if (yes) {
        int price = g_pMissionTracker->m_healthPrices[g_pMissionTracker->m_healthLevel + 1];
        g_healthBoost.set(4.0f);
        getPlayer()->resetHealth();
        g_pMissionTracker->m_essenceSpent += price;
        getPlayer()->handleMessage(tempPtr(ValueMessage(0x26, g_askingShrine, 0)));
    }
}

// 0x8008D12C
// The zen shrine's answer
void zenShrineAnswer(int yes)
{
    g_shrineAsking = 0;
    g_playerInteraction->mEnabled = 1;
    g_playerInteraction->mState = 1;
    if (yes) {
        int price = g_pMissionTracker->m_zenPrices[g_pMissionTracker->m_zenLevel + 1];
        g_zenBoost.set(4.0f);
        getPlayer()->resetHonor();
        g_pMissionTracker->m_essenceSpent += price;
        getPlayer()->handleMessage(tempPtr(ValueMessage(0x26, g_askingShrine, 1)));
    }
}

// 0x8008D1F0
// The power shrine's answer
void powerShrineAnswer(int yes)
{
    g_shrineAsking = 0;
    g_playerInteraction->mEnabled = 1;
    g_playerInteraction->mState = 1;
    if (yes) {
        int price = g_pMissionTracker->m_powerPrices[g_pMissionTracker->m_powerLevel + 1];
        g_powerBoost.set(4.0f);
        g_pMissionTracker->m_essenceSpent += price;
        getPlayer()->handleMessage(tempPtr(ValueMessage(0x26, g_askingShrine, 2)));
    }
}

// 0x8008B878
// The sword shrine's answer
void swordShrineAnswer(int yes)
{
    MissionTracker* tracker = g_pMissionTracker;
    unsigned int element = tracker->m_whichRealm;
    g_shrineAsking = 0;
    g_playerInteraction->mEnabled = 1;
    g_playerInteraction->mState = 1;
    if (element < 4) {
        if (tracker->m_rescuedHere + tracker->m_rescuedInRealm > 29) {
            tracker->m_swordLevels[0] = 1;
            getPlayer()->resetHonor();
            const char* names[4] = {"get_fire_sword_1", "get_crystal_sword_1", "get_ice_sword_1",
                                    "get_electric_sword_1"};
            getOverlays()->startOverlay(names[element]);
            ValueMessage msg(0x20, 0, 0);
            getPlayer()->handleMessage(&msg);
        }
        if (g_pMissionTracker->m_rescuedHere + g_pMissionTracker->m_rescuedInRealm > 59) {
            g_pMissionTracker->m_swordLevels[0] = 2;
            getPlayer()->resetHonor();
            const char* names[4] = {"get_fire_sword_2", "get_crystal_sword_2", "get_ice_sword_2",
                                    "get_electric_sword_2"};
            getOverlays()->startOverlay(names[element]);
            ValueMessage msg(0x20, 0, 0);
            getPlayer()->handleMessage(&msg);
        }
    }
}

// 0x8008BA24
int Shrine::askPlayer()
{
    FixedString<64> query;
    FixedString<64>* fixedString = &query;
    void (*answer)(int);
    g_shrineAsking = 1;
    g_playerInteraction->mEnabled = 0;
    g_sim->requests->mWalkTarget = 0;
    switch (mKind) {
    case 0:
        fixedString->format("health_%d_query", g_pMissionTracker->m_healthLevel + 1);
        answer = healthShrineAnswer;
        break;
    case 1:
        fixedString->format("zen_%d_query", g_pMissionTracker->m_zenLevel + 1);
        answer = zenShrineAnswer;
        break;
    case 2:
        fixedString->format("power_%d_query", g_pMissionTracker->m_powerLevel + 1);
        answer = powerShrineAnswer;
        break;
    case 3:
        fixedString->format("sword_%d_query", g_pMissionTracker->m_powerLevel + 1);
        answer = swordShrineAnswer;
        break;
    }
    g_askingShrine = this;
    getOverlays()->startByName(fixedString->mText, answer);
    return 1;
}

// 0x8008BB6C
void Shrine::handleMessage(const void* message)
{
    // NON-MATCHING: 21 of 235 instructions differ (ours has 2 more), starting before the call to
    // MissionTracker::getRealmSwordLevel.
    const ButtonMessage* msg = (const ButtonMessage*)message;
    if (g_shrineAsking) {
        return;
    }
    if (msg->mType == 0) {
        int price = 0;
        switch (mKind) {
        case 0:
            if (g_pMissionTracker->m_healthLevel == 3) {
                return;
            }
            price = g_pMissionTracker->m_healthPrices[g_pMissionTracker->m_healthLevel + 1];
            break;
        case 1:
            if (g_pMissionTracker->m_zenLevel == 3) {
                return;
            }
            price = g_pMissionTracker->m_zenPrices[g_pMissionTracker->m_zenLevel + 1];
            break;
        case 2:
            if (g_pMissionTracker->m_powerLevel == 3) {
                return;
            }
            price = g_pMissionTracker->m_powerPrices[g_pMissionTracker->m_powerLevel + 1];
            break;
        case 3:
            if (g_pMissionTracker->getRealmSwordLevel() > 1) {
                return;
            }
            price = g_pMissionTracker->m_powerPrices[g_pMissionTracker->m_powerLevel + 1];
            break;
        }
        Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
        if (critter != getPlayer()) {
            return;
        }
        if (g_pMissionTracker->m_relicsFoundHere + g_pMissionTracker->m_relicsFoundElsewhere - g_pMissionTracker->m_essenceSpent >= price) {
            if (getOverlays()->mRunning) {
                return;
            }
            askPlayer();
        } else {
            g_sim->requests->mWalkTarget = 0;
            switch (mKind) {
        case 0:
            if (mNoEssenceShown && msg->mButton != 0.0f) {
                getOverlays()->stopOverlay("health_shrine_declined");
                mNoEssenceShown = 0;
            } else if (!getOverlays()->mRunning && msg->mButton != 0.0f) {
                getOverlays()->startOverlay("health_shrine_declined");
                mNoEssenceShown = 1;
            }
            break;
        case 1:
            if (mNoEssenceShown && msg->mButton != 0.0f) {
                getOverlays()->stopOverlay("zen_shrine_declined");
                mNoEssenceShown = 0;
            } else if (!getOverlays()->mRunning && msg->mButton != 0.0f) {
                getOverlays()->startOverlay("zen_shrine_declined");
                mNoEssenceShown = 1;
            }
            break;
        case 2:
            if (mNoEssenceShown && msg->mButton != 0.0f) {
                getOverlays()->stopOverlay("power_shrine_declined");
                mNoEssenceShown = 0;
            } else if (!getOverlays()->mRunning && msg->mButton != 0.0f) {
                getOverlays()->startOverlay("power_shrine_declined");
                mNoEssenceShown = 1;
            }
            break;
        case 3:
            if (mNoEssenceShown && msg->mButton != 0.0f) {
                getOverlays()->stopOverlay("sword_shrine_declined");
                mNoEssenceShown = 0;
            } else if (!getOverlays()->mRunning && msg->mButton != 0.0f) {
                getOverlays()->startOverlay("sword_shrine_declined");
                mNoEssenceShown = 1;
            }
            break;
            }
        }
        Platform::handleMessage(message);
    } else {
        Platform::handleMessage(message);
    }
}

// FrameTimer::isDone (the timer is done), inlined
static inline int timerDone(const FrameTimer& timer)
{
    return timer.mState == 3;
}

// 0x8008BF10
void SwitchPlatform::handleMessage(const void* entry)
{
    const ButtonMessage* msg = (const ButtonMessage*)entry;
    if (msg->mType == 0) {
        g_playerInteraction->mEnabled = 1;
        g_playerInteraction->mState = 1;
        if (mReuseDelay != 0.0f && timerDone(unk1D8)) {
            unk1D8.stopTimer();
            mUsed = 0;
        }
        Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
        if (!mUsed && critter == getPlayer()) {
            critter->handleMessage(tempPtr(ValueMessage(0x25, this, 0xDD)));
            Platform::handleMessage(entry);
            if (mReuseDelay != 0.0f) {
                unk1D8.startTimer(mReuseDelay);
            }
            mUsed = 1;
        }
    } else {
        Platform::handleMessage(entry);
    }
}

// 0x8008D360
void LockPlatform::handleMessage(const void* entry)
{
    const ButtonMessage* msg = (const ButtonMessage*)entry;
    if (msg->mType == 0) {
        g_playerInteraction->mEnabled = 1;
        g_playerInteraction->mState = 1;
        if (!mOpen) {
            Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
            if (critter->getKeys() > 0 && critter == getPlayer()) {
                critter->addKeys(-1);
                critter->handleMessage(tempPtr(ValueMessage(0x25, this, 0xDE)));
                Platform::handleMessage(entry);
                mOpen = 1;
            }
        }
    } else {
        Platform::handleMessage(entry);
    }
}

// 0x8008D468
void HurtPlatform::handleMessage(const void* message)
{
    // NON-MATCHING: 14 of 60 instructions differ.
    const ButtonMessage* msg = (const ButtonMessage*)message;
    if (msg->mType != 2) {
        return;
    }
    Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
    if (critter == getPlayer() && !mDone) {
        critter->handleMessage(tempPtr(HitMessage(this, mPosition, 0.0f, 0x19, 0, 0)));
        mDone = 1;
    }
}

// 0x8008D558
void RespawnPoint::handleMessage(const void* entry)
{
    const ButtonMessage* msg = (const ButtonMessage*)entry;
    if (msg->mType != 2) {
        return;
    }
    Critter* critter = msg->mFrom ? (Critter*)msg->mFrom->asCritter() : 0;
    if (critter == getPlayer()) {
        critter->handleMessage(tempPtr(SenderMessage(0x2F, 0)));
    }
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

void registerPlatformCreator(const char* name, PlatformCreator f);  // elem/mud/platform.cpp

// Registers a platform type (like ELEM_RESTYPE)
class PlatformRegistration {
public:
    PlatformRegistration(const char* name, PlatformCreator f) { registerPlatformCreator(name, f); }
};

static PlatformRegistration lbl_platform_0("essence_lock_wood", makeWoodLock);
static PlatformRegistration lbl_platform_1("essence_lock_water", makeWaterLock);
static PlatformRegistration lbl_platform_2("essence_lock_leaf", makeLeafLock);
static PlatformRegistration lbl_platform_3("essence_lock_zombie", makeZombieLock);
static PlatformRegistration lbl_platform_4("essence_lock_shade", makeShadeLock);
static PlatformRegistration lbl_platform_5("essence_lock_minion", makeMinionLock);
static PlatformRegistration lbl_platform_6("essence_lock_bounty_hunter", makeBountyHunterLock);
static PlatformRegistration lbl_platform_7("essence_lock_slave_driver", makeSlaveDriverLock);
static PlatformRegistration lbl_platform_8("lock", makeLock);
static PlatformRegistration lbl_platform_9("switch", makeSwitch);
static PlatformRegistration lbl_platform_10("switch_reusable", makeReusableSwitch);
static PlatformRegistration lbl_platform_11("ladder_top", makeLadderTop);
static PlatformRegistration lbl_platform_12("ladder_bottom", makeLadderBottom);
static PlatformRegistration lbl_platform_13("ladder_rung", makeLadderRung);
static PlatformRegistration lbl_platform_14("relic_boost_health", makeHealthShrine);
static PlatformRegistration lbl_platform_15("relic_boost_health_1", makeHealthShrine);
static PlatformRegistration lbl_platform_16("relic_boost_zen", makeZenShrine);
static PlatformRegistration lbl_platform_17("relic_boost_power", makePowerShrine);
static PlatformRegistration lbl_platform_18("sword_boost_power", makeSwordShrine);
static PlatformRegistration lbl_platform_19("trap", makeTrap);
static PlatformRegistration lbl_platform_20("respawn", makeRespawn);
static PlatformRegistration lbl_platform_21("water", makeWater);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8A4 = 0;
int lbl_803BE8A8 = 0;
int lbl_803BE8AC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
