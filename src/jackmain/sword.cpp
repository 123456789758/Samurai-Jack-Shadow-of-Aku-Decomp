#line 2 "c:/ad/jack/src/jackmain/sword.cpp"
// The file name is made up (the original's isn't known).
// Jack's sword: its effect (in the hand or in the sheath), its trail and its element's effect
// (fire, crystal, ice, electric). The names are made up.
// NON-MATCHING: the unit's .data also holds about 45 KB of unreferenced vertex data after the trail
// table (8026252C-8026D7A8), not reproduced here.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/critter.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
CellId getThingCell(Thing* o);  // its cell
TaskManager* getGameScheduler();  // jackmain/game.cpp

// The sword's element effects, by element (0: none)
const char* g_swordElementEffects[5] = {
    "", "characters/jack3/fx/fx_sword_fire", "characters/jack3/fx/fx_sword_crystal",
    "characters/jack3/fx/fx_sword_ice", "characters/jack3/fx/fx_sword_electric",
};

// The trails, by element
const char* g_swordTrails[5] = {
    "", "characters/jack3/fx/fx_swordtrail_fire", "characters/jack3/fx/fx_swordtrail_crystal",
    "characters/jack3/fx/fx_swordtrail_ice", "characters/jack3/fx/fx_swordtrail_electric",
};

// The trails without an element, by upgrade
const char* g_swordUpgradeTrails[8] = {
    "characters/jack3/fx/fx_swordtrail_upgrade_0a", "characters/jack3/fx/fx_swordtrail_upgrade_1a",
    "characters/jack3/fx/fx_swordtrail_upgrade_2a", "characters/jack3/fx/fx_swordtrail_upgrade_3a",
    "characters/jack3/fx/fx_swordtrail_upgrade_0b", "characters/jack3/fx/fx_swordtrail_upgrade_1b",
    "characters/jack3/fx/fx_swordtrail_upgrade_2b", "characters/jack3/fx/fx_swordtrail_upgrade_3b",
};

// Unreferenced binary data after the trail tables (little-endian, the same layout as
// debugmenu.cpp's lbl_8024BC28), extracted from main.dol at build time. What it is and
// which file really owns it are unknown: no code or data points into it.
unsigned char lbl_8026242C[0xB37C] = {
#include "jackmain/lbl_8026242C.inc"
};

class Sword : public EffectHost, public Task {
public:
    Sword(Critter* c);
    ~Sword();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void attachRenderable(Renderable* r);
    virtual void detachRenderable(Renderable* r);
    virtual void update();
    void moveEffect();  // moves the sword's effect
    void startTrail();  // shows the trail
    void showElementEffect();  // shows the element's effect
    void hideElementEffect();  // hides it
    void pickElement(int element);
    void hideTrail();  // hides the trail
    void unsheathe();  // draws the sword
    void sheathe();  // sheathes it

    /* 0x20 */ EffectHandle mSwordEffect;  // the sword
    /* 0x2C */ int mDrawn;
    /* 0x30 */ EffectHandle mTrail;
    /* 0x3C */ EffectHandle mElementEffect;
    /* 0x48 */ WeakRef<Critter> mCritter;  // the character
    /* 0x50 */ int mElement;
    /* 0x54 */ int mUpgrade;
};

// 0x8008A768
Sword::Sword(Critter* critter)
    : Task(critter->Task::mManager, 8), mDrawn(0), mCritter(critter)
{
    // NON-MATCHING: 53 of 127 instructions differ (ours has 1 fewer), starting before the call to
    // getThingCell.
    mUpgrade = 0;
    mElement = 0;
    CellList cells(getThingCell(mCritter.operator->()));
    mSwordEffect.startNamed("characters/jack3/fx/fx_sword", &cells, 8, this, 0,
                      mCritter->Task::mManager, 8);
    start();
}

// 0x8008A964
void Sword::fn_v02(CellList& out)
{
    if (!mCritter.operator->()) {
        return;
    }
    CellList cells(getThingCell(mCritter.operator->()));
    out = cells;
}

// 0x8008AA90
void Sword::update()
{
    // NON-MATCHING: deferred here, not in the original.
    CellId id = getThingCell(mCritter.operator->());
    if (id.mIndex == g_noCell.mIndex) {
        start();
    } else {
        scheduleNextFrame(this);
        moveEffect();
    }
}

