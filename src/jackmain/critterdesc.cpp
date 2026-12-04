#line 2 "c:/ad/jack/src/jackmain/critterdesc.cpp"
// The file name is made up (the original's isn't known).
// What it takes to make a character: its species, where it goes, its controller, what made it. The
// names are made up.
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_basicstring.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/aicontroller.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

Species* findSpecies(const char* name);  // jackmain/species.cpp
void loadModel(Species* species);             // loads it

int lbl_803BE61C = 0;
int lbl_803BE620 = 0;
int lbl_803BE624 = 0;

// 0x8006C170
CritterDesc::CritterDesc()
    : mOwner(0), mSpecies(0), mName(0), mCell(0), mPosition(0.0f, 0.0f, 0.0f), mRotation(0.0f, 0.0f, 0.0f, 1.0f),
      mController(0), mGround(0), mNoEffects(0), mStartAnim(0), mSpawnEffect(0), mForceSpawn(0), mIntangible(0)
{
}

// 0x8006C1DC
CritterDesc::~CritterDesc()
{
}

// 0x8006C204
Critter* CritterDesc::make(int* made)
{
    if (!mSpecies) {
        if (made) {
            *made = 0;
        }
        return 0;
    }
    if (((CritterRespawner*)g_sim->mRespawner)->fn_v02(this)) {
        ((CritterRespawner*)g_sim->mRespawner)->fn_v00(this);
        if (made) {
            *made = 1;
        }
        return 0;
    }
    Critter* critter = new Critter(this);
    if (made) {
        *made = critter != 0;
    }
    return critter;
}

// 0x8006C2DC
Species* loadSpecies(const char* name)
{
    Species* species = findSpecies(name);
    if (species) {
        loadModel(species);
    }
    return species;
}

// 0x8006C318
CritterController* newCritterAI()
{
    return new CritterAI;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
