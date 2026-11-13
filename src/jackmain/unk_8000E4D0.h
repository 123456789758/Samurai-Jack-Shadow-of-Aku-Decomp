#ifndef JACKMAIN_UNK_8000E4D0_H
#define JACKMAIN_UNK_8000E4D0_H
// What the behaviour files share: the hit and knockback messages, timers, paths and the player.
// (jackmain/unk_80006514.cpp and jackmain/unk_8000E52C.cpp still have their own copies.) All
// names are placeholders (see CLAUDE.md).
#include "elem/mud/sim.h"
#include "jackmain/unk_8003F26C.h"
#include "jackmain/unk_800C1388.h"

extern "C" long long OSGetTime(void);

// A timer (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was set
    void fn_80193504_inline() { unk0 = OSGetTime(); }

    long long unk0;
};

// A path
class Class_800ECCE8 {
public:
    virtual int fn_v00();  // points
    virtual Vec fn_v01(int i);
};

Class_800ECCE8* fn_800ECCE8(const char* name);  // a path

// A hit message (type 3)
struct Struct_80006514_Msg {
    Struct_80006514_Msg(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
    {
        unk0 = 3;
        unk4 = from;
        unk8 = p;
        unk14 = amount;
        unk18 = kind;
        unk1C = a;
        unk20 = b;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    float unk14;  // damage
    int unk18;
    int unk1C;
    int unk20;
};

// A knockback message (type 0x29)
struct Struct_8000E52C_Push {
    Struct_8000E52C_Push(Class_800683D4* from, const Vec& v, int damage)
    {
        unk0 = 0x29;
        unk4 = from;
        unk8 = v;
        unk14 = damage;
        unk18 = v;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    int unk14;
    Vec unk18;
};

// A message with only a type and a sender (0x2A: knocked down)
struct Struct_8000E4D0_Msg {
    Struct_8000E4D0_Msg(int type, Class_800683D4* from)
    {
        unk0 = type;
        unk4 = from;
    }

    int unk0;
    Class_800683D4* unk4;
};

static inline Class_800683D4* fn_8000E4D0_inline()  // the player
{
    return (Class_800683D4*)lbl_803C020C->playerCritter;
}

#endif
