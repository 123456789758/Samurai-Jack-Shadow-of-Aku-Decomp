#line 2 "c:/ad/jack/src/jackmain/pickup.cpp"
// The pickups: the kinds (name, effect, what the mission tracker counts them as), a pickup in the
// world, and the task that tosses a new one out and lets it fall (or, for honor, flies it to the
// player). All names are placeholders (see CLAUDE.md).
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

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource
void fn_801451FC(void* sound, int a, int b, const Vec& pos);  // plays it
void fn_801952B0(Mat& m, const Vec& t);  // a translation
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
float fn_8019412C(float lo, float hi);  // random in [lo, hi)
// The objects that are deleted at the end of the frame (elem/unk_8014AA04.cpp)
class Class_8014AA04 {
public:
    void fn_8014AA04(Class_80149CAC* o);  // takes it out
    void fn_8014B7DC(Class_80149CAC* o);  // puts it in
};
struct Struct_80188E88;
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Struct_80188E88* out);

// The names of the pickup kinds
std::list<char*> lbl_803BFE00;

// A pickup kind
struct Struct_8009DD24 {
    Struct_8009DD24(int kind, const char* name, const char* fx, int type);

    int unk0;  // what it is
    Class_8008D2AC<0x50> unk4;  // its name
    Class_8008D2AC<0x100> unk54;  // its effect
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
    Struct_8009C488_Msg(int type, Class_80149CAC* by) : unk0(type), unk4(by) {}

    int unk0;  // 2: taken
    Class_80149CAC* unk4;  // by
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

class Class_8009D984 : public Class_800FDA70, public Class_80191558 {
public:
    Class_8009D984(Class_8009B8BC* p, Vec pos, Vec v, Vec a, int fly);
    ~Class_8009D984();
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_801916B8();
    void fn_8009AA9C();  // places the effect

