#ifndef JACKMAIN_UNK_800BF41C_H
#define JACKMAIN_UNK_800BF41C_H
#pragma interface
// A task that keeps a value and a reference to a character, and the call of a powerup type's
// behaviour by name; jackmain/unk_800BF41C.cpp implements it (emits its inline members and vtable).
// All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/sim.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_800BF880.h"


class Class_800BF760 : public Class_80191558 {
public:
    void* fn_800BF704() const { return unk18; }
    static int fn_800BF70C(const char* name, void* arg)  // runs a powerup type's behaviour
    {
        Struct_800BFB80* e = fn_800C1258(name);
        if (e && e->unk14) {
            return e->unk14(e, arg);
        }
        return 0;
    }
    // NON-MATCHING: first draft (the original schedules the reference's address earlier)
    Class_800BF760(void* a, Class_800683D4* c) : Class_80191558(lbl_803C020C->scheduler, 5), unk18(a), unk1C(c) {}
    virtual ~Class_800BF760() {}
    virtual void fn_801916B8() {}

    void* unk18;
    Class_801960B8_Ref<Class_800683D4> unk1C;
};

#endif
