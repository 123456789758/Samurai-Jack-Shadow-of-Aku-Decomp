#line 2 "c:/ad/jack/src/elem/mud/particlething.cpp"
// A particle system in the world: a simulated object (it updates the system at its two intervals)
// and a renderable (in the cells its bounds touch). ParticleThing follows the file name
// and the setting's name is real; the other names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include "elem/thing.h"
#include "elem/settings.h"
#include "elem/mud/renderable.h"
#include "elem/renderthing.h"
#include "elem/mud/particlebase.h"
#include "elem/mud/inplacevector.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/box.h"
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
    void getBounds(AABox& bounds);
    void emit();
    void drawParticles();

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
    virtual int getRenderType();
    virtual float getDepthBias();
    virtual void drawItem(int what, const void* arg);
    virtual const AABox* getRenderBounds();

    void setEmitInterval(float t);
    void setSimulateInterval(float t);
    void moveToCells(const CellList& cells);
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
    /* 0x148 */ CellList mCells;
    /* 0x154 */ char unk154[0x4];
    /* 0x158 */ AABox mBounds;
};

// Task::schedule, inlined
static inline void scheduleTask(Task* task, int delay)
{
    TaskManager* mgr = task->mManager;
    int frame = mgr->mFrame + delay;
    task->mFrame = frame;
    if (delay == 0) {
        if (0 > mgr->mRunningPriority) {
            task->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            task->linkBefore(mgr->mPriorityLists + task->mPriority);
        }
    } else if ((unsigned long)delay < 64) {
        task->linkBefore(mgr->mFrameLists + (frame & 63));
    } else {
        task->linkBefore(&mgr->mLaterList);
    }
}

// 0x8011F1C0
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
    float timer = mEmitTimer;
    if (mSimulateTimer < timer) {
        timer = mSimulateTimer;
    }
    int delay = (int)(timer * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    scheduleTask(this, delay);
}

// 0x8011F39C
ParticleThing::~ParticleThing()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 27 of 72 instructions differ
    // (ours has 1 more), starting before the call to CellPortalGraph::removeRenderable.
    void* cells = g_sim->renderer->cellGraph;
    for (CellId* it = mCells.mData; it != mCells.mEnd; it++) {
        CellId cell = *it;
        ((CellPortalGraph*)cells)->removeRenderable(this, &cell);
    }
    if (mSystem) {
        delete mSystem;
    }
    mCells.mEnd = mCells.mData;
}

// 0x8011F4B8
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
    float timeStep = (float)(mLastFrame - last) * Task::mManager->mScaledFrameTime;
    mEmitTimer -= timeStep;
    mSimulateTimer -= timeStep;
    if (mEmitTimer <= 0.00001f) {
        mEmitTimer = mEmitInterval;
        mSystem->emit();
    }
    if (mSimulateTimer <= 0.00001f) {
        mSimulateTimer = mSimulateInterval;
        mSystem->simulate();
    }
    updateBounds();
    float timer = mEmitTimer;
    if (timer > mSimulateTimer) {
        timer = mSimulateTimer;
    }
    int delay = (int)(timer * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    scheduleTask(this, delay);
}

// 0x8011F664
void ParticleThing::setEmitInterval(float interval)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    mEmitInterval = interval;
    if (mEmitTimer > interval) {
        mEmitTimer = interval;
    }
    unsigned int delay = (int)(mEmitInterval * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Task::mNext || (unsigned long)mFrame > Task::mManager->mFrame + delay) {
        scheduleTask(this, delay);
    }
}

// 0x8011F76C
void ParticleThing::setSimulateInterval(float interval)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    mSimulateInterval = interval;
    if (mSimulateTimer > interval) {
        mSimulateTimer = interval;
    }
    unsigned int delay = (int)(mSimulateInterval * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Task::mNext || (unsigned long)mFrame > Task::mManager->mFrame + delay) {
        scheduleTask(this, delay);
    }
}

// 0x8011F874
void ParticleThing::moveToCells(const CellList& cells)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 58 instructions differ
    // (ours has 3 fewer), starting before the call to CellPortalGraph::removeRenderable.
    SimRenderer* renderer = g_sim->renderer;
    CellId* it;
    for (it = mCells.mData; it != mCells.mEnd; it++) {
        CellId cell = *it;
        ((CellPortalGraph*)renderer->cellGraph)->removeRenderable(this, &cell);
    }
    mCells = cells;
    for (it = mCells.mData; it != mCells.mEnd; it++) {
        CellId cell = *it;
        ((CellPortalGraph*)renderer->cellGraph)->addRenderable(this, &cell);
    }
}

// 0x8011FCA8
int ParticleThing::getRenderType()
{
    return 2;
}

// 0x8011FCB0
float ParticleThing::getDepthBias()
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
const AABox* ParticleThing::getRenderBounds()
{
    return &mBounds;
}

// 0x8011FCE0
void ParticleThing::drawItem(int what, const void* arg)
{
    if (what == 4 && ((const DrawItem*)arg)->mDepth <= mDrawDistance) {
        mSystem->drawParticles();
    }
}

// 0x8011FD20
void ParticleThing::updateBounds()
{
    mSystem->getBounds(mBounds);
}

// 0x8011FD4C
void ParticleThing::setMatrix(const Mat& matrix)
{
    mSystem->setMatrix(matrix);
    mSystem->getBounds(mBounds);
}

// 0x8011FD88
Quat ParticleThing::getRotation() const
{
    return Quat(mSystem->getMatrix());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
