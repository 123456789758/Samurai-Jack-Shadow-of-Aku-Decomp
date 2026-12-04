#line 2 "c:/ad/jack/src/jackmain/ailocator.cpp"
// The file name is made up (the original's isn't known).
// Two behaviours of the AI controller: "follow_locator" (walks to, faces or turns like a locator
// node of the level's graph) and "play_anim" (plays one of the character's animations, then follows
// what it rides until that stops). The names are made up, and the unmatched functions keep their
// address names.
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
Quat getFollowedRotation(FollowerNode* n);  // a transform node's rotation (elem/mud/nodecells.cpp)
void* findAnimation(const char* name, ResourceSet* a);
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
static inline void fn_80059FAC_word(char* dst, const char* src, unsigned long len)
{
    unsigned long n = 0x104;
    if (n > len) {
        n = len;
    }
    strlcpy(dst, src, n);
}

// 0x80059FAC
void makeFollowLocator(CritterAI* ai, const char* arg)
{
    int mode = 0;
    const char* sp;
    while ((sp = strchr(arg, ' ')) != 0) {
        char word[264];
        fn_80059FAC_word(word, arg, sp - arg + 1);
        arg = sp + 1;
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

static inline float fn_8005A148_inline2(float x, float hi)  // at most hi
{
    if (x <= hi) {
        return x;
    }
    x = hi;
    return x;
}

static inline Vec fn_8005A148_inline(FollowerNode* loc)  // where the locator is
{
    const Mat& m = loc->getFollowedMatrix();
    Vec local(*(const Vec*)(loc->mAttributes + 1));
    Vec out;
    transformPoint(m, local, out);
    return out;
}

int FollowLocatorTask::step()
{
    // NON-MATCHING: 46 of 221 instructions differ (ours has 1 more), starting before the call to
    // getFollowedRotation.
    CritterAI* ai = mAI;
    Critter* c = ai->mCritter;
    Species* p = c->mSpecies;
    FollowerNode* loc = (FollowerNode*)mGraph->getNode(mIndex)->asLocator();
    Vec at = fn_8005A148_inline(loc);
    Vec d = at - c->mPosition;
    d[2] = 0.0f;
    float dist = fn_vecops_inline(d, d);
    float speed;
    Vec dir;
    switch (mMode) {
    case 0:
        dir = at - c->mPosition;
        speed = p->mRunSpeed * fn_8005A148_inline2(dist, 1.0f);
        break;
    case 1:
        dir = at - c->mPosition;
        speed = 0.0f;
        break;
    case 2:
        dir = getFollowedRotation(loc).getYAxis();
        speed = 0.0f;
        break;
    }
    int done;
    Quat q = turnTowards(p->mTurnSpeed, c->getRotation(), dir, &done);
    float s = speed * c->mScale;
    Vec fwd = q.getYAxis();
    Vec v(fwd.mX * s, fwd.mY * s, fwd.mZ * s);
    ai->moveWithGravity(q, v, 1, 0);
    if (speed <= 0.0f) {
        ai->playAnim(1, 2);
        ai->setAnimSpeed(1.0f);
    } else if (speed <= p->mWalkSpeed) {
        ai->playAnim(0x28, 2);
        ai->setAnimSpeed(speed / p->mWalkAnimSpeed);
    } else {
        ai->playAnim(0x2A, 2);
        ai->setAnimSpeed(speed / p->mRunAnimSpeed);
    }
    return 3;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// Waits while the character rides something that moves, keeping it on it
class RideTask : public AITask {
public:
    // 0x8005AAFC: the implicit destructor
    virtual int step();

    /* 0x14 */ int unk14;
};

void fn_8005A4B8(CritterAI* ai, const char* arg)
{
    // NON-MATCHING: 27 of 57 instructions differ, starting before the call to strlcpy.
    Critter* c = ai->mCritter;
    int mode = 4;
    Species* p = c->mSpecies;
    char name[264];
    const char* sp;
    while ((sp = strchr(arg, ' ')) != 0) {
        fn_80059FAC_word(name, arg, sp - arg + 1);
        arg = sp + 1;
        if (strcmp(name, "loop")) {
            return;
        }
        mode = 2;
    }
    name[0] = 0;
    formatFilePath(name, "characters/%s/%s", p->mResourceName, arg);
    void* anim = findAnimation(name, 0);
    if (anim) {
        c->playAnimWithSound((int)anim, 0, mode);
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
        critter->fn_8006B21C(0.0f, from, 0, to, rot);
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
