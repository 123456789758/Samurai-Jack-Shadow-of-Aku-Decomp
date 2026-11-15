#line 2 "c:/ad/jack/src/jackmain/unk_8008A768.cpp"
// Jack's sword: its effect (in the hand or in the sheath), its trail and its element's effect
// (fire, crystal, ice, electric). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the unit's .data also holds about 45 KB of unreferenced vertex data after the trail
// table (8026252C-8026D7A8), not reproduced here.
#include <new>
#include <string.h>
#include "elem/bent/unk_80194800.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
Class_80192DE8* fn_80084FB4();  // the game's scheduler (jackmain/game.cpp)
extern unsigned short lbl_803C0364;  // a cell id

// The sword's element effects, by element (0: none)
const char* lbl_802623E4[5] = {
    "", "characters/jack3/fx/fx_sword_fire", "characters/jack3/fx/fx_sword_crystal",
    "characters/jack3/fx/fx_sword_ice", "characters/jack3/fx/fx_sword_electric",
};

// The trails, by element
const char* lbl_802623F8[5] = {
    "", "characters/jack3/fx/fx_swordtrail_fire", "characters/jack3/fx/fx_swordtrail_crystal",
    "characters/jack3/fx/fx_swordtrail_ice", "characters/jack3/fx/fx_swordtrail_electric",
};

// The trails without an element, by upgrade
const char* lbl_8026240C[8] = {
    "characters/jack3/fx/fx_swordtrail_upgrade_0a", "characters/jack3/fx/fx_swordtrail_upgrade_1a",
    "characters/jack3/fx/fx_swordtrail_upgrade_2a", "characters/jack3/fx/fx_swordtrail_upgrade_3a",
    "characters/jack3/fx/fx_swordtrail_upgrade_0b", "characters/jack3/fx/fx_swordtrail_upgrade_1b",
    "characters/jack3/fx/fx_swordtrail_upgrade_2b", "characters/jack3/fx/fx_swordtrail_upgrade_3b",
};

class Class_8008A768 : public Class_800FDA70, public Class_80191558 {
public:
    Class_8008A768(Class_800683D4* c);
    ~Class_8008A768();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_800FDA80(Class_80133938* r);
    virtual void fn_800FDA84(Class_80133938* r);
    virtual void fn_801916B8();
    void fn_8008AB6C();  // moves the sword's effect
    void fn_8008ACAC();  // shows the trail
    void fn_8008AF00();  // shows the element's effect
    void fn_8008B188();  // hides it
    void fn_8008B690(int element);
    void fn_8008B708();  // hides the trail
    void fn_8008B730();  // draws the sword
    void fn_8008B764();  // sheathes it

    Class_800FE1A0 unk20;  // the sword
    int unk2C;  // drawn
    Class_800FE1A0 unk30;  // the trail
    Class_800FE1A0 unk3C;  // the element's effect
    Class_801960B8_Ref<Class_800683D4> unk48;  // the character
    int unk50;  // element
    int unk54;  // upgrade
};

Class_8008A768::Class_8008A768(Class_800683D4* c)
    : Class_80191558(c->Class_80191558::unk8, 8), unk2C(0), unk48(c)
{
    // NON-MATCHING: first draft
    unk54 = 0;
    unk50 = 0;
    Struct_800FB90C id = fn_8014A850(unk48.operator->());
    Class_80107BB0_Vec4 cells;
    if (id.unk0 != 0xFFFF) {
        new (cells.unk8++) unsigned short(id.unk0);
    }
    unk20.fn_800FE22C("characters/jack3/fx/fx_sword", &cells, 8, this, 0,
                      unk48->Class_80191558::unk8, 8);
    fn_80191558_inline6();
}

void Class_8008A768::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    if (!unk48.operator->()) {
        return;
    }
    Struct_800FB90C id = fn_8014A850(unk48.operator->());
    Class_80107BB0_Vec4 cells;
    if (id.unk0 != 0xFFFF) {
        new (cells.unk8++) unsigned short(id.unk0);
    }
    out = cells;
}

void Class_8008A768::fn_801916B8()
{
    // NON-MATCHING: first draft (deferred here, not in the original)
    Struct_800FB90C id = fn_8014A850(unk48.operator->());
    if (id.unk0 == lbl_803C0364) {
        fn_80191558_inline6();
    } else {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
        fn_8008AB6C();
    }
}

