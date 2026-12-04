#line 2 "c:/ad/jack/src/elem/mud/particlething.cpp"
// A particle system in the world: a simulated object (it updates the system at its two intervals)
// and a renderable (in the cells its bounds touch). ParticleThing follows the file name
// and the setting's name is real; the other names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include "elem/unk_80149CAC.h"
#include "elem/unk_80183234.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/unk_8011FDF4.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/debug.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

SettingHandle g_noParticles("no particles [on load]", 0, 0, 2, 0);  // main() sets it (-noparticles)

// A particle system
class ParticleSystem : public ParticleTransform {
public:
    void simulate();
    void fn_80130F34(AABox& bounds);
    void emit();
    void fn_80132380();

    /* 0x94 */ TaskManager* mManager;
};

void addRenderable(void* cells, Renderable* r, const unsigned short* cell);  // adds it to a cell
void removeRenderable(void* cells, Renderable* r, const unsigned short* cell);  // removes it

class ParticleThing : public RenderableThing {
public:
    ParticleThing(ParticleSystem* psys);
    virtual ~ParticleThing();
    virtual void update();
    virtual Quat getRotation() const;
    virtual int fn_801338CC();
    virtual float fn_801338D4();
    virtual void fn_801338EC(int what, const void* arg);
    virtual const AABox* fn_v19();

    void fn_8011F664(float t);
    void fn_8011F76C(float t);
    void fn_8011F874(const CellList& cells);
    void fn_8011FCB8(float v);
    void setDrawDistance(float v);
    ParticleSystem* getSystem();
    const ParticleSystem* getSystem() const;
    void updateBounds();
    void setMatrix(const Mat& matrix);  // moves it

    /* 0x128 */ ParticleSystem* mSystem;  // the particle system
    /* 0x12C */ float mEmitTimer;            // time to the next emission (a frame)
    /* 0x130 */ float mSimulateTimer;            // time to the next simulation step
    /* 0x134 */ float mEmitInterval;            // 1/60 s
    /* 0x138 */ float mSimulateInterval;            // 1/15 s
    /* 0x13C */ float unk13C;
    /* 0x140 */ float mDrawDistance;            // the distance it's drawn up to
    /* 0x144 */ int mLastFrame;              // the frame it was last run
    /* 0x148 */ CellList mCells;  // its cells
    /* 0x154 */ char unk154[0x4];
    /* 0x158 */ AABox mBounds;   // bounds
};

// Task::schedule, inlined
static inline void scheduleTask(Task* t, int delay)
{
    TaskManager* mgr = t->mManager;
    int frame = mgr->mFrame + delay;
    t->mFrame = frame;
    if (delay == 0) {
        if (0 > mgr->mRunningPriority) {
            t->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            t->linkBefore(mgr->mPriorityLists + t->mPriority);
        }
    } else if ((unsigned long)delay < 64) {
        t->linkBefore(mgr->mFrameLists + (frame & 63));
    } else {
        t->linkBefore(&mgr->mLaterList);
    }
}

ParticleThing::ParticleThing(ParticleSystem* psystem)
    : mSystem(psystem), mEmitInterval(1.0f / 60.0f), mSimulateInterval(1.0f / 15.0f), unk13C(0.0f), mDrawDistance(3.4028235e38f)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; 23 of 119 instructions differ
    // (ours has 3 fewer), starting before the call to Thing's constructor.
    setManager(psystem->mManager);
    mPriority = 10;
    Renderable::mRenderFlags = 4;
    ELEM_ASSERT(59, psystem);
    mEmitTimer = mEmitInterval;
    mSimulateTimer = mSimulateInterval;
    mLastFrame = Task::mManager->mFrame;
    float t = mEmitTimer;
    if (mSimulateTimer < t) {
        t = mSimulateTimer;
    }
    int delay = (int)(t * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    scheduleTask(this, delay);
}

ParticleThing::~ParticleThing()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 27 of 72 instructions differ
    // (ours has 1 more), starting before the call to CellPortalGraph::removeRenderable.
    void* cells = g_sim->renderer->cellGraph;
    for (CellId* p = mCells.mData; p != mCells.mEnd; p++) {
        CellId c = *p;
        ((CellPortalGraph*)cells)->removeRenderable(this, &c);
    }
    if (mSystem) {
        delete mSystem;
    }
    mCells.mEnd = mCells.mData;
}

