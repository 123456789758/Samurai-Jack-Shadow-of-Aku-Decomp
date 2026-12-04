#line 2 "c:/ad/jack/src/jackmain/ailocator.cpp"
// The file name is made up (the original's isn't known).
// Two behaviours of the AI controller: "follow_locator" (walks to, faces or turns like a locator
// node of the level's graph) and "play_anim" (plays one of the character's animations, then follows
// what it rides until that stops). The names are made up; the functions whose purpose is unknown
// keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/transform.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/aishared.h"
#include "elem/unk_basicstring.h"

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
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
Quat getFollowedRotation(FollowerNode* n);  // a transform node's rotation (elem/mud/nodecells.cpp)
void* findAnimation(const char* name, ResourceSet* set);
inline void formatFilePath(char* buf, const char* fmt, ...);

// What a character's unk17C points to: a base, at 0x3C, of a transform node it rides
class RideBase {
public:
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // a point
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual int fn_v05(int a);  // whether it is still moving

    /* 0x00 */ int unk0;
};

// Follows a locator node: 0 walks to it, 1 faces it, 2 turns like it
class FollowLocatorTask : public AITask {
public:
    // 0x8005A9DC: the implicit destructor
    virtual int step();

    /* 0x14 */ WeakRef<NodeGraph> mGraph;
    /* 0x1C */ int mIndex;
    /* 0x20 */ int mMode;
};

// Copies the first word of a factory argument (up to and including the space, at most 0x104)
static inline void copyFirstWord(char* dst, const char* src, unsigned long len)
{
    unsigned long size = 0x104;
    if (size > len) {
        size = len;
    }
    strlcpy(dst, src, size);
}

// 0x80059FAC
void makeFollowLocator(CritterAI* ai, const char* arg)
{
    int mode = 0;
    const char* space;
    while ((space = strchr(arg, ' ')) != 0) {
        char word[264];
        copyFirstWord(word, arg, space - arg + 1);
        arg = space + 1;
        if (!strcmp(word, "face")) {
            mode = 1;
        } else if (!strcmp(word, "orient")) {
            mode = 2;
        } else {
            return;
        }
    }
    Node* node = (Node*)g_sim->levelGraph->findFollower(arg);
    if (!node) {
        return;
    }
    Node* loc = (Node*)node->asLocator();
    if (!loc) {
        return;
    }
    FollowLocatorTask* task = new FollowLocatorTask;
    task->mGraph.attach(loc->mGraph);
    task->mIndex = loc->getIndex();
    task->mMode = mode;
    ai->addTask(task);
}

static inline float atMost(float value, float limit)  // at most hi
{
    if (value <= limit) {
        return value;
    }
    value = limit;
    return value;
}

static inline Vec locatorPos(FollowerNode* loc)  // where the locator is
{
    const Mat& matrix = loc->getFollowedMatrix();
    Vec local(*(const Vec*)(loc->mAttributes + 1));
    Vec out;
    transformPoint(matrix, local, out);
    return out;
}

// 0x8005A148
int FollowLocatorTask::step()
{
    // NON-MATCHING: 46 of 221 instructions differ (ours has 1 more), starting before the call to
    // getFollowedRotation.
    CritterAI* ai = mAI;
    Critter* critter = ai->mCritter;
    Species* species = critter->mSpecies;
    FollowerNode* loc = (FollowerNode*)mGraph->getNode(mIndex)->asLocator();
    Vec at = locatorPos(loc);
    Vec delta = at - critter->mPosition;
    delta[2] = 0.0f;
    float dist = dotProduct(delta, delta);
    float speed;
    Vec dir;
    switch (mMode) {
    case 0:
        dir = at - critter->mPosition;
        speed = species->mRunSpeed * atMost(dist, 1.0f);
        break;
    case 1:
        dir = at - critter->mPosition;
        speed = 0.0f;
        break;
    case 2:
        dir = getFollowedRotation(loc).getYAxis();
        speed = 0.0f;
        break;
    }
    int done;
    Quat rot = turnTowards(species->mTurnSpeed, critter->getRotation(), dir, &done);
    float step = speed * critter->mScale;
    Vec fwd = rot.getYAxis();
    Vec vel(fwd.mX * step, fwd.mY * step, fwd.mZ * step);
    ai->moveWithGravity(rot, vel, 1, 0);
    if (speed <= 0.0f) {
        ai->playAnim(1, 2);
        ai->setAnimSpeed(1.0f);
    } else if (speed <= species->mWalkSpeed) {
        ai->playAnim(0x28, 2);
        ai->setAnimSpeed(speed / species->mWalkAnimSpeed);
    } else {
        ai->playAnim(0x2A, 2);
        ai->setAnimSpeed(speed / species->mRunAnimSpeed);
    }
    return 3;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
    buf[0x103] = 0;
}

// Waits while the character rides something that moves, keeping it on it
class RideTask : public AITask {
public:
    // 0x8005AAFC: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

// 0x8005A4B8
void fn_8005A4B8(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: 27 of 57 instructions differ, starting before the call to strlcpy.
    Critter* critter = ai->mCritter;
    int mode = 4;
    Species* species = critter->mSpecies;
    char name[264];
    const char* space;
    while ((space = strchr(arg, ' ')) != 0) {
        copyFirstWord(name, arg, space - arg + 1);
        arg = space + 1;
        if (strcmp(name, "loop")) {
            return;
        }
        mode = 2;
    }
    name[0] = 0;
    formatFilePath(name, "characters/%s/%s", species->mResourceName, arg);
    void* anim = findAnimation(name, 0);
    if (anim) {
        critter->playAnimWithSound((int)anim, 0, mode);
        ai->waitWhileRiding();
    }
}

// 0x8005A59C
int RideTask::step()
{
    Critter* critter = mAI->mCritter;
    if (((RideBase*)critter->mOwner.mList)->fn_v05(0)) {
        FollowerNode* followerNode = ((RideBase*)critter->mOwner.mList) ? (FollowerNode*)((char*)((RideBase*)critter->mOwner.mList) - 0x3C) : 0;
        Quat rot;
        rot.setFromScaledMatrix(followerNode->getFollowedMatrix());
        Vec from = ((RideBase*)critter->mOwner.mList)->fn_v01(0);
        Vec to = ((RideBase*)critter->mOwner.mList)->fn_v01(0);
        critter->moveToBone(0.0f, from, 0, to, rot);
        return 3;
    }
    return 1;
}

JACK_BEHAVIOUR("follow_locator", makeFollowLocator);
JACK_BEHAVIOUR("play_anim", fn_8005A4B8);

// 0x8005AB2C
void CritterAI::waitWhileRiding()
{
    RideTask* task = new RideTask;
    task->unk14 = 0;
    addTask(task);
}

// 0x8005AB8C
void* findAnimation(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('b', 'a', 'n', 'm'), files);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE4D8 = 0;
int lbl_803BE4DC = 0;
int lbl_803BE4E0 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
