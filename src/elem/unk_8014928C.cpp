#line 2 "c:/ad/jack/src/elem/unk_8014928C.cpp"
// Things (simulated objects, elem/unk_80149CAC.h): a leaf of the sim's bounding box tree with a
// timer task, a position and the cell it is in, and default virtual functions for the collision
// queries. Also the queries over the tree (box, sphere, sweep, contacts), the sim's tree and a
// thing that is drawn.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include "elem/unk_80149CAC.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_80149624.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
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

// What getState gives
struct ThingState {
    /* 0x00 */ Vec unk0;  // position
    /* 0x0C */ Quat unkC;  // rotation
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

// A sweep (for testSweep; elem/mud/platform.h has a copy)
struct Sweep {
    /* 0x00 */ Thing* mMover;
    /* 0x04 */ float unk4;
    /* 0x08 */ float mRadius;
    /* 0x0C */ float mHeight;
    /* 0x10 */ float mHeightRatio;  // height / radius
    /* 0x14 */ float mRadiusRatio;  // radius / height
    /* 0x18 */ unsigned long mMask;  // what it collides with
    /* 0x1C */ Vec mFrom;
    /* 0x28 */ Vec mTo;
    /* 0x34 */ Vec mScaledFrom;  // from, scaled to a sphere
    /* 0x40 */ Vec mScaledTo;  // to, scaled
};


// A contact
struct ContactSurface {
    ContactSurface() : mFlags(0x8000), mPush(0.0f, 0.0f, 0.0f), mName(0) {}

    /* 0x00 */ unsigned long mFlags;
    /* 0x04 */ Vec mPush;
    /* 0x10 */ int mName;
};

struct ContactHit {
    /* 0x00 */ char unk0[0x18];
    /* 0x18 */ float mDepth;
    /* 0x1C */ char unk1C[0x4];
    /* 0x20 */ ContactSurface mSurface;
};

struct ContactMessage {
    ContactMessage(int type, Thing* from, const Vec& point, ContactSurface* surface)
        : mType(type), mFrom(from), mPoint(point), mSurface(surface)
    {
    }

    /* 0x00 */ int mType;  // the message type (2)
    /* 0x04 */ Thing* mFrom;
    /* 0x08 */ Vec mPoint;
    /* 0x14 */ ContactSurface* mSurface;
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

unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 32 of 98 instructions differ
    // (ours has 6 fewer), starting before the call to ScratchBlock::resizeBytes.
    AABox box(Vec(p.mX - r, p.mY - r, p.mZ - r), Vec(p.mX + r, p.mY + r, p.mZ + r));
    return findLeavesInBox(*tree, box, out);
}

int fn_80149EE0(float radius, float height, BoxTree* tree, const Vec& from, const Vec& to);  // a capsule query (always 0)

int fn_80149624(BoxTree* tree, Thing* self, const Vec& from, const Vec& to, float t,
                float r, float h, unsigned long mask, SweepHit* hit)
{
    BoxTreeLeafVector found(0);
    AABox box;
    OrientedBox cap;
    PSMTX44Identity(cap.mTransform.mValues);
    Sweep s;
    SweepHit h2;
    int kind = fn_80149EE0(r, h, tree, from, to);
    if (!kind) {
        box.fn_8017EA60(from);
        box.fn_8017EA60(to);
        box.grow(Vec(r, r, h));
        findThingsInBox(tree, box, found);
        h2.unk34 = kind;  // what the query used: the box
        h2.unk38 = (int)&box;
    } else {
        OrientedBox q;
        q.fn_8017F14C(from, to, r, h);
        cap = q;
        findThingsInOrientedBox(tree, cap, found);
        h2.unk34 = 1;  // or the capsule
        h2.unk38 = (int)&cap;
    }
    if (!found.size()) {
        return 0;
    }
    s.mMover = self;
    s.unk4 = t;
    s.mFrom = from;
    s.mTo = to;
    s.mRadius = r;
    s.mHeight = h;
    if (r == 0.0f || h == 0.0f) {
        s.mHeightRatio = 1.0f;
        s.mRadiusRatio = 1.0f;
    } else {
        s.mHeightRatio = h / r;
        s.mRadiusRatio = r / h;
    }
    float best = 1.0f;
    s.mMask = mask;
    s.mScaledFrom.mX = from.mX;
    s.mScaledFrom.mY = from.mY;
    s.mScaledFrom.mZ = from.mZ * s.mRadiusRatio;
    s.mScaledTo.mX = to.mX;
    s.mScaledTo.mY = to.mY;
    s.mScaledTo.mZ = to.mZ * s.mRadiusRatio;
    int ret = 0;
    for (unsigned long i = 0; i < found.size(); i++) {
        Thing* o = (Thing*)found[i];
        if (o != self && o->testSweep(&s, &h2) && h2.mTime <= best) {
            *hit = h2;
            ret = 1;
            best = h2.mTime;
            hit->mThing = o;
        }
    }
    return ret;
}

void fn_80149A1C(BoxTree* tree, const Vec& p, Thing* self, ContactSurface* out, float* depth,
                 int notify)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; 24 of 164 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80191A44Ul.
    *out = ContactSurface();
    float d = -50.0f;
    BoxTreeLeafVector found(0);
    AABox box(p, p);
    findThingsInBox(tree, box, found);
    for (unsigned long i = 0; i < found.size(); i++) {
        Thing* o = (Thing*)found[i];
        if (o != self) {
            ContactHit h;
            if (o->testContact((int)self, (void*)&p, 0x20, &h)) {
                if (notify) {
                    o->handleMessage(tempPtr(ContactMessage(2, self, p, &h.mSurface)));
                }
                out->mFlags |= h.mSurface.mFlags;
                out->mPush += h.mSurface.mPush;
                if (h.mSurface.mName) {
                    out->mName = h.mSurface.mName;
                }
                if ((h.mSurface.mFlags & 0x100) && h.mDepth > d) {
                    d = h.mDepth;
                }
            }
        }
    }
    if (depth) {
        *depth = d;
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

void Thing::fn_80149D58()
{
    // NON-MATCHING: 33 of 98 instructions differ (ours has 2 fewer), starting before the call to
    // find.
    std::vector<void*>& v = g_sim->objectsToDelete;
    void* p = this;
    if (std::find(v.begin(), v.end(), p) == v.end()) {
        v.push_back(this);
    }
}

// 0x80149EE0
// Whether the sweep should query the tree with a capsule instead of a box: never. The original
// stays in place among the large functions (its body must have been larger before optimization)
int fn_80149EE0(float radius, float height, BoxTree* tree, const Vec& from, const Vec& to)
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
int Thing::fn_8014A3D4(void* out)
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
    out->unk0 = mPosition;
    out->unkC = getRotation();
    out->unk20 = 0;
    out->unk1C = 0;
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
