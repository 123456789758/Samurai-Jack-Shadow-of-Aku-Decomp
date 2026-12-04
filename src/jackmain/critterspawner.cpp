#line 2 "c:/ad/jack/src/jackmain/critterspawner.cpp"
// The file name is made up (the original's isn't known).
// The sleeping characters: characters far from the camera are kept as records in a box tree (the
// sim's character spawner, g_sim->unkFC), with their parent if they stand on something that moves;
// every five frames the ones the camera has come close to are woken. The names are made up.
// NON-MATCHING: 7 of 17 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include "elem/bent/circular.h"
#include "elem/bent/boxtree.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/scratch.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/cell.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/cell.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "game/camera.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/vecops.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

// A sleeping character
class SleepingCritter : public BoxTreeLeaf {
public:
    SleepingCritter();
    void followParent();  // follows its parent
    int isSeen();   // whether the camera sees it
    void insertIntoTree();  // puts its box in the tree

    /* 0x58 */ CircularNode mSpawnerLink;  // in the spawner's list
    /* 0x60 */ Species* mSpecies;
    /* 0x64 */ WeakRef<RefList> mSpawner;  // what makes it
    /* 0x6C */ int mIndex;  // its number there
    /* 0x70 */ WeakRef<Thing> mGround;  // what it stands on
    /* 0x78 */ Vec mPos;
    /* 0x84 */ Vec mLocalPos;  // position on what it stands on
    /* 0x90 */ Quat mRot;
    /* 0xA0 */ LevelCell* mCell;
    /* 0xA4 */ int unkA4;
};

// The spawner
class CritterSpawner : public Task, public CritterRespawner {
public:
    CritterSpawner();
    virtual ~CritterSpawner();
    virtual void update();
    virtual void fn_v00(const CritterDesc* desc);  // puts a character to sleep
    virtual int fn_v01(Critter* c);  // whether a character can sleep
    virtual int fn_v02(const CritterDesc* desc);  // whether a new character sleeps

    /* 0x1C */ CircularNode mSleeping;  // the sleeping characters
    /* 0x24 */ int unk24;
    /* 0x28 */ BoxTree mBoxes;  // and their boxes
};

static inline SleepingCritter* recordOf(CircularNode* node)  // the record of a list node
{
    return (SleepingCritter*)((char*)node - 0x58);
}

// 0x800CD2F4
void SleepingCritter::insertIntoTree()
{
    // NON-MATCHING: the original also keeps v's address in a register for the += (and stores v's
    // x, z, y); same shape as the camera bounds in game/camera.cpp
    AABox box(mPos, mPos);
    float radius = mSpecies->mFarClip;
    Vec extent(radius, radius, radius);
    box.grow(extent);
    setBounds(box);
}

// 0x800CC354
void SleepingCritter::followParent()
{
    // NON-MATCHING: 52 of 104 instructions differ (ours has 5 fewer), starting before the call to
    // BoxTreeLeaf::setBounds.
    if (!mGround.operator->()) {
        return;
    }
    const Vec& pos = mGround->localToWorld(mLocalPos);
    if (pos != mPos) {
        LevelCell* cell = mCell ? mCell->traceCell(mPos, pos) : 0;
        mPos = pos;
        mCell = cell;
        insertIntoTree();
    }
}

// 0x800CC4F4
CritterSpawner::CritterSpawner() : Task(g_sim->scheduler, 0)
{
    mFrame = mManager->mFrame + 5;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x800CC594
CritterSpawner::~CritterSpawner()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 46 of 83 instructions differ
    // (ours has 6 fewer), starting before the call to unlinkNode.
    CircularNode* node = mSleeping.next;
    while (node != &mSleeping) {
        CircularNode* next = node->next;
        unlinkNode(node);
        delete recordOf(node);
        node = next;
    }
}

