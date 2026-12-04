#line 2 "c:/ad/jack/src/jackmain/bow.cpp"
// The file name is made up (the original's isn't known).
// Jack's bow: its effect on the left gun bone and the arrow's (by kind) on the gun bone, moved
// along with the character every frame. The names are made up.
#include "elem/macros.h"
#include <new>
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
#include "game/animplayer.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
CellId getThingCell(Thing* o);  // its cell

// The arrows' effects, by kind
const char* g_arrowEffects[21] = {
    "characters/jack3/fx/fx_arrow_dummy",     "characters/jack3/fx/fx_arrow_dummy_flame",
    "characters/jack3/fx/fx_arrow_dummy_crystal", "characters/jack3/fx/fx_arrow_dummy_ice",
    "characters/jack3/fx/fx_arrow_dummy_electric",
};

class Bow : public EffectHost, public Task {
public:
    Bow(Critter* c);
    ~Bow();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void moveEffects();  // moves the effects
    void showBow();
    void showArrow(int kind);
    void hideBow();  // hides the bow
    void hideArrow();  // hides the arrow

    /* 0x20 */ WeakRef<Critter> mCritter;  // the character
    /* 0x28 */ EffectHandle mBowEffect;  // the bow
    /* 0x34 */ EffectHandle mArrowEffect;  // the arrow
};

// 0x80089A78
Bow::Bow(Critter* critter) : Task(critter->Task::mManager, 8), mCritter(critter)
{
    // NON-MATCHING: deferred here, not in the original.
    scheduleNextFrame(this);
}

// 0x80089B68
void Bow::fn_v02(CellList& out)
{
    if (!mCritter.operator->()) {
        return;
    }
    CellList cells(getThingCell(mCritter.operator->()));
    out = cells;
}

// 0x80089C94
void Bow::getControls(float* values)
{
    Critter* critter = (Critter*)g_sim->playerCritter;
    if (mCritter.operator->() && !mBowEffect.isEmpty()) {
        BoneInfo bone2;
        Mat unused;  // never used: the original's frame has 0x40 bytes here
        int bone = critter->findBone("m_gun_L");
        critter->getBone(bone, &bone2);
        bone = critter->findBone("m_gun");
        critter->getBone(bone, &bone2);
        Mat matrix;
        critter->getMatrix(matrix);
        PSMTX44Concat(&bone2.mMatrix, &matrix, &matrix);
        Vec target(0.0f, 0.0f, 0.0f);
        if (critter->mAnimPlayer) {
            target = critter->mAnimPlayer->getBonePosition("m_sword_switch");
        }
        values[0] = 2.0f * (target.mZ * -12.125f);
    }
}

// 0x80089E10
void Bow::moveEffects()
{
    if (!mCritter.operator->()) {
        return;
    }
    BoneInfo boneInfo;
    BoneInfo* infoPtr = &boneInfo;
    Mat matrix;
    int bone = mCritter->findBone("m_gun_L");
    mCritter->getBone(bone, infoPtr);
    mCritter->getMatrix(matrix);
    PSMTX44Concat(&infoPtr->mMatrix, &matrix, &matrix);
    if (!mBowEffect.isEmpty()) {
        mBowEffect.setMatrix(matrix);
    }
    bone = mCritter->findBone("m_gun");
    mCritter->getBone(bone, infoPtr);
    mCritter->getMatrix(matrix);
    PSMTX44Concat(&infoPtr->mMatrix, &matrix, &matrix);
    if (!mArrowEffect.isEmpty()) {
        mArrowEffect.setMatrix(matrix);
    }
}

// 0x80089FFC
void Bow::showBow()
{
    if (mBowEffect.isEmpty()) {
        CellList cells(getThingCell((Critter*)g_sim->playerCritter));
        mBowEffect.startNamedSim("characters/jack3/fx/fx_bow", &cells, 8, this, 0, -1);
    }
}

// 0x8008A10C
void Bow::showArrow(int kind)
{
    // NON-MATCHING: deferred here, not in the original.
    if (mArrowEffect.isEmpty()) {
        const char* name = g_arrowEffects[kind];
        CellList cells(getThingCell((Critter*)g_sim->playerCritter));
        mArrowEffect.startNamedSim(name, &cells, 8, this, 0, -1);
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

// 0x8008A550
Bow::~Bow()
{
    mBowEffect.stop(1);
    mBowEffect.release();
    mArrowEffect.stop(1);
    mArrowEffect.release();
}

// 0x8008A644
void Bow::update()
{
    scheduleNextFrame(this);
    moveEffects();
}

// 0x8008A6A4
void Bow::hideBow()
{
    if (!mBowEffect.isEmpty()) {
        mBowEffect.stop(1);
        mBowEffect.release();
    }
}

// 0x8008A6F0
void Bow::hideArrow()
{
    if (!mArrowEffect.isEmpty()) {
        mArrowEffect.stop(1);
        mArrowEffect.release();
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE844 = 0;
int lbl_803BE848 = 0;
int lbl_803BE84C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
