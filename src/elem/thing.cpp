#line 2 "c:/ad/jack/src/elem/thing.cpp"
// The file name is made up (the original's isn't known).
// Things (simulated objects, elem/thing.h): a leaf of the sim's bounding box tree with a
// timer task, a position and the cell it is in, and default virtual functions for the collision
// queries. Also the queries over the tree (box, sphere, sweep, contacts), the sim's tree and a
// thing that is drawn.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include "elem/thing.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/box.h"
#include "elem/sweep.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/renderable.h"
#include "elem/renderthing.h"
#include "elem/mud/cellportalgraph.h"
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

extern "C" void PSMTX44Identity(float matrix[4][4]);
CellId getZoneCell(Sim* sim, LevelCell* zone);  // a cell's id


// A contact
struct ContactMessage {
    ContactMessage(int type, Thing* from, const Vec& point, SurfaceInfo* surface)
        : mType(type), mFrom(from), mPoint(point), mSurface(surface)
    {
    }

    /* 0x00 */ int mType;  // the message type (2)
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ SurfaceInfo* mSurface;
};

// The sim's tree
class ThingTree : public BoxTree {
public:
    ThingTree();
    void setDistances(float first, float second);

    /* 0x60 */ float unk60;  // squared
    /* 0x64 */ float unk64;
};

// 0x8014928C
// The things whose bounds meet a box
unsigned long findThingsInBox(BoxTree* tree, const AABox& box, BoxTreeLeafVector& out)
{
    return findLeavesInBox(*tree, box, out);
}

// 0x80149394
unsigned long findThingsInOrientedBox(BoxTree* tree, const OrientedBox& box, BoxTreeLeafVector& out)
{
    return findLeavesInOrientedBox(*tree, box, out);
}

// 0x8014949C
unsigned long findThingsInSphere(BoxTree* tree, const Vec& center, float radius, BoxTreeLeafVector& out)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 32 of 98 instructions differ
    // (ours has 6 fewer), starting before the call to ScratchBlock::resizeBytes.
    AABox box(Vec(center.mX - radius, center.mY - radius, center.mZ - radius), Vec(center.mX + radius, center.mY + radius, center.mZ + radius));
    return findLeavesInBox(*tree, box, out);
}

int testCapsule(float radius, float height, BoxTree* tree, const Vec& from, const Vec& to);  // a capsule query (always 0)

// 0x80149624
int sweepTree(BoxTree* tree, Thing* self, const Vec& from, const Vec& to, float time,
                float radius, float height, unsigned long mask, SweepHit* hit)
{
    BoxTreeLeafVector found(0);
    AABox box;
    OrientedBox cap;
    PSMTX44Identity(cap.mTransform.mValues);
    Sweep sweep;
    SweepHit hit2;
    int kind = testCapsule(radius, height, tree, from, to);
    if (!kind) {
        box.addPoint(from);
        box.addPoint(to);
        box.grow(Vec(radius, radius, height));
        findThingsInBox(tree, box, found);
        hit2.unk34 = kind;  // what the query used: the box
        hit2.unk38 = (int)&box;
    } else {
        OrientedBox obb;
        obb.fromCapsule(from, to, radius, height);
        cap = obb;
        findThingsInOrientedBox(tree, cap, found);
        hit2.unk34 = 1;  // or the capsule
        hit2.unk38 = (int)&cap;
    }
    if (!found.size()) {
        return 0;
    }
    sweep.mMover = self;
    sweep.mOnPlatforms = time;
    sweep.mFrom = from;
    sweep.mTo = to;
    sweep.mRadius = radius;
    sweep.mHeight = height;
    if (radius == 0.0f || height == 0.0f) {
        sweep.mHeightRatio = 1.0f;
        sweep.mRadiusRatio = 1.0f;
    } else {
        sweep.mHeightRatio = height / radius;
        sweep.mRadiusRatio = radius / height;
    }
    float best = 1.0f;
    sweep.mMask = mask;
    sweep.mScaledFrom.mX = from.mX;
    sweep.mScaledFrom.mY = from.mY;
    sweep.mScaledFrom.mZ = from.mZ * sweep.mRadiusRatio;
    sweep.mScaledTo.mX = to.mX;
    sweep.mScaledTo.mY = to.mY;
    sweep.mScaledTo.mZ = to.mZ * sweep.mRadiusRatio;
    int ret = 0;
    for (unsigned long i = 0; i < found.size(); i++) {
        Thing* thing = (Thing*)found[i];
        if (thing != self && thing->testSweep(&sweep, &hit2) && hit2.mTime <= best) {
            *hit = hit2;
            ret = 1;
            best = hit2.mTime;
            hit->mThing = thing;
        }
    }
    return ret;
}

