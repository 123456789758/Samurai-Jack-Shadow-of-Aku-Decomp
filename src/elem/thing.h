#ifndef ELEM_THING_H
#define ELEM_THING_H
// The file name is made up (the original's isn't known).
// A thing: a simulated object (elem/thing.cpp). It is a leaf of the sim's bounding box
// tree (0x00), a timer task (0x58, whose vtable pointer at 0x6C it shares) and the list of
// what refers to it (0x70; platformnode.cpp's references downcast from it), with a position
// and the cell it is in. Its name follows the sim's real things and playerThing (assert);
// the other names are made up.
#include "elem/bent/taskmanager.h"
#include "elem/bent/pad.h"
#include "elem/weakref.h"
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/bent/box.h"

struct LevelCell;

// What getState gives (the camera reads its target's)
struct ThingState {
    /* 0x00 */ Vec mPos;  // a character's head
    /* 0x0C */ Quat mRot;
    /* 0x1C */ int mPlayerControl;  // the player has control (not walked, on a path or busy): the
                                    // camera may be turned
    /* 0x20 */ int unk20;
};

// Its first 0x58 bytes have the layout of a leaf of the sim's bounding box tree
// (BoxTreeLeaf, elem/bent/boxtree.h: a node and the node joining it to the tree), whose
// constructors build each box (a call of makeEmpty) and clear the parent and tree pointers.
// The tree's classes are 8-aligned (a long long key), which would move every field after this
// base; the original's offsets show a 4-aligned base. Still, every sim object the original
// allocates has a size that is a multiple of 8 (0x98, 0xC8, 0x140, ...), so some member it has
// is probably 8-aligned; derived classes that come out 4 bytes short get a trailing char[4].
struct ThingLeafNode {
    ThingLeafNode() : mParent(0), mTree(0) {}

    /* 0x00 */ AABox mBounds;
    /* 0x18 */ unsigned long mKey[2];
    /* 0x20 */ void* mParent;
    /* 0x24 */ void* mTree;
};

struct ThingLeaf {
    /* 0x00 */ ThingLeafNode mLeaf;
    /* 0x28 */ ThingLeafNode mBranch;  // the node joining it to the tree
    /* 0x50 */ void* mChildren[2];
};

class Thing : public ThingLeaf, public Task, public ScopedRefList {
public:
    Thing();
    virtual ~Thing();
    virtual void update();
    virtual void zoneChanged(LevelCell* old, LevelCell* cell);
    virtual int asCritter();  // a character returns itself (jackmain/aicombat.cpp)
    virtual Vec worldToLocal(const Vec& point) const;
    virtual Vec localToWorld(const Vec& point) const;
    virtual Vec getCenter() const;  // of its bounds
    virtual Quat getRotation() const;
    virtual Vec getVelocity() const;
    virtual Vec getPointVelocity(const Vec& point) const;  // of a world point on it
    virtual int getTarget();  // what a camera looks at (game/camera.h)
    virtual float getRadius();  // elem/mud/cellportalgraph.cpp
    virtual int isPlatform();
    virtual int testSweep(const void* sweep, void* hit);  // a moving sphere against it
    virtual int testContact(int self, void* point, int mask, void* hit);  // a point in it
    virtual int testBox(void* box, const Mat* matrices, unsigned long mask, void* hit);
    virtual int getDebugInfo(void* out);  // what to show about it under the camera (jackmain/game.cpp)
    virtual void getState(struct ThingState* out);
    virtual void handleMessage(const void* message);  // contacts, hits (jackmain)
    virtual void queueDelete();  // queues it for deletion at the end of the frame

    void setFlags(unsigned long flags);
    void setZone(LevelCell* zone);

    // (0x00 ThingLeaf; 0x58 Task, its vtable at 0x6C; 0x70 ScopedRefList)
    /* 0x74 */ int unk74;
    /* 0x78 */ LevelCell* mZone;  // the cell it is in
    /* 0x7C */ Vec mPosition;
    /* 0x88 */ unsigned long mFlags;  // 0x4000000 initially, 0x10000000 the player passes through
                                      // platforms, 0x20000000 a moving platform
    /* 0x8C */ unsigned short mFlags2;
    /* 0x8E */ char unk8E[0x2];
};

// Sets some of the flags at 0x8C. Not a member: this file's vtable would emit it.
inline void addFlags2(Thing* thing, unsigned long flags)
{
    thing->mFlags2 |= flags;
}

#endif
