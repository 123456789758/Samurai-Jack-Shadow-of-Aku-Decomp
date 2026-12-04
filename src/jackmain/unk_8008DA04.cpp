#pragma implementation "unk_8008DA04.h"
#line 2 "c:/ad/jack/src/jackmain/unk_8008DA04.cpp"
// The lock-on reticle: a task that looks for a target around its character (the nearest one, the
// one closest to where it faces, or a mix of both) and keeps the reticle effect on it, sized to
// stay the same on screen. All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 4 of 29 functions still differ (each has a note), and the unit's .sbss has 0x24
// unreferenced bytes after the static float (803BFD4C-803BFD70).
#include "elem/macros.h"
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8017CF2C.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/unk_8008DA04.h"
#include "elem/unk_basicstring.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
extern "C" float tanf(float x);
void makeTranslation(Mat& m, const Vec& t);  // a translation
CellId getThingCell(Thing* o);  // its cell
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
float moveTowards(float* x, float target, float dt, float speed);  // moves x towards target
int fn_800D4448(Struct_800683D4_Params* p);  // its health (jackmain/species.cpp)

void Class_8008DA04::fn_8008F794(int frames)
{
    unk64 = frames;
}

void Class_8008DA04::fn_8008F79C(const Quat& q)
{
    Quat& r = unk78;
    r.mX = q.mX;
    r.mY = q.mY;
    r.mZ = q.mZ;
    r.mW = q.mW;
}

Class_800683D4* Class_8008DA04::fn_8008F7C4()
{
    return unk40.operator->();
}

void Class_8008DA04::fn_8008F7DC(const Vec& v)
{
    unk6C = v;
}

Vec Class_8008DA04::fn_8008F7FC()
{
    return unk6C;
}

Vec Class_8008DA04::fn_8008F820()
{
    return unk88;
}

void Class_8008DA04::fn_8008F844()
{
    unk68 = 0;
}

void Class_8008DA04::fn_8008F850()
{
    unk68 = 1;
}

Class_8008DA04::Class_8008DA04(Class_800683D4* c)
    : Task(c->Task::mManager, 8), unk20(0.3926991f), unk24(1.5707964f), unk28(c),
      unk54(0), unk58(0), unk5C(30.0f), unk60(0), unk64(30), unk68(0), unk88(0.0f, 0.0f, 0.0f)
{
    fn_8008F8F8();
    scheduleNextFrame(this);
}

Class_8008DA04::~Class_8008DA04()
{
    fn_8008F904();
}

void Class_8008DA04::fn_v02(CellList& out)
{
    if (unk40.operator->()) {
        CellList cells(getThingCell(unk40.operator->()));
        out = cells;
    } else {
        CellList cells(g_noCell);
        out = cells;
    }
}

// The target's damage (0 to 1, smoothed while it stays the same target) and how bad it is (0-2)
void Class_8008DA04::getControls(float* v)
{
    // NON-MATCHING: 15 of 130 instructions differ (ours has 1 more), starting before the call to
    // atexit.
    static WeakRef<Class_800683D4> last;
    static float damage;
    if (unk40.operator->()) {
        int hp = unk40->unk22C;
        float d = 1.0f - (float)hp / (float)fn_800D4448(unk40->unk134);
        if (unk40.operator->() != last.operator->()) {
            damage = d;
        } else {
            moveTowards(&damage, d, mManager->mScaledFrameTime, 8.0f);
        }
        float s = damage;
        v[0] = s;
        if (s > 0.666666f) {
            v[1] = 2.0f;
        } else {
            v[1] = (s > 0.333333f ? 1.0f : 0.0f);
        }
        last.attach(unk40.operator->());
    }
}

int Class_8008DA04::fn_8008F898()
{
    if (unk60++ > unk64) {
        unk60 = 0;
        return 1;
    }
    return 0;
}

int Class_8008DA04::fn_8008F8D0()
{
    if (unk40.operator->()) {
        return 1;
    }
    return 0;
}

void Class_8008DA04::update()
{
    if (!unk40.operator->() || fn_8008F898()) {
        fn_8008F2B4();
        fn_8008EA30();
    }
    fn_8008E2C0();
    scheduleNextFrame(this);
}