// 0x8008AB6C
void Sword::moveEffect()
{
    if (!mCritter.operator->()) {
        return;
    }
    int bone;
    if (mDrawn) {
        bone = mCritter->findBone("m_gun");
    } else {
        bone = mCritter->findBone("sheath_sword");
    }
    BoneInfo bone2;
    mCritter->getBone(bone, &bone2);
    Mat matrix;
    mCritter->getMatrix(matrix);
    PSMTX44Concat(&bone2.mMatrix, &matrix, &matrix);
    if (!mSwordEffect.isEmpty()) {
        mSwordEffect.setMatrix(matrix);
    }
}

// 0x8008ACAC
void Sword::startTrail()
{
    // NON-MATCHING: 28 of 149 instructions differ (ours has 2 fewer), starting before the call to
    // getThingCell.
    if (!mCritter.operator->()) {
        return;
    }
    if (mElement == 0) {
        const char* name = g_swordUpgradeTrails[mUpgrade];
        CellList cells(getThingCell(mCritter.operator->()));
        mTrail.startNamedSim(name, &cells, 0, mCritter.operator->(), 0, -1);
    } else {
        const char* name = g_swordTrails[mElement];
        CellList cells(getThingCell(mCritter.operator->()));
        mTrail.startNamedSim(name, &cells, 0, mCritter.operator->(), 0, -1);
    }
}

// 0x8008AF00
void Sword::showElementEffect()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 27 of 162 instructions differ
    // (ours has 2 fewer), starting before the call to EffectHandle::isEmpty.
    if (!mCritter.operator->() || !mElementEffect.isEmpty()) {
        return;
    }
    Critter* player = (Critter*)g_sim->playerCritter;
    if (strlen(g_swordElementEffects[mElement]) != 0) {
        mSwordEffect.stop(1);
        mSwordEffect.release();
        const char* name = g_swordElementEffects[mElement];
        CellList cells(getThingCell(player));
        mElementEffect.startNamed(name, &cells, 0, player, 0, getGameScheduler(), 9);
    } else {
        if (mElement == 0 && mSwordEffect.isEmpty()) {
            CellList cells(getThingCell(player));
            mSwordEffect.startNamed("characters/jack3/fx/fx_sword", &cells, 8, this, 0, getGameScheduler(), 8);
        }
    }
}

// 0x8008B188
void Sword::hideElementEffect()
{
    // NON-MATCHING: 21 of 80 instructions differ, starting before the call to getThingCell.
    if (!mCritter.operator->() || mElementEffect.isEmpty()) {
        return;
    }
    mElementEffect.stop(1);
    mElementEffect.release();
    CellList cells(getThingCell((Critter*)g_sim->playerCritter));
    mSwordEffect.startNamedSim("characters/jack3/fx/fx_sword", &cells, 8, this, 0, -1);
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// 0x8008B5B0
Sword::~Sword()
{
    mSwordEffect.stop(1);
}

// 0x8008B68C
void Sword::getControls(float* values)
{
}

// 0x8008B690
void Sword::pickElement(int element)
{
    if (element != mElement) {
        if (!mElementEffect.isEmpty()) {
            mElementEffect.stop(1);
            mElementEffect.release();
        }
        mElement = element;
        if (mDrawn) {
            showElementEffect();
        }
    }
}

// 0x8008B708
void Sword::hideTrail()
{
    mTrail.stop(1);
}

// 0x8008B730
void Sword::unsheathe()
{
    showElementEffect();
    mDrawn = 1;
}

// 0x8008B764
void Sword::sheathe()
{
    mDrawn = 0;
    hideElementEffect();
}

// 0x8008B78C
void Sword::attachRenderable(Renderable* renderable)
{
    if (mCritter.operator->()) {
        mCritter->attachRenderable(renderable);
    }
}

// 0x8008B7EC
void Sword::detachRenderable(Renderable* renderable)
{
    if (mCritter.operator->()) {
        mCritter->detachRenderable(renderable);
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE870 = 0;
int lbl_803BE874 = 0;
int lbl_803BE878 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
