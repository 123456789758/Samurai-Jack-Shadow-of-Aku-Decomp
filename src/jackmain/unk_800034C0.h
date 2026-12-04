#ifndef JACKMAIN_UNK_800034C0_H
#define JACKMAIN_UNK_800034C0_H
// The player's interaction task (jackmain/unk_800034C0.cpp) and the messages it sends to the
// object it picked. All names are placeholders (see CLAUDE.md).
#include "elem/unk_80149CAC.h"
#include "elem/unk_801960B8_list.h"
#include "elem/mud/sim.h"

class AABox;

// A button message
struct Struct_800034C0_Msg0 {
    Struct_800034C0_Msg0(Thing* from, float button, int changed)
    {
        unk0 = 0;
        unk4 = from;
        unk8 = button;
        unkC = changed;
    }

    int unk0;  // 0
    Thing* unk4;  // from
    float unk8;  // button
    int unkC;  // changed
};

// A stick message
struct Struct_800034C0_Msg1 {
    Struct_800034C0_Msg1(Thing* from, float x, float y, int c)
    {
        unk0 = 1;
        unk4 = from;
        unk8 = x;
        unkC = y;
        unk10 = c;
    }

    int unk0;  // 1
    Thing* unk4;  // from
    float unk8;  // x
    float unkC;  // y
    int unk10;
};

// A point for the sim (sim->unkDC->unk14)
struct Struct_802CABC0 {
    Vec unk0;
    int unkC;
};

class Class_800034C0 : public Task {
public:
    Class_800034C0(Sim* sim);
    virtual void update();  // fn_80003E38

    // ordinary functions, defined before the update so that it inlines them
    void fn_80004BB4(Thing* player);
    void fn_80004BBC(int on);
    void fn_80004BC4();
    void fn_80004BD0(float button);
    void fn_80004C60(float x, float y, int c);
    void fn_80004CCC(const Vec* p);

    int fn_80003578(const AABox& box, float* out);  // in front of the player
    int fn_80003B8C();  // picks the target

    int unk18;  // state
    int unk1C;  // enabled
    Sim* unk20;  // sim
    Thing* unk24;  // player
    WeakRef<Thing> unk28;  // target
    float unk30;  // the previous button
    float unk34;  // the previous stick
    float unk38;
};

extern Class_800034C0* lbl_803BFCD0;  // the player's (jackmain/unk_8008B878.cpp)

#endif
