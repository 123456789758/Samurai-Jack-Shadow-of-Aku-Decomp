#line 2 "c:/ad/jack/src/jackmain/pickup.cpp"
// The pickups: the kinds (name, effect, what the mission tracker counts them as), a pickup in the
// world, and the task that tosses a new one out and lets it fall (or, for honor, flies it to the
// player). All names are placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <list>
#include <string>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/bent/unk_8017CF2C.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/twig/restype.h"
#include "elem/unk_80149624.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/missiontracker.h"
#include "jackmain/pickup.h"
#include "elem/unk_8008D2AC.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
inline void* fn_8000E4A4(const char* name, ResourceSet* a);  // a 'wave' resource
void playSoundOnce(void* sound, int a, int b, const Vec& pos);  // plays it
void makeTranslation(Mat& m, const Vec& t);  // a translation
CellId getThingCell(Thing* o);  // its cell
float randomFloat(float lo, float hi);  // random in [lo, hi)
#include "elem/unk_8014AA04.h"
struct Contact;
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Contact* out);

// The names of the pickup kinds
std::list<char*> lbl_803BFE00;

// A pickup kind
struct Struct_8009DD24 {
    Struct_8009DD24(int kind, const char* name, const char* fx, int type);

    int unk0;  // what it is
    FixedString<0x50> unk4;  // its name
    FixedString<0x100> unk54;  // its effect
    int unk154;  // what the mission tracker counts it as
};

extern Struct_8009DD24 lbl_802D0F3C[30];

// A pickup kind's name in the list of names
class Class_8009B83C {
public:
    Class_8009B83C(const char* name);
    ~Class_8009B83C();

    char unk0[0x50];
};

// What a pickup tells what touched it
struct Struct_8009C488_Msg {
    Struct_8009C488_Msg(int type, Thing* by) : unk0(type), unk4(by) {}

    int unk0;  // 2: taken
    Thing* unk4;  // by
};

// What it asks what took it
struct Struct_8009C488_Ask {
    Struct_8009C488_Ask(int kind, int* answer, int a) : unk0(0xF), unk4(0), unk8(kind), unkC(answer), unk10(a) {}

    int unk0;  // 0xF
    int unk4;
    int unk8;  // its kind
    int* unkC;  // the answer: nonzero if it won't take it
    int unk10;
};

// The task that moves a new pickup (a transform node: the pickup's effect is attached to it)
// A position and the cell it is in
struct Struct_8009D984_Where {
    Struct_8009D984_Where(const Vec& p, int cell) : unk0(p), unkC(cell) {}

    Vec unk0;
    int unkC;
};

class Class_8009D984 : public EffectHost, public Task {
public:
    Class_8009D984(Class_8009B8BC* p, Vec pos, Vec v, Vec a, int fly);
    ~Class_8009D984();
    virtual void fn_v02(CellList& out);
    virtual void getControls(float* v);
    virtual void update();
    void fn_8009AA9C();  // places the effect

    WeakRef<Class_8009B8BC> unk20;  // the pickup
    int unk28;  // flies to the player
    float unk2C;  // scale
    Vec unk30;  // velocity
    Struct_8009D984_Where unk3C;  // position, and the player's cell
    Vec unk4C;  // acceleration
    int unk58;  // landed
    float unk5C;  // age
    Vec unk60;  // where it started
    int unk6C;  // blinks
    int unk70;  // when it blinks next
};

float Class_8009B8BC::getRadius()
{
    return 1.0f;
}

void Class_8009D984::getControls(float* v)
{
}

inline Class_8009D984::Class_8009D984(Class_8009B8BC* p, Vec pos, Vec v, Vec a, int fly)
    : Task(g_sim->scheduler, 5), unk28(fly), unk2C(1.0f), unk30(v),
      unk3C(pos, getThingCell((Thing*)g_sim->playerCritter).mIndex), unk4C(a), unk58(0), unk5C(0.0f),
      unk60(pos), unk6C(0), unk70(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 66 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80191558P14Class_80192DE8i.
    unk20.attach(p);
    p->unkA0 = 1;
    scheduleNextFrame(this);
    Vec r(1.0f, 1.0f, 1.0f);
    ((BoxTreeLeaf*)unk20.operator->())->setBounds(AABox(unk3C.unk0 - r, unk3C.unk0 + r));
}

