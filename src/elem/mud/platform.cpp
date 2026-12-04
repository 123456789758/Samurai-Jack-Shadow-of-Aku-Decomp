#line 2 "c:/ad/jack/src/elem/mud/platform.cpp"
// Platforms: simulated objects made of level sectors and a collision mesh that follow a matrix
// (moving floors, doors, conveyors). Rays and points are tested in the platform's own space, and a
// hit on a moving platform gets the velocity of the hit point (elem/mud/platform.h).
#include "elem/macros.h"
#include <new>
#include <map>
#include <string.h>
#include <stdlib.h>
#include "elem/mud/platform.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/quat.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/scope.h"
#include "elem/bent/scratch.h"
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

extern "C" void PSMTX44Scale(float matrix[4][4], float x, float y, float z);
extern "C" void PSMTX44Concat(const float first[4][4], const float second[4][4], float product[4][4]);
extern Mat g_identity;
extern float g_floatHalf;  // 0.5f
extern float g_floatThree;  // 3.0f

void invertMatrix(const Mat& matrix, Mat& inverse);
void rotateVector(const Mat& matrix, const Vec& in, Vec& out);
CellZone* getCellZone(Sim* sim, const CellId* id);

// The name of a kind of platform
struct PlatformKind {
    PlatformKind() { unk0[0] = 0; }
    PlatformKind(const char* name)
    {
        if (name) {
            strlcpy(unk0, name, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    PlatformKind(const PlatformKind& other)
    {
        if (other.unk0) {
            strlcpy(unk0, other.unk0, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    /* 0x000 */ char unk0[0x104];
};

struct PlatformKindLess : std::binary_function<PlatformKind, PlatformKind, bool> {
    bool operator()(const PlatformKind& left, const PlatformKind& right) const
    {
        if (strcmp(left.unk0, right.unk0) >= 0) {
            return 0;
        }
        return 1;
    }
};

typedef std::map<PlatformKind, PlatformCreator, PlatformKindLess> CreatorMap;

static PlatformCreator s_defaultCreator;  // for every other kind

// 0x80126064
// The creators, by the first word of the surface name
static CreatorMap& getCreators()
{
    static CreatorMap creators;
    return creators;
}

// 0x801260E4
// Without a name, the creator for every other kind
void registerPlatformCreator(const char* name, PlatformCreator creator)
{
    if (name) {
        getCreators()[PlatformKind(name)] = creator;
    } else {
        s_defaultCreator = creator;
    }
}

template <class T>
T* allocArray(VAllocator* allocator, int count);
template <class T>
void freeArray(VAllocator* allocator, T* array, int count);

// 0x80126214
Platform::Platform(const PlatformDesc* desc)
    : mTransform(g_identity, g_identity), mPrevTransform(g_identity, g_identity), mPrevFrame(0), mSurface(0x8000), mListener(0),
      mTurnSpeed(0.0f), mMesh(0), mAllocator(desc->mAllocator), mSectorCount(0), mSectors(0)
{
    CallScope scope("c:/ad/jack/src/elem/mud/platform.cpp", 75, "Platform");
    setPriority(5);
    mCollideMask = desc->mCollideMask;
    mMesh = desc->mMesh;
    mListener = desc->mListener;
    mSectorCount = desc->mPartCount;
    if (mSectorCount) {
        mSectors = allocArray<Sector>(mAllocator, mSectorCount);
        if (mSectors) {
            for (int i = 0; i < mSectorCount; i++) {
                mSectors[i].setUp(&desc->mParts[i], (Renderer*)g_sim->renderer,
                                      desc->mInInstance ^ 1);
            }
        } else {
            mSectorCount = 0;
        }
    }
}

// 0x8012653C
// Moves its sectors to another zone's lists
void Platform::setDrawZone(RefList* zone)
{
    if (zone == mDrawZone.mList) {
        return;
    }
    int i;
    if (mDrawZone.mList) {
        for (i = 0; i < mSectorCount; i++) {
            mDrawZone->fn_v09(&mSectors[i]);
        }
    }
    if (zone) {
        for (i = 0; i < mSectorCount; i++) {
            static_cast<CellZone*>(zone)->fn_v08(&mSectors[i]);
        }
    }
    mDrawZone.attach(zone);
}

// The frame the previous matrix has to be from for the platform to count as moving: the one
// before when the frame has ended
static inline int getMovingFrame(const Platform* platform)
{
    int frame = platform->getManager()->mFrame;
    int ended = frame != platform->getManager()->mEndFrame;
    if (!ended) {
        frame--;
    }
    return frame;
}

// 1 / sqrt(x)
static inline float invSqrt(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    return g_floatHalf * (-(estimate * estimate * value - g_floatThree) * estimate);
}

static inline unsigned long minLength(unsigned long first, unsigned long second)  // the smaller
{
    return second < first ? second : first;
}

static inline Vec operator-(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

static inline Vec rotatedVector(const Mat& matrix, const Vec& vec)
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

static inline Vec transformPointBy(const Mat& matrix, const Vec& point)
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

static inline Vec getTranslation(const Mat& matrix)
{
    return Vec(matrix.mValues[3][0], matrix.mValues[3][1], matrix.mValues[3][2]);
}

static inline Vec operator+(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline void scaleMatrix44(float matrix[4][4], float scaleX, float scaleY, float scaleZ)
{
    PSMTX44Scale(matrix, scaleX, scaleY, scaleZ);
}

// The matrix pair with a scale applied on each side
static inline MatrixPair scalePair(const MatrixPair& pair, const float scale[4][4], const float unscale[4][4])
{
    MatrixPair result;
    PSMTX44Concat(pair.mMatrix.mValues, scale, result.mMatrix.mValues);
    PSMTX44Concat(unscale, pair.mInverse.mValues, result.mInverse.mValues);
    return result;
}

// 0x80126684
int Platform::testSweep(const void* sweepData, void* hitData)
{
    // NON-MATCHING: the original keeps `moving` in cr4 (a callee-saved CR field, one compare
    // for both tests); ours saves cr0 in a GPR around the calls. The turn speed's `d` and the
    // position temporary also take each other's stack slots.
    const Sweep* seg = (const Sweep*)sweepData;
    SweepHit* hit = (SweepHit*)hitData;
    if (!(seg->mMask & mSurface.mFlags)) {
        return 0;
    }
    if ((seg->mMask & 0x1000) &&
        (mCollideMask != 0x7FFFFFFF || (seg->mMover == g_sim->playerThing && (mFlags & 0x10000000)))) {
        return 0;
    }
    if (!mMesh) {
        return 0;
    }
    if (seg->mMover && !(seg->mMover->mFlags & mCollideMask)) {
        return 0;
    }
    float scaled[4][4];
    float scaledInv[4][4];
    scaleMatrix44(scaled, 1.0f, 1.0f, seg->mRadiusRatio);
    scaleMatrix44(scaledInv, 1.0f, 1.0f, seg->mHeightRatio);
    MatrixPair pair = scalePair(mTransform, scaled, scaledInv);
    int frame = getMovingFrame(this);
    const int moving = seg->mOnPlatforms != 0.0f && mPrevFrame == frame;
    Vec moved;
    if (moving) {
        moved = transformPointBy(mPrevTransform.mInverse, seg->mFrom);
        moved = transformPointBy(pair.mMatrix, moved);
    } else {
        moved = seg->mScaledFrom;
    }
    if (!sweepSphereAt(mMesh, seg->mRadius, moved, seg->mScaledTo, (const MatrixPair*)&pair, (CollisionHit*)hit, 0x8000)) {
        return 0;
    }
    hit->mSurface = mSurface;
    if (moving) {
        Vec point = transformPointBy(pair.mInverse, hit->mPoint);
        point = transformPointBy(mPrevTransform.mMatrix, point);
        point = transformPointBy(*(Mat*)scaled, point);
        hit->mPointVelocity = (hit->mPoint - point) * (1.0f / getManager()->mScaledFrameTime);
    }
    hit->mPoint.mZ *= seg->mHeightRatio;
    hit->mPointVelocity.mZ *= seg->mHeightRatio;
    hit->mNormal.mZ *= seg->mRadiusRatio;
    float lengthSq = hit->mNormal.lengthSquared();
    if (lengthSq != 0.0f) {
        hit->mNormal *= fastRsqrt(lengthSq);
    }
    if (mSurface.mFlags & 8) {
        if (mTurnSpeed != 0.0f) {
            Vec offset = moved - getTranslation(mTransform.mMatrix);
            offset.mZ = 0.0f;
            float distSq = offset.lengthSquared();
            if (distSq >= 1e-6f) {
                offset *= mTurnSpeed * fastRsqrt(distSq);
            }
            hit->mSurface.mSpeed = offset;
        } else {
            hit->mSurface.mSpeed = rotatedVector(mTransform.mMatrix, mSurface.mSpeed);
            const Vec& normal = hit->mNormal;
            Vec& speed = hit->mSurface.mSpeed;
            float offset = (speed.mX * normal.mX + speed.mY * normal.mY + speed.mZ * normal.mZ) / normal.lengthSquared();
            hit->mPointVelocity += Vec(speed.mX - normal.mX * offset, speed.mY - normal.mY * offset, speed.mZ - normal.mZ * offset);
        }
    }
    return 1;
}

// 0x80126CC4
int Platform::testContact(int thingArg, void* pointArg, int arg2, void* hitArg)
{
    // NON-MATCHING: `v` and the position temporary take each other's stack slots (and
    // two saved registers are swapped)
    Thing* thing = (Thing*)thingArg;
    const Vec& point = *(const Vec*)pointArg;
    SweepHit* out = (SweepHit*)hitArg;
    if (!(arg2 & mSurface.mFlags) || !mMesh || (thing && !(thing->mFlags & mCollideMask))) {
        return 0;
    }
    Vec local = transformPointBy(mTransform.mInverse, point);
    CollisionHit hit;
    if (castDown(mMesh, local, &hit, 0x8000) <= 0) {
        return 0;
    }
    out->mPoint = transformPointBy(mTransform.mMatrix, hit.mPoint);
    out->mNormal = rotatedVector(mTransform.mMatrix, hit.mNormal);
    out->mTime = hit.mTime;
    out->mDepth = hit.mDepth;
    out->mSurface = mSurface;
    if (8 & mSurface.mFlags) {
        if (mTurnSpeed != 0.0f) {
            Vec offset = point - getTranslation(mTransform.mMatrix);
            offset.mZ = 0.0f;
            float distSq = offset.lengthSquared();
            if (distSq >= 1e-6f) {
                offset *= mTurnSpeed * invSqrt(distSq);
            }
            out->mSurface.mSpeed = offset;
        } else {
            out->mSurface.mSpeed = rotatedVector(mTransform.mMatrix, mSurface.mSpeed);
        }
    }
    return 1;
}

// 0x80126F84
// Keeps the previous one for the velocities, once per frame
void Platform::setMatrix(const Mat& matrix)
{
    int frame = getManager()->mFrame;
    if (mPrevFrame != frame) {
        mPrevTransform = mTransform;
        mPrevFrame = frame;
    }
    MatrixPair& current = mTransform;
    current.mMatrix = matrix;
    invertMatrix(current.mMatrix, current.mInverse);
    if (mMesh) {
        AABox bounds;
        getTerrainBounds(mMesh, bounds);
        bounds.transformBy(mTransform.mMatrix, bounds);
        ((BoxTreeLeaf*)this)->setBounds(bounds);
    }
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].setMatrix(mTransform.mMatrix);
    }
}

// 0x80127194
// Of its position, while it moves
Vec Platform::getVelocity() const
{
    if (mPrevFrame != getMovingFrame(this)) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    Vec delta = getTranslation(mTransform.mMatrix) - getTranslation(mPrevTransform.mMatrix);
    return delta * (1.0f / getManager()->mScaledFrameTime);
}

// 0x80127278
// Its surface's speed, plus the point's velocity while it moves
Vec Platform::getPointVelocity(const Vec& point) const
{
    Vec velocity(0.0f, 0.0f, 0.0f);
    if (mSurface.mFlags & 8) {
        velocity = rotatedVector(mTransform.mMatrix, mSurface.mSpeed);
    }
    if (mPrevFrame != getMovingFrame(this)) {
        return velocity;
    }
    Vec before = transformPointBy(mPrevTransform.mMatrix, transformPointBy(mTransform.mInverse, point));
    return (point - before) * (1.0f / getManager()->mScaledFrameTime) + velocity;
}

// 0x8012742C
Platform* Platform::create(const PlatformDesc* desc)
{
    PlatformCreator creator = 0;
    if (desc->mName) {
        const char* space = strchr(desc->mName, ' ');
        PlatformKind kind;
        if (space) {
            strlcpy(kind.unk0, desc->mName, minLength(sizeof(kind.unk0), space - desc->mName + 1));
        } else {
            if (desc->mName) {
                strlcpy(kind.unk0, desc->mName, sizeof(kind.unk0));
            } else {
                kind.unk0[0] = 0;
            }
        }
        CreatorMap::iterator it = getCreators().find(PlatformKind(kind.unk0));
        if (it != getCreators().end()) {
            creator = (*it).second;
        }
    }
    if (creator) {
        return creator(desc);
    }
    if (s_defaultCreator) {
        return s_defaultCreator(desc);
    }
    return allocThing<Platform, PlatformDesc>(desc->mAllocator, desc);
}

// 0x8012830C
Platform::~Platform()
{
    setDrawZone(0);
    freeArray(mAllocator, mSectors, mSectorCount);
}

// 0x801283A0
void Platform::remapPointers(const std::map<const void*, void*>& remap, int unused)
{
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].remapPointers(remap);
    }
}

// 0x80128404
void Platform::zoneChanged(LevelCell* old, LevelCell* cell)
{
}

// 0x80128408
void Platform::setAttribute25(float value)
{
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].setAttribute25(value);
    }
}

// 0x80128440
void Platform::setAlphaLevel(float value)
{
    for (int i = 0; i < mSectorCount; i++) {
        (&mSectors[i])->setAlphaLevel(value);
    }
}

// 0x801284C0
void Platform::setFadeLevel(float scale)
{
    for (int i = 0; i < mSectorCount; i++) {
        (&mSectors[i])->setFadeLevel(scale);
    }
}

// 0x80128540
int Platform::testBox(void* box, const Mat* matrices, unsigned long mask, void* hit)
{
    if (!(mask & mSurface.mFlags) || ((mask & 0x1000) && (mFlags & 0x10000000)) || !mMesh) {
        return 0;
    }
    MatrixPair scaled = scalePair(mTransform, matrices[1].mValues, matrices[0].mValues);
    if (!findInBox(mMesh, *(const AABox*)box, (const MatrixPair&)scaled, (CollisionHit*)hit, 0x8000)) {
        return 0;
    }
    return 1;
}

// 0x80128650
void Platform::handleMessage(const void* message)
{
    if (mListener) {
        mListener->fn_v01((const PlatformEvent*)message);
    }
}

// 0x80128690
// The zones of the cells it is in; the first is its own
void Platform::setCells(const void* cells)
{
    const CellList& ids = *(const CellList*)cells;
    CellZone* zones[4];
    int count = 0;
    int size = ids.size();
    for (int i = 0; i < size; i++) {
        const CellId& cell = ids.mData[i];
        if (cell.isValid()) {
            CellId id = cell;
            zones[count++] = getCellZone(g_sim, &id);
        }
    }
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].setZones((LevelCell**)zones, count);
    }
    if (count) {
        setZone((LevelCell*)zones[0]);
    } else {
        setZone(0);
    }
}

