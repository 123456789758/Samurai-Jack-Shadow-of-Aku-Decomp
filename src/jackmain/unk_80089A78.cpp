#line 2 "c:/ad/jack/src/jackmain/unk_80089A78.cpp"
// Jack's bow: its effect on the left gun bone and the arrow's (by kind) on the gun bone, moved
// along with the character every frame. All names are placeholders (see CLAUDE.md).
#include <new>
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
Vec fn_800F52B8(Class_800F0F28* a, const char* bone);  // a bone's position

// The arrows' effects, by kind
const char* lbl_80262390[21] = {
    "characters/jack3/fx/fx_arrow_dummy",     "characters/jack3/fx/fx_arrow_dummy_flame",
    "characters/jack3/fx/fx_arrow_dummy_crystal", "characters/jack3/fx/fx_arrow_dummy_ice",
    "characters/jack3/fx/fx_arrow_dummy_electric",
};

class Class_80089A78 : public Class_800FDA70, public Class_80191558 {
public:
    Class_80089A78(Class_800683D4* c);
    ~Class_80089A78();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_801916B8();
    void fn_80089E10();  // moves the effects
    void fn_80089FFC();  // shows the bow
    void fn_8008A10C(int kind);  // shows an arrow
    void fn_8008A6A4();  // hides the bow
    void fn_8008A6F0();  // hides the arrow

    Class_801960B8_Ref<Class_800683D4> unk20;  // the character
    Class_800FE1A0 unk28;  // the bow
    Class_800FE1A0 unk34;  // the arrow
};

Class_80089A78::Class_80089A78(Class_800683D4* c) : Class_80191558(c->Class_80191558::unk8, 8), unk20(c)
{
    // NON-MATCHING: first draft (deferred here, not in the original)
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

void Class_80089A78::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    if (!unk20.operator->()) {
        return;
    }
    Struct_800FB90C id = fn_8014A850(unk20.operator->());
    Class_80107BB0_Vec4 cells;
    if (id.unk0 != 0xFFFF) {
        new (cells.unk8++) unsigned short(id.unk0);
    }
    out = cells;
}

void Class_80089A78::fn_800FDAF0(float* v)
{
    // NON-MATCHING: first draft
    Class_800683D4* p = (Class_800683D4*)lbl_803C020C->playerCritter;
    if (unk20.operator->() && !unk28.fn_800FE5E0()) {
        Struct_800FDADC b;
        p->fn_800FDADC(p->fn_800FDAD4("m_gun_L"), &b);
        p->fn_800FDADC(p->fn_800FDAD4("m_gun"), &b);
        Mat m;
        p->fn_800FDAEC(m);
        PSMTX44Concat(&b.unk0, &m, &m);
        Vec t(0.0f, 0.0f, 0.0f);
        if (p->unk138) {
            t.unk8 = fn_800F52B8(p->unk138, "m_sword_switch").unk8;
        }
        v[0] = t.unk8 * -12.125f + t.unk8 * -12.125f;
    }
}

void Class_80089A78::fn_80089E10()
{
    // NON-MATCHING: first draft
    if (!unk20.operator->()) {
        return;
    }
    Struct_800FDADC b;
    Mat m;
    int bone = unk20->fn_800FDAD4("m_gun_L");
    unk20->fn_800FDADC(bone, &b);
    unk20->fn_800FDAEC(m);
    PSMTX44Concat(&b.unk0, &m, &m);
    if (!unk28.fn_800FE5E0()) {
        unk28.fn_800FE454(m);
    }
    bone = unk20->fn_800FDAD4("m_gun");
    unk20->fn_800FDADC(bone, &b);
    unk20->fn_800FDAEC(m);
    PSMTX44Concat(&b.unk0, &m, &m);
    if (!unk34.fn_800FE5E0()) {
        unk34.fn_800FE454(m);
    }
}

void Class_80089A78::fn_80089FFC()
{
    // NON-MATCHING: first draft
    if (unk28.fn_800FE5E0()) {
        Struct_800FB90C id = fn_8014A850((Class_800683D4*)lbl_803C020C->playerCritter);
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk28.fn_800FE2E8("characters/jack3/fx/fx_bow", &cells, 8, this, 0, -1);
    }
}

void Class_80089A78::fn_8008A10C(int kind)
{
    // NON-MATCHING: first draft (deferred here, not in the original)
    if (unk34.fn_800FE5E0()) {
        const char* name = lbl_80262390[kind];
        Struct_800FB90C id = fn_8014A850((Class_800683D4*)lbl_803C020C->playerCritter);
        Class_80107BB0_Vec4 cells;
        if (id.unk0 != 0xFFFF) {
            new (cells.unk8++) unsigned short(id.unk0);
        }
        unk34.fn_800FE2E8(name, &cells, 8, this, 0, -1);
    }
}

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

Class_80089A78::~Class_80089A78()
{
    // NON-MATCHING: first draft
    unk28.fn_800FE3B8(1);
    unk28.fn_800FDDC8();
    unk34.fn_800FE3B8(1);
    unk34.fn_800FDDC8();
}

void Class_80089A78::fn_801916B8()
{
    // NON-MATCHING: first draft
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    fn_80089E10();
}

void Class_80089A78::fn_8008A6A4()
{
    if (!unk28.fn_800FE5E0()) {
        unk28.fn_800FE3B8(1);
        unk28.fn_800FDDC8();
    }
}

void Class_80089A78::fn_8008A6F0()
{
    if (!unk34.fn_800FE5E0()) {
        unk34.fn_800FE3B8(1);
        unk34.fn_800FDDC8();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE844 = 0;
int lbl_803BE848 = 0;
int lbl_803BE84C = 0;

#include "elem/unk_static48.h"
