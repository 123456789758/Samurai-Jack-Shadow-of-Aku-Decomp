#line 2 "c:/ad/jack/src/jackmain/unk_8008A768.cpp"
// Jack's sword: its effect (in the hand or in the sheath), its trail and its element's effect
// (fire, crystal, ice, electric). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: the unit's .data also holds about 45 KB of unreferenced vertex data after the trail
// table (8026252C-8026D7A8), not reproduced here.
#include "elem/macros.h"
#include <new>
#include <string.h>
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
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
CellId getThingCell(Thing* o);  // its cell
TaskManager* fn_80084FB4();  // the game's scheduler (jackmain/game.cpp)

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

// Unreferenced binary data after the trail tables (little-endian, the same layout as
// unk_80062640.cpp's lbl_8024BC28), extracted from main.dol at build time. What it is and
// which file really owns it are unknown: no code or data points into it.
unsigned char lbl_8026242C[0xB37C] = {
#include "jackmain/lbl_8026242C.inc"
};

class Class_8008A768 : public EffectHost, public Task {
public:
    Class_8008A768(Class_800683D4* c);
    ~Class_8008A768();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void attachRenderable(Renderable* r);
    virtual void detachRenderable(Renderable* r);
    virtual void update();
    void fn_8008AB6C();  // moves the sword's effect
    void fn_8008ACAC();  // shows the trail
    void fn_8008AF00();  // shows the element's effect
    void fn_8008B188();  // hides it
    void fn_8008B690(int element);
    void fn_8008B708();  // hides the trail
    void fn_8008B730();  // draws the sword
    void fn_8008B764();  // sheathes it

    EffectHandle unk20;  // the sword
    int unk2C;  // drawn
    EffectHandle unk30;  // the trail
    EffectHandle unk3C;  // the element's effect
    WeakRef<Class_800683D4> unk48;  // the character
    int unk50;  // element
    int unk54;  // upgrade
};

Class_8008A768::Class_8008A768(Class_800683D4* c)
    : Task(c->Task::mManager, 8), unk2C(0), unk48(c)
{
    // NON-MATCHING: 53 of 127 instructions differ (ours has 1 fewer), starting before the call to
    // getThingCell.
    unk54 = 0;
    unk50 = 0;
    CellList cells(getThingCell(unk48.operator->()));
    unk20.fn_800FE22C("characters/jack3/fx/fx_sword", &cells, 8, this, 0,
                      unk48->Task::mManager, 8);
    start();
}

void Class_8008A768::fn_v02(CellList& out)
{
    if (!unk48.operator->()) {
        return;
    }
    CellList cells(getThingCell(unk48.operator->()));
    out = cells;
}

void Class_8008A768::update()
{
    // NON-MATCHING: deferred here, not in the original.
    CellId id = getThingCell(unk48.operator->());
    if (id.mIndex == g_noCell.mIndex) {
        start();
    } else {
        scheduleNextFrame(this);
        fn_8008AB6C();
    }
}

void Class_8008A768::fn_8008AB6C()
{
    if (!unk48.operator->()) {
        return;
    }
    int bone;
    if (unk2C) {
        bone = unk48->findBone("m_gun");
    } else {
        bone = unk48->findBone("sheath_sword");
    }
    BoneInfo b;
    unk48->getBone(bone, &b);
    Mat m;
    unk48->getMatrix(m);
    PSMTX44Concat(&b.mMatrix, &m, &m);
    if (!unk20.isEmpty()) {
        unk20.setMatrix(m);
    }
}

void Class_8008A768::fn_8008ACAC()
{
    // NON-MATCHING: 28 of 149 instructions differ (ours has 2 fewer), starting before the call to
    // getThingCell.
    if (!unk48.operator->()) {
        return;
    }
    if (unk50 == 0) {
        const char* name = lbl_8026240C[unk54];
        CellList cells(getThingCell(unk48.operator->()));
        unk30.fn_800FE2E8(name, &cells, 0, unk48.operator->(), 0, -1);
    } else {
        const char* name = lbl_802623F8[unk50];
        CellList cells(getThingCell(unk48.operator->()));
        unk30.fn_800FE2E8(name, &cells, 0, unk48.operator->(), 0, -1);
    }
}

void Class_8008A768::fn_8008AF00()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 27 of 162 instructions differ
    // (ours has 2 fewer), starting before the call to EffectHandle::isEmpty.
    if (!unk48.operator->() || !unk3C.isEmpty()) {
        return;
    }
    Class_800683D4* p = (Class_800683D4*)g_sim->playerCritter;
    if (strlen(lbl_802623E4[unk50]) != 0) {
        unk20.stop(1);
        unk20.release();
        const char* name = lbl_802623E4[unk50];
        CellList cells(getThingCell(p));
        unk3C.fn_800FE22C(name, &cells, 0, p, 0, fn_80084FB4(), 9);
    } else {
        if (unk50 == 0 && unk20.isEmpty()) {
            CellList cells(getThingCell(p));
            unk20.fn_800FE22C("characters/jack3/fx/fx_sword", &cells, 8, this, 0, fn_80084FB4(), 8);
        }
    }
}

void Class_8008A768::fn_8008B188()
{
    // NON-MATCHING: 21 of 80 instructions differ, starting before the call to getThingCell.
    if (!unk48.operator->() || unk3C.isEmpty()) {
        return;
    }
    unk3C.stop(1);
    unk3C.release();
    CellList cells(getThingCell((Class_800683D4*)g_sim->playerCritter));
    unk20.fn_800FE2E8("characters/jack3/fx/fx_sword", &cells, 8, this, 0, -1);
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

Class_8008A768::~Class_8008A768()
{
    unk20.stop(1);
}

void Class_8008A768::getControls(float* v)
{
}

void Class_8008A768::fn_8008B690(int element)
{
    if (element != unk50) {
        if (!unk3C.isEmpty()) {
            unk3C.stop(1);
            unk3C.release();
        }
        unk50 = element;
        if (unk2C) {
            fn_8008AF00();
        }
    }
}

void Class_8008A768::fn_8008B708()
{
    unk30.stop(1);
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

void Class_8008A768::attachRenderable(Renderable* r)
{
    if (unk48.operator->()) {
        unk48->attachRenderable(r);
    }
}

void Class_8008A768::detachRenderable(Renderable* r)
{
    if (unk48.operator->()) {
        unk48->detachRenderable(r);
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE870 = 0;
int lbl_803BE874 = 0;
int lbl_803BE878 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
