#line 2 "c:/ad/jack/src/jackmain/unk_80086B44.cpp"
// A weapon's hit detection (Class_80086B44, jackmain/unk_80065CA8.h): spheres around named bones of
// the character, swept from their last positions each frame.
// All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include "elem/bent/unk_80194800.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_80065CA8.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
void queueSphere(float r, const Vec& p, const Vec4& c);  // draws a sphere (elem/unk_8015AE30.cpp)
extern const Vec4 g_redF;  // red (elem/bent/unk_8018246C.cpp)

Class_80086B44::Class_80086B44(Class_800683D4* c, void (*hit)(Class_800683D4* c, int i, SweepHit* h))
    : unk2A0(c)
{
    unk3F8 = hit;
    unk2A0->unk288 = this;
    fn_800871B4(-1);
}

Class_80086B44::~Class_80086B44()
{
    fn_800871B4(-1);
}

int Class_80086B44::fn_80086D70(int i, int again)
{
    // NON-MATCHING: 29 of 275 instructions differ (ours has 2 more), starting before the call to
    // fn_80149624.
    if (i == -1) {
        int r = 0;
        for (int j = 0; j < 21; j++) {
            if (fn_80086D70(j, again)) {
                r = 1;
            }
        }
        return r;
    }
    Struct_80086B44_Res p = fn_80087250(i);
    if (p.unkC == 0.0f) {
        return 0;
    }
    Vec last = unk150[i];
    Vec cur = p.unk0;
    if (unk24C[i]) {
        last = cur;
        unk24C[i] = 0;
    }
    bool moved = false;
    if (last.mX != cur.mX || last.mY != cur.mY || last.mZ != cur.mZ) {
        moved = true;
    }
    if (moved) {
        SweepHit hit;
        Vec a = last;
        Vec b = cur;
        if (fn_80149624((BoxTree*)g_sim->things, unk2A0.operator->(), a, b, 0.0f, p.unkC, p.unkC, 0x10, &hit)
            && (again || !fn_80087A4C(i, hit.mThing))) {
            if (unk3F8) {
                unk3F8(unk2A0.operator->(), i, &hit);
            }
            unk0[i].push_back(hit.mThing);
            return 1;
        }
    }
    unk150[i] = cur;
    return 0;
}

void Class_80086B44::fn_800871B4(int i)
{
    if (i == -1) {
        for (int j = 0; j < 21; j++) {
            fn_800871B4(j);
        }
    } else {
        unk0[i].clear();
        unk24C[i] = 1;
    }
}

Struct_80086B44_Res Class_80086B44::fn_80087250(int i) return r
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger and it copies the position
    // field by field where ours copies words (ours has 8 fewer instructions).
    if (unk2A8[i].empty()) {
        r.unk0.mZ = 0.0f;
        r.unkC = 0.0f;
        r.unk0.mX = 0.0f;
        r.unk0.mY = 0.0f;
    } else {
        int bone = unk2A0->findBone(unk2A8[i].c_str());
        BoneInfo b;
        unk2A0->getBone(bone, &b);
        Mat m;
        unk2A0->getMatrix(m);
        PSMTX44Concat(&b.mMatrix, &m, &m);
        Vec o(0.0f, 0.0f, 0.0f);
        Vec p;
        transformPoint(m, o, p);
        r.unk0 = p;
        r.unkC = b.mRadius;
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

int Class_80086B44::fn_800876C0(int i)
{
    return fn_800876F8(i) != 0.0f;
}

float Class_80086B44::fn_800876F8(int i)
{
    //! @bug: reads one float past the end of the 0x10-byte result: it returns whatever is on
    //! the stack there, not the bone's weight
    return (&fn_80087250(i).unk0.mX)[4];
}

Vec Class_80086B44::fn_8008773C(int i)
{
    return fn_80087250(i).unk0;
}

inline void Class_80086B44::fn_800877A0(int i, const char* name)
{
    unk2A8[i] = name;
}

int Class_80086B44::fn_800879DC(int i)
{
    return i >= 0 && i < 21;
}

int Class_80086B44::fn_800879EC(float r, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask)
{
    // NON-MATCHING: register allocation differs near the call to fn_80149624.
    return fn_80149624((BoxTree*)g_sim->things, unk2A0.operator->(), from, to, 0.0f, r, r, mask, hit);
}

int Class_80086B44::fn_80087A4C(int i, Thing* target)
{
    int j;
    if (i == -1) {
        for (j = 0; j < 21; j++) {
            if (fn_80087A4C(j, target)) {
                return 1;
            }
        }
    } else {
        for (j = 0; j < unk0[i].size(); j++) {
            if (unk0[i][j].unk0 == target) {
                return 1;
            }
        }
    }
    return 0;
}

void Class_80086B44::fn_80087B0C(int i)
{
    if (i == -1) {
        for (int j = 0; j < 21; j++) {
            fn_80087B0C(j);
        }
    } else {
        Struct_80086B44_Res p = fn_80087250(i);
        if (p.unkC > 0.0f) {
            queueSphere(p.unkC, p.unk0, g_redF);
        }
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE7EC = 0;
int lbl_803BE7F0 = 0;
int lbl_803BE7F4 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
