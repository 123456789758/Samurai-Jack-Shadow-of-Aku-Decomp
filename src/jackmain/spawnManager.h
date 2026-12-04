#ifndef JACKMAIN_SPAWNMANAGER_H
#define JACKMAIN_SPAWNMANAGER_H
// The spawn manager (jackmain/spawnManager.cpp, lbl_803BEDE0): characters waiting to be made, and
// the ones it made, both sorted by their distance to the player. All names are placeholders (see
// CLAUDE.md).
#include <vector>
#include "elem/bent/unk_80190F58.h"
#include "elem/unk_801960B8_list.h"
#include "jackmain/unk_80065CA8.h"

// A reference to a character that can be copied (the copy is linked in too)
class Class_800CD5D4_Ref : public WeakRef<Class_800683D4> {
public:
    Class_800CD5D4_Ref(Class_800683D4* c) : WeakRef<Class_800683D4>(c) {}
    Class_800CD5D4_Ref(const Class_800CD5D4_Ref& r)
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
    Class_800CD5D4_Ref& operator=(const Class_800CD5D4_Ref& r)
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
    operator Class_800683D4*() const { return get(); }
};

class Class_800CD5D4 : public Task {
public:
    Class_800CD5D4();
    virtual ~Class_800CD5D4();
    virtual void update();  // makes the queued characters that are near enough
    void fn_800CD92C();  // forgets everything
    void fn_800CD9F8(const Struct_8006C170* d);  // queues a character
    void fn_800CDE4C(Class_800683D4* deadCritter);  // a character it made is gone
    Class_800683D4* fn_800CE00C();  // makes the nearest queued character
    void fn_800D1218();  // sorts the queue
    void fn_800D1248();  // sorts the characters

    std::vector<Class_800CD5D4_Ref> unk18;  // the characters it made, nearest first
    std::vector<Struct_8006C170> unk28;  // the queue, nearest first
    int unk38;  // how many characters it made
    Class_800683D4* unk3C;  // the farthest of them
    Struct_8006C170* unk40;  // the nearest queued one
};

extern Class_800CD5D4* lbl_803BEDE0;

#endif
