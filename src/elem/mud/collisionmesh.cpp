#line 2 "c:/ad/jack/src/elem/mud/collisionmesh.cpp"
// The file name is made up (the original's isn't known).
// The level's collision mesh as a thing: sweeps and contacts against it inside a fixed box
// (jackmain/game.cpp makes it from the level's collisionSection).
#include "elem/macros.h"
#include <new>
#include "elem/thing.h"
#include "elem/bent/box.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/boxtree.h"
#include "elem/mud/sim.h"
#include "elem/collisionhit.h"

ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Scale(float matrix[4][4], float x, float y, float z);


#include "elem/thingset.h"
// The same in elem/mud/platform.cpp: the constant scales are copied into registers
static inline void scaleMatrix44(float matrix[4][4], float scaleX, float scaleY, float scaleZ)
{
    PSMTX44Scale(matrix, scaleX, scaleY, scaleZ);
}

// Everything outside it hits
static AABox s_terrainBounds(Vec(-8000.0f, -8000.0f, -8000.0f), Vec(8000.0f, 8000.0f, 8000.0f));

class TerrainThing : public Thing {
public:
    TerrainThing(void* terrain);
    virtual ~TerrainThing();
    virtual Vec getCenter() const;
    virtual Quat getRotation() const;
    virtual int testSweep(const void* sweep, void* hit);
    virtual int testContact(int self, void* point, int mask, void* hit);
    virtual int testBox(void* box, const Mat* matrices, unsigned long mask, void* hit);
    virtual void handleMessage(const void* message);

    // (0x00 Thing)
    /* 0x90 */ const Terrain* mMesh;
    /* 0x94 */ char unk94[0x4];
};

static inline Vec upVector() { return Vec(0.0f, 0.0f, 1.0f); }

// 0x80109E6C
int TerrainThing::testSweep(const void* sweepData, void* hitData)
{
    // NON-MATCHING: the axis scaling loads in another register order
    const Sweep* seg = (const Sweep*)sweepData;
    SweepHit* hit = (SweepHit*)hitData;
    if (!s_terrainBounds.contains(seg->mFrom) || !s_terrainBounds.contains(seg->mTo)) {
        hit->mPoint = seg->mFrom;
        hit->mNormal = upVector();
        hit->mTime = 0.0f;
        hit->mDepth = 0.0f;
        hit->mSurface = SurfaceInfo(seg->mMask | 0x8000);
        hit->mPointVelocity.set(0.0f, 0.0f, 0.0f);
        return 1;
    }
    if (!mMesh) {
        return 0;
    }
    MatrixPair pair;
    scaleMatrix44(pair.mMatrix.mValues, 1.0f, 1.0f, seg->mRadiusRatio);
    scaleMatrix44(pair.mInverse.mValues, 1.0f, 1.0f, seg->mHeightRatio);
    if (!sweepSphereAt(mMesh, seg->mRadius, seg->mScaledFrom, seg->mScaledTo, &pair, (CollisionHit*)hit, seg->mMask)) {
        return 0;
    }
    hit->mPoint.mZ *= seg->mHeightRatio;
    hit->mNormal.mZ *= seg->mRadiusRatio;
    float lengthSq = hit->mNormal.lengthSquared();
    if (lengthSq != 0.0f) {
        hit->mNormal *= fastRsqrt(lengthSq);
    }
    hit->mPointVelocity.set(0.0f, 0.0f, 0.0f);
    return 1;
}

// 0x8010A38C
// Among the things to delete at the end of the level
TerrainThing::TerrainThing(void* terrain)
{
    setFlags(mFlags | 0x20000000);
    mMesh = (const Terrain*)terrain;
    ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(s_terrainBounds);
    g_sim->thingsToDelete->addThing(this);
}

// 0x8010A400
TerrainThing::~TerrainThing()
{
    g_sim->thingsToDelete->removeThing(this);
}

// 0x8010A454
void TerrainThing::handleMessage(const void* message)
{
}

// 0x8010A458
int TerrainThing::testBox(void* box, const Mat* matrices, unsigned long mask, void* hit)
{
    if (!mMesh) {
        return 0;
    }
    return findInBox(mMesh, *(const AABox*)box, *(const MatrixPair*)matrices, (CollisionHit*)hit, mask);
}

// 0x8010A498
int TerrainThing::testContact(int self, void* point, int mask, void* hit)
{
    int found = 0;
    if (mMesh) {
        found = castDown(mMesh, *(const Vec*)point, (CollisionHit*)hit, mask) > 0;
    }
    return found;
}

// 0x8010A4E4
Quat TerrainThing::getRotation() const
{
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x8010A50C
// Not its bounds' center
Vec TerrainThing::getCenter() const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x8010A528
Thing* createTerrainThing(void* terrain)
{
    return new TerrainThing(terrain);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
