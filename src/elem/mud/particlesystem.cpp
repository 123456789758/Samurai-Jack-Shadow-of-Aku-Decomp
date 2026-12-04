#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/particlesystem.cpp"
// The file name is made up (the original's isn't known).
// The particle system: its components emit and update the particles, and a renderer draws them.
// The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include "elem/mud/particlesystem.h"
#include "elem/bent/taskmanager.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

void setModelMatrix(const Mat& m, int a);
extern Vec g_eye;  // the camera's position

float g_shrinkInterval = 3.33f;
float g_compactionInterval = 0.5f;
int g_maxCompactionMoves = 1000;
int g_maxUndrawnFrames = 60;
int g_totalCapacity = 0;
int lbl_803BF0BC = 0;
int lbl_803BF0C0 = 0;
int lbl_803BF0C4 = 0;
int lbl_803BF0C8 = 0;
int lbl_803BF0CC = 0;
int lbl_803BF0D0 = 0;

// Orders components by priority
struct ByPriority {
    bool operator()(ParticleComponent* a, ParticleComponent* b) const { return a->getPriority() < b->getPriority(); }
};

// 0x80130518
void ParticleRange::allocate(int count, Particle*& begin, Particle*& end)
{
    // NON-MATCHING: 49 of 99 instructions differ (ours has 3 fewer), starting before the call to
    // ParticlePool's constructor.
    int max = mMax;
    int size = mEnd - mBegin;
    int want = size + count;
    if (want > max) {
        want = max;
    }
    int cap = mStorageEnd - mBegin;
    if (want > cap) {
        int grow = count * 4;
        if (grow < 16) {
            grow = 16;
        }
        grow += size;
        cap *= 2;
        if (cap < grow) {
            cap = grow;
        }
        if (cap > max) {
            cap = max;
        }
        ParticlePool& pool = getPool();
        g_totalCapacity -= mStorageEnd - mBegin;
        pool.setRangeCapacity(this, cap);
        g_totalCapacity += mStorageEnd - mBegin;
        cap = mStorageEnd - mBegin;
        want = (mEnd - mBegin) + count;
        if (want > cap) {
            want = cap;
        }
    }
    begin = mEnd;
    mEnd = mBegin + want;
    end = mEnd;
    if (want > mPeak) {
        mPeak = want;
    }
}

// 0x801306A4
void ParticlePool::setRangeCapacity(ParticleRange* range, int count)
{
    // NON-MATCHING: 34 of 215 instructions differ (ours has 3 fewer), starting before the call to
    // memmove.
    unsigned int cap = range->mStorageEnd - range->mBegin;
    if (count > cap) {
        CircularIterator where(0);
        Particle* at = 0;
        int room = 0;
        if (range->next != range) {
            CircularIterator it(range->next);
            int space = (it == CircularIterator(&mRanges) ? mStorageEnd : static_cast<ParticleRange*>(it.mNode)->mBegin) - range->mBegin;
            if (space >= count) {
                range->mStorageEnd = range->mBegin + count;
                return;
            }
            if (space > cap) {
                range->mStorageEnd = range->mBegin + space;
                cap = space;
            }
            it = CircularIterator(range->prev);
            if (it == CircularIterator(&mRanges)) {
                space = range->mStorageEnd - mStorage;
            } else {
                space = range->mStorageEnd - static_cast<ParticleRange*>(it.mNode)->mStorageEnd;
            }
            if (space >= count) {
                int shift = count - cap;
                memmove(range->mBegin - shift, range->mBegin, (range->mEnd - range->mBegin) * sizeof(Particle));
                range->mBegin -= shift;
                range->mEnd -= shift;
                return;
            }
            at = range->mStorageEnd - space;
            room = space;
            where = CircularIterator(range->next);
        }
        Particle* top = mStorageEnd;
        for (CircularIterator it(mRanges.prev); it != CircularIterator(&mRanges); --it) {
            ParticleRange* other = static_cast<ParticleRange*>(it.mNode);
            int space = top - other->mStorageEnd;
            if (space > room) {
                room = space;
                at = other->mStorageEnd;
                where = CircularIterator(other->next);
                if (room >= count) {
                    // leave the range before room to grow to its maximum
                    int spare = top - (other->mBegin + other->mMax);
                    if (spare < count) {
                        spare = count;
                    }
                    at += room - spare;
                    room = spare;
                    break;
                }
            }
            top = other->mBegin;
        }
        if (room < count) {
            int space = top - mStorage;
            if (space > room) {
                at = mStorage;
                room = space;
                where = CircularIterator(mRanges.next);
            }
        }
        if (room > cap) {
            int size = range->mEnd - range->mBegin;
            memmove(at, range->mBegin, size * sizeof(Particle));
            range->mEnd = at + size;
            range->mBegin = at;
            int space = room;
            if (space > count) {
                space = count;
            }
            range->mStorageEnd = at + space;
            moveToBack(where.mNode, range);
        }
    } else if (count < cap) {
        if (count == 0) {
            unlinkNode(range);
            range->mBegin = 0;
            range->mEnd = 0;
            range->mStorageEnd = 0;
            return;
        }
        Particle* start = range->mBegin;
        int size = range->mEnd - start;
        int kept = count;
        if (count > size) {
            kept = size;
        }
        range->mEnd = start + kept;
        range->mStorageEnd = start + count;
    }
}