// 0x80128794
Vec Platform::worldToLocal(const Vec& point) const
{
    return transformPointBy(mTransform.mInverse, point);
}

// 0x801287E8
Vec Platform::localToWorld(const Vec& point) const
{
    return transformPointBy(mTransform.mMatrix, point);
}

// 0x8012883C
// In the thing tree only while it collides with something
void Platform::setSurface(const SurfaceInfo* surface)
{
    mSurface = *surface;
    if (surface->mFlags & ~0x8005) {
        if (!((BoxTreeLeaf*)this)->mTree) {
            ((BoxTree*)g_sim->things)->insertLeaf((BoxTreeLeaf*)this);
        }
    } else if (((BoxTreeLeaf*)this)->mTree) {
        ((BoxTree*)g_sim->things)->removeLeaf((BoxTreeLeaf*)this);
    }
    if (surface->mFlags & 0x10) {
        setFlags(mFlags | 0x20000000);
    } else {
        setFlags(mFlags & ~0x20000000);
    }
}

// 0x80128914
int Platform::isPlatform()
{
    return 1;
}

// 0x8012891C
void Platform::markReflections()
{
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].markReflection();
    }
}

// 0x80128958
int Platform::receivesShadows()
{
    for (int i = 0; i < mSectorCount; i++) {
        if ((Renderable*)(&mSectors[i])->receivesShadows()) {
            return 1;
        }
    }
    return 0;
}

// 0x80128A34
// An array from an allocator
template <class T>
T* allocArray(VAllocator* allocator, int count)
{
    T* array = (T*)allocator->allocate(count * sizeof(T));
    if (array) {
        T* end = array + count;
        for (T* it = array; it != end; it++) {
            new (it) T;
        }
    }
    return array;
}

// 0x80128B0C
template <class T>
void freeArray(VAllocator* allocator, T* array, int count)
{
    if (array) {
        T* end = array + count;
        for (T* it = array; it != end; it++) {
            it->~T();
        }
        allocator->deallocate(array);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
