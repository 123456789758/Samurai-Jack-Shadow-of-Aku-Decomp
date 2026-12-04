#ifndef ELEM_BENT_STAGED_H
#define ELEM_BENT_STAGED_H
// The file name is made up (the original's isn't known).
// Objects that are brought up in stages (elem/bent/staged.cpp): a request raises the
// wanted state, and the object then advances one state at a time while its listeners (and the
// global ones) agree. The pool blocks of packablepool.h are such objects.
#include "elem/bent/circular.h"

class StagedObject;

// Iterator over a circular list
class ListIterator {
public:
    ListIterator() {}
    ListIterator(CircularNode* node) : mNode(node) {}
    ListIterator(const ListIterator& other) : mNode(other.mNode) {}
    bool operator!=(const ListIterator& other) const { return mNode != other.mNode; }
    bool operator==(const ListIterator& other) const { return mNode == other.mNode; }
    ListIterator& operator++()
    {
        mNode = mNode->next;
        return *this;
    }
    ListIterator& operator--()
    {
        mNode = mNode->prev;
        return *this;
    }
    CircularNode& operator*() const { return *mNode; }

    /* 0x00 */ CircularNode* mNode;
};

// A list head
class ListHead : public CircularNode {
public:
    ListIterator begin() { return ListIterator(next); }
    ListIterator end() { return ListIterator(this); }
    void pushBack(CircularNode* node) { moveToBack(this, node); }
};

enum StageState {
    STAGE_RELEASED,
    STAGE_REQUESTED,
    STAGE_PREPARED,
    STAGE_READY
};

// Gets told about state changes; the can* calls return 0 to hold an object in its state
class StageListener : public CircularNode {
public:
    virtual void onReleased(StagedObject* obj);
    virtual int canPrepare(StagedObject* obj);  // may it enter STAGE_PREPARED?
    virtual int canBeReady(StagedObject* obj);  // may it enter STAGE_READY?
    virtual void onReady(StagedObject* obj);
    // 0x8018C4F8
    virtual ~StageListener() {}

    /* 0x08 vtable */
};

// A list node that knows its owner
class OwnerNode : public CircularNode {
public:
    OwnerNode(StagedObject* owner) : mOwner(owner) {}
    StagedObject* getOwner() const { return mOwner; }

    /* 0x08 */ StagedObject* mOwner;
};

class StagedObject {
public:
    StagedObject(void* data, int size);
    ~StagedObject();
    void release();
    int request(int level);  // 0 to 2 (levelToState); 1 once it is ready
    void advance();
    void setData(void* data, int size);
    bool isReady() const { return mState == STAGE_READY; }
    void* getData() const { return mData; }
    int getSize() const { return mSize; }

    /* 0x00 */ int mState;  // a StageState
    /* 0x04 */ int mPreparedFrame;  // it becomes ready a frame after the listeners allow it
    /* 0x08 */ void* mData;
    /* 0x0C */ int mSize;
    /* 0x10 */ ListHead mListeners;
    /* 0x18 */ OwnerNode mPendingLink;  // in the list of objects still advancing
};

void addGlobalStageListener(StageListener* listener);

#endif