inline Class_8009D984::~Class_8009D984()
{
    if (isScheduled()) {
        if (isScheduled()) {  // the original tests it twice
            unlink();
        }
    }
}

void Class_8009D984::fn_8009AA9C()
{
    // The matrix is never set to the identity: the original scales whatever is on the stack
    Mat m;
    float s = unk2C;
    float* r = m[0];
    r[0] *= s;
    r[1] *= s;
    r[2] *= s;
    r[3] *= s;
    r = m[1];
    r[0] *= s;
    r[1] *= s;
    r[2] *= s;
    r[3] *= s;
    r = m[2];
    r[0] *= s;
    r[1] *= s;
    r[2] *= s;
    r[3] *= s;
    makeTranslation(m, unk3C.unk0);
    unk20->unkAC.setMatrix(m);
}

void Class_8009D984::fn_v02(CellList& out)
{
    CellList cells(getThingCell((Thing*)g_sim->playerCritter));
    out = cells;
}

void Class_8009D984::update()
{
    // NON-MATCHING: 219 of 711 instructions differ (ours has 4 more), starting before the call to
    // Class_8009D984::fn_8009AA9C.
    const float full = 1.0f;
    Class_8009B8BC* p = unk20.operator->();
    if (!p) {
        delete this;
        return;
    }
    unk5C += getManager()->mScaledFrameTime;
    unk2C = unk5C + unk5C;
    if (unk2C > full) {
        unk2C = full;
    }
    if (unk5C > 14.0f) {
        if (unk5C > (float)unk70) {
            if (unk6C) {
                unk6C++;
                unk2C = 0.0f;
            } else {
                unk2C = full;
                unk6C = -1;
            }
            fn_8009AA9C();
            unk70 = (int)(unk5C + (float)(int)floorf((15.0f - unk5C) / 360.0f * 15.0f));
        }
    } else if (unk5C > 0.5f) {
        unk20->unkA0 = 0;
    }
    if (!unk28) {
        if (!unk58) {
            Vec from = unk3C.unk0;
            float dt = getManager()->mScaledFrameTime;
            unk30 += unk4C * dt;
            Vec to = unk3C.unk0 + unk30 * getManager()->mScaledFrameTime;
            SweepHit hit;
            int r = fn_80149624((BoxTree*)g_sim->things, ((Thing*)g_sim->playerCritter), from, to, 0.0f, 0.5f, 0.5f, 0x10, &hit);
            unk3C.unk0 = to;
            fn_8009AA9C();
            if (unk3C.unk0.mZ < ((Thing*)g_sim->playerCritter)->getCenter().mZ - 100.0f) {
                unk3C.unk0.mZ = ((Thing*)g_sim->playerCritter)->getCenter().mZ - 100.0f;
                unk30 = hit.unk40;
            }
            if (r && !hit.mThing->asCritter()) {
                unk30 = hit.mNormal.normalized();
                float l = unk30.lengthSquared();
                if (l != 0.0) {
                    unk30 *= fastRsqrt(l) * 0.5;
                }
            }
            Vec e(1.0f, 1.0f, 1.0f);
            ((BoxTreeLeaf*)unk20.operator->())->setBounds(AABox(unk3C.unk0 - e, unk3C.unk0 + e));
        }
    } else {
        float top = fastSqrt(120.0f);
        unk20->unkA0 = 1;
        Vec from = unk3C.unk0;
        float dt = getManager()->mScaledFrameTime;
        unk30 += unk4C * dt;
        float l = unk30.lengthSquared();
        if (l > top * top && l != 0.0f) {
            unk30 *= top * fastRsqrt(l);
        }
        Vec target = ((Thing*)g_sim->playerCritter)->mPosition;
        float a = fastSqrt(unk4C.lengthSquared());
        unk4C = target - from;
        l = unk4C.lengthSquared();
        if (l != 0.0f) {
            unk4C *= fastRsqrt(l) * (a + 1.0f);
        }
        if (a > 8000.0f) {
            unk30 = unk4C * getManager()->mScaledFrameTime;
            l = unk4C.lengthSquared();
            if (l != 0.0f) {
                unk4C *= fastRsqrt(l) * 8000.0f;
            }
        }
        Vec step;
        float d = (unk3C.unk0 - ((Thing*)g_sim->playerCritter)->mPosition).lengthSquared();
        if (d < 1.0f) {
            step = unk3C.unk0 + (target - unk3C.unk0) * getManager()->mScaledFrameTime * 32.0f;
        } else {
            step = unk3C.unk0 + unk30 * getManager()->mScaledFrameTime;
        }
        unk3C.unk0 = step;
        fn_8009AA9C();
        if (d < 0.25f) {
            Vec e(0.0f, 0.0f, 0.0f);
            ((BoxTreeLeaf*)unk20.operator->())->setBounds(AABox(unk3C.unk0 - e, unk3C.unk0 + e));
            unk20->handleMessage(tempPtr(Struct_8009C488_Msg(2, (Thing*)g_sim->playerCritter)));
        }
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

const char* fn_8009B7AC(const char* name)
{
    std::list<char*>::iterator it;
    for (it = lbl_803BFE00.begin(); it != lbl_803BFE00.end(); ++it) {
        char* e = *it;
        if (!strcmp(e, name)) {
            return e;
        }
    }
    return 0;
}

Class_8009B83C::Class_8009B83C(const char* name)
{
    // NON-MATCHING: out of line and called in the original; here it is small enough (72 RTL insns,
    // limit 80) to be deferred and inlined into fn_8009DD9C.
    if (name) {
        strlcpy(unk0, name, 0x50);
    } else {
        unk0[0] = 0;
    }
    lbl_803BFE00.push_back(unk0);
}

Class_8009B8BC::Class_8009B8BC(const Struct_8009DE14& d, int* made)
    : unk90(d.unk0), unk98(d.unk4), unk9C(d.unk8)
{
    // NON-MATCHING: ours calls BoxTreeLeaf::setBounds where the original inlines it; the
    // original's stack frame is 0x18 bytes smaller; 360 of 609 instructions differ (ours has 11
    // fewer), starting before the call to __14Class_80149CAC.
    int fresh = 1;
    if (d.unk0 && d.unk0->fn_v05(d.unk4)) {
        unkA0 = 0;
        fresh = 0;
    }
    if (made) {
        *made = 1;
    }
    Mat m;
    d.unk28.toTransform(d.unk1C, m);
    const char* fx = 0;
    for (int i = 0; i < 30; i++) {
        if (!strcmp(d.unkC, lbl_802D0F3C[i].unk4.mText)) {
            fx = lbl_802D0F3C[i].unk54.mText;
            unkA4 = lbl_802D0F3C[i].unk0;
            break;
        }
    }
    Vec e(1.0f, 1.0f, 1.0f);
    ((BoxTreeLeaf*)this)->setBounds(AABox(d.unk1C - e, d.unk1C + e));
    if (fx) {
        Class_8009D984* t = 0;
        if (fresh) {
            Vec dir = directionFromAngles(randomFloat(-3.1415927f, 3.1415927f), 0.0f);
            Vec a(0.0f, 0.0f, -20.0f);
            if (!strcmp(d.unkC, "honor_coin")) {
                Vec v = dir * 7.0f;
                float x = randomFloat(-5.0f, 5.0f);
                float y = randomFloat(-5.0f, 5.0f);
                v += Vec(x, y, 5.0f);
                t = new Class_8009D984(this, Vec(d.unk1C), v, a, 1);
            } else {
                Vec p = ((Thing*)g_sim->playerThing)->getCenter();
                Vec v = Vec(p.mX - d.unk1C.mX, p.mY - d.unk1C.mY, 0.0f) * 0.0f + Vec(0.0f, 0.0f, 10.0f);
                t = new Class_8009D984(this, d.unk1C, v, a, 0);
            }
        }
        CellList cells;
        CellId id;
        id.set(d.unk18);
        if (id.isValid()) {
            cells.pushBack(id);
        }
        unkAC.fn_800FE2E8(fx, &cells, 0, t, &m, -1);
    }
    unkA8 = d.unk10;
    g_sim->thingsToDelete->addThing(this);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // component by component
{
    return Vec(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ);
}

int Class_8009B8BC::testSweep(const void* p, void* q)
{
    // NON-MATCHING: the original keeps 0.0f in a saved FPR from before the position call (used by
    // the surface and the normalization), and loads `to` after the stores of `from`
    struct Seg {
        char unk0[0x8];
        float unk8;  // radius
        float unkC;  // height
        char unk10[0x8];
        unsigned long unk18;  // what it hits
        Vec unk1C;  // from
        Vec unk28;  // to
    };
    const Seg* s = (const Seg*)p;
    SweepHit* hit = (SweepHit*)q;
    if (!(s->unk18 & 0x80) || unkA0) {
        return 0;
    }
    getRadius();
    float k = (s->unk8 + 0.1f) / (s->unkC + 0.1f);
    const Vec& from = s->unk1C;
    Vec a(from.mX, from.mY, from.mZ * k);
    const Vec& to = s->unk28;
    Vec b(to.mX, to.mY, to.mZ * k);
    Vec at = getCenter() * Vec(1.0f, 1.0f, k);
    if (!fn_80188E88(s->unk8, 0.1f, a, b, at, at, (Contact*)hit)) {
        return 0;
    }
    hit->mSurface = HitSurface(0x8011);
    hit->mPoint.mZ *= 1.0f / k;
    hit->unk40.mZ *= 1.0f / k;
    hit->mNormal.mZ *= k;
    float l = hit->mNormal.lengthSquared();
    if (l != 0.0f) {
        hit->mNormal *= fastRsqrt(l);
    }
    return 1;
}

void Class_8009B8BC::handleMessage(const void* e)
{
    // NON-MATCHING: 12 of 409 instructions differ, starting before the call to strlen.
    const Struct_8009C488_Msg* msg = (const Struct_8009C488_Msg*)e;
    if (msg->unk0 != 2) {
        return;
    }
    Thing* who = (Thing*)msg->unk4->asCritter();
    int no = 0;
    Struct_8009C488_Ask ask(unkA4, &no, unkA8);
    who->handleMessage(&ask);
    if (no) {
        return;
    }
    std::string fx;
    int i;
    for (i = 0; i < 30; i++) {
        if (unkA4 == lbl_802D0F3C[i].unk0) {
            fx = lbl_802D0F3C[i].unk54.mText;
            fx += "_burst";
            break;
        }
    }
    int type = lbl_802D0F3C[i].unk154;
    ELEM_ASSERT(605, g_pMissionTracker);
    g_pMissionTracker->fn_80095C84(type, 1);
    Vec pos = getCenter();
    Mat m;
    makeTranslation(m, pos);
    CellId id = getThingCell(who);
    {
        CellList cells;
        if (id.isValid()) {
            cells.pushBack(id);
        }
        unkB8.fn_800FE2E8(fx.c_str(), &cells, 1, 0, &m, -1);
    }
    unkAC.stop(1);
    unkAC.release();
    if (unk90.operator->() && unk9C) {
        unk90->fn_v02(unk98);
    }
    fn_80149D58();
}

Struct_8009DD24::Struct_8009DD24(int kind, const char* name, const char* fx, int type)
    : unk0(kind), unk4(name), unk54(fx), unk154(type)
{
}

void fn_8009DD9C()  // puts every kind's name in the list
{
    // NON-MATCHING: ours inlines the name's constructor, which the original calls (see the
    // constructor).
    for (Struct_8009DD24* k = lbl_802D0F3C; k < lbl_802D0F3C + 30; k++) {
        new Class_8009B83C(k->unk4.mText);
    }
}

Class_8009B83C::~Class_8009B83C()
{
}

Struct_8009DE14::Struct_8009DE14() : unk18(0), unk0(0), unkC(0), unk10(0), unk14(0), unk1C(Vec(0.0f, 0.0f, 0.0f)), unk28(Quat(0.0f, 0.0f, 0.0f, 1.0f))
{
    
}

Struct_8009DE14::~Struct_8009DE14()
{
}

Class_8009B8BC::~Class_8009B8BC()
{
    g_sim->thingsToDelete->removeThing(this);
}

void fn_8009DF34(const char* name)  // plays a sound
{
    void* s = fn_8000E4A4(name, 0);
    if (s) {
        playSoundOnce(s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
    }
}

Struct_8009DD24 lbl_802D0F3C[30] = {
    Struct_8009DD24(0, "honor_coin", "powerups/honor_coin/fx_honor_trail", 1),
    Struct_8009DD24(1, "full_honor", "powerups/honor_coin/fx_honor_coin", 2),
    Struct_8009DD24(2, "squid_special", "powerups/squid_special/fx_squid_special", 3),
    Struct_8009DD24(0xF, "key", "powerups/key/fx_key", 8),
    Struct_8009DD24(3, "armor_leather", "powerups/armor_leather/fx_armor_leather", 5),
    Struct_8009DD24(4, "armor_bamboo", "powerups/armor_bamboo/fx_armor_bamboo", 5),
    Struct_8009DD24(5, "armor_rock", "powerups/armor_rock/fx_armor_rock", 5),
    Struct_8009DD24(6, "armor_urban", "powerups/armor_urban/fx_armor_urban", 5),
    Struct_8009DD24(7, "stars_small", "powerups/stars/fx_stars_small", 6),
    Struct_8009DD24(8, "stars_large", "powerups/stars/fx_stars_large", 6),
    Struct_8009DD24(9, "arrows_small", "powerups/arrow/fx_arrow_small", 7),
    Struct_8009DD24(10, "arrows_large", "powerups/arrow/fx_arrow_large", 7),
    Struct_8009DD24(0xB, "sushi", "powerups/sushi/fx_sushi", 4),
    Struct_8009DD24(0xC, "relic_small", "powerups/relic_small/fx_relic_small", 0),
    Struct_8009DD24(0xD, "relic_medium", "powerups/relic_medium/fx_relic_medium", 0),
    Struct_8009DD24(0xE, "relic_large", "powerups/relic_large/fx_relic_large", 0),
    Struct_8009DD24(0x10, "scroll_combo_1", "powerups/scroll_combo_1/fx_scroll_combo_1", 9),
    Struct_8009DD24(0x11, "scroll_combo_2", "powerups/scroll_combo_1/fx_scroll_combo_1", 10),
    Struct_8009DD24(0x12, "scroll_combo_3", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xB),
    Struct_8009DD24(0x13, "scroll_combo_4", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xC),
    Struct_8009DD24(0x14, "scroll_combo_5", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xD),
    Struct_8009DD24(0x15, "scroll_combo_6", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xE),
    Struct_8009DD24(0x16, "scroll_combo_7", "powerups/scroll_combo_1/fx_scroll_combo_1", 0xF),
    Struct_8009DD24(0x17, "scroll_combo_8", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x10),
    Struct_8009DD24(0x18, "scroll_combo_9", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x11),
    Struct_8009DD24(0x19, "scroll_combo_10", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x12),
    Struct_8009DD24(0x1A, "scroll_combo_11", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x13),
    Struct_8009DD24(0x1B, "scroll_combo_12", "powerups/scroll_combo_1/fx_scroll_combo_1", 0x14),
    Struct_8009DD24(0x1C, "checkpoint", "powerups/checkpoint/fx_checkpoint", 0x15),
    Struct_8009DD24(0x1D, "map_tablet", "powerups/map_tablet/fx_map_tablet", 0x16),
};

inline void* fn_8000E4A4(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header); this one
// has a fourth
int lbl_803BEA48 = 0;
int lbl_803BEA4C = 0;
int lbl_803BEA50 = 0;
int lbl_803BEA54 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
