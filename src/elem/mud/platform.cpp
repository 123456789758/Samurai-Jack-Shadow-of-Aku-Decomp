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
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_80191A1C.h"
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
extern Mat g_identity;  // identity
extern float g_floatHalf;  // 0.5f
extern float g_floatThree;  // 3.0f

void invertMatrix(const Mat& matrix, Mat& inverse);
void rotateVector(const Mat& matrix, const Vec& in, Vec& out);
int fn_8016D1B0(const Terrain* mesh, float radius, const Vec& from, const Vec& to,
                const MatrixPair* transform, Struct_8016D1B0* hit, unsigned long flags);
int fn_8016D994(const Terrain* mesh, const AABox& box, const MatrixPair& transform,
                Struct_8016D1B0* out, unsigned long flags);
int fn_8016E138(const Terrain* mesh, const Vec& point, Struct_8016D1B0* hit, unsigned long flags);
void getTerrainBounds(const Terrain* mesh, AABox& box);  // its bounds
Class_8012653C_Zone* fn_80143410(Sim* sim, const CellId* id);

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
                mSectors[i].fn_801366E4((const char*)desc->mParts + i * 0x44, (Renderer*)g_sim->renderer,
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
            static_cast<Class_8012653C_Zone*>(zone)->fn_v08(&mSectors[i]);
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
static inline float invSqrt(float x)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(x));
    return g_floatHalf * (-(estimate * estimate * x - g_floatThree) * estimate);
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

static inline void scaleMatrix44(float matrix[4][4], float x, float y, float z)
{
    PSMTX44Scale(matrix, x, y, z);
}

// The matrix pair with a scale applied on each side
static inline MatrixPair scalePair(const MatrixPair& pair, const float scale[4][4], const float unscale[4][4])
{
    MatrixPair result;
    PSMTX44Concat(pair.mMatrix.mValues, scale, result.mMatrix.mValues);
    PSMTX44Concat(unscale, pair.mInverse.mValues, result.mInverse.mValues);
    return result;
}

int Platform::testSweep(const void* s, void* h)
{
    // NON-MATCHING: the original keeps `moving` in cr4 (a callee-saved CR field, one compare
    // for both tests); ours saves cr0 in a GPR around the calls. The turn speed's `d` and the
    // position temporary also take each other's stack slots.
    const Struct_80126684_Seg* seg = (const Struct_80126684_Seg*)s;
    Struct_80126684_Hit* hit = (Struct_80126684_Hit*)h;
    if (!(seg->unk18 & mSurface.mFlags)) {
        return 0;
    }
    if ((seg->unk18 & 0x1000) &&
        (mCollideMask != 0x7FFFFFFF || (seg->unk0 == g_sim->playerThing && (mFlags & 0x10000000)))) {
        return 0;
    }
    if (!mMesh) {
        return 0;
    }
    if (seg->unk0 && !(seg->unk0->mFlags & mCollideMask)) {
        return 0;
    }
    float sn[4][4];
    float sp[4][4];
    scaleMatrix44(sn, 1.0f, 1.0f, seg->unk14);
    scaleMatrix44(sp, 1.0f, 1.0f, seg->unk10);
    MatrixPair m2 = scalePair(mTransform, sn, sp);
    int f = getMovingFrame(this);
    const int moving = seg->unk4 != 0.0f && mPrevFrame == f;
    Vec a;
    if (moving) {
        a = transformPointBy(mPrevTransform.mInverse, seg->unk1C);
        a = transformPointBy(m2.mMatrix, a);
    } else {
        a = seg->unk34;
    }
    if (!fn_8016D1B0(mMesh, seg->unk8, a, seg->unk40, (const MatrixPair*)&m2, hit, 0x8000)) {
        return 0;
    }
    hit->unk20 = mSurface;
    if (moving) {
        Vec p = transformPointBy(m2.mInverse, hit->unk0);
        p = transformPointBy(mPrevTransform.mMatrix, p);
        p = transformPointBy(*(Mat*)sn, p);
        hit->unk40 = (hit->unk0 - p) * (1.0f / getManager()->mScaledFrameTime);
    }
    hit->unk0.mZ *= seg->unk10;
    hit->unk40.mZ *= seg->unk10;
    hit->unkC.mZ *= seg->unk14;
    float l = hit->unkC.lengthSquared();
    if (l != 0.0f) {
        hit->unkC *= fastRsqrt(l);
    }
    if (mSurface.mFlags & 8) {
        if (mTurnSpeed != 0.0f) {
            Vec d = a - getTranslation(mTransform.mMatrix);
            d.mZ = 0.0f;
            float l2 = d.lengthSquared();
            if (l2 >= 1e-6f) {
                d *= mTurnSpeed * fastRsqrt(l2);
            }
            hit->unk20.mSpeed = d;
        } else {
            hit->unk20.mSpeed = rotatedVector(mTransform.mMatrix, mSurface.mSpeed);
            const Vec& n = hit->unkC;
            Vec& w = hit->unk20.mSpeed;
            float d = (w.mX * n.mX + w.mY * n.mY + w.mZ * n.mZ) / n.lengthSquared();
            hit->unk40 += Vec(w.mX - n.mX * d, w.mY - n.mY * d, w.mZ - n.mZ * d);
        }
    }
    return 1;
}