// 0x80130A00
void ParticlePool::shrinkRanges()
{
    // NON-MATCHING: the original walks an iterator in memory (a materialized test), but that form
    // scores 0% (ours moves the divisor constant and the call's arguments into the loop test)
    CircularNode* it = mRanges.next;
    while (it != &mRanges) {
        ParticleRange* range = static_cast<ParticleRange*>(it);
        it = it->next;
        int size = range->mEnd - range->mBegin;
        int max = range->mPeak + (range->mPeak >> 1);
        if ((range->mStorageEnd - range->mBegin) > max) {
            g_totalCapacity -= range->mStorageEnd - range->mBegin;
            setRangeCapacity(range, max);
            g_totalCapacity += range->mStorageEnd - range->mBegin;
        }
        range->mPeak = size;
    }
}

// 0x80130ADC
void ParticlePool::compactRanges()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 16 of 111 instructions differ
    // (ours has 3 fewer), starting before the call to moveToBack.
    CircularIterator last(&mRanges);
    --last;
    if (!(last != CircularIterator(&mRanges))) {
        return;
    }
    Particle* dest = mStorage;
    if (static_cast<ParticleRange*>(last.mNode)->mStorageEnd - dest < (mStorageEnd - dest) >> 1) {
        return;
    }
    int moved = 0;
    for (CircularIterator it(mRanges.next); it != CircularIterator(&mRanges); ++it) {
        if (static_cast<ParticleRange*>(it.mNode)->mBegin != dest) {
            CircularIterator lastIt(&mRanges);
            --lastIt;
            if (lastIt != it &&
                static_cast<ParticleRange*>(lastIt.mNode)->mStorageEnd - static_cast<ParticleRange*>(lastIt.mNode)->mBegin <=
                static_cast<ParticleRange*>(it.mNode)->mBegin - dest) {
                // the last range fits into the gap
                moveToBack(it.mNode, lastIt.mNode);
                it = lastIt;
            }
            int size = static_cast<ParticleRange*>(it.mNode)->mEnd - static_cast<ParticleRange*>(it.mNode)->mBegin;
            moved += size;
            memmove(dest, static_cast<ParticleRange*>(it.mNode)->mBegin, size * sizeof(Particle));
            int shift = static_cast<ParticleRange*>(it.mNode)->mBegin - dest;
            static_cast<ParticleRange*>(it.mNode)->mBegin = dest;
            static_cast<ParticleRange*>(it.mNode)->mEnd -= shift;
            static_cast<ParticleRange*>(it.mNode)->mStorageEnd -= shift;
            if (moved >= g_maxCompactionMoves) {
                return;
            }
        }
        dest = static_cast<ParticleRange*>(it.mNode)->mStorageEnd;
    }
}

// 0x80130C98
ParticleSystem::~ParticleSystem()
{
    // NON-MATCHING: the base destructor's copy isn't emitted.
    if (mComponents) {
        delete[] mComponents;
    }
}

// 0x80130DB4
void ParticleSystem::simulate()
{
    if (mEnabled && mFramesUndrawn <= g_maxUndrawnFrames) {
        int i;
        for (i = 0; i < mComponentCount; i++) {
            ParticleComponent* component = mComponents[i];
            if (component->mEnabled) {
                component->kill(&mParticles, this);
            }
        }
        for (i = 0; i < mComponentCount; i++) {
            ParticleComponent* component = mComponents[i];
            if (component->mEnabled) {
                component->affect(&mParticles, this);
            }
        }
        if (mFramesUndrawn < 2 && mRenderer) {
            if (mRenderer->isSorted()) {
                const ParticleRange& particles = mParticles;
                mRenderer->sort(particles.mBegin, particles.mEnd);
            }
        }
        mBoundsValid = 0;
    }
    mSimulateFrame = mManager->mFrame;
    mFramesUndrawn++;
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)  // transformed
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

