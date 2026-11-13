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
class Class_800CD5D4_Ref : public Class_801960B8_Ref<Class_800683D4> {
public:
    Class_800CD5D4_Ref(Class_800683D4* c) : Class_801960B8_Ref<Class_800683D4>(c) {}
    Class_800CD5D4_Ref(const Class_800CD5D4_Ref& r)
    {
        if (r.unk0) {
            unk0 = r.unk0;
            unk4 = r.unk0->unk0;
            r.unk0->unk0 = this;
        } else {
            unk4 = 0;
            unk0 = 0;
        }
    }
    Class_800CD5D4_Ref& operator=(const Class_800CD5D4_Ref& r)
    {
        Class_801960B8* list = r.fn_801960B8_inline2();
        if (unk0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
        if (list) {
            unk0 = list;
            unk4 = list->unk0;
            list->unk0 = this;
        } else {
            unk0 = 0;
            unk4 = 0;
        }
        return *this;
    }
    operator Class_800683D4*() const { return fn_801960B8_inline2(); }
};

class Class_800CD5D4 : public Class_80191558 {
public:
    Class_800CD5D4();
    virtual ~Class_800CD5D4();
    virtual void fn_801916B8();  // makes the queued characters that are near enough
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