// 0x80149A1C
void surfaceAt(BoxTree* tree, const Vec& point, Thing* self, SurfaceInfo* out, float* depth,
                 int notify)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); ours has 3 fewer of its 164 instructions, starting before the call to
    // __14Class_80191A44Ul.
    *out = SurfaceInfo();
    float best = -50.0f;
    BoxTreeLeafVector found(0);
    AABox box(point, point);
    findThingsInBox(tree, box, found);
    for (unsigned long i = 0; i < found.size(); i++) {
        Thing* thing = (Thing*)found[i];
        if (thing != self) {
            CollisionHit hit;
            if (thing->testContact((int)self, (void*)&point, 0x20, &hit)) {
                if (notify) {
                    thing->handleMessage(tempPtr(ContactMessage(2, self, point, &hit.mSurface)));
                }
                out->mFlags |= hit.mSurface.mFlags;
                out->mSpeed += hit.mSurface.mSpeed;
                if (hit.mSurface.mName) {
                    out->mName = hit.mSurface.mName;
                }
                if ((hit.mSurface.mFlags & 0x100) && hit.mTime > best) {  // (a contact's depth)
                    best = hit.mTime;
                }
            }
        }
    }
    if (depth) {
        *depth = best;
    }
}

// 0x80149CAC
Thing::Thing() : Task(g_sim->scheduler, 0)
{
    mZone = 0;
    mPosition.set(0.0f, 0.0f, 0.0f);
    mFlags = 0x4000000;
    mFlags2 = 0;
    ((BoxTree*)g_sim->things)->insertLeaf((BoxTreeLeaf*)this);
}

// 0x80149D58
void Thing::queueDelete()
{
    // NON-MATCHING: 33 of 98 instructions differ (ours has 2 fewer), starting before the call to
    // find.
    std::vector<void*>& v = g_sim->objectsToDelete;
    void* self = this;
    if (std::find(v.begin(), v.end(), self) == v.end()) {
        v.push_back(this);
    }
}

// 0x80149EE0
// Whether the sweep should query the tree with a capsule instead of a box: never. The original
// stays in place among the large functions (its body must have been larger before optimization)
int testCapsule(float radius, float height, BoxTree* tree, const Vec& from, const Vec& to)
{
    // NON-MATCHING: ours is deferred to the end of the file
    Vec unused;  // the original's frame has room for one (0x10 bytes, never touched)
    return 0;
}

// 0x8014A2CC
void Thing::zoneChanged(LevelCell* old, LevelCell* cell)
{
}

// 0x8014A2D0
unsigned long getThingFlags(Thing* thing)
{
    return thing->mFlags;
}

// 0x8014A2D8
// Not a character
int Thing::asCritter()
{
    return 0;
}

// 0x8014A2E0
const Vec& getThingPosition(Thing* thing)
{
    return thing->mPosition;
}

// 0x8014A2E8
LevelCell* getThingZone(Thing* thing)
{
    return thing->mZone;
}

// 0x8014A2F0
Vec Thing::getCenter() const
{
    const AABox& box = *(const AABox*)this;
    Vec sum = box.mMin + box.mMax;
    return Vec(sum.mX * 0.5f, sum.mY * 0.5f, sum.mZ * 0.5f);
}

