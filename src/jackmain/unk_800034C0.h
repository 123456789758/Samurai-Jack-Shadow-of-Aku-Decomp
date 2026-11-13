#ifndef JACKMAIN_UNK_800034C0_H
#define JACKMAIN_UNK_800034C0_H
// The player's interaction task (jackmain/unk_800034C0.cpp) and the messages it sends to the
// object it picked. All names are placeholders (see CLAUDE.md).
#include "elem/unk_80149CAC.h"
#include "elem/unk_801960B8_list.h"
#include "elem/mud/sim.h"

class Class_80039DD0;

// A button message
struct Struct_800034C0_Msg0 {
    Struct_800034C0_Msg0(Class_80149CAC* from, float button, int changed)
    {
        unk0 = 0;
        unk4 = from;
        unk8 = button;
        unkC = changed;
    }

    int unk0;  // 0
    Class_80149CAC* unk4;  // from
    float unk8;  // button
    int unkC;  // changed
};

// A stick message
struct Struct_800034C0_Msg1 {
    Struct_800034C0_Msg1(Class_80149CAC* from, float x, float y, int c)
    {
        unk0 = 1;
        unk4 = from;
        unk8 = x;
        unkC = y;
        unk10 = c;
    }

    int unk0;  // 1
    Class_80149CAC* unk4;  // from
    float unk8;  // x
    float unkC;  // y
    int unk10;
};

// A point for the sim (sim->unkDC->unk14)
struct Struct_802CABC0 {
    Vec unk0;
    int unkC;
};

class Class_800034C0 : public Class_80191558 {
public:
    Class_800034C0(Class_80142760* sim);
    virtual void fn_801916B8();  // fn_80003E38

    void fn_80004BB4(Class_80149CAC* player) { unk24 = player; }
    void fn_80004BBC(int on) { unk1C = on; }
    void fn_80004BC4() { unk18 = 1; }
    void fn_80004BD0(float button)
    {
        Struct_800034C0_Msg0 m(unk24, button, (button != 0.0f) != (unk30 != 0.0f));
        unk28.fn_801960B8_inline2()->fn_8014A464(&m);
    }
    void fn_80004C60(float x, float y, int c)
    {
        Struct_800034C0_Msg1 m(unk24, x, y, c);
        unk28.fn_801960B8_inline2()->fn_8014A464(&m);
    }
    void fn_80004CCC(const Vec* p)
    {
        if (p) {
            static Struct_802CABC0 lbl_802CABC0;
            lbl_802CABC0.unk0 = *p;
            lbl_802CABC0.unkC = 0;
            unk20->unkDC->unk14 = (int)&lbl_802CABC0;
        } else {
            unk20->unkDC->unk14 = 0;
        }
    }

    int fn_80003578(const Class_80039DD0& box, float* out);  // in front of the player
    int fn_80003B8C();  // picks the target

    int unk18;  // state
    int unk1C;  // enabled
    Class_80142760* unk20;  // sim
    Class_80149CAC* unk24;  // player
    Class_801960B8_Ref<Class_80149CAC> unk28;  // target
    float unk30;  // the previous button
    float unk34;  // the previous stick
    float unk38;
};

extern Class_800034C0* lbl_803BFCD0;  // the player's (jackmain/unk_8008B878.cpp)

#endif
