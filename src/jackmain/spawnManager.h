#ifndef JACKMAIN_SPAWNMANAGER_H
#define JACKMAIN_SPAWNMANAGER_H
// The file name is made up (the original's isn't known).
// The spawn manager (jackmain/spawnManager.cpp, g_spawnManager): characters waiting to be made, and
// the ones it made, both sorted by their distance to the player. The names are made up; the
// functions whose purpose is unknown keep their address names.
#include <vector>
#include "elem/bent/taskmanager.h"
#include "elem/weakref.h"
#include "jackmain/critter.h"

// A reference to a character that can be copied (the copy is linked in too)
class CritterRef : public WeakRef<Critter> {
public:
    CritterRef(Critter* critter) : WeakRef<Critter>(critter) {}
    CritterRef(const CritterRef& r)
    {
        if (r.mList) {
            mList = r.mList;
            mNext = r.mList->mFirst;
            r.mList->mFirst = this;
        } else {
            mNext = 0;
            mList = 0;
        }
    }
    CritterRef& operator=(const CritterRef& r)
    {
        RefList* list = r.get();
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
        return *this;
    }
    operator Critter*() const { return get(); }
};

class SpawnManager : public Task {
public:
    SpawnManager();
    virtual ~SpawnManager();
    virtual void update();  // makes the queued characters that are near enough
    void forgetAll();  // forgets everything
    void queue(const CritterDesc* desc);  // queues a character
    void critterGone(Critter* deadCritter);  // a character it made is gone
    Critter* fn_800CE00C();  // makes the nearest queued character
    void sortQueue();
    void sortMade();  // sorts the characters

    /* 0x18 */ std::vector<CritterRef> mMade;  // the characters it made, nearest first
    /* 0x28 */ std::vector<CritterDesc> mQueue;  // nearest first
    /* 0x38 */ int mMadeCount;  // how many characters it made
    /* 0x3C */ Critter* mFarthest;  // the farthest of them
    /* 0x40 */ CritterDesc* mNearestQueued;  // the nearest queued one
};

extern SpawnManager* g_spawnManager;

#endif