// 0x800CC6E0
int SleepingCritter::isSeen()
{
    // NON-MATCHING: 13 of 65 instructions differ (ours has 1 fewer), starting before the call to
    // isBoxVisible.
    if (mCell && ((CellPortalGraph*)g_sim->renderer->cellGraph)->mFrame != mCell->mReadyFrame) {
        return 0;
    }
    AABox box(mPos, mPos);
    float radius = mSpecies->mBoundRadius;
    Vec extent(radius, radius, radius);
    box.grow(extent);
    return isBoxVisible((const PlaneSet*)&g_sim->mClipPlanes, (const Box*)&box);
}

// 0x800CC7E4
void CritterSpawner::update()
{
    // NON-MATCHING
    for (CircularIterator it(mSleeping.next); it != CircularIterator(&mSleeping); ++it) {
        recordOf(it.mNode)->followParent();
    }
    if (g_sim->playerThing) {
        Vec eye = ((Camera*)g_sim->cameraStack->top())->getEye();
        ScratchVector<SleepingCritter*> found(0);
        if (findLeavesInBox(mBoxes, AABox(eye, eye), found))
        for (SleepingCritter** it = found.begin();
             it != found.begin() + found.size(); it++) {
            SleepingCritter* record = *it;
            const Vec& pos = record->mPos;
            float deltaX = eye.mX - pos.mX;
            float deltaY = eye.mY - pos.mY;
            float deltaZ = eye.mZ - pos.mZ;
            float distSq = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
            float far = record->mSpecies->mFarClip;
            if (distSq > far * far) {
                continue;
            }
            float near = record->mSpecies->mAwakeDistance;
            if (!(distSq <= near * near) && !record->isSeen()) {
                continue;
            }
            CritterDesc desc;
            desc.mSpecies = record->mSpecies;
            desc.mPosition = record->mPos;
            desc.mRotation = record->mRot;
            desc.mCell = record->mCell;
            desc.mOwner = (RefList*)record->mSpawner.mList;
            desc.mOwnerIndex = record->mIndex;
            mBoxes.removeLeaf(record);
            unlinkNode(&record->mSpawnerLink);
            delete record;
        }
    }
    mFrame = mManager->mFrame + 5;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x800CCC1C
void CritterSpawner::fn_v00(const CritterDesc* desc)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 66 of 218 instructions differ
    // (ours has 11 fewer), starting before the call to __builtin_new.
    SleepingCritter* record = new SleepingCritter;
    record->mSpecies = desc->mSpecies;
    record->mSpawner.attach(desc->mOwner);
    record->mIndex = desc->mOwnerIndex;
    record->mPos = desc->mPosition;
    if (desc->mGround && desc->mGround->isPlatform()) {
        record->mGround = desc->mGround;
        record->mLocalPos = record->mGround->worldToLocal(record->mPos);
    } else {
        record->mGround = 0;
        record->mLocalPos = record->mPos;
    }
    record->mRot = desc->mRotation;
    record->mCell = (LevelCell*)desc->mCell;
    record->insertIntoTree();
    moveToBack(&mSleeping, &record->mSpawnerLink);
    mBoxes.insertLeaf(record);
}

// 0x800CD280
SleepingCritter::SleepingCritter()
{
}

// 0x800CD3C0
CritterRespawner* getCritterRespawner()  // makes the spawner
{
    // NON-MATCHING: largely different code; the original calls __14Class_800CC4F4 where ours
    // inlines it; ours calls __14Class_8017D3F8, __14Class_80191558P14Class_80192DE8i where the
    // original inlines it; the original's stack frame is 0x8 bytes smaller; 44 of 46 instructions
    // differ (ours has 31 more), starting before the call to __builtin_new.
    return new CritterSpawner;
}

// 0x800CD3FC
void deleteSpawner(CritterRespawner* critterRespawner)  // deletes it
{
    delete static_cast<CritterSpawner*>(critterRespawner);
}

// 0x800CD464
int CritterSpawner::fn_v01(Critter* critter)
{
    return critter->mSpecies->mAwakeDistance != 0.0f;
}

// 0x800CD488
int CritterSpawner::fn_v02(const CritterDesc* desc)
{
    if (!desc->mNoEffects) {
        return 0;
    }
    return desc->mSpecies->mAwakeDistance != 0.0f;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEDB4 = 0;
int lbl_803BEDB8 = 0;
int lbl_803BEDBC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
