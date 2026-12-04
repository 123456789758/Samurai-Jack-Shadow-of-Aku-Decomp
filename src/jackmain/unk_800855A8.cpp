#line 2 "c:/ad/jack/src/jackmain/unk_800855A8.cpp"
// The player's damage table: named amounts ("damage10", "damage25knockdown", ...) worked out from
// the player species' health, and hitting the player with one of them by name.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdlib.h>
#include <hash_map>
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/game.h"
#include "jackmain/vecops.h"

#include "elem/bent/unk_80193B24.h"
#include "elem/unk_basicstring.h"

typedef std::hash_map<const char*, int, CStringHash, CStringEqual> Map_800855A8;

// A message with only a type and a sender (0x2A: knocked down)
struct Struct_80085C40_Msg {
    Struct_80085C40_Msg(int type, Class_800683D4* from)
    {
        unk0 = type;
        unk4 = from;
    }

    int unk0;
    Class_800683D4* unk4;
};

// A hit message (type 3)
struct Struct_80085C40_Hit {
    Struct_80085C40_Hit(Class_800683D4* from, const Vec& p, float amount, int kind, int a, int b)
    {
        unk4 = from;
        unk8.mX = p.mX;
        unk8.mY = p.mY;
        unk8.mZ = p.mZ;
        unk14 = amount;
        unk18 = kind;
        unk1C = a;
        unk20 = b;
        unk0 = 3;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    float unk14;
    int unk18;
    int unk1C;
    int unk20;
};

// A knockback message (type 0x29)
struct Struct_80085C40_Push {
    Struct_80085C40_Push(Class_800683D4* from, const Vec& v, int damage) : unk0(0x29), unk4(from), unk8(v), unk14(damage), unk18(v)
    {
        
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
    int unk14;
    Vec unk18;
};

class Class_800855A8 {
public:
    Class_800855A8();
    void fn_80085C40(const char* name);  // hits the player with a named amount
    static Class_800855A8* fn_80086A40();  // the table

    Map_800855A8 unk0;
};

static Class_800855A8* lbl_803BE7BC = 0;

Class_800855A8::Class_800855A8() : unk0(100)
{
    int health = fn_8006C2DC(lbl_802D06FC.unk4)->unk198;
    unk0["damage"] = health / 10;
    unk0["damage10"] = health / 10;
    unk0["damage25"] = health / 4;
    unk0["damage50"] = health / 2;
    unk0["damage10knockdown"] = -health / 10;
    unk0["damage25knockdown"] = -health / 4;
    unk0["damage50knockdown"] = -health / 2;
}

void Class_800855A8::fn_80085C40(const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes smaller; 130 of 232 instructions
    // differ (ours has 2 more), starting before the call to strlen.
    if (name && strlen(name) && unk0.find(name) != unk0.end()) {
        int damage = unk0[name];
        Class_800683D4* player = (Class_800683D4*)g_sim->playerCritter;
        if ((unsigned int)(player->unk18C - 0xE6) > 3) {
        player->handleMessage(tempPtr(Struct_80085C40_Msg(0x2A, 0)));
        Vec p = player->mPosition + player->getVelocity();
        player->handleMessage(tempPtr(Struct_80085C40_Hit(0, p, 4.0f, abs(damage), 0x10, 0)));
    }
        if (damage < 0) {
        Quat q = player->getRotation();
        Vec f = q.getYAxis();
        Vec v = -f * 1000.0f;
        v.mZ = fastSqrt(0.0f);
        player->handleMessage(tempPtr(Struct_80085C40_Push(player, v, 0)));
    }
    }
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

Class_800855A8* Class_800855A8::fn_80086A40()
{
    if (!lbl_803BE7BC) {
        lbl_803BE7BC = new Class_800855A8();
    }
    return lbl_803BE7BC;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE7C0 = 0;
int lbl_803BE7C4 = 0;
int lbl_803BE7C8 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
