#line 2 "c:/ad/jack/src/jackmain/spawnManager.cpp"
// The spawn manager (jackmain/spawnManager.h): characters are queued (the critter generators of
// jackmain/pignodes.cpp) and made nearest first, as long as fewer than maxSurroundingCritter are
// around or a queued one is nearer than the farthest one it made (which then goes). All names are
// placeholders (see CLAUDE.md).
// NON-MATCHING: 11 of 32 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include "elem/bent/debug.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/spawnManager.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

TaskManager* fn_80084FBC();  // the game's scheduler (jackmain/game.cpp)
extern int lbl_803BFA3C;  // maxSurroundingCritter (jackmain/unk_800A4E94.cpp)

Class_800CD5D4* lbl_803BEDE0 = 0;

static inline float fn_800CD51C_inline(const Vec& a, const Vec& b)  // distance
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return fastSqrt(x * x + y * y + z * z);
}

bool fn_800CD51C(Class_800683D4* a, Class_800683D4* b)  // a is nearer to the player
{
    const Vec& p = ((Thing*)g_sim->playerCritter)->mPosition;
    return fn_800CD51C_inline(a->mPosition, p) < fn_800CD51C_inline(b->mPosition, p);
}

Class_800CD5D4::Class_800CD5D4() : Task(fn_80084FBC(), 5)
{
    unk28.clear();
    unk18.clear();
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
    start();
}

Class_800CD5D4::~Class_800CD5D4()
{
    unk18.clear();
    unk28.clear();
    if (isScheduled()) {
        if (isScheduled()) {
            unlink();
        }
    }
}

void Class_800CD5D4::fn_800CD92C()
{
    unk28.clear();
    unk18.clear();
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
}

void Class_800CD5D4::fn_800CD9F8(const Struct_8006C170* d)
{
    unk28.push_back(*d);
}

void Class_800CD5D4::fn_800CDE4C(Class_800683D4* deadCritter)
{
    ELEM_ASSERT_MSG(104, deadCritter, "this is a NULL critter");
    for (std::vector<Class_800CD5D4_Ref>::iterator it = unk18.begin(); it != unk18.end(); ++it) {
        if (deadCritter == it->get()) {
            unk18.erase(it);
            unk38--;
            return;
        }
    }
}

bool fn_800D1160(const Struct_8006C170& a, const Struct_8006C170& b)  // a is nearer to the player
{
    const Vec& p = ((Thing*)g_sim->playerCritter)->mPosition;
    return fn_800CD51C_inline(a.unk14, p) < fn_800CD51C_inline(b.unk14, p);
}

void Class_800CD5D4::fn_800D1218()
{
    std::sort(unk28.begin(), unk28.end(), fn_800D1160);
}

void Class_800CD5D4::fn_800D1248()
{
    std::sort(unk18.begin(), unk18.end(), fn_800CD51C);
}

Class_800683D4* Class_800CD5D4::fn_800CE00C()
{
    // NON-MATCHING: 84 of 342 instructions differ (ours has 20 more), starting before the call to
    // Struct_8006C170::fn_8006C204.
    int ok = 0;
    if (unk28.empty()) {
        return 0;
    }
    Class_800683D4* crit = unk28.begin()->fn_8006C204(&ok);
    ELEM_ASSERT(133, crit);
    if (!crit) {
        return 0;
    }
    crit->unk220 = 100.0f;
    unk38++;
    unk28.erase(unk28.begin());
    if (unk38 > lbl_803BFA3C) {
        Class_800683D4* c = unk18[unk18.size() - 1];
        ELEM_ASSERT(155, c);
        c->fn_80066E68();
    }
    unk18.push_back(Class_800CD5D4_Ref(crit));
    fn_800D1248();
    fn_800D1218();
    return crit;
}

void Class_800CD5D4::update()
{
    fn_800D1218();
    fn_800D1248();
    Vec p = ((Thing*)g_sim->playerCritter)->mPosition;
    float farthest = 100.0f;
    float queued = 100.0f;
    if (!unk28.empty()) {
        unk40 = unk28.begin();
    } else {
        unk40 = 0;
    }
    if (!unk18.empty()) {
        unk3C = unk18[unk18.size() - 1];
    } else {
        unk3C = 0;
    }
    if (unk40) {
        queued = fn_800CD51C_inline(unk40->unk14, p) + 0.5f;
    }
    if (unk3C) {
        farthest = fn_800CD51C_inline(unk3C->mPosition, p);
    }
    while (farthest > queued || unk38 < lbl_803BFA3C) {
        if (!fn_800CE00C()) {
            break;
        }
        if (!unk28.empty()) {
            unk40 = unk28.begin();
        } else {
            unk40 = 0;
        }
        if (!unk18.empty()) {
            unk3C = unk18[unk18.size() - 1];
        } else {
            unk3C = 0;
        }
        if (unk40) {
            queued = fn_800CD51C_inline(unk40->unk14, p) + 1.0f;
        } else {
            queued = 100.0f;
        }
        if (unk3C) {
            farthest = fn_800CD51C_inline(unk3C->mPosition, p);
        } else {
            farthest = 100.0f;
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEDE4 = 0;
int lbl_803BEDE8 = 0;
int lbl_803BEDEC = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
