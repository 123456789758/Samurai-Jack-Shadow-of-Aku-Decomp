#ifndef ELEM_MUD_UNK_80130518_H
#define ELEM_MUD_UNK_80130518_H
#pragma interface
// The particle system (elem/mud/unk_80130518.cpp): its particles live in ranges of one shared
// pool, which is shrunk and compacted from time to time. The names are made up.
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/circular.h"
#include "elem/mud/unk_8011FDF4.h"

// A particle
struct Particle {
    /* 0x00 */ Vec mPosition;  // position
    /* 0x0C */ float unkC;
    /* 0x10 */ Vec mVelocity;  // velocity
    /* 0x1C */ float unk1C;
    /* 0x20 */ float mAge;  // age
    /* 0x24 */ float mSize;  // size
    /* 0x28 */ float unk28;
    /* 0x2C */ int unk2C;
};

class TaskManager;  // the one the particle system's thing runs on (its clock)

// What draws the particles
class ParticleRenderer {
public:
    virtual int draw(float t, float s, Particle* begin, Particle* end, const Vec& eye) = 0;
    virtual void sort(Particle* begin, Particle* end) = 0;  // sorts them
    virtual ~ParticleRenderer();
    virtual int isSorted() = 0;  // sorted
    virtual float getMaxSize() = 0;  // the largest size

    /* 0x00 */ int mEnabled;
    /* 0x04 vtable */
};

// A range of the pool: on the pool's list while it has storage
class ParticleRange : public CircularNode {
public:
    ParticleRange();
    ~ParticleRange();
    void fn_80130518(int n, Particle*& begin, Particle*& end);  // allocates n more
    void clear();
    void setMax(int max);

    /* 0x08 */ Particle* mBegin;   // begin
    /* 0x0C */ Particle* mEnd;   // end
    /* 0x10 */ Particle* mStorageEnd;  // end of the storage
    /* 0x14 */ int mMax;  // the most particles it may hold
    /* 0x18 */ int mPeak;  // the most it held since the last shrink
};

// The shared pool of particles
class ParticlePool {
public:
    ParticlePool(unsigned long size);
    ~ParticlePool();
    void fn_801306A4(ParticleRange* h, int n);  // sets the capacity of a range
    void fn_80130A00();  // shrinks the ranges
    void fn_80130ADC();  // compacts the ranges
    void advance(float dt);

    /* 0x00 */ Particle* mStorage;  // storage
    /* 0x04 */ Particle* mStorageEnd;  // end of the storage
    /* 0x08 */ CircularNode mRanges;    // the ranges, in storage order
    /* 0x10 */ float mSinceCompaction;  // time since the last compaction
    /* 0x14 */ float mSinceShrink;  // time since the last shrink
};

// The particle system
class ParticleSystem : public ParticleTransform {
public:
    ParticleSystem(TaskManager* manager);
    virtual ~ParticleSystem();

    int setup(int max, int ncomponents);
    void addComponent(ParticleComponent* component);  // adds a component
    void sortComponents();  // sorts the components
    void emitParticle(const Vec& pos, const Vec& velocity);  // emits one particle
    void setRenderer(ParticleRenderer* renderer);
    void simulate();  // the components kill and move the particles
    void emit();  // the components emit
    void fn_80132380();  // draws
    void fn_80130F34(AABox& out);  // bounds
    float timeSinceEmission();  // since the last emit
    float timeSinceSimulation();  // since the last simulate
    // 0x80131CCC
    void setMaxParticleSize(float size) { mMaxParticleSize = size; }
    // 0x80131CD4
    void setEnabled(int on) { mEnabled = on; }
    // 0x80131CDC
    int isEnabled() { return mEnabled; }
    // 0x80131CE4
    ParticleRange* getParticles() { return &mParticles; }
    // 0x80131CEC
    TaskManager* getManager() { return mManager; }

    /* 0x94 */ TaskManager* mManager;
    /* 0x98 */ ParticleRange mParticles;  // the particles
    /* 0xB4 */ ParticleComponent** mComponents;  // components
    /* 0xB8 */ int mComponentCount;
    /* 0xBC */ int mComponentCapacity;
    /* 0xC0 */ ParticleRenderer* mRenderer;
    /* 0xC4 */ int mDrawn;
    /* 0xC8 */ unsigned long mEmitFrame;  // the frame of the last emit
    /* 0xCC */ unsigned long mSimulateFrame;  // of the last simulate
    /* 0xD0 */ int mFramesUndrawn;  // frames since it was drawn
    /* 0xD4 */ int mEnabled;  // enabled
    /* 0xD8 */ AABox mBounds;  // bounds
    /* 0xF0 */ int mBoundsValid;  // the bounds are up to date
    /* 0xF4 */ float mMaxParticleSize;
};

extern float g_shrinkInterval;  // seconds between shrinks
extern float g_compactionInterval;  // seconds between compactions
extern int g_maxCompactionMoves;    // the most particles one compaction moves
extern int g_maxUndrawnFrames;    // the frames a system runs without being drawn
extern int g_totalCapacity;    // the particles all ranges can hold

// 0x80131CF4
inline int getTotalCapacity()
{
    return g_totalCapacity;
}

static inline ParticlePool& getPool()
{
    static ParticlePool pool(0x12C00);
    return pool;
}

// 0x80131D28
inline void advancePool(float dt)
{
    getPool().advance(dt);
}

// 0x80131D94
inline ParticleRange::ParticleRange()
{
    mBegin = 0;
    mEnd = 0;
    mStorageEnd = 0;
    mMax = 0;
    mPeak = 0;
}

// 0x80131DBC
inline ParticleRange::~ParticleRange()
{
    if (!empty()) {
        ParticlePool& pool = getPool();
        g_totalCapacity -= mStorageEnd - mBegin;
        pool.fn_801306A4(this, 0);
        g_totalCapacity += mStorageEnd - mBegin;
    }
}

// 0x80131EAC
inline void ParticleRange::clear()  // empties it
{
    mBegin = 0;
    mEnd = 0;
    mStorageEnd = 0;
}

// 0x80131EC0
inline void ParticleRange::setMax(int max)
{
    clear();
    if (max < 0) {
        max = 0;
    }
    mMax = max;
}

// 0x80131EE4
inline ParticlePool::ParticlePool(unsigned long size) : mStorage(0), mStorageEnd(0)
{
    mSinceShrink = mSinceCompaction = 0.0f;
    int count = size / sizeof(Particle);
    if (count > 0) {
        mStorage = new Particle[count];
        mStorageEnd = mStorage + count;
    }
}

// Takes the first range off the list, or 0
static inline ParticleRange* popRange(CircularNode* l)
{
    CircularNode* node = l->next;
    if (node->empty()) {
        return 0;
    }
    unlinkNode(node);
    return static_cast<ParticleRange*>(node);
}

// 0x80131F7C
inline ParticlePool::~ParticlePool()
{
    for (;;) {
        ParticleRange* range = popRange(&mRanges);
        if (!range) {
            break;
        }
        range->mBegin = 0;
        range->mEnd = 0;
        range->mStorageEnd = 0;
    }
    if (mStorage) {
        delete[] mStorage;
    }
}

// 0x80132020
inline void ParticlePool::advance(float dt)
{
    mSinceShrink += dt;
    if (mSinceShrink >= g_shrinkInterval) {
        mSinceShrink = 0.0f;
        fn_80130A00();
    }
    mSinceCompaction += dt;
    if (mSinceCompaction >= g_compactionInterval) {
        mSinceCompaction = 0.0f;
        fn_80130ADC();
    }
}

#endif
