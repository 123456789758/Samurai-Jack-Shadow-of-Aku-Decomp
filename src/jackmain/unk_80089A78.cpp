#line 2 "c:/ad/jack/src/jackmain/unk_80089A78.cpp"
// Jack's bow: its effect on the left gun bone and the arrow's (by kind) on the gun bone, moved
// along with the character every frame. All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/unk_80065CA8.h"
#include "game/unk_800F0768.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
CellId getThingCell(Thing* o);  // its cell

// The arrows' effects, by kind
const char* lbl_80262390[21] = {
    "characters/jack3/fx/fx_arrow_dummy",     "characters/jack3/fx/fx_arrow_dummy_flame",
    "characters/jack3/fx/fx_arrow_dummy_crystal", "characters/jack3/fx/fx_arrow_dummy_ice",
    "characters/jack3/fx/fx_arrow_dummy_electric",
};

class Class_80089A78 : public EffectHost, public Task {
public:
    Class_80089A78(Class_800683D4* c);
    ~Class_80089A78();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void fn_80089E10();  // moves the effects
    void fn_80089FFC();  // shows the bow
    void fn_8008A10C(int kind);  // shows an arrow
    void fn_8008A6A4();  // hides the bow
    void fn_8008A6F0();  // hides the arrow

    WeakRef<Class_800683D4> unk20;  // the character
    EffectHandle unk28;  // the bow
    EffectHandle unk34;  // the arrow
};

Class_80089A78::Class_80089A78(Class_800683D4* c) : Task(c->Task::mManager, 8), unk20(c)
{
    // NON-MATCHING: deferred here, not in the original.
    scheduleNextFrame(this);
}

void Class_80089A78::fn_v02(CellList& out)
{
    if (!unk20.operator->()) {
        return;
    }
    CellList cells(getThingCell(unk20.operator->()));
    out = cells;
}

void Class_80089A78::getControls(float* v)
{
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    if (unk20.operator->() && !unk28.isEmpty()) {
        BoneInfo b;
        Mat unused;  // never used: the original's frame has 0x40 bytes here
        int bone = p->findBone("m_gun_L");
        p->getBone(bone, &b);
        bone = p->findBone("m_gun");
        p->getBone(bone, &b);
        Mat m;
        p->getMatrix(m);
        PSMTX44Concat(&b.mMatrix, &m, &m);
        Vec t(0.0f, 0.0f, 0.0f);
        if (p->unk138) {
            t = p->unk138->fn_800F52B8("m_sword_switch");
        }
        v[0] = 2.0f * (t.mZ * -12.125f);
    }
}

void Class_80089A78::fn_80089E10()
{
    if (!unk20.operator->()) {
        return;
    }
    BoneInfo b;
    BoneInfo* pb = &b;
    Mat m;
    int bone = unk20->findBone("m_gun_L");
    unk20->getBone(bone, pb);
    unk20->getMatrix(m);
    PSMTX44Concat(&pb->mMatrix, &m, &m);
    if (!unk28.isEmpty()) {
        unk28.setMatrix(m);
    }
    bone = unk20->findBone("m_gun");
    unk20->getBone(bone, pb);
    unk20->getMatrix(m);
    PSMTX44Concat(&pb->mMatrix, &m, &m);
    if (!unk34.isEmpty()) {
        unk34.setMatrix(m);
    }
}

void Class_80089A78::fn_80089FFC()
{
    if (unk28.isEmpty()) {
        CellList cells(getThingCell((Class_800683D4*)g_sim->playerCritter));
        unk28.fn_800FE2E8("characters/jack3/fx/fx_bow", &cells, 8, this, 0, -1);
    }
}

void Class_80089A78::fn_8008A10C(int kind)
{
    // NON-MATCHING: deferred here, not in the original.
    if (unk34.isEmpty()) {
        const char* name = lbl_80262390[kind];
        CellList cells(getThingCell((Class_800683D4*)g_sim->playerCritter));
        unk34.fn_800FE2E8(name, &cells, 8, this, 0, -1);
    }
}

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

Class_80089A78::~Class_80089A78()
{
    unk28.stop(1);
    unk28.release();
    unk34.stop(1);
    unk34.release();
}

void Class_80089A78::update()
{
    scheduleNextFrame(this);
    fn_80089E10();
}

void Class_80089A78::fn_8008A6A4()
{
    if (!unk28.isEmpty()) {
        unk28.stop(1);
        unk28.release();
    }
}

void Class_80089A78::fn_8008A6F0()
{
    if (!unk34.isEmpty()) {
        unk34.stop(1);
        unk34.release();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE844 = 0;
int lbl_803BE848 = 0;
int lbl_803BE84C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