    Class_801960B8_Ref<Class_8009B8BC> unk20;  // the pickup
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

float Class_8009B8BC::fn_8014A3BC()
{
    return 1.0f;
}

void Class_8009D984::fn_800FDAF0(float* v)
{
}

inline Class_8009D984::Class_8009D984(Class_8009B8BC* p, Vec pos, Vec v, Vec a, int fly)
    : Class_80191558(lbl_803C020C->scheduler, 5), unk28(fly), unk2C(1.0f), unk30(v),
      unk3C(pos, fn_8014A850((Class_80149CAC*)lbl_803C020C->playerCritter).unk0), unk4C(a), unk58(0), unk5C(0.0f),
      unk60(pos), unk6C(0), unk70(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 66 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80191558P14Class_80192DE8i.
    unk20.fn_801960B8_inline3(p);
    p->unkA0 = 1;
    fn_80191558_inline7(this);
    Vec r(1.0f, 1.0f, 1.0f);
    ((Class_8017DEF8*)unk20.operator->())->fn_8017DEF8(Class_80039DD0(unk3C.unk0 - r, unk3C.unk0 + r));
}

inline Class_8009D984::~Class_8009D984()
{
    if (fn_80191558_inline()) {
        if (fn_80191558_inline()) {  // the original tests it twice
            fn_801913F8();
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
    fn_801952B0(m, unk3C.unk0);
    unk20->unkAC.fn_800FE454(m);
}

void Class_8009D984::fn_v02(Class_80107BB0_Vec4& out)
{
    Class_80107BB0_Vec4 cells(fn_8014A850((Class_80149CAC*)lbl_803C020C->playerCritter));
    out = cells;
}

void Class_8009D984::fn_801916B8()
{
    // NON-MATCHING: 219 of 711 instructions differ (ours has 4 more), starting before the call to
    // Class_8009D984::fn_8009AA9C.
    const float full = 1.0f;
    Class_8009B8BC* p = unk20.operator->();
    if (!p) {
        delete this;
        return;
    }
    unk5C += fn_80191558_inline5()->unk18;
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
            float dt = fn_80191558_inline5()->unk18;
            unk30 += unk4C * dt;
            Vec to = unk3C.unk0 + unk30 * fn_80191558_inline5()->unk18;
            Struct_80149624_Hit hit;
            int r = fn_80149624((Class_8017D3F8*)lbl_803C020C->things, ((Class_80149CAC*)lbl_803C020C->playerCritter), from, to, 0.0f, 0.5f, 0.5f, 0x10, &hit);
            unk3C.unk0 = to;
            fn_8009AA9C();
            if (unk3C.unk0.unk8 < ((Class_80149CAC*)lbl_803C020C->playerCritter)->fn_8014A2F0().unk8 - 100.0f) {
                unk3C.unk0.unk8 = ((Class_80149CAC*)lbl_803C020C->playerCritter)->fn_8014A2F0().unk8 - 100.0f;
                unk30 = hit.unk40;
            }
            if (r && !hit.unk3C->fn_8014A2D8()) {
                unk30 = hit.unkC.fn_80194800_inline3();
                float l = unk30.fn_80194800_inline2();
                if (l != 0.0) {
                    unk30 *= fn_80194800_inline(l) * 0.5;
                }
            }
            Vec e(1.0f, 1.0f, 1.0f);
            ((Class_8017DEF8*)unk20.operator->())->fn_8017DEF8(Class_80039DD0(unk3C.unk0 - e, unk3C.unk0 + e));
        }
    } else {
        float top = fn_80194800_inline6(120.0f);
        unk20->unkA0 = 1;
        Vec from = unk3C.unk0;
        float dt = fn_80191558_inline5()->unk18;
        unk30 += unk4C * dt;
        float l = unk30.fn_80194800_inline2();
        if (l > top * top && l != 0.0f) {
            unk30 *= top * fn_80194800_inline(l);
        }
        Vec target = ((Class_80149CAC*)lbl_803C020C->playerCritter)->unk7C;
        float a = fn_80194800_inline6(unk4C.fn_80194800_inline2());
        unk4C = target - from;
        l = unk4C.fn_80194800_inline2();
        if (l != 0.0f) {
            unk4C *= fn_80194800_inline(l) * (a + 1.0f);
        }
        if (a > 8000.0f) {
            unk30 = unk4C * fn_80191558_inline5()->unk18;
            l = unk4C.fn_80194800_inline2();
            if (l != 0.0f) {
                unk4C *= fn_80194800_inline(l) * 8000.0f;
            }
        }
        Vec step;
        float d = (unk3C.unk0 - ((Class_80149CAC*)lbl_803C020C->playerCritter)->unk7C).fn_80194800_inline2();
        if (d < 1.0f) {
            step = unk3C.unk0 + (target - unk3C.unk0) * fn_80191558_inline5()->unk18 * 32.0f;
        } else {
            step = unk3C.unk0 + unk30 * fn_80191558_inline5()->unk18;
        }
        unk3C.unk0 = step;
        fn_8009AA9C();
        if (d < 0.25f) {
            Vec e(0.0f, 0.0f, 0.0f);
            ((Class_8017DEF8*)unk20.operator->())->fn_8017DEF8(Class_80039DD0(unk3C.unk0 - e, unk3C.unk0 + e));
            unk20->fn_8014A464(&Struct_8009C488_Msg(2, (Class_80149CAC*)lbl_803C020C->playerCritter));
        }
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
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
        fn_80191BC0(unk0, name, 0x50);
    } else {
        unk0[0] = 0;
    }
    lbl_803BFE00.push_back(unk0);
}

Class_8009B8BC::Class_8009B8BC(const Struct_8009DE14& d, int* made)
    : unk90(d.unk0), unk98(d.unk4), unk9C(d.unk8)
{
    // NON-MATCHING: ours calls Class_8017DEF8::fn_8017DEF8 where the original inlines it; the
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
    d.unk28.fn_8018EDFC(d.unk1C, m);
    const char* fx = 0;
    for (int i = 0; i < 30; i++) {
        if (!strcmp(d.unkC, lbl_802D0F3C[i].unk4.unk0)) {
            fx = lbl_802D0F3C[i].unk54.unk0;
            unkA4 = lbl_802D0F3C[i].unk0;
            break;
        }
    }
    Vec e(1.0f, 1.0f, 1.0f);
    ((Class_8017DEF8*)this)->fn_8017DEF8(Class_80039DD0(d.unk1C - e, d.unk1C + e));
    if (fx) {
        Class_8009D984* t = 0;
        if (fresh) {
            Vec dir = fn_800FCD74(fn_8019412C(-3.1415927f, 3.1415927f), 0.0f);
            Vec a(0.0f, 0.0f, -20.0f);
            if (!strcmp(d.unkC, "honor_coin")) {
                Vec v = dir * 7.0f;
                float x = fn_8019412C(-5.0f, 5.0f);
                float y = fn_8019412C(-5.0f, 5.0f);
                v += Vec(x, y, 5.0f);
                t = new Class_8009D984(this, Vec(d.unk1C), v, a, 1);
            } else {
                Vec p = ((Class_80149CAC*)lbl_803C020C->playerThing)->fn_8014A2F0();
                Vec v = Vec(p.unk0 - d.unk1C.unk0, p.unk4 - d.unk1C.unk4, 0.0f) * 0.0f + Vec(0.0f, 0.0f, 10.0f);
                t = new Class_8009D984(this, d.unk1C, v, a, 0);
            }
        }
        Class_80107BB0_Vec4 cells;
        Struct_800FB90C id;
        id.fn_800FB868_inline2(d.unk18);
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        unkAC.fn_800FE2E8(fx, &cells, 0, t, &m, -1);
    }
    unkA8 = d.unk10;
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014B7DC(this);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // component by component
{
    return Vec(a.unk0 * b.unk0, a.unk4 * b.unk4, a.unk8 * b.unk8);
}

int Class_8009B8BC::fn_8014A8A4(const void* p, void* q)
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
    Struct_80149624_Hit* hit = (Struct_80149624_Hit*)q;
    if (!(s->unk18 & 0x80) || unkA0) {
        return 0;
    }
    fn_8014A3BC();
    float k = (s->unk8 + 0.1f) / (s->unkC + 0.1f);
    const Vec& from = s->unk1C;
    Vec a(from.unk0, from.unk4, from.unk8 * k);
    const Vec& to = s->unk28;
    Vec b(to.unk0, to.unk4, to.unk8 * k);
    Vec at = fn_8014A2F0() * Vec(1.0f, 1.0f, k);
    if (!fn_80188E88(s->unk8, 0.1f, a, b, at, at, (Struct_80188E88*)hit)) {
        return 0;
    }
    hit->unk20 = Struct_80149624_Mat(0x8011);
    hit->unk0.unk8 *= 1.0f / k;
    hit->unk40.unk8 *= 1.0f / k;
    hit->unkC.unk8 *= k;
    float l = hit->unkC.fn_80194800_inline2();
    if (l != 0.0f) {
        hit->unkC *= fn_80194800_inline(l);
    }
    return 1;
}

void Class_8009B8BC::fn_8014A464(const void* e)
{
    // NON-MATCHING: 12 of 409 instructions differ, starting before the call to strlen.
    const Struct_8009C488_Msg* msg = (const Struct_8009C488_Msg*)e;
    if (msg->unk0 != 2) {
        return;
    }
    Class_80149CAC* who = (Class_80149CAC*)msg->unk4->fn_8014A2D8();
    int no = 0;
    Struct_8009C488_Ask ask(unkA4, &no, unkA8);
    who->fn_8014A464(&ask);
    if (no) {
        return;
    }
    std::string fx;
    int i;
    for (i = 0; i < 30; i++) {
        if (unkA4 == lbl_802D0F3C[i].unk0) {
            fx = lbl_802D0F3C[i].unk54.unk0;
            fx += "_burst";
            break;
        }
    }
    int type = lbl_802D0F3C[i].unk154;
#line 605
    ELEM_ASSERT(g_pMissionTracker);
    g_pMissionTracker->fn_80095C84(type, 1);
    Vec pos = fn_8014A2F0();
    Mat m;
    fn_801952B0(m, pos);
    Struct_800FB90C id = fn_8014A850(who);
    {
        Class_80107BB0_Vec4 cells;
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        unkB8.fn_800FE2E8(fx.c_str(), &cells, 1, 0, &m, -1);
    }
    unkAC.fn_800FE3B8(1);
    unkAC.fn_800FDDC8();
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
        new Class_8009B83C(k->unk4.unk0);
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
    ((Class_8014AA04*)lbl_803C020C->thingsToDelete)->fn_8014AA04(this);
}

void fn_8009DF34(const char* name)  // plays a sound
{
    void* s = fn_8000E4A4(name, 0);
    if (s) {
        fn_801451FC(s, 0, 0, Vec(0.0f, 0.0f, 0.0f));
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

inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header); this one
// has a fourth
int lbl_803BEA48 = 0;
int lbl_803BEA4C = 0;
int lbl_803BEA50 = 0;
int lbl_803BEA54 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