static inline float fn_8008E2C0_inline2(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

static inline Vec fn_8008E2C0_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

void Class_8008DA04::fn_8008E2C0()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 127 of 372 instructions
    // differ, starting before the call to EffectHandle::isEmpty.
    if (unk48.isEmpty() || !unk40.operator->()) {
        return;
    }
    int bone = unk40->findBone("m_reticle");
    BoneInfo b;
    unk40->getBone(bone, &b);
    Mat m;
    unk40->getMatrix(m);
    Vec p;
    if (bone) {
        PSMTX44Concat(&b.mMatrix, &m, &m);
        p = fn_8008E2C0_inline(m, Vec(0.0f, 0.0f, 0.0f));
    } else {
        Class_800F0F28* a = unk40->unk138;
        Vec sum(0.0f, 0.0f, 0.0f);
        int n = a->fn_800F5360();
        for (int i = 0; i < n; i++) {
            sum += Vec((const Vec&)a->unk48[i].unk40.getRow(3));
        }
        float k = 1.0f / (float)n;
        sum.mZ *= k;
        sum.mX *= k;
        sum.mY *= k;
        p = unk40->localToWorld(sum);
    }
    Vec d = unk88 - p;
    if (d.lengthSquared() < 25.0f) {
        moveTowards(&unk88.mX, p.mX, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&unk88.mY, p.mY, getManager()->mScaledFrameTime, 16.0f);
        moveTowards(&unk88.mZ, p.mZ, getManager()->mScaledFrameTime, 16.0f);
    } else {
        unk88 = p;
    }

    // Its size: the same on screen at any distance
    Vec c = ((Class_800F5AE0*)g_sim->cameraStack->top())->getCenter() - unk88;
    float fov = ((Class_800F5AE0*)g_sim->cameraStack->top())->fn_800F5BF0();
    float dist = fastSqrt(c.lengthSquared());
    float s = fn_8008E2C0_inline2((dist * 1.3333334f) * tanf(fov * 0.5f * 0.017453292f), 0.0f, 1000.0f);
    float scale = s * 0.1f;

    const AABox* box = (const AABox*)(ThingLeaf*)unk40.operator->();
    Vec off(0.0f, 0.0f, (box->mMax - box->mMin).mZ * 0.5f);
    off *= unk40->unk134->unk228;
    makeTranslation(m, unk88 + off);
    if (unk68) {
        scale = 0.0f;
    }
    m.mValues[0][0] = scale;
    m.mValues[1][1] = scale;
    m.mValues[2][2] = scale;
    unk48.setMatrix(m);
}

void Class_8008DA04::fn_8008E890(Class_800683D4* t)
{
    // NON-MATCHING: the original has `addi r31, r1, 0x8` where ours has `addi r3, r1, 0x18`; the
    // original has `addi r3, r1, 0x18` where ours has `li r4, 0x0` near the call to getThingCell.
    unk40 = t;
    if (unk40.operator->() && unk48.isEmpty()) {
        CellList cells(getThingCell(unk40.operator->()));
        unk48.fn_800FE2E8("interface/fx_reticle_2", &cells, 0, this, 0, -1);
    }
}

void Class_8008DA04::fn_8008EA30()
{
    // NON-MATCHING: register allocation differs near the call to Class_8008DA04::fn_8008E890.
    Quat q0(unk78);
    float heading = getHeading(q0);
    Vec p = unk28->mPosition;
    BoxTreeLeafVector found(0);
    int n = fn_8014949C((BoxTree*)g_sim->things, p, unk5C, found);
    float nearest = 3.4028235e38f;
    float closest = 3.4028235e38f;
    for (int i = 0; i < n; i++) {
        Thing* o = (Thing*)found[i];
        Class_800683D4* t = (Class_800683D4*)o->asCritter();
        if (!t || t == unk28.operator->() || t->unk134->unk1B4 || t->unk22C <= 0 ||
            (t->mFlags & 0x1000)) {
            continue;
        }
        Vec d = t->mPosition - p;
        float r = wrapValue(heading - getHeading(d), -3.1415927f, 3.1415927f);
        float yaw = r;
        r = getPitch(d);
        r = wrapValue(getPitch(unk78) - r, -3.1415927f, 3.1415927f);
        float pitch = r;

        // On screen?
        Class_800F5AE0* cam = (Class_800F5AE0*)g_sim->cameraStack->top();
        Vec e = t->mPosition - cam->mPosition;
        Quat q = ((Class_800F5AE0*)g_sim->cameraStack->top())->getRotation();
        r = wrapValue(getHeading(q) - getHeading(e), -3.1415927f, 3.1415927f);
        float view = r;
        float k = ((Class_800F5AE0*)g_sim->cameraStack->top())->fn_800F5BF0() * 0.5f * 0.017453292f;
        if (absValue(view) > k ||
            absValue(pitch) > unk20 ||
            absValue(yaw) > unk24) {
            continue;
        }
        float dist = d.lengthSquared();
        if (dist < nearest && t->unk224 != 0.0f) {
            nearest = dist;
            unk30 = t;
        }
        if (yaw < closest && t->unk224 != 0.0f) {
            closest = yaw;
            unk38 = t;
        }
    }
    switch (unk58) {
    case 0:
        fn_8008E890(unk30.operator->());
        break;
    case 1:
        fn_8008E890(unk38.operator->());
        break;
    case 2:
        if (nearest / unk5C > closest / unk24) {
            fn_8008E890(unk30.operator->());
        } else {
            fn_8008E890(unk38.operator->());
        }
        break;
    }
}

void Class_8008DA04::fn_8008F8F8()
{
    unk54 = 1;
}

void Class_8008DA04::fn_8008F904()
{
    unk54 = 0;
    if (!unk48.isEmpty()) {
        unk48.stop(0);
        unk48.release();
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
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE8D0 = 0;
int lbl_803BE8D4 = 0;
int lbl_803BE8D8 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