void Class_8008A768::fn_8008AB6C()
{
    // NON-MATCHING: first draft
    if (!unk48.operator->()) {
        return;
    }
    int bone = unk48->fn_800FDAD4(unk2C ? "m_gun" : "sheath_sword");
    Struct_800FDADC b;
    unk48->fn_800FDADC(bone, &b);
    Mat m;
    unk48->fn_800FDAEC(m);
    PSMTX44Concat(&b.unk0, &m, &m);
    if (!unk20.fn_800FE5E0()) {
        unk20.fn_800FE454(m);
    }
}

void Class_8008A768::fn_8008ACAC()
{
    // NON-MATCHING: first draft
    if (!unk48.operator->()) {
        return;
    }
    if (unk50 == 0) {
        const char* name = lbl_8026240C[unk54];
        Class_80107BB0_Vec4 cells;
        Struct_800FB90C id = fn_8014A850(unk48.operator->());
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk30.fn_800FE2E8(name, &cells, 0, unk48.operator->(), 0, -1);
    } else {
        const char* name = lbl_802623F8[unk50];
        Class_80107BB0_Vec4 cells;
        Struct_800FB90C id = fn_8014A850(unk48.operator->());
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk30.fn_800FE2E8(name, &cells, 0, unk48.operator->(), 0, -1);
    }
}

void Class_8008A768::fn_8008AF00()
{
    // NON-MATCHING: first draft
    if (!unk48.operator->() || !unk3C.fn_800FE5E0()) {
        return;
    }
    Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
    if (strlen(lbl_802623E4[unk50]) != 0) {
        unk20.fn_800FE3B8(1);
        unk20.fn_800FDDC8();
        const char* name = lbl_802623E4[unk50];
        Class_80107BB0_Vec4 cells;
        Struct_800FB90C id = fn_8014A850(p);
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk3C.fn_800FE22C(name, &cells, 0, p, 0, fn_80084FB4(), 9);
    } else {
        if (unk50 == 0 && unk20.fn_800FE5E0()) {
            Struct_800FB90C id = fn_8014A850(p);
            Class_80107BB0_Vec4 cells;
            if (id.unk0 != 0xFFFF) {
                new (cells.unk8++) unsigned short(id.unk0);
            }
            unk20.fn_800FE22C("characters/jack3/fx/fx_sword", &cells, 8, this, 0, fn_80084FB4(), 8);
        }
    }
}

void Class_8008A768::fn_8008B188()
{
    // NON-MATCHING: first draft
    if (!unk48.operator->() || unk3C.fn_800FE5E0()) {
        return;
    }
    unk3C.fn_800FE3B8(1);
    unk3C.fn_800FDDC8();
    Class_80107BB0_Vec4 cells;
    Struct_800FB90C id = fn_8014A850((Class_800683D4*)lbl_803C020C->playerCritter);
    if (id.unk0 != 0xFFFF) {
        new (cells.unk8++) unsigned short(id.unk0);
    }
    unk20.fn_800FE2E8("characters/jack3/fx/fx_sword", &cells, 8, this, 0, -1);
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

Class_8008A768::~Class_8008A768()
{
    // NON-MATCHING: first draft
    unk20.fn_800FE3B8(1);
}

void Class_8008A768::fn_800FDAF0(float* v)
{
}

void Class_8008A768::fn_8008B690(int element)
{
    if (element != unk50) {
        if (!unk3C.fn_800FE5E0()) {
            unk3C.fn_800FE3B8(1);
            unk3C.fn_800FDDC8();
        }
        unk50 = element;
        if (unk2C) {
            fn_8008AF00();
        }
    }
}

void Class_8008A768::fn_8008B708()
{
    unk30.fn_800FE3B8(1);
}

void Class_8008A768::fn_8008B730()
{
    fn_8008AF00();
    unk2C = 1;
}

void Class_8008A768::fn_8008B764()
{
    unk2C = 0;
    fn_8008B188();
}

void Class_8008A768::fn_800FDA80(Class_80133938* r)
{
    if (unk48.operator->()) {
        unk48->fn_800FDA80(r);
    }
}

void Class_8008A768::fn_800FDA84(Class_80133938* r)
{
    if (unk48.operator->()) {
        unk48->fn_800FDA84(r);
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE870 = 0;
int lbl_803BE874 = 0;
int lbl_803BE878 = 0;

#include "elem/unk_static48.h"