void ParticleThing::update()
{
    // NON-MATCHING: the original calls ParticleSystem::emit, ParticleSystem::update
    // where ours inlines it; ours calls ParticleSystem::emit, ParticleSystem::update
    // where the original inlines it; a float test the original has in the bso form (cror + bso;
    // unsolved, see CLAUDE.md); the original's stack frame is 0x8 bytes smaller; 47 of 107
    // instructions differ (ours has 2 fewer), starting before the call to
    // ParticleSystem::update.
    if (g_noParticles.getValue() != 0) {
        return;
    }
    int last = mLastFrame;
    mLastFrame = Task::mManager->mFrame;
    float dt = (float)(mLastFrame - last) * Task::mManager->mScaledFrameTime;
    mEmitTimer -= dt;
    mSimulateTimer -= dt;
    if (mEmitTimer <= 0.00001f) {
        mEmitTimer = mEmitInterval;
        mSystem->emit();
    }
    if (mSimulateTimer <= 0.00001f) {
        mSimulateTimer = mSimulateInterval;
        mSystem->simulate();
    }
    updateBounds();
    float t = mEmitTimer;
    if (t > mSimulateTimer) {
        t = mSimulateTimer;
    }
    int delay = (int)(t * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    scheduleTask(this, delay);
}

void ParticleThing::fn_8011F664(float t)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    mEmitInterval = t;
    if (mEmitTimer > t) {
        mEmitTimer = t;
    }
    unsigned int delay = (int)(mEmitInterval * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Task::mNext || (unsigned long)mFrame > Task::mManager->mFrame + delay) {
        scheduleTask(this, delay);
    }
}

void ParticleThing::fn_8011F76C(float t)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    mSimulateInterval = t;
    if (mSimulateTimer > t) {
        mSimulateTimer = t;
    }
    unsigned int delay = (int)(mSimulateInterval * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Task::mNext || (unsigned long)mFrame > Task::mManager->mFrame + delay) {
        scheduleTask(this, delay);
    }
}

void ParticleThing::fn_8011F874(const CellList& cells)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 58 instructions differ
    // (ours has 3 fewer), starting before the call to CellPortalGraph::removeRenderable.
    SimRenderer* r = g_sim->renderer;
    CellId* p;
    for (p = mCells.mData; p != mCells.mEnd; p++) {
        CellId c = *p;
        ((CellPortalGraph*)r->cellGraph)->removeRenderable(this, &c);
    }
    mCells = cells;
    for (p = mCells.mData; p != mCells.mEnd; p++) {
        CellId c = *p;
        ((CellPortalGraph*)r->cellGraph)->addRenderable(this, &c);
    }
}

// 0x8011FCA8
int ParticleThing::fn_801338CC()
{
    return 2;
}

// 0x8011FCB0
float ParticleThing::fn_801338D4()
{
    return unk13C;
}

// 0x8011FCB8
void ParticleThing::fn_8011FCB8(float value)
{
    unk13C = value;
}

// 0x8011FCC0
void ParticleThing::setDrawDistance(float distance)
{
    mDrawDistance = distance;
}

// 0x8011FCC8
ParticleSystem* ParticleThing::getSystem()
{
    return mSystem;
}

// 0x8011FCD0
const ParticleSystem* ParticleThing::getSystem() const
{
    return mSystem;
}

// 0x8011FCD8
const AABox* ParticleThing::fn_v19()
{
    return &mBounds;
}

// 0x8011FCE0
void ParticleThing::fn_801338EC(int what, const void* arg)
{
    if (what == 4 && *(const float*)((const char*)arg + 8) <= mDrawDistance) {
        mSystem->fn_80132380();
    }
}

// 0x8011FD20
void ParticleThing::updateBounds()
{
    mSystem->fn_80130F34(mBounds);
}

// 0x8011FD4C
void ParticleThing::setMatrix(const Mat& matrix)
{
    mSystem->setMatrix(matrix);
    mSystem->fn_80130F34(mBounds);
}

// 0x8011FD88
Quat ParticleThing::getRotation() const
{
    return Quat(mSystem->getMatrix());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