int Platform::testContact(int a, void* b, int c, void* d)
{
    // NON-MATCHING: `v` and the position temporary take each other's stack slots (and
    // two saved registers are swapped)
    Thing* o = (Thing*)a;
    const Vec& p = *(const Vec*)b;
    Struct_80126684_Hit* out = (Struct_80126684_Hit*)d;
    if (!(c & mSurface.mFlags) || !mMesh || (o && !(o->mFlags & mCollideMask))) {
        return 0;
    }
    Vec q = transformPointBy(mTransform.mInverse, p);
    Struct_8016D1B0 h;
    h.unk20.mFlags = 0x8000;
    h.unk20.mSpeed.mZ = h.unk20.mSpeed.mY = h.unk20.mSpeed.mX = 0.0f;
    h.unk20.mName = 0;
    if (fn_8016E138(mMesh, q, &h, 0x8000) <= 0) {
        return 0;
    }
    out->unk0 = transformPointBy(mTransform.mMatrix, h.unk0);
    out->unkC = rotatedVector(mTransform.mMatrix, h.unkC);
    out->unk18 = h.unk18;
    out->unk1C = h.unk1C;
    out->unk20 = mSurface;
    if (8 & mSurface.mFlags) {
        if (mTurnSpeed != 0.0f) {
            Vec v = p - getTranslation(mTransform.mMatrix);
            v.mZ = 0.0f;
            float l2 = v.lengthSquared();
            if (l2 >= 1e-6f) {
                v *= mTurnSpeed * invSqrt(l2);
            }
            out->unk20.mSpeed = v;
        } else {
            out->unk20.mSpeed = rotatedVector(mTransform.mMatrix, mSurface.mSpeed);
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
        bounds.fn_8017EBC0(mTransform.mMatrix, bounds);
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
    return fn_8008D688<Platform, PlatformDesc>(desc->mAllocator, desc);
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
void Platform::fn_80128408(float value)
{
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].fn_8013816C(value);
    }
}

// 0x80128440
void Platform::fn_80128440(float value)
{
    for (int i = 0; i < mSectorCount; i++) {
        (&mSectors[i])->fn_80133860(value);
    }
}

// 0x801284C0
void Platform::fn_801284C0(float scale)
{
    for (int i = 0; i < mSectorCount; i++) {
        (&mSectors[i])->fn_80133864(scale);
    }
}

// 0x80128540
int Platform::testBox(void* box, const Mat* matrices, unsigned long mask, void* hit)
{
    if (!(mask & mSurface.mFlags) || ((mask & 0x1000) && (mFlags & 0x10000000)) || !mMesh) {
        return 0;
    }
    MatrixPair scaled = scalePair(mTransform, matrices[1].mValues, matrices[0].mValues);
    if (!fn_8016D994(mMesh, *(const AABox*)box, (const MatrixPair&)scaled, (Struct_8016D1B0*)hit, 0x8000)) {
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
    Class_8012653C_Zone* zones[4];
    int count = 0;
    int size = ids.size();
    for (int i = 0; i < size; i++) {
        const CellId& cell = ids.mData[i];
        if (cell.isValid()) {
            CellId id = cell;
            zones[count++] = fn_80143410(g_sim, &id);
        }
    }
    for (int i = 0; i < mSectorCount; i++) {
        mSectors[i].fn_80136B88((LevelCell**)zones, count);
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
void Platform::fn_8012891C()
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