static inline Vec uniformVec(float value)  // the same in each axis, by value
{
    return Vec(value, value, value);
}

// Grows it by d on each side (by value, as talkingmodel.cpp's)
static inline void growBox(AABox& box, Vec delta)
{
    box.mMin -= delta;
    box.mMax += delta;
}

// 0x80130F34
void ParticleSystem::getBounds(AABox& out)
{
    // NON-MATCHING: 23 of 148 instructions differ (ours has 3 fewer), starting before the call to
    // AABox::addPoint.
    if (!mBoundsValid) {
        mBounds.makeEmpty();
        float largest = 0.0f;
        ParticleRange& particles = mParticles;
        Particle* end = particles.mEnd;
        for (Particle* particle = particles.mBegin; particle != end; particle++) {
            if (particle->mSize > largest) {
                largest = particle->mSize;
            }
            mBounds.addPoint(particle->mPosition);
        }
        mBoundsValid = 1;
        if (mRenderer && !mBounds.isEmpty()) {
            float radius = mRenderer->getMaxSize() * largest * 0.5f;
            growBox(mBounds, uniformVec(radius));
        }
        mBounds.transformBy(getMatrix(), mBounds);
    }
    out = mBounds;
    for (int i = 0; i < mComponentCount; i++) {
        ParticleComponent* component = mComponents[i];
        if (component->emits()) {
            Vec pos = transformedPoint(component->getMatrix(), component->getPosition());
            out.addPoint(pos);
        }
    }
}

// 0x801320B0
ParticleSystem::ParticleSystem(TaskManager* manager)
    : mComponents(0), mComponentCount(0), mComponentCapacity(0), mRenderer(0), mDrawn(0), mFramesUndrawn(0), mEnabled(1)
{
    mManager = manager;
    mEmitFrame = mSimulateFrame = manager->mFrame;
}

// 0x8013214C
int ParticleSystem::setup(int max, int ncomponents)
{
    if (ncomponents) {
        mComponents = new ParticleComponent*[ncomponents];
        if (!mComponents) {
            return 0;
        }
        mComponentCapacity = ncomponents;
        mComponentCount = 0;
    }
    mParticles.setMax(max);
    return 1;
}

// 0x801321D0
void ParticleSystem::addComponent(ParticleComponent* component)
{
    mComponents[mComponentCount++] = component;
}

// 0x801321EC
void ParticleSystem::sortComponents()
{
    std::sort(mComponents, mComponents + mComponentCount, ByPriority());
}

// 0x80132228
void ParticleSystem::emitParticle(const Vec& pos, const Vec& velocity)
{
    Particle* begin;
    Particle* end;
    mParticles.allocate(1, begin, end);
    if (begin != end) {
        Particle* particle = begin;
        particle->mPosition = pos;
        particle->mVelocity = velocity;
        particle->mAge = 0.0f;
        particle->mSize = 1.0f;
    }
}

// 0x801322C4
void ParticleSystem::setRenderer(ParticleRenderer* renderer)
{
    mRenderer = renderer;
}

// 0x801322CC
void ParticleSystem::emit()
{
    if (mEnabled && mFramesUndrawn <= g_maxUndrawnFrames) {
        for (int i = 0; i < mComponentCount; i++) {
            ParticleComponent* component = mComponents[i];
            if (component->mEnabled) {
                component->emit(&mParticles, this);
            }
        }
        mBoundsValid = 0;
    }
    mEmitFrame = mManager->mFrame;
}

// 0x80132380
void ParticleSystem::drawParticles()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 15 of 48 instructions differ
    // (ours has 2 fewer), starting before the call to ParticleTransform::getMatrix.
    mFramesUndrawn = 0;
    if (mEnabled && mRenderer && mRenderer->mEnabled) {
        setModelMatrix(getMatrix(), 0);
        const Vec& eye = mBounds.closestPoint(g_eye);
        mDrawn = mRenderer->draw(timeSinceSimulation(), mMaxParticleSize, mParticles.mBegin, mParticles.mEnd, eye);
    }
}

// 0x80132440
float ParticleSystem::timeSinceEmission()
{
    return (float)(mManager->mFrame - mEmitFrame) * mManager->mScaledFrameTime;
}

// 0x80132484
float ParticleSystem::timeSinceSimulation()
{
    return (float)(mManager->mFrame - mSimulateFrame) * mManager->mScaledFrameTime;
}
