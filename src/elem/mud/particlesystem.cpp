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

void ParticleRange::fn_80130518(int n, Particle*& begin, Particle*& end)
{
    // NON-MATCHING: 49 of 99 instructions differ (ours has 3 fewer), starting before the call to
    // ParticlePool's constructor.
    int max = mMax;
    int size = mEnd - mBegin;
    int want = size + n;
    if (want > max) {
        want = max;
    }
    int cap = mStorageEnd - mBegin;
    if (want > cap) {
        int grow = n * 4;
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
        pool.fn_801306A4(this, cap);
        g_totalCapacity += mStorageEnd - mBegin;
        cap = mStorageEnd - mBegin;
        want = (mEnd - mBegin) + n;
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

void ParticlePool::fn_801306A4(ParticleRange* h, int n)
{
    // NON-MATCHING: 34 of 215 instructions differ (ours has 3 fewer), starting before the call to
    // memmove.
    unsigned int cap = h->mStorageEnd - h->mBegin;
    if (n > cap) {
        CircularIterator where(0);
        Particle* at = 0;
        int room = 0;
        if (h->next != h) {
            CircularIterator it(h->next);
            int r = (it == CircularIterator(&mRanges) ? mStorageEnd : static_cast<ParticleRange*>(it.mNode)->mBegin) - h->mBegin;
            if (r >= n) {
                h->mStorageEnd = h->mBegin + n;
                return;
            }
            if (r > cap) {
                h->mStorageEnd = h->mBegin + r;
                cap = r;
            }
            it = CircularIterator(h->prev);
            if (it == CircularIterator(&mRanges)) {
                r = h->mStorageEnd - mStorage;
            } else {
                r = h->mStorageEnd - static_cast<ParticleRange*>(it.mNode)->mStorageEnd;
            }
            if (r >= n) {
                int d = n - cap;
                memmove(h->mBegin - d, h->mBegin, (h->mEnd - h->mBegin) * sizeof(Particle));
                h->mBegin -= d;
                h->mEnd -= d;
                return;
            }
            at = h->mStorageEnd - r;
            room = r;
            where = CircularIterator(h->next);
        }
        Particle* hi = mStorageEnd;
        for (CircularIterator it(mRanges.prev); it != CircularIterator(&mRanges); --it) {
            ParticleRange* o = static_cast<ParticleRange*>(it.mNode);
            int r = hi - o->mStorageEnd;
            if (r > room) {
                room = r;
                at = o->mStorageEnd;
                where = CircularIterator(o->next);
                if (room >= n) {
                    // leave the range before room to grow to its maximum
                    int m = hi - (o->mBegin + o->mMax);
                    if (m < n) {
                        m = n;
                    }
                    at += room - m;
                    room = m;
                    break;
                }
            }
            hi = o->mBegin;
        }
        if (room < n) {
            int r = hi - mStorage;
            if (r > room) {
                at = mStorage;
                room = r;
                where = CircularIterator(mRanges.next);
            }
        }
        if (room > cap) {
            int size = h->mEnd - h->mBegin;
            memmove(at, h->mBegin, size * sizeof(Particle));
            h->mEnd = at + size;
            h->mBegin = at;
            int r = room;
            if (r > n) {
                r = n;
            }
            h->mStorageEnd = at + r;
            moveToBack(where.mNode, h);
        }
    } else if (n < cap) {
        if (n == 0) {
            unlinkNode(h);
            h->mBegin = 0;
            h->mEnd = 0;
            h->mStorageEnd = 0;
            return;
        }
        Particle* b = h->mBegin;
        int size = h->mEnd - b;
        int s = n;
        if (n > size) {
            s = size;
        }
        h->mEnd = b + s;
        h->mStorageEnd = b + n;
    }
}

void ParticlePool::fn_80130A00()
{
    // NON-MATCHING: the original walks an iterator in memory (a materialized test), but that form
    // scores 0% (ours moves the divisor constant and the call's arguments into the loop test)
    CircularNode* it = mRanges.next;
    while (it != &mRanges) {
        ParticleRange* h = static_cast<ParticleRange*>(it);
        it = it->next;
        int size = h->mEnd - h->mBegin;
        int max = h->mPeak + (h->mPeak >> 1);
        if ((h->mStorageEnd - h->mBegin) > max) {
            g_totalCapacity -= h->mStorageEnd - h->mBegin;
            fn_801306A4(h, max);
            g_totalCapacity += h->mStorageEnd - h->mBegin;
        }
        h->mPeak = size;
    }
}

void ParticlePool::fn_80130ADC()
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
                CircularIterator l(&mRanges);
                --l;
                if (l != it &&
                    static_cast<ParticleRange*>(l.mNode)->mStorageEnd - static_cast<ParticleRange*>(l.mNode)->mBegin <=
                        static_cast<ParticleRange*>(it.mNode)->mBegin - dest) {
                    // the last range fits into the gap
                    moveToBack(it.mNode, l.mNode);
                    it = l;
                }
                int size = static_cast<ParticleRange*>(it.mNode)->mEnd - static_cast<ParticleRange*>(it.mNode)->mBegin;
                moved += size;
                memmove(dest, static_cast<ParticleRange*>(it.mNode)->mBegin, size * sizeof(Particle));
                int d = static_cast<ParticleRange*>(it.mNode)->mBegin - dest;
                static_cast<ParticleRange*>(it.mNode)->mBegin = dest;
                static_cast<ParticleRange*>(it.mNode)->mEnd -= d;
                static_cast<ParticleRange*>(it.mNode)->mStorageEnd -= d;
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

static inline Vec transformedPoint(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

static inline Vec uniformVec(float r)  // the same in each axis, by value
{
    return Vec(r, r, r);
}

// Grows it by d on each side (by value, as talkingmodel.cpp's)
static inline void growBox(AABox& b, Vec d)
{
    b.mMin -= d;
    b.mMax += d;
}

void ParticleSystem::fn_80130F34(AABox& out)
{
    // NON-MATCHING: 23 of 148 instructions differ (ours has 3 fewer), starting before the call to
    // AABox::fn_8017EA60.
    if (!mBoundsValid) {
        mBounds.makeEmpty();
        float s = 0.0f;
        ParticleRange& v = mParticles;
        Particle* e = v.mEnd;
        for (Particle* p = v.mBegin; p != e; p++) {
            if (p->mSize > s) {
                s = p->mSize;
            }
            mBounds.fn_8017EA60(p->mPosition);
        }
        mBoundsValid = 1;
        if (mRenderer && !mBounds.isEmpty()) {
            float r = mRenderer->getMaxSize() * s * 0.5f;
            growBox(mBounds, uniformVec(r));
        }
        mBounds.fn_8017EBC0(getMatrix(), mBounds);
    }
    out = mBounds;
    for (int i = 0; i < mComponentCount; i++) {
        ParticleComponent* c = mComponents[i];
        if (c->emits()) {
            Vec q = transformedPoint(c->getMatrix(), c->getPosition());
            out.fn_8017EA60(q);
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
    mParticles.fn_80130518(1, begin, end);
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

void ParticleSystem::fn_80132380()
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