// 0x8014A354
Quat Thing::getRotation() const
{
    return Quat(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x8014A37C
Vec Thing::getVelocity() const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x8014A398
Vec Thing::getPointVelocity(const Vec& point) const
{
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x8014A3B4
int Thing::getTarget()
{
    return 0;
}

// 0x8014A3BC
float Thing::getRadius()
{
    return 0.0f;
}

// 0x8014A3C8
int Thing::isPlatform()
{
    return 0;
}

// 0x8014A3D0
void Thing::update()
{
}

// 0x8014A3D4
int Thing::getDebugInfo(void* out)
{
    return 0;
}

// 0x8014A3DC
// Returns the flags it didn't have
unsigned long addThingFlags(Thing* thing, unsigned long flags)
{
    flags &= ~thing->mFlags;
    thing->setFlags(thing->mFlags | flags);
    return flags;
}

// 0x8014A414
void removeThingFlags(Thing* thing, unsigned long flags)
{
    thing->setFlags(thing->mFlags & ~flags);
}

// 0x8014A43C
void addThingFlags2(Thing* thing, unsigned short flags)
{
    thing->mFlags2 |= flags;
}

// 0x8014A44C
void removeThingFlags2(Thing* thing, unsigned short flags)
{
    thing->mFlags2 &= ~flags;
}

// 0x8014A45C
unsigned short getThingFlags2(Thing* thing)
{
    return thing->mFlags2;
}

// 0x8014A464
void Thing::handleMessage(const void* message)
{
}

// 0x8014A46C
ThingTree::ThingTree()
{
    unk60 = 10000.0f;
    unk64 = 1000.0f;
}

// 0x8014A4B4
Thing::~Thing()
{
    setManager(0);
    if (((BoxTreeLeaf*)this)->mTree) {
        ((BoxTree*)g_sim->things)->removeLeaf((BoxTreeLeaf*)this);
    }
    setZone(0);
}

// 0x8014A548
// Moves it, following the portals from a cell
void moveThing(Thing* thing, LevelCell* zone, const Vec& from, const Vec& to)
{
    LevelCell* next;
    if (zone) {
        next = zone->traceCell(from, to);
    } else {
        next = 0;
    }
    thing->setZone(next);
    thing->mPosition = to;
}

// 0x8014A5B8
// Moves it, following the portals from its cell
void moveThing(Thing* thing, const Vec& to)
{
    const Vec& from = thing->mPosition;
    LevelCell* next;
    if (thing->mZone) {
        next = thing->mZone->traceCell(from, to);
    } else {
        next = 0;
    }
    thing->setZone(next);
    thing->mPosition = to;
}

// 0x8014A62C
// Puts it in a cell, without following portals
void placeThing(Thing* thing, const Vec& pos, LevelCell* zone)
{
    thing->setZone(zone);
    thing->mPosition = pos;
}

// 0x8014A67C
// Tells it when the cell changes
void Thing::setZone(LevelCell* zone)
{
    LevelCell* old = mZone;
    if (old != zone) {
        mZone = zone;
        zoneChanged(old, zone);
    }
}

// 0x8014A6C8
void RenderableThing::zoneChanged(LevelCell* old, LevelCell* cell)
{
    // NON-MATCHING: the original's id is at the frame base with the call results above it (an
    // 8-byte BLKmode slot); ours gets a 2-byte slot after the first result
    CellId id;
    if (old) {
        id = getZoneCell(g_sim, old);
        ((CellPortalGraph*)g_sim->renderer->cellGraph)->removeRenderable(this, &id);
    }
    if (cell) {
        id = getZoneCell(g_sim, cell);
        ((CellPortalGraph*)g_sim->renderer->cellGraph)->addRenderable(this, &id);
    }
}

// 0x8014A768
RenderableThing::~RenderableThing()
{
    setZone(0);
}

// 0x8014A850
// Its cell's id (g_noCell without one)
CellId getThingCell(Thing* thing)
{
    if (thing->mZone) {
        return getZoneCell(g_sim, thing->mZone);
    }
    return g_noCell;
}

// 0x8014A8A4
int Thing::testSweep(const void* sweep, void* hit)
{
    return 0;
}

// 0x8014A8AC
int Thing::testBox(void* box, const Mat* matrices, unsigned long mask, void* hit)
{
    return 0;
}

// 0x8014A8B4
int Thing::testContact(int self, void* point, int mask, void* hit)
{
    return 0;
}

// 0x8014A8BC
Vec Thing::worldToLocal(const Vec& point) const
{
    return point;
}

// 0x8014A8DC
Vec Thing::localToWorld(const Vec& point) const
{
    return point;
}

// 0x8014A8FC
void Thing::setFlags(unsigned long flags)
{
    mFlags = flags;
}

// 0x8014A904
void Thing::getState(ThingState* out)
{
    out->mPos = mPosition;
    out->mRot = getRotation();
    out->unk20 = 0;
    out->mPlayerControl = 0;
}

// 0x8014A99C
// Empty (jackmain/game.cpp calls it with the things)
void updateThingTree(ThingTree* tree)
{
}

// 0x8014A9A0
void ThingTree::setDistances(float first, float second)
{
    unk64 = second;
    unk60 = first * first;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
