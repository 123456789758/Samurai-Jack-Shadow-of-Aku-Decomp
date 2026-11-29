#line 2 "c:/ad/jack/src/jackmain/aicombat.cpp"
// The newer enemies' combat (the hunter, the new zombies, Mad Jack and his machine, the
// Scotsman, the sword minions, the rock boss and Aku's new forms): combat helpers (facing and
// line-of-sight tests, bone positions, sparks and water effects) and behaviour tasks of the AI
// controller, with their factories and message handlers. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/unk_80149624.h"
#include "elem/unk_801435C8.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/unk_8000E4D0.h"
#include "jackmain/unk_800DFF98.h"
#include "elem/unk_atof.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
class Class_8013EA5C;
int fn_801941FC(int lo, int hi);             // random in [lo, hi)
unsigned long fn_801941C0(unsigned long n);  // random in [0, n)
float fn_8019412C(float lo, float hi);
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
int fn_800D435C(Struct_800683D4_Params* p);      // its damage (jackmain/species.cpp)
unsigned long fn_8014949C(Class_8017D3F8* tree, const Vec& p, float r, Class_8017D3F8_Vec& out);
void fn_801952B0(Mat& m, const Vec& t);           // translation
void fn_801948A8(Mat& m, const Vec& axis, float a);  // rotation about an axis
void fn_8001FC98(float t, Class_80044144* ai, const char* name, int a);
void* fn_800D408C(Struct_800683D4_Params* p, const char* name);  // an animation by name
int fn_800D4114(Struct_800683D4_Params* p, const char* name);
int fn_800D4448(Struct_800683D4_Params* p);  // its health (jackmain/species.cpp)

static inline float fn_aicombat_inline(float x, float lo, float hi)  // clamps
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// Plays one of Jack's sword sparks at p
void fn_8001C5D0(const Vec& p)
{
    // NON-MATCHING: 26 of 92 instructions differ (ours has 4 more), starting before the call to
    // fn_801941FC.
    Mat m;
    fn_801952B0(m, p);
    Class_800FE1A0 fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    Class_80107BB0_Vec4 cells;
    const char* name = names[fn_801941FC(0, 4)];
    Struct_800FB90C id = fn_8014A850(fn_8000E4D0_inline());
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
}

// A blast message: something exploded at a point
struct Struct_8001C730_Msg {
    Struct_8001C730_Msg(Class_800683D4* from, const Vec& p) : unk0(3), unk8(p.unk0, p.unk4, p.unk8)
    {
        unk4 = from;
    }

    int unk0;
    Class_800683D4* unk4;
    Vec unk8;
};

// Tells everything within r of the character that isn't a character about a blast
void fn_8001C730(float r, Class_800683D4* c)
{
    Class_8017D3F8_Vec found(0);
    unsigned long n = fn_8014949C((Class_8017D3F8*)lbl_803C020C->things, c->unk7C, r, found);
    for (unsigned long i = 0; i < n; i++) {
        Class_80149CAC* o = (Class_80149CAC*)found[i];
        if (!o->fn_8014A2D8()) {
            const Vec& p = c->unk7C;
            o->fn_8014A464(&Struct_8001C730_Msg(c, p));
        }
    }
}

// A bone's position in the world
static inline Vec fn_8001C858_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec p;
    fn_80195C18(m, v, p);
    return p;
}

Vec fn_8001C858(Class_800683D4* c, const char* bone)
{
    if (!c) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    int b = c->fn_800FDAD4(bone);
    Struct_800FDADC bm;
    Mat m;
    c->fn_800FDADC(b, &bm);
    c->fn_800FDAEC(m);
    PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
    Vec p = fn_8001C858_inline(m, Vec(0.0f, 0.0f, 0.0f));
    return p;
}

extern int lbl_803BE398;

// Ripples and splashes where a character wades through water
class Class_8001C964 : public Class_80191558 {
public:
    Class_8001C964(Class_80044144* ai)
        : Class_80191558(ai->unk28->Class_80191558::unk8, 8), unk18(ai->unk28), unk20(&ai->Class_8006BB78::unk0),
          unk24(0)
    {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
    ~Class_8001C964()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_801916B8();

    Class_801960B8_Ref<Class_80149CAC> unk18;  // the character
    const Vec* unk20;  // its velocity
    int unk24;  // it was in the water
    Vec unk28;  // where it was
};

// a * b, by value
static inline Mat fn_8001C964_inline2(const Mat& a, const Mat& b)
{
    Mat m;
    PSMTX44Concat(a.unk0, b.unk0, m.unk0);
    return m;
}

// The character (its reference, read again at each use)
static inline Class_800683D4* fn_8001C964_inline(const Class_8001C964* t)
{
    return (Class_800683D4*)t->unk18.fn_801960B8_inline2();
}

void Class_8001C964::fn_801916B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; the original copies a struct
    // field by field where ours copies words; 111 of 698 instructions differ (ours has 4 fewer),
    // starting before the call to fn_8001C858.
    if (!fn_8001C964_inline(this)) {
        return;
    }
    Vec at;
    int in = 0;
    Vec base = fn_8001C964_inline(this)->unk7C - Vec(0.0f, 0.0f, 1.0f);
    Vec lo(base.unk0, base.unk4, base.unk8 + 0.5f);  // unused
    Vec hi(base.unk0, base.unk4, base.unk8 + 2.5f);  // unused
    Vec p = fn_8001C858(fn_8001C964_inline(this), "root");
    Struct_80149624_Hit hit;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, fn_8001C964_inline(this), p + Vec(0.0f, 0.0f, 2.0f), p - Vec(0.0f, 0.0f, 1.0f), 0.0f, 0.0f, 0.0f, 0x100, &hit)) {
        at = hit.unk0;
        lbl_803BE398++;
        Vec v = *unk20;
        if (v.fn_80194800_inline2() == 0.0f) {
            Vec d;
            Quat q;
            fn_8001C964_inline(this)->unk138->fn_800F109C(fn_8001C964_inline(this)->Class_80191558::unk8->unk18, &d, &q, 0);
            d *= (1.0f / fn_8001C964_inline(this)->Class_80191558::unk8->unk18 * 60.0f);
            v = d * fn_8001C964_inline(this)->unk134->unk118;
        }
        float s = fn_80194800_inline6(v.fn_80194800_inline2());
        float speed = 0.0f;
        if (0.0f < s) {
            speed = fn_8001C964_inline(this)->unk134->unk118;
            if (s < speed) {
                speed = s;
            }
        }
        float f = speed / fn_8001C964_inline(this)->unk134->unk118;
        if (lbl_803BE398 > 20.0f - f * 18.0f) {
            lbl_803BE398 = 0;
            Mat t;
            fn_801952B0(t, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), rand());
            t = fn_8001C964_inline2(r, t);
            Class_800FE1A0 fx;
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(fn_8001C964_inline(this)));
                fx.fn_800FE2E8("fx/fx_ripple", &cells, 0, 0, &t, -1);
            }
            fx.fn_800FE3B8(0);
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(fn_8001C964_inline(this)));
                fx.fn_800FE4A0(cells);
            }
        }
        in = 1;
        if (!unk24 && 0.5f < f) {
            Mat t;
            fn_801952B0(t, at);
            Mat r;
            fn_801948A8(r, Vec(0.0f, 0.0f, 1.0f), rand());
            t = fn_8001C964_inline2(r, t);
            Class_800FE1A0 fx;
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(fn_8001C964_inline(this)));
                fx.fn_800FE2E8("fx/fx_splash", &cells, 0, 0, &t, -1);
            }
            fx.fn_800FE3B8(0);
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(fn_8001C964_inline(this)));
                fx.fn_800FE4A0(cells);
            }
        }
    }
    unk24 = in;
    unk28 = fn_8001C964_inline(this)->fn_8014A2F0();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

// Knocked back: slides away from the player, then recovers
class Class_8001D44C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;  // step
};

int Class_8001D44C::fn_801849B8()
{
    // NON-MATCHING: 25 of 253 instructions differ, starting before the call to fn_800476E4.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (!c->unk1B8) {
            if (!c->unk22C && !(c->unk88 & 0x1000000)) {
                ai->fn_80046098();
                return 1;
            }
            c->fn_8006AEFC(ai->fn_80005A98(0x70, 0), 4);
            unk14++;
        } else {
            if (c->unk18C != 0x53) {
                return 1;
            }
            c->fn_8006AEFC(0xAC, 4);
            unk14++;
        }
    case 1:
        if (*(float*)((char*)c + 0x228) != 0.0f) {
            Vec d = fn_8000E4D0_inline()->unk7C - c->unk7C;
            d[2] = 0.0f;
            fn_vecops_inline2(d, *(float*)((char*)c->unk134 + 0x194) * *(float*)((char*)c + 0x228));
            Struct_80149624_Hit hit;
            {
                Vec to = c->unk7C - d;
                if (fn_800476E4(c, c->fn_8014A3BC(), c->unk7C, to, &hit, 0x10)) {
                    float l = fn_vecops_inline3(c->unk7C, hit.unk0);
                    if (l < *(float*)((char*)c + 0x228) * *(float*)((char*)c->unk134 + 0x194)) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec pos = c->unk7C - d;
            c->fn_800683D4(0.0f, pos, c->fn_8014A354());
            ai->fn_80005318(c->fn_8014A354());
            unk14++;
            return 3;
        }
        c->unk254 = 0x14;
        unk14 = 2;
    case 2:
        if (unkC->fn_800063C4()) {
            unk14++;
        }
        return 3;
    case 3:
        return 1;
    }
    return 1;
}

void Class_8001D44C::fn_80184D18()
{
    if (0 < unkC->unk28->unk22C) {
        fn_80184F74(unk4, (int)"");
    }
}

// The angle between where the character faces and the player
float fn_8001D840(Class_800683D4* c)
{
    float a = fn_800FCC50(c->fn_8014A354().fn_8018EF1C());
    const Vec& p = c->unk7C;
    float b = fn_800FCC50(fn_8000E4D0_inline()->unk7C - p);
    return fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
}

// The angle between where the player faces and the character
float fn_8001D934(Class_800683D4* c)
{
    float a = fn_800FCC50(fn_8000E4D0_inline()->fn_8014A354().fn_8018EF1C());
    const Vec& p = c->unk7C;
    float b = fn_800FCC50(p - fn_8000E4D0_inline()->unk7C);
    return fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
}

// Whether the player sees the character within an angle (degrees), and maybe in the open
int fn_8001DA30(float deg, Class_800683D4* c, int clear)
{
    if (fn_80194800_inline5(fn_8001D934(c)) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        Struct_80149624_Hit hit;
        if (fn_800476E4(c, 1.0f, c->unk7C, fn_8000E4D0_inline()->unk7C, &hit, 0x10) &&
            hit.unk3C != fn_8000E4D0_inline()) {
            return 0;
        }
    }
    return 1;
}

// Whether the player is within an angle (degrees) of where a bone of the character points
int fn_8001DB2C(float deg, Class_800683D4* c, const char* bone, int clear)
{
    // NON-MATCHING: ours calls Class_8018D71C::fn_8018D824 where the original inlines it; the
    // original's stack frame is 0x10 bytes smaller; 79 of 165 instructions differ (ours has 3
    // more), starting before the call to strlen.
    if (strlen(bone) == 0) {
        return 0;
    }
    int b = c->fn_800FDAD4(bone);
    Struct_800FDADC bm;
    Mat m;
    c->fn_800FDADC(b, &bm);
    c->fn_800FDAEC(m);
    PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
    Vec at;
    fn_80195C18(m, Vec(0.0f, 0.0f, 0.0f), at);
    Vec p = at;
    Quat q = c->fn_8014A354();
    q *= Quat(m);
    float a = fn_800FCC50(q.fn_8018EF1C());
    float d = fn_800FCC50(fn_8000E4D0_inline()->unk7C - p);
    float r = fn_80194800_inline7(a - d, -3.1415927f, 3.1415927f);
    if (fn_80194800_inline5(r) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        Struct_80149624_Hit hit;
        if (fn_800476E4(c, 1.0f, p, fn_8000E4D0_inline()->unk7C, &hit, 0x10) &&
            hit.unk3C != fn_8000E4D0_inline()) {
            return 0;
        }
    }
    return 1;
}

// Whether the character faces the player within an angle (degrees), and maybe in the open
int fn_8001DDB4(float deg, Class_800683D4* c, int clear)
{
    if (fn_80194800_inline5(fn_8001D840(c)) > deg * 0.017453292f * 0.5f) {
        return 0;
    }
    if (clear) {
        Struct_80149624_Hit hit;
        if (fn_800476E4(c, 1.0f, c->unk7C, fn_8000E4D0_inline()->unk7C, &hit, 0x10) &&
            hit.unk3C != fn_8000E4D0_inline()) {
            return 0;
        }
    }
    return 1;
}

// Dodges (backwards, sideways) if there is room
int fn_8001DEB0(Class_80044144* ai)
{
    Class_800683D4* c = ai->unk28;
    float r = c->fn_8014A3BC();
    const Vec& p = c->unk7C;
    Struct_80149624_Hit hit;
    Vec to = p + -c->fn_8014A354().fn_8018EECC() * 2.0f;
    if (fn_800476E4(c, r, p, to, &hit, 0x10) == 1) {
        return 0;
    }
    fn_8003AAAC(ai, 200, 5, 1.0f);
    return 1;
}

int fn_8001E018(Class_80044144* ai)
{
    Class_800683D4* c = ai->unk28;
    float r = c->fn_8014A3BC();
    const Vec& p = c->unk7C;
    Struct_80149624_Hit hit;
    Vec to = p + c->fn_8014A354().fn_8018EECC() * 2.0f;
    if (fn_800476E4(c, r, p, to, &hit, 0x10) == 1) {
        return 0;
    }
    fn_8003AAAC(ai, 199, 5, 1.0f);
    return 1;
}

int fn_8001E168(Class_80044144* ai)
{
    Class_800683D4* c = ai->unk28;
    float r = c->fn_8014A3BC();
    const Vec& p = c->unk7C;
    Struct_80149624_Hit hit;
    Vec to = p + -c->fn_8014A354().fn_8018EF1C() * 2.0f;
    if (fn_800476E4(c, r, p, to, &hit, 0x10) == 1) {
        return 0;
    }
    fn_8003AAAC(ai, 0xC6, 5, 1.0f);
    return 1;
}

// A weapon's hit settings (a character's 0x208)
struct Struct_8001E2D0 {
    int unk0;
    int unk4;   // damage
    int unk8;   // only when the player is knocked down
    int unkC;   // knocks the player down
};

// A bone's position, by value (as in unk_80006514.cpp)
static inline Vec fn_8000EBC8_inline(Class_800683D4* c, int a)
{
    const Struct_80086B44_Res& r = c->unk288->fn_80087250(a);
    return r.fn_80086B44_inline();
}

// The new enemies' weapon hits
void fn_8001E2D0(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: 22 of 246 instructions differ, starting before the call to
    // Class_800683D4::fn_8006B860.
    Vec pos = fn_8000EBC8_inline(c, a);
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (o != fn_8000E4D0_inline()) {
        return;
    }
    Struct_8001E2D0* w = *(Struct_8001E2D0**)((char*)c + 0x208);
    if (!w) {
        o->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, fn_800D435C(c->unk134), -1, 0));
        return;
    }
    int damage = w->unk4;
    if (w->unkC) {
        Struct_8000E4D0_Msg m(0x2A, c);
        o->fn_8014A464(&m);
    }
    if (w->unk8 && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->unk7C - c->unk7C).fn_80194800_inline3();
        d.unk8 = 0.0f;
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(800.0f));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, damage, -1, 0));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
    } else {
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, damage, -1, 0));
    }
}

// Shakes the camera while the character's "m_rumble" bone is moved
class Class_8001E6A8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

// A camera shake message
struct Struct_8001E6A8_Msg {
    Struct_8001E6A8_Msg()
    {
        unk4 = 0;
        unk8 = 0x1E;
        unkC = 1.0f;
        unk0 = 0x17;
    }

    int unk0;
    int unk4;
    int unk8;   // frames
    float unkC;
};

int Class_8001E6A8::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 31 of 57 instructions differ
    // (ours has 2 fewer), starting before the call to Class_800F67EC::fn_800F681C.
    Class_800683D4* c = unkC->unk28;
    int b = c->fn_800FDAD4("m_rumble");
    if (b) {
        Struct_800FDADC m;
        c->fn_800FDADC(b, &m);
        if (m.unk0.unk0[3][1] != 0.0f) {
            Class_800683D4* o = ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C());
            Struct_8001E6A8_Msg msg;
            o->fn_8014A464(&msg);
        }
    }
    return 3;
}

// Stands, now and then fidgeting
class Class_8001E78C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // frames
};

int Class_8001E78C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    switch (unk10) {
    case 0:
        unk14 = 0;
        ai->fn_800478DC(2);
        unk10++;
        return 3;
    case 1: {
        int r = fn_801941C0(1000);
        if (300 < unk14++ && r < 10) {
            unk10++;
        }
        return 3;
    }
    case 2:
        ai->fn_80006428(ai->fn_80005A98(0xC, 0), 4);
        unk10++;
        return 0;
    case 3:
        if (ai->fn_800063C4()) {
            unk10 = 0;
            return 0;
        }
        return 3;
    }
    return 1;
}

// Makes the controller answer every message
static inline void fn_8001E89C_inline(Class_80044144* ai)
{
    ai->unk90.clear();
    ai->unk90.push_back(-1);
}

// Plays an animation (and answers every message meanwhile)
class Class_8001E89C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the animation
};

int Class_8001E89C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk10 == 0) {
        fn_8001E89C_inline(ai);
        fn_8003AAAC(ai, unk14, 5, 1.0f);
        unk10++;
        return 0;
    }
    ai->unk90.clear();
    ai->fn_80006428(1, 2);
    return 1;
}

// Plays the idle fidget
void fn_8003A424(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8001E89C);
}

// Taunts when the player is far away
class Class_8001EA60 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8001EA60::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    if (unk10 == 0) {
        if (25.0f < (c->unk7C - fn_8000E4D0_inline()->unk7C).fn_80194800_inline2()) {
            fn_8003AAAC(unkC, 0x4A, 5, 1.0f);
        }
        unk10++;
        return 3;
    }
    return 1;
}

// Taunts the player if far away
void fn_8003A4B0(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8001EA60);
}

// Blocks, and hits back when the block is over
class Class_8001EB30 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);
    int fn_8003A53C();  // the block animation for the direction

    int unk14;  // plays the block as an attack
    float unk18;  // time left
    float unk1C;
    int unk20;  // where it was hit from
};

int Class_8001EB30::fn_8003A53C()
{
    switch (unk20) {
    case 1:
        return 0xD6;
    case 2:
        return 0xD7;
    case 3:
        return 0xD8;
    case 4:
        return 0xD9;
    }
    return fn_801941C0(100) < 0x32 ? 0xD5 : 0xD4;
}

int Class_8001EB30::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0: {
        unk18 = 0.5f;
        if (!c->fn_8006B860()) {
            c->fn_8006B858(1);
        }
        int anim = ai->fn_80005A98(0x52, 0);
        if (unk14 != 0) {
            fn_8003AAAC(ai, anim, 2, 1.0f);
        } else {
            ai->fn_8004A1E4(anim, 2, 1.0f);
        }
        *(float*)((char*)c->unk138 + 0x54) = 0.0033333336f;
        unk10++;
        return 3;
    }
    case 1:
        if (c->fn_8006B860()) {
            unk18 -= ai->Class_80191558::unk8->unk18;
            if (unk18 <= 0.0f) {
                c->fn_8006B858(0);
                c->unk23C = 1;
                ai->fn_80006428(1, 2);
            } else {
                return 3;
            }
        }
        break;
    case 2: {
        unk18 = 0.5f;
        c->fn_800696B0();
        if (unk20 == -1) {
            fn_8003AAAC(ai, ai->fn_80005A98(0xCF, 0), 4, 1.0f);
        } else {
            ai->fn_8004A1E4(fn_8003A53C(), 5, 1.0f);
        }
        unk10 = 3;
        return 0;
    }
    case 3:
        c->fn_8006BC44();
        unk10 = 1;
        return 0;
    }
    return 1;
}

int Class_8001EB30::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s) {
        if (strcmp(s, "BLOCK") == 0) {
            unk10 = 2;
            unk20 = -1;
        } else if (strcmp(s, "BLOCK_F") == 0) {
            unk10 = 2;
            unk20 = 0;
        } else if (strcmp(s, "BLOCK_L") == 0) {
            unk10 = 2;
            unk20 = 1;
        } else if (strcmp(s, "BLOCK_R") == 0) {
            unk10 = 2;
            unk20 = 2;
        } else if (strcmp(s, "BLOCK_BL") == 0) {
            unk10 = 2;
            unk20 = 3;
        } else if (strcmp(s, "BLOCK_BR") == 0) {
            unk10 = 2;
            unk20 = 4;
        }
    }
    return 1;
}

// Blocks for a while
void fn_8003A6D8(Class_80044144* ai, int attack, float t)
{
    Class_8001EB30* b = new Class_8001EB30;
    b->unk14 = attack;
    b->unk1C = t;
    b->unk18 = t;
    ai->fn_8004E558(b);
}

// Flinches (an animation that answers every message)
class Class_8003A7DC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void fn_8003A780(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8003A7DC);
}

int Class_8003A7DC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk10 != 0) {
        return 1;
    }
    fn_8003AAAC(ai, ai->fn_80005A98(0xCF, 0), 4, 1.0f);
    unk10++;
    return 0;
}

// Blocks, then counters with the "att_block" attack
class Class_8001ED74 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;
};

int Class_8001ED74::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk10 == 0) {
        fn_8003A6D8(ai, unk14, unk18);
        unk10++;
        return 0;
    }
    if (unk10 == 1) {
        fn_8001E89C_inline(ai);
        fn_8001FC98(1.0f, ai, "att_block", 0);
        unk10++;
        return 0;
    }
    return 1;
}

// Blocks, then counters
void fn_8003A880(float t, Class_80044144* ai, int attack)
{
    Class_8001ED74* b = new Class_8001ED74;
    b->unk14 = attack;
    b->unk18 = t;
    ai->fn_8004E558(b);
}

// Wakes up when the player hits it
class Class_8003A380 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8003A380::fn_801849B8()
{
    return 1;
}

// Sends an event to the tasks of the character's node
void fn_8003A388(Class_80044144* ai, const char* event)
{
    Class_8003A380* t = new Class_8003A380;
    ai->fn_8004E558(t);
    fn_80184F74(t->unk4, (int)event);
}

// Gets up after being knocked down
class Class_8001EF7C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8001EF7C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0:
        c->unk254 = 10;
        if (c->unk22C <= 0) {
            ai->fn_80046098();
            break;
        }
        ai->fn_8004A1E4(ai->fn_80005A98(0x70, 0), 4, 1.0f);
        unk10++;
        return 0;
    case 1:
        fn_8003A388(ai, "WAKE_UP");
        return 3;
    }
    return 1;
}

// Plays an animation, moving with its root motion towards the player
class Class_8001F074 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    int unk14;  // the animation
    int unk18;  // its mode
    float unk1C;  // how far it moves
};

int Class_8001F074::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes smaller; 55 of 148 instructions differ
    // (ours has 7 more), starting before the call to Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk10 == 0) {
        c->fn_8006AEFC(unk14, unk18);
        unk10 = 1;
    }
    if (ai->unk28->unk18C != unk14 || ai->fn_800063C4() || 1 < unk10) {
        ai->fn_80006428(1, 2);
        return 1;
    }
    Vec d;
    Vec pos = c->unk7C;
    Quat q;
    c->unk138->fn_800F109C(c->fn_80191558_inline5()->unk18, &d, &q, 0);
    float k = 1.0f / c->fn_80191558_inline5()->unk18 * 60.0f;
    Vec v(d.unk0 * k * unk1C, d.unk4 * k * unk1C, d.unk8 * k * unk1C);
    float h = fn_800FCC50(fn_8000E4D0_inline()->unk7C - pos);
    Quat r;
    int done;
    r = fn_800475E0(h, c->unk134->unk120, c->fn_8014A354(), &done);
    q *= r;
    Mat m;
    q.fn_8018DC18(m);
    fn_80195C18(m, v, v);
    ai->Class_8006BB78::unk0 = v;
    ai->fn_80006310(q, v, 1, 0);
    return 3;
}

void Class_8001F074::fn_80184D14()
{
    fn_80184F74(unk4, (int)"");
}

void Class_8001F074::fn_80184D18()
{
}

// Plays an animation, moving with its root motion towards the player
void fn_8003AAAC(Class_80044144* ai, int anim, int mode, float k)
{
    Class_8001F074* t = new Class_8001F074;
    t->unk14 = anim;
    t->unk18 = mode;
    t->unk1C = k;
    ai->fn_8004E558(t);
}

// Runs towards the player, going around it when something is in the way
class Class_8001F2A8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;  // step
    int unk18;  // speed factor
    int unk1C;
    float unk20;  // run beyond this distance
    float unk24;  // stop at this distance
    char unk28[0x4];
    int unk2C;  // frames before it looks for a way around again
    int unk30;  // its animation
};

int Class_8001F2A8::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 245 of 535 instructions differ (ours has 5 more), starting before the call
    // to fn_800476E4.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    Struct_80149624_Hit hit;
    if (fn_800476E4(c, 0.0f, c->unk7C, p->unk7C, &hit, 0x10) && hit.unk3C != p) {
        if (--unk2C <= 0) {
            Vec s = c->unk7C - p->unk7C;
            s[2] = 0.0f;
            s = fn_vecops_inline4(s, Vec(0.0f, 0.0f, 1.0f));
            fn_vecops_inline2(s, 8.0f);
            bool go = false;
            if ((!fn_800476E4(p, 0.0f, p->unk7C, p->unk7C + s, &hit, 0x10) ||
                 16.0f < (hit.unk0 - p->unk7C).fn_80194800_inline2()) &&
                (!fn_800476E4(c, 0.0f, c->unk7C, p->unk7C + s, &hit, 0x10) ||
                 16.0f < (hit.unk0 - c->unk7C).fn_80194800_inline2())) {
                go = true;
            } else if ((!fn_800476E4(p, 0.0f, p->unk7C, p->unk7C - s, &hit, 0x10) ||
                        16.0f < (hit.unk0 - p->unk7C).fn_80194800_inline2()) &&
                       (!fn_800476E4(c, 0.0f, c->unk7C, p->unk7C - s, &hit, 0x10) ||
                        16.0f < (hit.unk0 - c->unk7C).fn_80194800_inline2())) {
                go = true;
                s = -s;
            }
            if (go) {
                unkC->unk28->fn_8006AEFC(0x2A, 2);
                Vec at(p->unk7C);
                at.unk0 += s.unk0;
                at.unk4 += s.unk4;
                at.unk8 = s.unk8 + c->unk7C.unk8;
                ai->fn_80049FC4(c->unk134->unk118, 0.025f, at, 1);
                return 3;
            }
            unk2C = fn_801941C0(5);
        }
        unkC->unk28->fn_8006AEFC(1, 2);
        unk14 = 0;
        return 3;
    } else {
        if (!c->unk17C.unk0) {
            return 1;
        }
        if (unk14 == 0) {
            unkC->unk28->fn_8006AEFC(unk30, 2);
            unk14++;
        }
        if (unk14 != 1) {
            return 3;
        }
        Class_800683D4* me = unkC->unk28;
        Vec d = fn_8000E4D0_inline()->unk7C - me->unk7C;
        float d2 = d.fn_80194800_inline2();
        if (d2 <= unk24 * unk24) {
            return 1;
        }
        if (c->unk18C == 0x28) {
            if (fn_80194800_inline6(d2) > unk20) {
                ai->fn_80006428(0x2A, 2);
            }
            if (c->unk18C == 0x28) {
                fn_vecops_inline2(d, unkC->unk28->unk134->unk110);
                c->unk138->fn_800F4E98(c->unk134->unk114);
                goto move;
            }
        }
        fn_vecops_inline2(d, unkC->unk28->unk134->unk118);
        c->unk138->fn_800F4E98(c->unk134->unk11C);
    move:
        d *= unk18;
        int done;
        Quat q = unkC->fn_80044144_inline(unkC->unk28->fn_8014A354(), d, &done);
        ai->Class_8006BB78::unk0 = d;
        ai->fn_80006310(q, d, 1, 0);
        return 3;
    }
}

void Class_8001F2A8::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk30, 2);
}

// Runs towards the player
void fn_8003AB88(float run, float stop, Class_80044144* ai, int anim, int speed)
{
    Class_8001F2A8* t = new Class_8001F2A8;
    t->unk14 = 0;
    t->unk1C = 0;
    t->unk18 = speed;
    t->unk30 = anim;
    t->unk20 = run;
    t->unk24 = stop;
    t->unk2C = fn_801941C0(5);
    ai->fn_8004E558(t);
}

// Plays an animation, maybe moving with its root motion
class Class_8001FAF0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the animation
    int unk18;
    int unk1C;
    int unk20;  // moves with it
};

int Class_8001FAF0::fn_801849B8()
{
    // NON-MATCHING: only offsets or constants differ near the call to Class_800F0F28::fn_800F109C.
    if (unk14) {
        Class_80044144* ai = unkC;
        Class_800683D4* c = ai->unk28;
        if (unk10 == 0) {
            c->fn_8006AFF4(unk14, unk18, unk1C);
            unk10++;
        }
        if (ai->fn_800063C4()) {
            return 1;
        }
        if (unk20) {
            Vec d;
            Vec pos = c->unk7C;
            Quat q;
            c->unk138->fn_800F109C(ai->fn_80191558_inline5()->unk18, &d, &q, 0);
            float k = 0.016666668f / ai->fn_80191558_inline5()->unk18;
            Vec v = d * k * 60.0f;
            q *= c->fn_8014A354();
            Mat m;
            q.fn_8018DC18(m);
            fn_80195C18(m, v, v);
            ai->Class_8006BB78::unk0 = v;
            ai->fn_80006310(q, v, 1, 0);
        }
        return 3;
    }
    return 1;
}

// Plays one of the character's animations by name
void fn_8003AC58(Class_80044144* ai, const char* name, int mode, int move)
{
    Struct_800683D4_Params* p = ai->unk28->unk134;
    Class_8001FAF0* t = new Class_8001FAF0;
    t->unk14 = (int)fn_800D408C(p, name);
    t->unk18 = fn_800D4114(p, name);
    t->unk1C = mode;
    t->unk20 = move;
    ai->fn_8004E558(t);
}

Struct_800D4398* fn_800D4398(Struct_800683D4_Params* p, const char* name);  // an attack (jackmain/species.cpp)
void fn_8003B13C(Class_80044144* ai, const char* name, int mode, float t, int a);

// Attacks: turns to the player if it may, then plays the attack by name
class Class_8001FF14 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    std::string unk14;  // the attack
    float unk24;
    int unk28;  // turns first
};

void fn_8001FC98(float t, Class_80044144* ai, const char* name, int turn)
{
    Class_8001FF14* a = new Class_8001FF14;
    a->unk14 = name;
    a->unk28 = turn;
    ai->fn_8004E558(a);
}

int Class_8001FF14::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (!unk28) {
        unk10++;
    }
    switch (unk10) {
    case 0: {
        float rate = c->unk134->unk120;
        if (!(!*(int*)((char*)c->unk134 + 0x5DC))) {
            ai->fn_80006428(0xE2, 4);
            rate = fabsf(fn_8001D840(c)) / (c->unk138->fn_800F4FF4() * ai->Class_80191558::unk8->unk18);
        } else {
            ai->fn_80006428(1, 4);
        }
        if (rate >= c->unk134->unk120 * 0.5f) {
            ai->fn_80044144(rate, 0.0f, 1);
        }
        unk10++;
        return 0;
    }
    case 1: {
        Struct_800D4398* d = fn_800D4398(c->unk134, unk14.c_str());
        *(void**)((char*)c + 0x208) = d;
        int n = d ? d->unk14 : 0;
        fn_8003B13C(ai, unk14.c_str(), 4, unk24, n);
        unk10++;
        return 0;
    }
    }
    *(void**)((char*)c + 0x208) = 0;
    return 1;
}

void Class_8001FF14::fn_80184D18()
{
    unk10 = 2;
}

// Attacks with a combo: "<name>_1", "<name>_2", ... while the player is close
class Class_8002006C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // the most attacks
    float unk1C;
    char unk20[0x50];  // the combo's name
};

int Class_8002006C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (0 < p->unk22C) {
        float d2 = (p->unk7C - c->unk7C).fn_80194800_inline2();
        if (d2 > 100.0f || (unk18 && unk10 > unk18)) {
            c->unk23C = 1;
            return 1;
        }
        char name[256];
        sprintf(name, "%s_%d", unk20, ++unk10);
        if (!fn_800D408C(c->unk134, name)) {
            return 1;
        }
        fn_8001FC98(unk1C, ai, name, unk14);
        return 0;
    }
    return 1;
}

// Attacks with a combo
void fn_8003AD98(float t, Class_80044144* ai, const char* name, int n, int turn)
{
    Class_8002006C* c = new Class_8002006C;
    __typeof__(c->unk20)& r_unk20 = c->unk20;
    r_unk20[0] = '\0';
    c->unk18 = n;
    if (name) {
        fn_80191BC0(r_unk20, name, 0x50);
    } else {
        r_unk20[0] = '\0';
    }
    c->unk1C = t;
    c->unk14 = turn;
    ai->fn_8004E558(c);
}

// Waits until the player is in reach and in front of a bone
class Class_80020194 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // angle
    const char* unk18;  // bone
    float unk1C;  // reach
};

int Class_80020194::fn_801849B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 8 of 75 instructions differ (ours has 2 fewer), starting before the call to
    // fn_8001DB2C.
    Class_800683D4* c = unkC->unk28;
    float d = fn_vecops_inline3(c->unk7C, fn_8000E4D0_inline()->unk7C);
    if (!(d > unk1C || !fn_8001DB2C(unk14, c, unk18, 1))) {
        return 1;
    }
    float t = d / (fn_8000E4D0_inline()->unk134->unk118 + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    unkC->fn_80047CFC((int)(t * 60.0f), 0);
    return 0;
}

// Waits until the player is in reach and in front of a bone
void fn_8003AE6C(float angle, float reach, Class_80044144* ai, const char* bone)
{
    Class_80020194* t = new Class_80020194;
    t->unk1C = reach;
    t->unk18 = bone;
    t->unk14 = angle;
    ai->fn_8004E558(t);
}

int fn_8015BC74(const Vec& a, const Vec& b, const Vec4& c, int d);
extern Vec4 lbl_80389184;

// Walks (or runs) to a point, stopping at ledges
class Class_800202C0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    Vec unk14;  // where to
    float unk20;  // how close is close enough (squared)
    float unk24;  // speed
    int unk28;  // the animation before
};

int Class_800202C0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* p = c->unk134;
    Vec d = unk14 - c->unk7C;
    d[2] = 0.0f;
    float d2 = d.fn_80194800_inline2();
    switch (unk10) {
    case 0:
        if (d2 > 100.0f) {
            ai->fn_80006428(0x2A, 2);
            unk24 = p->unk118;
        } else {
            ai->fn_80006428(0x28, 2);
            unk24 = p->unk110;
        }
        unk10++;
        return 0;
    case 1:
        if (d2 > unk20) {
            int done;
            Quat r = c->fn_8014A354();
            Quat q = fn_8003F3B0(p->unk120, r, d, &done);
            Vec v = c->fn_8014A8DC(Vec(0.0f, unk24, 0.0f)) - c->unk7C;
            v.unk8 = 0.0f;
            fn_8015BC74(c->fn_8014A2F0(), c->fn_8014A2F0() + v, lbl_80389184, 1);
            Struct_80149624_Hit hit;
            Vec from = c->fn_8014A2F0();
            Vec ahead = c->fn_8014A2F0() + v.fn_80194800_inline3() * c->fn_8014A3BC();
            if (fn_800476E4(c, c->fn_8014A3BC() * 0.75f, from, ahead, &hit, 0x10) != 1) {
                ai->fn_80006310(q, v, 1, 0);
                return 3;
            }
        }
        unk10++;
        return 0;
    default:
        ai->fn_80006428(1, 2);
        return 1;
    }
    unk10++;
    return 0;
}

void Class_800202C0::fn_80184D14()
{
    unk28 = unkC->unk28->unk18C;
}

void Class_800202C0::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk28, 2);
}

// Walks to a point
void fn_8003AF64(float r2, Class_80044144* ai, const Vec& to)
{
    Class_800202C0* t = new Class_800202C0;
    t->unk14 = to;
    t->unk20 = r2;
    ai->fn_8004E558(t);
}

// Runs off sideways (or backwards) during an animation, facing the player
class Class_800206A8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the animation
};

int Class_800206A8::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 79 of 141 instructions differ
    // (ours has 1 fewer), starting before the call to Class_80004D5C::fn_80006428.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    fn_8000E4D0_inline()->unk7C - c->unk7C;  // computed and dropped (a compiled-out debug print's argument?)
    if (unk10 == 0) {
        ai->fn_80006428(unk14, 4);
        unk10++;
    }
    if (!(ai->fn_800063C4())) {
        Vec d = -c->fn_8014A354().fn_8018EECC() * c->unk134->unk110;
        if (unkC->unk28->unk18C == 0xCB) {
            d = -d;
        }
        Quat q = fn_800FC630(fn_800FCC50(fn_8000E4D0_inline()->unk7C - c->unk7C), 0.0f, 0.0f);
        ai->Class_8006BB78::unk0 = d * 60.0f;
        ai->fn_80006310(q, d, 1, 0);
        return 3;
    }
    return 1;
}


// Switches swords during an animation, moving with its root motion
class Class_800208DC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_8003B078();
    int fn_8003B0A4();  // the switch is over

    int unk14;  // the animation
    int unk18;
    int unk1C;
    float unk20;
    int unk24;  // faces the player
};

int Class_800208DC::fn_8003B0A4()
{
    Class_800683D4* me = unkC->unk28;
    Class_800F0F28* a = me->unk138;
    if (!a) {
        return 1;
    }
    int anim = me->unk190;
    int done = 0;
    Vec s = a->fn_800F0F28(a->fn_800F4F54(), "m_sword_switch", anim);
    if (unkC->fn_800063C4() || 0.0f < s.unk8) {
        done = 1;
    }
    return done;
}

int Class_800208DC::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; 88 of 217 instructions differ
    // (ours has 6 fewer), starting before the call to Class_800683D4::fn_8006AFF4.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (c->unk288 && unk14) {
        if (unk10 == 0) {
            c->unk288->fn_800871B4(-1);
            c->fn_8006AFF4(unk14, unk18, unk1C);
            *(float*)((char*)c->unk138 + 0x54) = ai->Class_80191558::unk8->unk18 * 10.0f;
            unk10++;
        }
        if (c->unk190 == unk14) {
            if (!fn_8003B0A4()) {
                if (c->unk288) {
                    c->unk288->fn_80086D70(-1, 0);
                    if (c->unk288->fn_800876F8(2) != 0.0f || c->unk288->fn_800876F8(3) != 0.0f) {
                        c->fn_800696B0();
                    } else {
                        c->fn_8006BC44();
                    }
                }
                Vec d;
                Quat q;
                c->unk138->fn_800F109C(ai->Class_80191558::unk8->unk18, &d, &q, 0);
                Vec v = d * (0.016666668f / ai->Class_80191558::unk8->unk18) * 60.0f;
                if (!unk24) {
                    q *= c->fn_8014A354();
                } else {
                    q = fn_800FC630(fn_800FCC50(fn_8000E4D0_inline()->unk7C - c->unk7C), 0.0f, 0.0f);
                }
                Mat m;
                q.fn_8018DC18(m);
                fn_80195C18(m, v, v);
                ai->Class_8006BB78::unk0 = v;
                ai->fn_80006310(q, v, 1, 0);
                return 3;
            }
        }
        c->fn_8006BC44();
    }
    return 1;
}

void Class_800208DC::fn_80184D18()
{
    fn_80184F74(unk4, 0);
}

int Class_800208DC::fn_8003B078()
{
    unkC->unk28->fn_8006BC44();
    return 0;
}

// Switches swords during an animation by name
void fn_8003B13C(Class_80044144* ai, const char* name, int mode, float t, int a)
{
    Struct_800683D4_Params* p = ai->unk28->unk134;
    Class_800208DC* s = new Class_800208DC;
    s->unk14 = (int)fn_800D408C(p, name);
    s->unk18 = fn_800D4114(p, name);
    s->unk1C = mode;
    s->unk20 = t;
    s->unk24 = a;
    ai->fn_8004E558(s);
}

// The hunter's weapon hits: objects get a blast, other enemies a big hit
void fn_80020C40(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: 9 of 100 instructions differ, starting before the call to strcmp.
    Vec pos = fn_8000EBC8_inline(c, a);
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (!o) {
        Struct_8001C730_Msg m((Class_800683D4*)hit->unk3C, hit->unk0);
        hit->unk3C->fn_8014A464(&m);
        return;
    }
    if (hit->unk3C != fn_8000E4D0_inline()) {
        Class_800683D4* who = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
        if (strcmp((const char*)who->unk134, (const char*)c->unk134) != 0) {
            hit->unk3C->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 0.0f, 1000, -1, 0));
            return;
        }
    }
    fn_8001E2D0(c, a, hit);
}

// Gets knocked about (when hit from behind or while not blocking) or blocks
class Class_8003A9B0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void fn_8003A954(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8003A9B0);
}

int Class_8003A9B0::fn_801849B8()
{
    // NON-MATCHING: ours has an extra `stw r31, 0x14(r30)`; ours has an extra `addi r9, r9,
    // _vt.14Class_8001D44C@l` near the call to Class_80044144::fn_8004E558.
    Class_80044144* ai = unkC;
    if (unk10 != 0) {
        ai->fn_80006428(ai->fn_80005A98(1, 1), 2);
    } else {
        unk10 = 1;
        Class_8001D44C* t = new Class_8001D44C;
        t->unk14 = 0;
        ai->fn_8004E558(t);
    }
    return 1;
}

// The new enemies' messages: hits make them block, stagger or fall; 0x24 plays an animation
void fn_80020DD0(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
            break;
        }
        float a = fn_800FCC50(*(const Vec*)(msg + 2) - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        if (fn_80194800_inline5(r) < 1.5707964f) {
            if (c->fn_8006B860()) {
                fn_8003A388(ai, "BLOCK");
            } else {
                fn_8003A6D8(ai, 1, 0.5f);
            }
        } else {
            if (c->fn_8006B860()) {
                c->fn_8006B858(0);
            }
            if (!c->unk1B8) {
                c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
                c->fn_8006B444(((const float*)msg)[5]);
            } else {
                c->fn_8006B444(((const float*)msg)[5] * 0.25f);
            }
            ai->fn_8004E558(new Class_8003A9B0);
        }
        break;
    }
    case 0x1D:
    case 0x1E:
    case 0x1F:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

// Turns back to the player after an animation
class Class_80021150 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

// Turns the character to the player, turning on the spot if it has the animation for it
static inline void fn_80021150_inline(Class_80044144* ai, Class_800683D4* c)
{
    float rate = c->unk134->unk120;
    if (*(int*)((char*)c->unk134 + 0x5DC)) {
        ai->fn_80006428(0xE2, 4);
        rate = fabsf(fn_8001D840(c)) / (c->unk138->fn_800F4FF4() * ai->Class_80191558::unk8->unk18);
    } else {
        ai->fn_80006428(1, 4);
    }
    ai->fn_80044144(rate, 0.0f, 1);
}

int Class_80021150::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0:
        ai->fn_80006428(ai->fn_80005A98(0xC, 1), 4);
        unk10++;
        return 0;
    case 1:
        ai->fn_80049D84();
        unk10++;
        return 0;
    case 2:
        fn_80021150_inline(ai, c);
        unk10 = 0;
        return 0;
    }
    return 1;
}

// A camera shake message
struct Struct_8002550C_Msg {
    Struct_8002550C_Msg(int frames, float k) : unk0(0x17), unk4(0), unk8(frames), unkC(k) {}

    int unk0;
    int unk4;
    int unk8;   // frames
    float unkC;
};

// Watches a bone of its character and shakes the camera when the bone moves
class Class_80039EB4 : public Class_80191558 {
public:
    Class_80039EB4(Class_800683D4* c, const char* bone)
        : Class_80191558(c->Class_80191558::unk8, 7), unk18(c), unk20(bone)
    {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
    ~Class_80039EB4()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_801916B8();

    Class_801960B8_Ref<Class_800683D4> unk18;
    const char* unk20;
};

void Class_80039EB4::fn_801916B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 32 of 148 instructions differ
    // (ours has 1 more), starting before the call to Class_800F67EC::fn_800F681C.
    if (!unk18.fn_801960B8_inline2() || unk18->unk22C < 1) {
        return;
    }
    int b = unk18->fn_800FDAD4(unk20);
    if (b) {
        Struct_800FDADC m;
        unk18->fn_800FDADC(b, &m);
        if (*(float*)((char*)&m + 0x58) != 0.0f) {
            Vec d = ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - unk18->fn_8014A2F0();
            float d2 = d.fn_80194800_inline2();
            float t = fn_aicombat_inline(d2, 0.0f, 625.0f);
            float k = 1.0f - t / 625.0f;
            ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_8002550C_Msg(0x3C, k * 0.025f));
        }
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

extern float lbl_803BE39C;
void fn_8003B528(Class_80044144* ai);

// The hunter
class Class_800213CC : public Class_8000E4D0 {
public:
    Class_800213CC(Class_80044144* ai) : unk14(ai->unk28, "m_rumble") {}
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Class_80039EB4 unk14;
    float unk38;  // its reach
    int unk3C;  // it has been in a fight
};

static void fn_8002127C(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: 29 of 84 instructions differ (ours has 1 fewer), starting before the call to
    // __14Class_80184D48.
    Class_800213CC* t = new Class_800213CC(ai);
    Class_800683D4* c = ai->unk28;
    if (strlen(arg) == 0) {
        ai->unk28->unk234 = 0;
    } else {
        ai->unk28->unk234 = atoi(arg);
    }
    t->unk3C = 0;
    t->unk38 = 25.0f;
    c->fn_8014A8FC(ai->unk28->unk88 | 0x200);
    ai->fn_8004E558(t);
}

int Class_800213CC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_80020C40);
            *(std::string*)((char*)w + 0x2C8) = "L_hand";
            *(std::string*)((char*)w + 0x2D8) = "R_hand";
            *(std::string*)((char*)w + 0x2F8) = "R_elbow";
            *(std::string*)((char*)w + 0x2E8) = "L_elbow";
            *(std::string*)((char*)w + 0x388) = "R_shoulder";
            *(std::string*)((char*)w + 0x398) = "L_shoulder";
        }
        if (unk3C) {
            ai->fn_8004E558(new Class_80021150);
        } else {
            ai->fn_8004E558(new Class_8001E78C);
        }
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(lbl_803BE39C, unk38, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003B528(ai);
        unk10 = 0;
        unk3C = 1;
        return 0;
    }
    return 3;
}

void Class_800213CC::fn_80184D18()
{
}

int Class_800213CC::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}


// The hunter's fumble: attacks, stumbles, waits, gets up
class Class_800221EC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();
};

int Class_800221EC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    const char* who = (const char*)ai->unk28->unk134;
    int mode;
    switch (unk10) {
    case 0:
        fn_8001FC98(1.0f, ai, "att_combob_1", 0);
        unk10++;
        return 0;
    case 1:
        fn_8001FC98(1.0f, ai, "fumble_begin", 0);
        unk10++;
        return 0;
    case 2:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        fn_8003AC58(ai, "fumble_idle", mode, 1);
        unk10++;
        return 0;
    case 3:
        ai->fn_80047BE4(5.0f, 1);
        unk10++;
        return 0;
    case 4:
        mode = strcmp(who, "hunter_ultra") ? 3 : 2;
        fn_8003AC58(ai, "fumble_end", mode, 1);
        unk10++;
        return 0;
    default:
        return 1;
    }
}

void Class_800221EC::fn_80184D18()
{
}

void Class_800221EC::fn_80184D14()
{
    fn_80184F74(unk4, (int)"");
}

// The hunter fighting: closes in, turns to the player, then attacks or jumps
class Class_80022380 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_80022380::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d2 = (p->unk7C - c->unk7C).fn_80194800_inline2();
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d2 < 25.0f) {
            if (!fn_8001DDB4(180.0f, c, 0)) {
                fn_80021150_inline(ai, c);
            } else {
                unk10++;
            }
            return 0;
        }
        fn_8003AB88(10.0f, 3.5f, ai, 0x28, 1);
        return 3;
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        if (fn_801941C0(100) < 0x14) {
            ai->fn_8004E558(new Class_800221EC);
            unk10 = 0;
            return 0;
        }
        if (fn_801941C0(1000) < 5 && fn_8001DDB4(90.0f, c, 0) && !fn_8001DA30(90.0f, c, 0) &&
            (p->unk18C == 0x2A || p->unk18C == 0x27)) {
            fn_8001FC98(1.0f, ai, "att_jump", 0);
            unk10++;
            return 0;
        }
        unk10 = 2;
        return 0;
    case 2:
        if ((int)fn_801941C0(100) >= 0x33) {
            fn_8003AD98(1.0f, ai, "att_comboa", 3, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", 3, 1);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_80022380::fn_80184D18()
{
    unk10 = 0;
}

int Class_80022380::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    unk10 = s && strcmp(s, "BREAK_PLATFORM") == 0 ? 2 : 0;
    return 1;
}

// The hunter fights
void fn_8003B528(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80022380);
}

void fn_8003B5D4(Class_80044144* ai);
void fn_8003B864(Class_80044144* ai);

// The hunter's messages
void fn_80022DA8(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3:
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
        } else if (*ai->unkA8 == 0) {
            if ((*(msg + 6)) < 0x3C) {
                if (c->fn_8006B860()) {
                    fn_8003A388(ai, "BLOCK");
                } else {
                    fn_8003A6D8(ai, 1, 0.5f);
                }
            } else {
                if (!c->fn_8006B860()) {
                    ai->fn_80006428(0x52, 3);
                }
                fn_8003B5D4(ai);
            }
        } else if (!c->fn_8006B860()) {
            if (!c->unk1B8) {
                c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
                c->fn_8006B444(((const float*)msg)[5]);
            } else {
                c->fn_8006B444(((const float*)msg)[5] * 0.25f);
            }
            fn_8003B864(ai);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24:
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
}

// A bone of an animation player (its matrix and whether it is overridden)

extern Mat lbl_8038AEBC;

// The new zombie's weapon hits
void fn_8003B584(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    fn_8001E2D0(c, a, hit);
}

// The new zombie's shield breaks: it stops blocking and its left hand lets go of the shield
class Class_80023070 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_80023070::fn_801849B8()
{
    // NON-MATCHING: 62 of 706 instructions differ (ours has 4 fewer), starting before the call to
    // __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0: {
        fn_80022380_inline(ai, 3);
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        c->unk254 = 10;
        ai->fn_80006428(0x70, 4);
        Class_800FE1A0 fx;
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8("characters/zombie_new_1/fx/fx_shieldbreak", &cells, 0,
                       static_cast<Class_800FDA70*>(c), 0, -1);
        Struct_800F5360* hand = c->unk138->fn_800F4AFC("m_hand_l");
        if (hand) {
            static Mat lbl_802CABE0 = hand->unk0;
            hand->unkBC = 1;
            hand->unk0 = lbl_8038AEBC;
        }
        *ai->unkA8 = 1;
        c->fn_8006B858(0);
        unk10++;
        return 0;
    }
    case 1:
        if (c->unk254 < 1) {
            for (int* p = ai->unk90.begin(); p != ai->unk90.end(); p++) {
                if (*p == 3) {
                    ai->unk90.erase(p);
                    break;
                }
            }
        }
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    case 2:
        ai->fn_80006428(ai->fn_80005A98(1, 1), 4);
        ai->fn_80047BE4(0.5f, 0);
        unk10++;
        return 0;
    }
    ai->unk90.clear();
    return 1;
}

// The new zombie's shield breaks
void fn_8003B5D4(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80023070);
}

void fn_8003B584(Class_800683D4* c, int a, Struct_80149624_Hit* hit);
void fn_8003B7D8(Class_80044144* ai);

// The new zombie (with a shield)
class Class_80023B78 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    float unk14;  // its reach
    int unk18;  // its shield is broken
};

int Class_80023B78::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_8003B584);
            *(std::string*)((char*)w + 0x2C8) = "m_hand_l";
            w->unk2A8[3] = "m_hand_r";
            w->unk2A8[9] = "m_swordtip_L";
            *(std::string*)((char*)w + 0x348) = "m_swordtip_R";
            *(std::string*)((char*)w + 0x2A8) = "L_toe";
            *(std::string*)((char*)w + 0x2B8) = "R_toe";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(360.0f, unk14, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003B7D8(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

int Class_80023B78::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

void fn_8003B6B0(Class_80044144* ai, const char* arg)
{
    Class_80023B78* m = new Class_80023B78;
    m->unk18 = 0;
#line 2489
    ELEM_ASSERT(m);
    if (strlen(arg) != 0) {
        m->unk14 = atof(arg);
    } else {
        m->unk14 = 25.0f;
    }
    ai->unkA8 = &m->unk18;
    ai->fn_8004E558(m);
}

// The new zombie fighting: closes in, then attacks or blocks
class Class_8002494C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_8002494C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0: {
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 3.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    }
    case 1: {
        int* blocked = ai->unkA8;
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8003AD98(1.0f, ai, "att_comboa", 0, 1);
        } else if (*blocked == 0) {
            fn_8003AD98(1.0f, ai, "att_block", 0, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
        return 0;
    }
    case 3: {
        fn_8003AAAC(ai, 1, 2, 1.0f);
        unk10++;
        return 2;
    }
    case 4:
        ai->fn_80047BE4(1.0f, 1);
        unk10++;
        return 0;
    case 5:
        ai->fn_801847B0();
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_8002494C::fn_80184D18()
{
    unk10 = 0;
}

int Class_8002494C::fn_80184D1C(int msg)
{
    unk10 = 0;
    return 1;
}

// The new zombie fights
void fn_8003B7D8(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002494C);
}

// The new zombie dodging: gets knocked about, dodges, then attacks
class Class_800251C0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_800251C0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    char unused[40];  // 40 bytes of the original's frame that no instruction touches; what they were is unknown
    if (unk10 == 0) {
        ai->fn_8004E558(new Class_8003A9B0);
        unk10++;
        return 1;
    }
    if (unk10 == 1) {
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    }
    if (unk10 == 2) {
        if ((int)fn_801941C0(100) > 0x32) {
            fn_8003AD98(1.0f, ai, "att_comboa", 0, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
        return 0;
    }
    ai->unk90.clear();
    return 1;
}

// The new zombie dodges
void fn_8003B864(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_800251C0);
}

// Asks the player whether it may block (message 0x2D)
struct Struct_80025398_Msg {
    Struct_80025398_Msg(Class_800683D4* from, int* answer) : unk0(0x2D), unk4(from), unk8(answer) {}

    int unk0;
    Class_800683D4* unk4;
    int* unk8;
};

// Blocks, if the player is close or lets it
class Class_80025398 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_80025398::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (!(c->unk23C == 4 || 8 == c->unk23C)) {
        Vec d = p->unk7C - c->unk7C;
        float d2 = d.fn_80194800_inline2();
        if (unk10 != 0) {
            return 1;
        }
        if (*ai->unkA8 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = *ai->unkA8;
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(c, &ok));
            if (!ok) {
                goto done;
            }
        }
        {
            fn_8003A6D8(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

// The third new zombie's weapon hits: its slam shakes the camera, the ground gets a blast,
// other enemies a big hit
void fn_8002550C(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    Struct_800D4398* atk = *(Struct_800D4398**)((char*)c + 0x208);
    Class_800FE1A0 fx;
    Mat m;
    fn_801952B0(m, hit->unk0);
    if (atk && atk->unk0 && strcmp(atk->unk0, "att_combob_1") == 0) {
        float d2 = (((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A2F0() - c->fn_8014A2F0()).fn_80194800_inline2();
        float t = fn_aicombat_inline(d2, 0.0f, 625.0f);
        float k = 1.0f - t / 625.0f;
        ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_8002550C_Msg(0x3C, k * 0.25f));
    }
    if (!hit->unk3C->fn_8014A2D8()) {
        {
            Class_80107BB0_Vec4 cells(fn_8014A850(c));
            fx.fn_800FE2E8("characters/zombie_new_3/fx/fx_ground_hit", &cells, 1, 0, &m, -1);
        }
        hit->unk3C->fn_8014A464(&Struct_8001C730_Msg((Class_800683D4*)hit->unk3C, hit->unk0));
        return;
    }
    {
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8("characters/jack3/fx/fx_spark_blade", &cells, 1, 0, &m, -1);
    }
    if (hit->unk3C != fn_8000E4D0_inline()) {
        Class_800683D4* who = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
        if (strcmp((const char*)who->unk134, (const char*)c->unk134) != 0) {
            hit->unk3C->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 0.0f, 1000, -1, 0));
            return;
        }
    }
    fn_8001E2D0(c, a, hit);
}

// The third new zombie's messages
void fn_80025978(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
            break;
        }
        float a = fn_800FCC50(*(const Vec*)(msg + 2) - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        if (fn_80194800_inline5(r) < 1.5707964f) {
            if (c->fn_8006B860()) {
                fn_8003A388(ai, "BLOCK");
            } else {
                fn_8003A6D8(ai, 1, 0.5f);
            }
        } else {
            if (c->fn_8006B860()) {
                c->fn_8006B858(0);
            }
            if (!c->unk1B8) {
                c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
                c->fn_8006B444(((const float*)msg)[5]);
            } else {
                c->fn_8006B444(((const float*)msg)[5] * 0.25f);
            }
            ai->fn_8004E558(new Class_8003A9B0);
        }
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

extern float lbl_803BE3A4;
void fn_8003BAA0(Class_80044144* ai);

// The third new zombie
class Class_80025CF8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    float unk14;  // its reach
};

int Class_80025CF8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_8002550C);
            w->unk2A8[3] = "m_hand_r";
            w->unk2A8[9] = "m_swordtip";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(lbl_803BE3A4, unk14, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003BAA0(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

void Class_80025CF8::fn_80184D18()
{
}

int Class_80025CF8::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

void fn_8003B974(Class_80044144* ai, const char* arg)
{
    Class_80025CF8* t = new Class_80025CF8;
    if (strlen(arg) != 0) {
        t->unk14 = atof(arg);
    } else {
        t->unk14 = 25.0f;
    }
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x200);
    ai->fn_8004E558(t);
}

// The third new zombie fighting: closes in, then attacks with one of three combos
class Class_80026278 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_80026278::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 5.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 3.5f, ai, 0x28, 1);
        }
        return 3;
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        int r = fn_801941C0(100);
        if (!(r < 0x43)) {
            fn_8001FC98(1.0f, ai, "att_comboa_1", 0);
        } else {
            if (r >= 0x22) {
                fn_8001FC98(1.0f, ai, "att_combob_1", 0);
            } else {
                fn_8001FC98(1.0f, ai, "att_comboc_1", 0);
            }
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_80026278::fn_80184D18()
{
    unk10 = 0;
}

int Class_80026278::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    unk10 = s && strcmp(s, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// The third new zombie fights
void fn_8003BAA0(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80026278);
}

// Mad Jack's weapon hits the player: sparks, and a hit (or a knockdown with a push)
void fn_80026A98(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 61 of 293 instructions differ,
    // starting before the call to fn_801952B0.
    Vec pos = fn_8000EBC8_inline(c, a);
    if ((Class_800683D4*)hit->unk3C->fn_8014A2D8() != fn_8000E4D0_inline()) {
        return;
    }
    float amount = 0.0f;
    Mat m;
    fn_801952B0(m, hit->unk0);
    Class_800FE1A0 fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[fn_801941FC(0, 4)];
    {
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
    }
    if (c->unk23C & 0x20) {
        amount = 1.0f;
    }
    int damage = fn_800D435C(c->unk134);
    if (c->unk23C & 0x20) {
        Vec d = (fn_8000E4D0_inline()->unk7C - c->unk7C).fn_80194800_inline3();
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(800.0f));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E4D0_Msg(0x2A, c));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, amount, damage, -1, 0));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
    } else {
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, amount, damage, -1, 0));
    }
}

// Finds the living Mad Jack machine near the character
Class_800683D4* fn_80026F2C(Class_80044144* ai)
{
    Class_800683D4* c = ai->unk28;
    Class_8017D3F8_Vec found(0);
    int n = fn_8014949C((Class_8017D3F8*)lbl_803C020C->things, c->unk7C, 200.0f, found);
    for (int i = 0; i < n; i++) {
        Class_80149CAC* o = (Class_80149CAC*)found[i];
        Class_800683D4* m = (Class_800683D4*)o->fn_8014A2D8();
        if (m && 0 < m->unk22C && strcmp((const char*)m->unk134, "madjackmachine") == 0) {
            return m;
        }
    }
    return 0;
}

extern Class_801053E8 lbl_803BF9DC;  // "spawnMadJack"
void fn_8003BD3C(Class_80044144* ai);

// Mad Jack's messages: dodges arrows, blocks hits in the direction they come from, sometimes
// gets hit (and tells the machine when he dies), dodges the player's attacks
void fn_8002706C(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: 10 of 315 instructions differ, starting before the call to fn_801941C0.
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            ai->fn_8004E558(new Class_8001EF7C);
            break;
        }
        float a = fn_800FCC50(*(const Vec*)(msg + 2) - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        if (c->fn_8006B860()) {
            if (fn_801941C0(100) < 10 && 0x14 < msg[6]) {
                c->fn_8006B858(0);
            } else {
                const char* name;
                if (fn_80194800_inline5(r) < 0.7853982f) {
                    name = "BLOCK_F";
                } else if (fn_80194800_inline5(r) < 2.3561945f) {
                    name = r > 0.0f ? "BLOCK_L" : "BLOCK_R";
                } else {
                    name = r > 0.0f ? "BLOCK_BL" : "BLOCK_BR";
                }
                fn_8003A388(ai, name);
                break;
            }
        } else {
            fn_8003A6D8(ai, 0, 0.5f);
            break;
        }
        if (c->fn_8006B860()) {
            c->fn_8006B858(0);
        }
        if (!c->unk1B8) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            c->fn_8006B444(((const float*)msg)[5]);
            if (c->unk22C < 1) {
                Class_800683D4* m = fn_80026F2C(ai);
                m->fn_8014A464(&Struct_8000E4D0_Msg(0x30, c));
                lbl_803BF9DC.fn_80105550(0.0f);
            }
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        fn_8003BD3C(ai);
        break;
    }
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(ai->unk28, &ok));
        if (ok && fn_801941C0(100) < 0x28) {
            int anim = fn_8000E4D0_inline()->unk18C;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
            } else if (anim == 0xC9) {
                fn_8001E168(ai);
            }
        }
        break;
    }
    case 0x1F:
        if (c->unk23C != 0 && (const char*)msg[2] && strcmp((const char*)msg[2], "arrow") == 0 &&
            ((int)fn_801941C0(100) < 0x32 || !fn_8001DEB0(ai))) {
            fn_8001E018(ai);
        }
        break;
    }
}

void fn_8003BCB0(Class_80044144* ai);

// Mad Jack
class Class_80027558 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    float unk14;  // his reach
};

int Class_80027558::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_80026A98);
            w->unk2A8[9] = "m_swordtip";
            *(std::string*)((char*)w + 0x2C8) = "L_hand";
            w->unk2A8[3] = "R_hand";
            *(std::string*)((char*)w + 0x2A8) = "L_toe";
            *(std::string*)((char*)w + 0x2B8) = "R_toe";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(360.0f, unk14, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003BCB0(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

int Class_80027558::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

void fn_8003BB7C(Class_80044144* ai, const char* arg)
{
    Class_80027558* t = new Class_80027558;
    if (strlen(arg) != 0) {
        t->unk14 = atof(arg);
    } else {
        t->unk14 = 50.0f;
    }
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x200);
    ai->fn_8004E558(t);
}

// Jumps away from a point (forwards, sideways or back, by where it is)
class Class_80028118 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Vec unk14;  // from where
};

int Class_80028118::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk10 == 0) {
        c->fn_800696B0();
        float a = fn_800FCC50(unk14 - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        if (fn_80194800_inline5(r) < 0.7853982f) {
            if (fn_801941C0(100) < 0x32) {
                ai->fn_8004A1E4(0xD5, 5, 1.0f);
            } else {
                ai->fn_8004A1E4(0xD4, 5, 1.0f);
            }
        } else if (fn_80194800_inline5(r) < 2.3561945f) {
            if (r > 0.0f) {
                ai->fn_8004A1E4(0xD6, 5, 1.0f);
            } else {
                ai->fn_8004A1E4(0xD7, 5, 1.0f);
            }
        } else if (r > 0.0f) {
            ai->fn_8004A1E4(0xD8, 5, 1.0f);
        } else {
            ai->fn_8004A1E4(0xD9, 5, 1.0f);
        }
        unk10++;
        return 0;
    }
    c->fn_8006BC44();
    return 1;
}

void Class_80028118::fn_80184D18()
{
    unk10 = 0;
}

int Class_80028118::fn_80184D1C(int msg)
{
    unk10 = 0;
    return 1;
}

// Mad Jack fighting: closes in, attacks with a combo of one to three hits, dodges
class Class_800282FC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_800282FC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0: {
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 3.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    }
    case 1: {
        int r = fn_801941C0(100);
        int n = fn_801941C0(3) + 1;
        if (!(r < 0x4C)) {
            fn_8003AD98(1.0f, ai, "att_comboa", n, 1);
        } else {
            if (0x32 < r) {
                fn_8003AD98(1.0f, ai, "att_combob", n, 1);
            } else if (r >= 0x1A) {
                fn_8003AD98(1.0f, ai, "att_comboc", n, 1);
            } else {
                fn_8003AD98(1.0f, ai, "att_combod", n, 1);
            }
        }
        if (n >= 2) {
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 2:
        unk10 = 3;
        if (d < 3.0f) {
            fn_8001E168(ai);
            return 0;
        }
        // fall through
    case 3:
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10 = 0;
        return 0;
    case 4:
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        ai->fn_80006428(10, 2);
        ai->fn_80047CFC(300, 0);
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_800282FC::fn_80184D18()
{
    unk10 = 0;
}

int Class_800282FC::fn_80184D1C(int msg)
{
    unk10 = 0;
    return 1;
}

// Mad Jack fights
void fn_8003BCB0(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_800282FC);
}

// Mad Jack dodging: gets knocked about, dodges, then attacks with a four-hit combo
class Class_800289F0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_800289F0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk10 == 0) {
        ai->fn_8004E558(new Class_8003A9B0);
        unk10++;
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 3);
        return 0;
    } else if (unk10 == 1) {
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    } else if (unk10 == 2) {
        int r = fn_801941C0(100);
        int k = 4;
        if (r >= 0x4C) {
            fn_8003AD98(1.0f, ai, "att_comboa", k, 1);
        } else {
            if (0x32 < r) {
                fn_8003AD98(1.0f, ai, "att_combob", k, 1);
            } else if (0x19 < r) {
                fn_8003AD98(1.0f, ai, "att_comboc", k, 1);
            } else {
                fn_8003AD98(1.0f, ai, "att_combod", k, 1);
            }
        }
        unk10++;
    }
    ai->unk90.clear();
    return 1;
}

// Mad Jack dodges
void fn_8003BD3C(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_800289F0);
}

// Blocks, if the player is close or lets it
class Class_800290BC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_800290BC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (!(c->unk23C == 4 || c->unk23C == 8 || c->unk23C == 0x80)) {
        Vec d = p->unk7C - c->unk7C;
        float d2 = d.fn_80194800_inline2();
        if (unk10 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = unk10;
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(c, &ok));
            if (!ok) {
                goto done;
            }
        }
        {
            fn_8003A6D8(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

void fn_8003C024(Class_80044144* ai);

// The scotsman's messages: hits knock him about (or kill him), he sometimes dodges the
// player's attacks
void fn_80029228(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: only offsets or constants differ near the call to fn_801941C0.
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
            return;
        }
        float a = fn_800FCC50(*(const Vec*)(msg + 2) - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        if (c->fn_8006B860()) {
            c->fn_8006B858(0);
        }
        if (!c->unk1B8) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            c->fn_8006B444(((const float*)msg)[5]);
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        if (c->unk22C < 1) {
            fn_8003C024(ai);
            return;
        }
        ai->fn_8004E558(new Class_8003A9B0);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(ai->unk28, &ok));
        if (ok && fn_801941C0(100) < 0x14) {
            int anim = fn_8000E4D0_inline()->unk18C;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
            }
        }
        break;
    }
    }
}

void fn_8003BDC8(Class_800683D4* c, int a, Struct_80149624_Hit* hit);
void fn_8003BF98(Class_80044144* ai);

// The scotsman's weapon hits
void fn_8003BDC8(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    fn_8001E2D0(c, a, hit);
}

// The scotsman
class Class_80029578 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    int unk14;  // step
    float unk18;  // his reach
};

int Class_80029578::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk14) {
    case 0:
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_8003BDC8);
            w->unk2A8[9] = "m_swordtip";
            *(std::string*)((char*)w + 0x348) = "m_gun";
            *(std::string*)((char*)w + 0x2C8) = "L_hand";
            w->unk2A8[3] = "R_hand";
            *(std::string*)((char*)w + 0x2A8) = "L_toe";
            *(std::string*)((char*)w + 0x2B8) = "R_toe";
            *(std::string*)((char*)w + 0x328) = "head";
            w->unk2A8[13] = "breathing";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk14++;
        return 2;
    case 1: {
        fn_8003AE6C(lbl_803BE39C, unk18, ai, "head");
        unk14++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003BF98(ai);
        unk14 = 0;
        return 0;
    }
    return 3;
}

int Class_80029578::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk14 = 2;
    }
    return 1;
}

void fn_8003BE68(Class_80044144* ai, const char* arg)
{
    Class_80029578* t = new Class_80029578;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 25.0f;
    }
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x200);
    ai->fn_8004E558(t);
}

// The scotsman fighting: closes in, attacks with a combo of one to three hits, dodges
class Class_8002A770 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_8002A770::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 3.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        int r = fn_801941C0(100);
        int n = fn_801941C0(3) + 1;
        if (r >= 0x4C) {
            fn_8003AD98(1.0f, ai, "att_comboa", n, 1);
        } else {
            if (0x32 < r) {
                fn_8003AD98(1.0f, ai, "att_combob", n, 1);
            }
        }
        if (n >= 2) {
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 3:
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8001DEB0(ai);
        } else {
            fn_8001E018(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_8002A770::fn_80184D18()
{
    unk10 = 0;
}

int Class_8002A770::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    unk10 = s && strcmp(s, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// The scotsman fights
void fn_8003BF98(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002A770);
}

// Plays the death animation (answering no messages), then goes
class Class_8002AAA4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8002AAA4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    ai->unk90.clear();
    ai->unk90.push_back(-1);
    if (unk10 == 0) {
        ai->fn_80006428(0x67, 4);
        unk10++;
        return 0;
    }
    if (!ai->fn_800063C4()) {
        return 3;
    }
    ai->unk28->fn_v22(0);
    return 1;
}

// Dies
void fn_8003C024(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002AAA4);
}

// Blocks, if the player is close or lets it
class Class_8002AC7C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8002AC7C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (!(c->unk23C == 4 || c->unk23C == 8 || c->unk23C == 0x80)) {
        Vec d = p->unk7C - c->unk7C;
        float d2 = d.fn_80194800_inline2();
        if (unk10 != 0) {
            return 1;
        }
        if (!(d2 < 9.0f)) {
            int ok = unk10;
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(c, &ok));
            if (!ok) {
                goto done;
            }
        }
        {
            fn_8003A6D8(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

// The new sword minion's weapon hits the player: sparks, a knockdown if the attack does it,
// and a hit (with a push unless the attack doesn't push or the player blocks)
void fn_8002ADE8(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: 80 of 299 instructions differ (ours has 3 more), starting before the call to
    // fn_801952B0.
    Vec pos = fn_8000EBC8_inline(c, a);
    if ((Class_800683D4*)hit->unk3C->fn_8014A2D8() != fn_8000E4D0_inline()) {
        return;
    }
    float amount = 0.0f;
    Struct_800D4398* atk = *(Struct_800D4398**)((char*)c + 0x208);
    Mat m;
    fn_801952B0(m, hit->unk0);
    Class_800FE1A0 fx;
    const char* names[5] = {
        "characters/jack3/fx/fx_spark_blade",  "characters/jack3/fx/fx_spark_blade2",
        "characters/jack3/fx/fx_spark_blade3", "characters/jack3/fx/fx_spark_blade4",
        "characters/jack3/fx/fx_spark_blade5",
    };
    const char* name = names[fn_801941FC(0, 4)];
    {
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8(name, &cells, 1, 0, &m, -1);
    }
    int damage = atk->unk4;
    if (atk->unkC) {
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E4D0_Msg(0x2A, c));
    }
    if (atk->unk8 && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->unk7C - c->unk7C).fn_80194800_inline3();
        Vec v = d * 8.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(200.0f));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, Vec(hit->unk0), amount, damage, -1, 0));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
    } else {
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, amount, damage, -1, 0));
    }
}

void fn_8003C4A0(Class_80044144* ai);
void fn_8003C3D8(Class_80044144* ai);

// The new sword minion's messages: blocks hits from the front (or gets hit hard), sometimes
// dodges, dodges arrows
void fn_8002B288(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
            break;
        }
        float a = fn_800FCC50(*(const Vec*)(msg + 2) - c->unk7C);
        float b = fn_800FCC7C(c->fn_8014A354());
        float r = fn_80194800_inline7(a - b, -3.1415927f, 3.1415927f);
        int* state = ai->unkA8;
        if (fn_80194800_inline5(r) < 0.7853982f) {
            if (c->fn_8006B860()) {
                if (0x3C < msg[6]) {
                    fn_8003C4A0(ai);
                    return;
                }
                fn_8003A388(ai, "BLOCK");
                return;
            }
            if (state[10] == 0 && fn_801941C0(100) < 5) {
                fn_8003A6D8(ai, 1, 1.0f);
                return;
            }
        }
        if (c->fn_8006B860()) {
            c->fn_8006B858(0);
        }
        if (!c->unk1B8) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            c->fn_8006B444(((const float*)msg)[5]);
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        fn_8003C3D8(ai);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x1F:
        if (c->unk23C != 0 && (const char*)msg[2] && strcmp((const char*)msg[2], "arrow") == 0 &&
            ((int)fn_801941C0(100) < 0x32 || !fn_8001DEB0(ai))) {
            fn_8001E018(ai);
        }
        break;
    }
}

// The new sword minion's state, which its behaviours reach through the controller
struct Struct_8002B7C0_State {
    Struct_8002B7C0_State(Class_80192DE8* const& s) : unk0(0), unk4(s, 5), unk28(0) {}
    ~Struct_8002B7C0_State() { unk4.fn_800E01F8(); }

    int unk0;  // hits taken in a row
    Class_800DFF98 unk4;
    int unk28;  // it has dodged
};

// The new sword minion
class Class_8002B7C0 : public Class_8000E4D0 {
public:
    Class_8002B7C0(Class_80044144* ai) : unk14(ai), unk48(ai->Class_80191558::unk8) {}
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    Class_8001C964 unk14;  // its splashes
    Struct_8002B7C0_State unk48;
    float unk74;  // its reach
};

void fn_8002B674(Class_80044144* ai, const char* arg)
{
    Class_8002B7C0* t = new Class_8002B7C0(ai);
    if (strlen(arg) != 0) {
        t->unk74 = atof(arg);
    } else {
        t->unk74 = 25.0f;
    }
    ai->fn_8004E558(t);
}

void fn_8003C34C(Class_80044144* ai);

int Class_8002B7C0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        if (!ai->unkA8) {
            ai->unkA8 = (int*)&unk48;
        }
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_8002ADE8);
            *(std::string*)((char*)w + 0x2C8) = "m_gun_L";
            w->unk2A8[3] = "m_gun_R";
            w->unk2A8[9] = "m_swordtip_L";
            *(std::string*)((char*)w + 0x348) = "m_swordtip_R";
            *(std::string*)((char*)w + 0x2A8) = "L_toe";
            *(std::string*)((char*)w + 0x2B8) = "R_toe";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(360.0f, unk74, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003C34C(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

int Class_8002B7C0::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

// The new sword minion fighting: closes in, attacks with a combo of two or three hits, dodges
class Class_8002C5A8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_8002C5A8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 3.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 2.5f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        int r = fn_801941C0(100);
        int n = fn_801941C0(2) + 2;
        if (r >= 0x33) {
            fn_8003AD98(1.0f, ai, "att_comboa", n, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", n, 1);
        }
        unk10++;
        return 0;
    }
    case 2:
        if (!fn_8001DEB0(ai) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_8002C5A8::fn_80184D18()
{
}

int Class_8002C5A8::fn_80184D1C(int msg)
{
    unk10 = 0;
    return 1;
}

// The new sword minion fights
void fn_8003C34C(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002C5A8);
}

// The new sword minion gets hit: after four hits in a row it stops answering and dodges, then
// attacks
class Class_8002CD40 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8002CD40::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Struct_8002B7C0_State* s = (Struct_8002B7C0_State*)ai->unkA8;
    if (unk10 == 0) {
        Class_800DFF98& t = s->unk4;
        if (t.unk20 == 3) {
            s->unk0 = 0;
            t.fn_800E01F8();
        }
        t.fn_800E0068(2.0f);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        if (ai->unk28->unk22C < 1) {
            t.fn_800E01F8();
        }
        ai->fn_8004E558(new Class_8003A9B0);
        if (++s->unk0 >= 4) {
            ai->unk90.clear();
            ai->unk90.push_back(-1);
            s->unk0 = 0;
            unk10++;
            return 0;
        }
        return 1;
    } else if (unk10 == 1) {
        if (0x32 > (int)fn_801941C0(100) || !fn_8001DEB0(ai)) {
            fn_8001E018(ai);
        }
        unk10++;
        return 0;
    } else if (unk10 == 2) {
        if (!((int)fn_801941C0(100) < 0x33)) {
            fn_8003AD98(1.0f, ai, "att_comboa", 0, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", 0, 1);
        }
        unk10++;
        return 0;
    } else {
        ai->unk90.clear();
        return 1;
    }
}

// The new sword minion gets hit
void fn_8003C3D8(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002CD40);
}

// Blocks, if the player is close (or lets it) and in front
class Class_8002D3C0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8002D3C0::fn_801849B8()
{
    // NON-MATCHING: 44 of 102 instructions differ, starting before the call to fn_8001DDB4.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (!(c->unk23C == 4 || c->unk23C == 8)) {
        Vec d = p->unk7C - c->unk7C;
        if (unk10 != 0) {
            return 1;
        }
        if (9.0f <= d.fn_80194800_inline2()) {
            int ok = unk10;
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(c, &ok));
            if (!ok) {
                goto done;
            }
        }
        if (fn_8001DDB4(90.0f, c, 1) && fn_8001DA30(90.0f, c, 0)) {
            fn_8003A6D8(ai, 0, 0.5f);
        }
    done:
        unk10++;
        return 0;
    }
    return 1;
}

// The new sword minion dodges back (sideways one way or the other), then attacks or dodges
class Class_8002D558 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();

    int unk14;  // stays
};

int Class_8002D558::fn_801849B8()
{
    // NON-MATCHING: the original calls Class_80044144::fn_8004E558 where ours inlines it; an
    // if/else is laid out the other way round; 25 of 190 instructions differ (ours has 15 fewer),
    // starting before the call to __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_8002B7C0_State* s = (Struct_8002B7C0_State*)ai->unkA8;
    if (unk10 == 0) {
        c->fn_8006B858(0);
        s->unk28 = 1;
        if (fn_801941C0(100) < 0x32) {
            fn_8003AAAC(ai, 0xAD, 5, 1.0f);
        } else {
            fn_8003AAAC(ai, 0xAE, 5, 1.0f);
        }
    } else if (unk10 == 1) {
        ai->fn_80006428(ai->fn_80005A98(1, 1), 4);
        ai->fn_80047BE4(1.0f, 0);
    } else if (unk10 == 2) {
        s->unk28 = 0;
        if (unk14) {
            return 1;
        }
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        if (((int)fn_801941C0(100) < 0x32 || !fn_8001DEB0(ai)) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
    } else {
        return 1;
    }
    unk10++;
    return 0;
}

void Class_8002D558::fn_80184D14()
{
    unk14 = 1;
}

void fn_8003C4A0(Class_80044144* ai)
{
    Class_8002D558* t = new Class_8002D558;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// The rock boss's fists hit: objects get a blast (and a fist pound), the player a hit (and
// maybe a knockdown or a push)
void fn_8002D850(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 44 of 338 instructions differ
    // (ours has 1 fewer), starting before the call to __14Class_800FE1A0.
    Vec pos = fn_8000EBC8_inline(c, a);
    if (!hit->unk3C->fn_8014A2D8()) {
        hit->unk3C->fn_8014A464(&Struct_8001C730_Msg((Class_800683D4*)hit->unk3C, hit->unk0));
        Class_800FE1A0 unused;
        Mat t;
        fn_801952B0(t, hit->unk0);
        Class_800FE1A0 fx;
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        fx.fn_800FE2E8("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &t, -1);
    }
    Class_800683D4* o = (Class_800683D4*)hit->unk3C->fn_8014A2D8();
    if (o != fn_8000E4D0_inline()) {
        return;
    }
    Struct_800D4398* atk = *(Struct_800D4398**)((char*)c + 0x208);
    if (!atk) {
        o->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, fn_800D435C(c->unk134), -1, 0));
        return;
    }
    int damage = atk->unk4;
    if (atk->unkC != 0) {
        o->fn_8014A464(&Struct_8000E4D0_Msg(0x2A, c));
    }
    if (atk->unk8 && !fn_8000E4D0_inline()->fn_8006B860()) {
        Vec d = (fn_8000E4D0_inline()->unk7C - c->unk7C).fn_80194800_inline3();
        d.unk8 = 0.0f;
        Vec v = d * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(800.0f));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, damage, -1, 0));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, damage));
    } else {
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, hit->unk0, 1.0f, damage, -1, 0));
    }
}

void fn_8003C754(Class_80044144* ai);
void fn_8003C870(Class_80044144* ai);

// The rock boss's messages: a hit wakes it up; while it isn't blocking, only hits close to its
// "abs" bone hurt it
void fn_8002DD98(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 42 of 168 instructions differ
    // (ours has 3 fewer), starting before the call to Class_800683D4::fn_8006BC44.
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3:
        if (c->unk23C == 0) {
            fn_8003A388(ai, "WAKE_UP");
            return;
        }
        if (!c->fn_8006B860()) {
            if (c->unk1B8) {
                return;
            }
            int b = c->fn_800FDAD4("abs");
            Struct_800FDADC bm;
            Mat m;
            c->fn_800FDADC(b, &bm);
            c->fn_800FDAEC(m);
            PSMTX44Concat(bm.unk0.unk0, m.unk0, m.unk0);
            Vec p;
            fn_80195C18(m, Vec(0.0f, 0.0f, 0.0f), p);
            if ((p - *(const Vec*)(msg + 2)).fn_80194800_inline2() < 3.0) {
                c->fn_8006B444(0.0f);
                c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
                if (c->unk22C < 1) {
                    fn_8003C754(ai);
                    return;
                }
                fn_8003C870(ai);
                return;
            }
            return;
        }
        // fall through
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    }
}

// The rock boss
class Class_8002E174 : public Class_8000E4D0 {
public:
    Class_8002E174(Class_80044144* ai) : unk14(ai->unk28, "m_rumble") {}
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Class_80039EB4 unk14;
    float unk38;  // its reach
};

void fn_8002E038(Class_80044144* ai, const char* arg)
{
    Class_8002E174* t = new Class_8002E174(ai);
    if (strlen(arg) != 0) {
        t->unk38 = atof(arg);
    } else {
        t->unk38 = 25.0f;
    }
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x200);
    ai->fn_8004E558(t);
}

extern float lbl_803BE3B8;
void fn_8003CAD8(Class_80044144* ai);

int Class_8002E174::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk23C = 0;
    switch (unk10) {
    case 0:
        if (!c->unk288) {
            Class_80086B44* w = new Class_80086B44(c, fn_8002D850);
            *(std::string*)((char*)w + 0x2C8) = "L_hand";
            *(std::string*)((char*)w + 0x2D8) = "R_hand";
            *(std::string*)((char*)w + 0x2F8) = "R_elbow";
            *(std::string*)((char*)w + 0x2E8) = "L_elbow";
            *(std::string*)((char*)w + 0x388) = "R_shoulder";
            *(std::string*)((char*)w + 0x398) = "L_shoulder";
        }
        ai->fn_8004E558(new Class_8001E78C);
        unk10++;
        return 2;
    case 1: {
        fn_8003AE6C(lbl_803BE3B8, unk38, ai, "head");
        unk10++;
        return 0;
    }
    case 2:
        ai->fn_801847B0();
        fn_8003CAD8(ai);
        unk10 = 0;
        return 0;
    }
    return 3;
}

void Class_8002E174::fn_80184D18()
{
}

int Class_8002E174::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "WAKE_UP") == 0) {
        unk10 = 2;
    }
    return 1;
}

// Dies: answers no messages, falls, then goes
class Class_8002EF44 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8002EF44::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        c->unk254 = 10;
        ai->fn_8004A1E4(0x67, 4, 1.0f);
        unk10++;
        return 0;
    case 1:
        ai->fn_80046098();
        unk10++;
        return 0;
    }
    return 1;
}

// Dies
void fn_8003C754(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002EF44);
}

// Whether an animation's time passed x since the last frame (it may have wrapped around)
static inline bool fn_8002F114_inline2(float last, float t, float x)
{
    int crossed = (last < x) != (t < x);
    if (t < last) {
        return !crossed;
    }
    return crossed;
}

extern float lbl_803BE3BC;  // the roll's animation time in the last frame

// The rock boss rolls at the player for a while, pounding the ground, and hits the player or
// objects in its way
class Class_8002F114 : public Class_8000E4D0 {
public:
    Class_8002F114(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 7) {}
    virtual int fn_801849B8();

    Class_800DFF98 unk14;  // how long it rolls
    Class_800FE1A0 unk38;
};

int Class_8002F114::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes smaller; 187 of 650 instructions
    // differ (ours has 6 more), starting before the call to __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    Struct_800683D4_Params* params = c->unk134;
    if (unk10 == 0) {
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        ai->fn_8004E558(new Class_8003A9B0);
        unk10++;
        return 0;
    } else if (unk10 == 1) {
        fn_8003AC58(ai, "att_roll_start", 4, 1);
        unk10++;
        return 0;
    } else if (unk10 == 2) {
        if (!ai->fn_800063C4()) {
        } else {
            unk10++;
        }
        return 3;
    } else if (unk10 == 3) {
        unk14.fn_800E0068(10.0f);
        fn_8003AC58(ai, "att_roll", 3, 1);
        unk10++;
        return 2;
    } else if (unk10 == 4) {
        if (unk14.unk20 == 3) {
            unk10 = 5;
            lbl_803BE3BC = 0.0f;
        } else {
            float t = c->unk138->fn_800F4FBC();
            Mat m;
            fn_801952B0(m, c->fn_8014A2F0() + Vec(0.0f, 0.0f, -c->fn_8014A3BC()));
            if (fn_8002F114_inline2(lbl_803BE3BC, t, 0.0f) || fn_8002F114_inline2(lbl_803BE3BC, t, 0.5f) != 0) {
                Class_800FE1A0 fx;
                Class_80107BB0_Vec4 cells(fn_8014A850(c));
                fx.fn_800FE2E8("characters/boss_rock/fx/fx_fist_pound", &cells, 1, 0, &m, -1);
            }
            Vec d = p->unk7C - c->unk7C;
            Struct_80149624_Hit hit;
            lbl_803BE3BC = t;
            if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unkC->unk28, c->unk7C, c->unk7C + ai->Class_8006BB78::unk0 * ai->fn_80191558_inline5()->unk18, 0.0f, 4.0f, 4.0f, 0x8000, &hit)) {
                if (!hit.unk3C->fn_8014A2D8()) {
                    hit.unk3C->fn_8014A464(&Struct_8001C730_Msg((Class_800683D4*)hit.unk3C, Vec(hit.unk0)));
                } else if (hit.unk3C == fn_8000E4D0_inline()) {
                    Vec n = Vec(d.unk0, d.unk4, 0.0f).fn_80194800_inline3();
                    Vec v = n * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(400.0f));
                    fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, Vec(c->unk7C), 1.0f, 0x14, -1, 0));
                    fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, 0x14));
                    lbl_803BE3BC = 0.0f;
                    unk10++;
                }
            }
            int done;
            Quat r = c->fn_8014A354();
            Quat q = fn_8003F3B0(params->unk120, r, d, &done);
            ai->Class_8006BB78::unk0 = d;
            ai->fn_80006310(q, d, 1, 0);
        }
    }
    if (unk10 == 5) {
        fn_8003AC58(ai, "att_roll_end", 5, 1);
        *(float*)((char*)c->unk138 + 0x54) = 1.0f;
        unk10++;
    }
    if (unk10 == 6 && ai->fn_800063C4()) {
        return 1;
    }
    return 3;
}

void fn_8003C870(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002F114(ai));
}

// The rock boss's projectile
static Struct_800C2FE0 lbl_8024B868 = {
    "characters/boss_rock/fx/fx_projectile",
    "characters/boss_rock/fx/fx_targethit",
    "characters/boss_rock/fx/fx_groundhit",
    "characters/boss_rock/fx/fx_groundhit",
    "characters/boss_rock/fx/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "stalactite",
    0,
};

// Drops a rock near where the player will be (now and then right on the player)
void fn_8002FB24(Class_8000E4D0* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 135 of 185 instructions differ
    // (ours has 13 fewer), starting before the call to fn_8019412C.
    Class_80044144* ai = task->unkC;
    for (int i = 1; i != 0; i--) {
        Class_800683D4* c = ai->unk28;
        Vec r(fn_8019412C(-4.0f, 4.0f), fn_8019412C(-4.0f, 4.0f), fn_8019412C(-0.0f, 0.0f));
        if (fn_801941C0(100) < 10) {
            r = Vec(0.0f, 0.0f, 0.0f);
        }
        Struct_800C1388_At at;
        at.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        at.unkC = 0xFFFFFFFF;
        Class_800683D4* p = fn_8000E4D0_inline();
        Vec ahead = p->fn_8014A2F0() + p->fn_8014A37C() * 45.0f * ai->Class_80191558::unk8->unk18;
        at.unk0 = r + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.unkC = fn_8014A850(fn_8000E4D0_inline()).unk0;
        Vec v(0.0f, 0.0f, 0.0f);
        Vec g(0.0f, 0.0f, -50.0f);
        Class_800C1388* o = fn_800C2FE0(&lbl_8024B868, c, &at, &v, &g, 0, 0.0f);
        if (o) {
            o->fn_800C1644(lbl_8024B868.unk0, 1, 0);
        }
    }
}

// The Mad Jack machine fighting: closes in, attacks, then rumbles until its timer runs out and
// is vulnerable for a while
class Class_8002FE08 : public Class_8000E4D0 {
public:
    Class_8002FE08(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 7) {}
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Class_800DFF98 unk14;  // how long it fights
    int unk38;
};

// Turns into a rock-dropping run
class Class_8003C914 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8003C914::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (0 < fn_8000E4D0_inline()->unk22C) {
        switch (unk10) {
        case 0:
            fn_8002FB24(this);
            unk10++;
            return 0;
        case 1:
            ai->fn_80047BE4(fn_8019412C(0.125f, 0.25f), 0);
            unk10 = 0;
            return 0;
        }
    }
    return 1;
}

int Class_8002FE08::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d = fn_80194800_inline6((p->unk7C - c->unk7C).fn_80194800_inline2());
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        c->unk1B8 = 1;
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d < 6.0f) {
            unk10++;
        } else {
            fn_8003AB88(10.0f, 6.0f, ai, 0x28, 1);
        }
        return 3;
    case 1: {
        unk14.fn_800E0068(10.0f);
        unk38 = 0;
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 3);
        fn_80022380_inline(ai, 0x1F);
        int r = fn_801941C0(100);
        int n = fn_801941C0(1) + 2;
        if (r >= 0x33) {
            fn_8003AD98(1.0f, ai, "att_comboa", n, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", n, 1);
        }
        Class_800DFF98& t = unk14;
        if (t.unk20 == 3) {
            t.fn_800E01F8();
            unk10++;
        } else {
            unk10 = 0;
        }
        return 0;
    }
    case 2:
        ai->fn_8004E558(new Class_8003C914);
        unk10++;
        return 2;
    case 3: {
        Class_800DFF98& t = unk14;
        t.fn_800E0068(10.0f);
        fn_8001FC98(1.0f, ai, "att_rumble", 0);
        if (t.unk20 == 3) {
            ai->fn_801847B0();
            t.fn_800E01F8();
            unk10++;
        }
        return 3;
    }
    case 4:
        for (int* q = ai->unk90.begin(); q != ai->unk90.end(); q++) {
            if (*q == 3) {
                ai->unk90.erase(q);
                break;
            }
        }
        c->unk1B8 = 0;
        fn_8003AC58(ai, "vulnerable", 4, 1);
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_8002FE08::fn_80184D18()
{
    unk10 = 0;
}

int Class_8002FE08::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "BREAK_PLATFORM") == 0) {
        unk10 = 1;
    }
    if (unk10 == 4) {
        unk38 = 1;
    }
    return 1;
}

void fn_8003CAD8(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8002FE08(ai));
}

// A position and the cell it is in
struct Struct_80030A2C_Where {
    Struct_80030A2C_Where(const Vec& p, unsigned long cell) : unk0(p), unkC(cell) {}

    Vec unk0;
    unsigned long unkC;
};

// The Mad Jack machine's projectile: it waits, then flies to Mad Jack's gun, faster and faster
class Class_80030A2C : public Class_800FDA70, public Class_80191558 {
public:
    Class_80030A2C(Class_800683D4* owner, const Vec& p, const Vec& v, const Vec& a)
        : Class_80191558(lbl_803C020C->scheduler, 5), unk20(owner), unk34(0), unk38(1.5f), unk3C(v),
          unk48(p, fn_8014A850(fn_8000E4D0_inline()).unk0), unk58(a), unk64(p), unk70(0.0f)
    {
        fn_80191558_inline7(this);
    }
    ~Class_80030A2C()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_801916B8();
    int fn_8003CDF8();  // it has arrived
    void fn_8003CE00();  // moves its effect

    Class_801960B8_Ref<Class_80149CAC> unk20;  // its owner
    Class_800FE1A0 unk28;  // its effect
    int unk34;  // it has arrived
    float unk38;  // how long it waits
    Vec unk3C;  // velocity
    Struct_80030A2C_Where unk48;  // where it is, and its cell
    Vec unk58;  // acceleration
    Vec unk64;  // where it started
    float unk70;
};

void Class_80030A2C::fn_v02(Class_80107BB0_Vec4& out)
{
    Class_80107BB0_Vec4 cells(fn_8014A850(fn_8000E4D0_inline()));
    out = cells;
}

void Class_80030A2C::fn_800FDAF0(float* v)
{
}

int Class_80030A2C::fn_8003CDF8()
{
    return unk34;
}

void Class_80030A2C::fn_8003CE00()
{
    Mat m;
    fn_801952B0(m, unk48.unk0);
    unk28.fn_800FE454(m);
}

void Class_80030A2C::fn_801916B8()
{
    // NON-MATCHING: the original computes the first cell list's address before fn_8014A850 and
    // schedules the vector maths differently
    if (0.0f < unk38) {
        unk38 -= fn_80191558_inline5()->unk18;
        fn_80191558_inline7(this);
        return;
    }
    if (unk28.fn_800FE5E0()) {
        Mat m;
        fn_801952B0(m, Vec(unk48.unk0));
        Class_80107BB0_Vec4 cells(fn_8014A850(unk20.fn_801960B8_inline2()));
        unk28.fn_800FE2E8("characters/madjack/fx/fx_projectile", &cells, 0, 0, &m, -1);
    }
    Vec from = unk48.unk0;
    float top = fn_80194800_inline6(120.0f);
    unk3C += unk58 * fn_80191558_inline5()->unk18;
    float v2 = unk3C.fn_80194800_inline2();
    if (v2 > top * top && v2 != 0.0f) {
        unk3C *= top * fn_80194800_inline(v2);
    }
    Vec gun = fn_8001C858((Class_800683D4*)unk20.fn_801960B8_inline2(), "m_gun");
    float a = fn_80194800_inline6(unk58.fn_80194800_inline2());
    unk58 = gun - from;
    float l2 = unk58.fn_80194800_inline2();
    if (l2 != 0.0f) {
        unk58 *= fn_80194800_inline(l2) * (a + 2.0f);
    }
    if (8000.0f < a) {
        unk3C = unk58 * fn_80191558_inline5()->unk18;
        float m2 = unk58.fn_80194800_inline2();
        if (m2 != 0.0f) {
            unk58 *= fn_80194800_inline(m2) * 8000.0f;
        }
    }
    Vec p;
    float d2 = (unk48.unk0 - gun).fn_80194800_inline2();
    if (d2 < 1.0f) {
        p = unk48.unk0 + (gun - unk48.unk0) * fn_80191558_inline5()->unk18 * 32.0f;
    } else {
        p = unk48.unk0 + unk3C * fn_80191558_inline5()->unk18;
    }
    unk48.unk0 = p;
    fn_8003CE00();
    if (d2 < 0.25f) {
        unk28.fn_800FE3B8(0);
        unk28.fn_800FDDC8();
        Mat t;
        fn_801952B0(t, unk48.unk0);
        Class_800FE1A0 fx;
        {
            Class_80107BB0_Vec4 cells(fn_8014A850(unk20.fn_801960B8_inline2()));
            fx.fn_800FE2E8("characters/madjack/fx/fx_muzzle", &cells, 1, 0, &t, -1);
        }
        unk34 = 1;
    } else {
        fn_80191558_inline7(this);
    }
}

// Waits for its projectile to arrive
class Class_8003D1E0 : public Class_8000E4D0 {
public:
    Class_8003D1E0(Class_800683D4* owner, Vec p, Vec v, Vec a) : unk14(owner, p, v, a) {}
    virtual int fn_801849B8();

    Class_80030A2C unk14;
};

int Class_8003D1E0::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk10 == 0) {
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        if (!unk14.fn_8003CDF8()) {
            return 3;
        }
        unk10++;
        return 0;
    }
    if (unk10 == 1) {
        *(int*)((char*)ai->unkA8 + 0x28) = 1;
    }
    ai->unk90.clear();
    return 1;
}

void fn_8003D74C(Class_80044144* ai);
void fn_80031484(Class_80044144* ai, const Vec& p, const Vec& v, const Vec& a);

// The Mad Jack machine's force field state, which its behaviours reach through the controller
class Class_8003CEF4 : public Class_80191558 {
public:
    Class_8003CEF4(Class_800683D4* c)
        : Class_80191558(c->fn_80191558_inline5(), 7), unk18(0), unk1C(0.0f), unk20(0.0f), unk28(0),
          unk2C(c)
    {
        unkC = 1 + unk8->unk0;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
    ~Class_8003CEF4()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_801916B8();
    void fn_8003F208(int now);  // shows the force field
    void fn_8003F224(int now);  // hides the force field

    int unk18;  // how much it flickers
    float unk1C;
    float unk20;
    Class_801053E8* unk24;  // "disableForceField_<n>"
    int unk28;
    Class_801960B8_Ref<Class_80149CAC> unk2C;
};

void fn_80194440(float* v, float to, float dt, float rate);  // moves v towards to

static inline Vec4 operator*(const Vec4& v, float s)
{
    return Vec4(v.unk0 * s, v.unk4 * s, v.unk8 * s, v.unkC * s);
}

void Class_8003CEF4::fn_801916B8()
{
    if (!unk2C.fn_801960B8_inline2() || 1 > ((Class_800683D4*)unk2C.fn_801960B8_inline2())->unk22C) {
        return;
    }
    if (unk28) {
        fn_8003F208(1);
    } else {
        fn_8003F224(1);
    }
    Class_800F0F28* a = ((Class_800683D4*)unk2C.fn_801960B8_inline2())->unk138;
    if (!a) {
        return;
    }
    fn_80194440(&unk20, unk1C, unk8->unk18, 8.0f);
    float k = 1.0f;
    if (fn_801941C0(100) < unk18) {
        k = 0.0f;
    }
    Struct_800F5360* b = a->fn_800F4AFC("madjack");
    if (b) {
        static Mat lbl_802CAC20 = b->unk0;
        b->unkBC = 1;
        *(Vec4*)b->unk0[0] = *(const Vec4*)lbl_802CAC20[0] * k * unk20;
        *(Vec4*)b->unk0[1] = *(const Vec4*)lbl_802CAC20[1] * k;
        *(Vec4*)b->unk0[2] = *(const Vec4*)lbl_802CAC20[2] * k;
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

// The Mad Jack machine's messages: hits hurt it while it's vulnerable; when Mad Jack dies it
// throws him a projectile and its force field goes down
void fn_80031274(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 3:
        if (!c->unk1B8) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            c->fn_8006B444(0.0f);
            fn_8003D74C(ai);
        }
        break;
    case 0x30: {
        Class_800683D4* o = (Class_800683D4*)((Class_80149CAC*)msg[1])->fn_8014A2D8();
        if (!o || strcmp((const char*)o->unk134, "madjack") != 0) {
            break;
        }
        Vec dir = fn_800FCD74(fn_8019412C(-3.1415927f, 3.1415927f), 0.0f);
        Vec g(0.0f, 0.0f, -20.0f);
        Vec v = dir * 10.0f + Vec(0.0f, 0.0f, 5.0f);
        Vec at = o->unk7C;
        fn_80031484(ai, at, Vec(v), Vec(g));
        ((Class_8003CEF4*)ai->unkA8)->unk24->fn_80105550(1.0f);
        break;
    }
    }
}

void fn_80031484(Class_80044144* ai, const Vec& p, const Vec& v, const Vec& a)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; the original copies a struct
    // field by field where ours copies words; 41 of 151 instructions differ (ours has 18 fewer),
    // starting before the call to __builtin_new.
    ai->fn_8004E558(new Class_8003D1E0(ai->unk28, p, v, a));
}

extern Class_801053E8 lbl_803BF9D0;  // "disableForceField_1"
extern Class_801053E8 lbl_803BF9D4;  // "disableForceField_2"
extern Class_801053E8 lbl_803BF9D8;  // "disableForceField_3"

// The Mad Jack machine
class Class_80031884 : public Class_8000E4D0 {
public:
    Class_80031884(Class_800683D4* c) : unk24(c->fn_80191558_inline5(), 7), unk48(0), unk4C(c) {}
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;
    char unk18[0x4];
    float unk1C;
    float unk20;
    Class_800DFF98 unk24;
    int unk48;
    Class_8003CEF4 unk4C;
};

void fn_800316E0(Class_80044144* ai, const char* arg)
{
    Class_80031884* t = new Class_80031884(ai->unk28);
    ai->unkA8 = (int*)&t->unk4C;
    if (strlen(arg) != 0) {
        switch (atoi(arg)) {
        case 1:
            t->unk4C.unk24 = &lbl_803BF9D0;
            break;
        case 2:
            t->unk4C.unk24 = &lbl_803BF9D4;
            break;
        case 3:
            t->unk4C.unk24 = &lbl_803BF9D8;
            break;
        }
    } else {
        t->unk4C.unk24 = &lbl_803BF9D0;
    }
    t->unk1C = 1.0f;
    t->unk20 = 1.0f;
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1200);
    ai->fn_8004E558(t);
}

int Class_80031884::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_8003CEF4* s = (Class_8003CEF4*)ai->unkA8;
    Class_800683D4* c = ai->unk28;
    if (s->unk24 && s->unk24->fn_80105530() != 0.0f) {
        Class_800DFF98& t = unk24;
        c->unk1B8 = 0;
        ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x1200);
        if (t.unk20 == 0) {
            t.fn_800E0068(10.0f);
        } else if (t.unk20 == 3) {
            c->unk1B8 = 1;
            s->unk24->fn_80105550(0.0f);
            s->unk28 = 0;
            lbl_803BF9DC.fn_80105550(1.0f);
            t.fn_800E01F8();
        }
    } else {
        c->unk1B8 = 1;
    }
    return 3;
}

void Class_80031884::fn_80184D18()
{
    unk14 = 0;
}


// The Mad Jack machine gets hit: it reels by how hurt it is, or dies and spawns Mad Jack again
class Class_80031964 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    int fn_8003D5B4();  // how hurt it is: 2 to 4
    int fn_8003D698();  // the animation for how hurt it is
};

int Class_80031964::fn_8003D5B4()
{
    Class_800683D4* c = unkC->unk28;
    int hp = c->unk22C;
    float f = (float)hp / (float)fn_800D4448(c->unk134);
    if (0.666f <= f) {
        return 2;
    }
    if (f >= 0.333f) {
        return 3;
    }
    return 4;
}

int Class_80031964::fn_8003D698()
{
    Class_800683D4* c = unkC->unk28;
    int hp = c->unk22C;
    float f = (float)hp / (float)fn_800D4448(c->unk134);
    if (0.666f <= f) {
        return 0x71;
    }
    if (f >= 0.333f) {
        return 0x72;
    }
    return 0x73;
}

int Class_80031964::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_8003CEF4* s = (Class_8003CEF4*)ai->unkA8;
    switch (unk10) {
    case 0:
        if (c->unk22C > 0) {
            int n = s->unk18 + 5;
            int v;
            if (n > 0) {
                v = 0x32;
                if (v > n) {
                    v = n;
                }
            } else {
                v = 0;
            }
            s->unk18 = v;
            ai->fn_80006428(fn_8003D698(), 4);
            c->unk254 = 0x14;
            unk10++;
            return 0;
        }
        lbl_803BF9DC.fn_80105550(1.0f);
        ai->fn_80046098();
        break;
    case 1:
        ai->fn_80049D84();
        unk10++;
        return 0;
    }
    return 1;
}

// The Mad Jack machine gets hit
void fn_8003D74C(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80031964);
}

// Aku changes into another form: the new character takes his place
class Class_80031F70 : public Class_8000E4D0 {
public:
    Class_80031F70() {}
    virtual int fn_801849B8();

    std::string unk14;  // the animation he plays
    std::string unk24;  // what he changes into
    char unk34[0x4];
    int unk38;  // waits for the animation
    Class_801960B8_Ref<Class_80149CAC> unk3C;  // the new form
};

void fn_80031AD0(Class_80044144* ai, const char* anim, const char* type, int wait)
{
    Class_80031F70* t = new Class_80031F70;
    t->unk14 = anim;
    t->unk24 = type;
    t->unk38 = wait;
    ai->fn_8004E558(t);
}

int Class_80031F70::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes smaller; an if/else is laid out the
    // other way round; 65 of 638 instructions differ (ours has 4 more), starting before the call to
    // __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0: {
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        ai->fn_80005318(c->fn_8014A354());
        *(int*)((char*)c + 0x28C) = 1;
        Struct_8006C170 d;
        std::string name(unk24 + " aku_morphed");
        d.unk8 = fn_8006C2DC(unk24.c_str());
        d.unkC = name.c_str();
        d.unk0 = c->unk17C.unk0;
        d.unk4 = c->unk184;
        d.unk38 = 0;
        d.unk20 = c->fn_8014A354();
        d.unk14 = Vec(0.0f, 0.0f, 0.0f);
        d.unk10 = c->unk78;
        Class_800683D4* o = d.fn_8006C204(0);
        unk3C.fn_801960B8_inline3(o);
        Class_800683D4* n = (Class_800683D4*)unk3C.fn_801960B8_inline2();
        n->fn_8006B464(c->unk22C);
        ((Class_800683D4*)unk3C.fn_801960B8_inline2())->unk1B8 = 0;
        ((Class_800683D4*)unk3C.fn_801960B8_inline2())->unk224 = 0.0f;
        Vec ctr = c->fn_8014A2F0();
        const Vec* cb = (const Vec*)c;
        Vec cs = cb[1] - cb[0];
        const Vec* nb = (const Vec*)unk3C.fn_801960B8_inline2();
        Vec ns = nb[1] - nb[0];
        float z = ns.unk8 * 0.5f + (ctr.unk8 - cs.unk8 * 0.5f);
        Vec a = c->fn_8014A2F0();
        Vec b = c->fn_8014A2F0();
        d.unk14 = Vec(a.unk0, b.unk4, z);
        ((Class_800683D4*)unk3C.fn_801960B8_inline2())->fn_800683D4(0.0f, d.unk14, d.unk20);
        unk10++;
        if (!unk38) {
            return 0;
        }
        return 3;
    }
    case 1:
        if (unk38) {
            ((Class_800683D4*)unk3C.fn_801960B8_inline2())->unk224 = 1.0f;
        }
        unk10++;
        fn_8003AC58(ai, unk14.c_str(), 4, 0);
        return 3;
    }
    ((Class_800683D4*)unk3C.fn_801960B8_inline2())->unk224 = 1.0f;
    c->unk224 = 0.0f;
    c->fn_v22(0);
    return 1;
}

Class_80192DE8* fn_80084FBC();  // jackmain/unk_80084xxx.cpp
inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a);  // a 'wave' resource

// The timer between Aku's lines
static inline Class_800DFF98& fn_80032958_inline()
{
    static Class_800DFF98 lbl_802CAC60(fn_80084FBC(), 5);
    return lbl_802CAC60;
}

// Plays a sound at a character
static inline void fn_80032958_inline2(Class_800683D4* c, const char* const& name)
{
    const Vec& p = c->fn_8014A2F0();
    void* s = fn_8000E4A4(name, 0);
    if (s != 0) {
        fn_801451FC((const Struct_801500D4_Data*)s, 0x20, 0, p);
    }
}

// Says one of Aku's lines at a character, unless he said one too recently
const char* lbl_803BE3C4[] = {
    "characters/aku_legs_new/sounds/dialog/aku_frustrated",
};
float lbl_803BE3C0 = 2.0f;

// Aku is frustrated
void fn_80032958(Class_800683D4* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to fn_8000E4A4.
    if (i < 0) {
        i = fn_801941C0(1) % 1;
    }
    if (!force && fn_80032958_inline().unk20 != 0 && fn_80032958_inline().unk20 != 3) {
        return;
    }
    fn_80032958_inline2(c, *(lbl_803BE3C4 + i));
    fn_80032958_inline().fn_800E01F8();
    fn_80032958_inline().fn_800E0068(lbl_803BE3C0);
}

const char* lbl_8024B894[] = {
    "characters/aku_legs_new/sounds/dialog/aku_laugh",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_2",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_3",
    "characters/aku_legs_new/sounds/dialog/aku_laugh_4",
};
float lbl_803BE3C8 = 3.0f;

// Aku laughs
void fn_80032AFC(Class_800683D4* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to fn_8000E4A4.
    if (i < 0) {
        i = fn_801941C0(4) % 4;
    }
    if (!force && fn_80032958_inline().unk20 != 0 && fn_80032958_inline().unk20 != 3) {
        return;
    }
    fn_80032958_inline2(c, *(lbl_8024B894 + i));
    fn_80032958_inline().fn_800E01F8();
    fn_80032958_inline().fn_800E0068(lbl_803BE3C8);
}

const char* lbl_8024B8A4[] = {
    "characters/aku_legs_new/sounds/dialog/aku_youwillneverdefeatme",
    "characters/aku_legs_new/sounds/dialog/aku_evilislaw",
    "characters/aku_legs_new/sounds/dialog/aku_worldmine",
    "characters/aku_legs_new/sounds/dialog/aku_wrathofaku",
};
float lbl_803BE3CC = 3.0f;

// Aku taunts
void fn_80032CA4(Class_800683D4* c, int i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to fn_8000E4A4.
    if (i < 0) {
        i = fn_801941C0(4) % 4;
    }
    if (!force && fn_80032958_inline().unk20 != 0 && fn_80032958_inline().unk20 != 3) {
        return;
    }
    fn_80032958_inline2(c, *(lbl_8024B8A4 + i));
    fn_80032958_inline().fn_800E01F8();
    fn_80032958_inline().fn_800E0068(lbl_803BE3CC);
}

const char* lbl_8024B8B4[] = {
    "characters/aku_legs_new/sounds/dialog/aku_ouch_1", "characters/aku_legs_new/sounds/dialog/aku_ouch_2",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_3", "characters/aku_legs_new/sounds/dialog/aku_ouch_4",
    "characters/aku_legs_new/sounds/dialog/aku_ouch_5",
};
float lbl_803BE3D0 = 1.0f;

// Aku is hurt
void fn_80032E4C(Class_800683D4* c, unsigned long i, int force)
{
    // NON-MATCHING: the original has `lwzx r3, r30, r29` where ours has `lwzx r3, r29, r30`; the
    // original has `addi r6, r1, 0x8` where ours has `li r4, 0x20` near the call to fn_8000E4A4.
    if ((int)i < 0) {
        i = fn_801941C0(5) % 5;
    }
    if (!force && fn_80032958_inline().unk20 != 0 && fn_80032958_inline().unk20 != 3) {
        return;
    }
    fn_80032958_inline2(c, *(lbl_8024B8B4 + i));
    fn_80032958_inline().fn_800E01F8();
    fn_80032958_inline().fn_800E0068(lbl_803BE3D0);
}

// Aku's legs hit: objects get a blast; he laughs when he hits the player
void fn_8003300C(Class_800683D4* c, int a, Struct_80149624_Hit* hit)
{
    Vec pos = fn_8000EBC8_inline(c, a);
    if (!hit->unk3C->fn_8014A2D8()) {
        hit->unk3C->fn_8014A464(&Struct_8001C730_Msg((Class_800683D4*)hit->unk3C, hit->unk0));
        return;
    }
    if (hit->unk3C == fn_8000E4D0_inline() && !fn_8000E4D0_inline()->fn_8006B860()) {
        fn_80032AFC(c, -1, 0);
    }
    fn_8001E2D0(c, a, hit);
}

extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
void fn_8003DB08(Class_80044144* ai);

// Aku's legs' messages: hits hurt him (blade hits only spark), he dodges the player's attacks
void fn_80033128(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: 39 of 315 instructions differ (ours has 1 more), starting before the call to
    // Class_800683D4::fn_8006BC44.
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3: {
        if (c->unk23C == 0) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            ai->fn_8004E558(new Class_8001EF7C);
            return;
        }
        if (msg[7] == 0x20) {
            if (5 > fn_801941C0(100)) {
                fn_80032AFC(c, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
            return;
        }
        Mat m;
        Mat t;
        fn_801952B0(t, *(const Vec*)(msg + 2));
        Mat s;
        PSMTX44Scale(s.unk0, 2.0f, 2.0f, 2.0f);
        m = fn_8001C964_inline2(s, t);
        Class_800FE1A0 fx;
        {
            Class_80107BB0_Vec4 cells(fn_8014A850(c));
            fx.fn_800FE2E8("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &m, -1);
        }
        if (!c->unk1B8) {
            c->fn_8006B58C((int)c->fn_800685B8(msg[6], msg[7]));
            c->fn_8006B444(((const float*)msg)[5]);
            fn_80032E4C(c, 0xFFFFFFFF, 0);
            if (c->unk22C < 1) {
                fn_8003DB08(ai);
                return;
            }
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        ai->fn_8004E558(new Class_8003A9B0);
        break;
    }
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    case 0x2E: {
        int ok = 0;
        fn_8000E4D0_inline()->fn_8014A464(&Struct_80025398_Msg(ai->unk28, &ok));
        if (ok && fn_801941C0(100) < 0x14) {
            int anim = fn_8000E4D0_inline()->unk18C;
            if (anim == 200) {
                fn_8001DEB0(ai);
            } else if (anim == 199) {
                fn_8001E018(ai);
            }
        }
        break;
    }
    }
}

void fn_8003DA6C(Class_80044144* ai);
extern Class_801053E8 lbl_803BF9EC;  // "aku_defeated"

// Aku's legs form: morphs in (if he just morphed), then fights; when he loses this form he
// changes into the dragon
class Class_80033610 : public Class_8000E4D0 {
public:
    Class_80033610(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 5), unk38(0) {}
    ~Class_80033610() { unk14.fn_800E01F8(); }
    virtual int fn_801849B8();

    Class_800DFF98 unk14;
    int unk38;  // he just morphed
};

void fn_8003D89C(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original sets the flag with branches (li 1; beq; li 0), this with
    // subfic/adde
    Class_80033610* t = new Class_80033610(ai);
    if (arg) {
        t->unk38 = strcmp(arg, "aku_morphed") == 0;
    }
    ai->unk28->fn_8006B858(1);
    ai->fn_8004E558(t);
}

int Class_80033610::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk38) {
        if (c->unk224 != 1.0f) {
            return 3;
        }
        if (unk10 == 0) {
            if (c->unk22C >= 1) {
                ai->unk90.clear();
                ai->unk90.push_back(-1);
                fn_8003AC58(ai, "morph_in", 5, 0);
                unk10++;
                return 0;
            }
            ai->unk90.clear();
            ai->unk90.push_back(-1);
            fn_8003AC58(ai, "morph_in_defeated", 5, 0);
            unk10 = 3;
            return 0;
        }
    } else if (unk10 == 0) {
        unk10 = 1;
    }
    switch (unk10) {
    case 1:
        ai->unk90.clear();
        fn_8003DA6C(ai);
        unk10++;
        return 0;
    case 2:
        if (fn_801941C0(100) < 0x32) {
            fn_80032CA4(c, 0, 0);
        } else {
            fn_80032AFC(c, -1, 0);
        }
        fn_80031AD0(ai, "morph_out", "aku_dragon_new", 0);
        return 1;
    case 3: {
        lbl_803BF9EC.fn_80105550(1.0f);
        Class_800683D4* me = unkC->unk28;
        Struct_800683D4_Params* p = me->unk134;
        const char* n = "death_idle";
        me->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        ai->fn_80047BE4(10.0f, 0);
        unk10++;
        return 1;
    }
    }
    return 1;
}

int lbl_803BE3D4 = 4;  // how close Aku's legs come

// Aku's legs fighting for a while: close in, turn to the player, attack, dodge
class Class_80033B30 : public Class_8000E4D0 {
public:
    Class_80033B30(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 5) {}
    ~Class_80033B30() { unk14.fn_800E01F8(); }
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Class_800DFF98 unk14;  // how long he fights
};

void fn_8003DA6C(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80033B30(ai));
}

int Class_80033B30::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = ai->unk28;
    if (p->unk22C < 1) {
        ai->fn_80006428(1, 2);
        return 3;
    }
    float d2 = (p->unk7C - c->unk7C).fn_80194800_inline2();
    switch (unk10) {
    case 0: {
        Class_800DFF98& t = unk14;
        t.fn_800E0068(15.0f);
        if (t.unk20 == 3) {
            return 1;
        }
        ai->unk90.clear();
        if (c->unk288 == 0) {
            Class_80086B44* w = new Class_80086B44(c, fn_8003300C);
            *(std::string*)((char*)w + 0x2C8) = "L_hand";
            *(std::string*)((char*)w + 0x2D8) = "R_hand";
            *(std::string*)((char*)w + 0x2F8) = "R_elbow";
            *(std::string*)((char*)w + 0x2E8) = "L_elbow";
            *(std::string*)((char*)w + 0x388) = "R_shoulder";
            *(std::string*)((char*)w + 0x398) = "L_shoulder";
        }
        c->unk23C = 1;
        ai->fn_80006428(1, 2);
        if (d2 < (float)(lbl_803BE3D4 * lbl_803BE3D4)) {
            if (!fn_8001DDB4(180.0f, c, 0)) {
                fn_80021150_inline(ai, c);
            } else {
                unk10++;
            }
            return 0;
        }
        fn_8003AB88(10.0f, (float)lbl_803BE3D4, ai, 0x28, 1);
        return 3;
    }
    case 1:
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        if (fn_801941C0(100) < 0x28) {
            fn_80032958(c, -1, 0);
        }
        if ((int)fn_801941C0(100) < 0x32) {
            fn_8003AD98(1.0f, ai, "att_comboa", 2, 1);
        } else {
            fn_8003AD98(1.0f, ai, "att_combob", 1, 1);
        }
        unk10++;
        return 0;
    case 2:
        if ((fn_801941C0(100) < 0x32 || !fn_8001DEB0(ai)) && !fn_8001E018(ai)) {
            fn_8001E168(ai);
        }
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_80033B30::fn_80184D18()
{
    unk10 = 0;
}

int Class_80033B30::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    unk10 = s && strcmp(s, "BREAK_PLATFORM") == 0 ? 1 : 0;
    return 1;
}

// Aku's legs die: he falls and lies there, and the level hears that he is defeated
class Class_800351DC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void fn_8003DB08(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_800351DC);
}

int Class_800351DC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    ai->unk90.clear();
    ai->unk90.push_back(-1);
    switch (unk10) {
    case 0:
        ai->fn_80006428(0x67, 4);
        unk10++;
        return 0;
    case 1:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    case 2: {
        lbl_803BF9EC.fn_80105550(1.0f);
        Class_800683D4* me = unkC->unk28;
        Struct_800683D4_Params* p = me->unk134;
        const char* n = "death_idle";
        me->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        ai->fn_80047BE4(10.0f, 0);
        unk10++;
        return 0;
    }
    default:
        ai->unk28->fn_v22(0);
        return 1;
    }
    unk10++;
    return 0;
}

// The dragon's messages: only his own fireballs knock him down; blade hits spark
void fn_8003543C(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    c->fn_8006BC44();
    switch (msg[0]) {
    case 3:
        if ((const char*)msg[8] && strcmp((const char*)msg[8], "aku_fireball") == 0) {
            fn_80032E4C(c, 0xFFFFFFFF, 0);
            c->unk254 = 10;
            fn_8003A388(ai, "FALL");
        } else if (msg[7] == 0x20) {
            if (fn_801941C0(100) < 5) {
                fn_80032AFC(c, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

// Follows the dragon (not scheduled until it is needed)
class Class_8003DC18 : public Class_80191558 {
public:
    Class_8003DC18(Class_800683D4* const& c) : Class_80191558(c->Class_80191558::unk8, 8), unk18(c) {}
    ~Class_8003DC18()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_801916B8();

    Class_801960B8_Ref<Class_80149CAC> unk18;
    float unk20;  // time to the next dust wave
};

extern Mat lbl_8038AE7C;

void Class_8003DC18::fn_801916B8()
{
    // NON-MATCHING: the original's stack frame is 0x28 bytes larger; the original copies a struct
    // field by field where ours copies words; 129 of 266 instructions differ, starting before the
    // call to __14Class_800FE1A0.
    Class_800683D4* c = (Class_800683D4*)unk18.fn_801960B8_inline2();
    if (!c) {
        return;
    }
    Class_800683D4* p = fn_8000E4D0_inline();
    if ((p->unk7C - c->unk7C).fn_80194800_inline2() < 100.0f) {
        Vec d = (p->unk7C - c->unk7C).fn_80194800_inline3();
        Vec v = Vec(d.unk0, d.unk4, 0.0f) * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(800.0f));
        fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push((Class_800683D4*)unk18.fn_801960B8_inline2(), v, 10));
    }
    unk20 -= unk8->unk18;
    if (unk20 <= 0.0f) {
        Mat m = lbl_8038AE7C;
        Class_800FE1A0 fx;
        {
            Class_80107BB0_Vec4 cells(fn_8014A850(unk18.fn_801960B8_inline2()));
            fx.fn_800FE2E8("characters/aku_dragon_new/fx/fx_dust_wave", &cells, 0, 0, &m, -1);
        }
        unk20 = 2.0f;
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

// The dragon
class Class_80035730 : public Class_8000E4D0 {
public:
    Class_80035730(Class_80044144* ai)
        : unk14(ai->unk28, "m_rumble"), unk38(ai->unk28), unk5C(ai->fn_80191558_inline5(), 5),
          unk80(ai->fn_80191558_inline5(), 5)
    {
    }
    ~Class_80035730() { unk5C.fn_800E01F8(); }
    virtual int fn_801849B8();
    virtual int fn_80184D1C(int msg);

    Class_80039EB4 unk14;
    Class_8003DC18 unk38;
    Class_800DFF98 unk5C;
    Class_800DFF98 unk80;
};

void fn_800355B0(Class_80044144* ai, const char* arg)
{
    ai->fn_8004E558(new Class_80035730(ai));
}

void fn_8003E3E8(Class_80044144* ai);
void fn_8003E474(Class_80044144* ai);

int Class_80035730::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 71 of 813 instructions differ
    // (ours has 2 more), starting before the call to __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (c->unk224 != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        fn_8003AC58(ai, "morph_in_from_aku", 5, 0);
        unk10++;
        return 0;
    case 1: {
        ai->fn_80006428(1, 2);
        Vec to(0.0f, 0.0f, c->fn_8014A2F0().unk8);
        ai->fn_8004A098(c->unk134->unk110, 1.0f, to, 0);
        unk10++;
        return 0;
    }
    case 2:
        ai->unk90.clear();
        fn_80022380_inline(ai, 0x2E);
        fn_80022380_inline(ai, 0x1D);
        fn_80022380_inline(ai, 0x1E);
        fn_80022380_inline(ai, 0x1F);
        ai->fn_80006428(1, 2);
        unk5C.fn_800E0068(15.0f);
        unk80.fn_800E01F8();
        unk80.fn_800E0068(1.0f);
        if (!unk38.fn_80191558_inline()) {
            unk38.fn_80191558_inline6();
        }
        unk10++;
        return 0;
    case 3: {
        if (unk5C.unk20 == 3) {
            unk10 = 4;
            return 0;
        }
        Vec d = fn_8000E4D0_inline()->fn_8014A2F0() - c->fn_8014A2F0();
        int done;
        Quat from = c->fn_8014A354();
        Quat q = fn_8003F3B0(c->unk134->unk120, from, d, &done);
        ai->Class_8006BB78::unk0 = d;
        ai->fn_80006310(q, Vec(0.0f, 0.0f, 0.0f), 1, 1);
        if (unk80.unk20 == 3) {
            if ((int)fn_801941C0(100) < 0x32) {
                fn_8003E3E8(ai);
            } else {
                fn_8003E474(ai);
            }
            unk10 = 2;
            return 3;
        }
        return 3;
    }
    case 4:
        unk10 = 7;
        return 0;
    case 5: {
        c->fn_8014A8FC(c->unk88 | 0x1000);
        if (unk38.fn_80191558_inline()) {
            if (unk38.fn_80191558_inline()) {
                unk38.fn_801913F8();
            }
        }
        ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_8002550C_Msg(0x3C, 0.5f));
        fn_8003AC58(ai, "fall", 5, 0);
        unk10++;
        return 0;
    }
    case 6:
        fn_80031AD0(ai, "morph_out_to_blob", "aku_blob", 1);
        return 1;
    case 7:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk10++;
        return 0;
    case 8:
        if (unk38.fn_80191558_inline()) {
            if (unk38.fn_80191558_inline()) {
                unk38.fn_801913F8();
            }
        }
        fn_80032958(c, -1, 0);
        fn_80031AD0(ai, "morph_out_fish", "aku_piranha_new", 0);
        return 1;
    default:
        return 1;
    }
}

int Class_80035730::fn_80184D1C(int msg)
{
    const char* s = (const char*)msg;
    if (s && strcmp(s, "FALL") == 0) {
        unk10 = 5;
    }
    return 1;
}

// The dragon's mortar shots
static Struct_800C2FE0 lbl_8024B8C8 = {
    "characters/aku_dragon_new/fx/mortar/fx_projectile",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    "characters/aku_dragon_new/fx/mortar/fx_wallhit",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    "characters/aku_dragon_new/fx/mortar/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "aku_mortar",
    0,
};

// Turns the character to the player on the spot
static inline void fn_800363DC_inline(Class_80044144* ai, Class_800683D4* c)
{
    Vec d = fn_8000E4D0_inline()->fn_8014A2F0() - c->fn_8014A2F0();
    int done;
    Quat q = fn_8003F3B0(c->unk134->unk120, c->fn_8014A354(), d, &done);
    ai->Class_8006BB78::unk0 = d;
    Vec v(0.0f, 0.0f, 0.0f);
    ai->fn_80006310(q, v, 1, 1);
}

// The dragon lobs five mortar shots at where the player is going
class Class_800363DC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_800363DC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    fn_800363DC_inline(ai, c);
    switch (unk10) {
    case 0: {
        Struct_800683D4_Params* p = c->unk134;
        const char* n = "att_lob";
        c->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 4);
        unk10++;
        return 0;
    }
    case 1:
        if (ai->unk28->unk138->fn_800F4FBC() <= 0.625f) {
            return 3;
        }
        unk10++;
        return 0;
    case 2:
        for (int i = 5; i != 0; i--) {
            Vec r(fn_8019412C(-4.0f, 4.0f), fn_8019412C(-4.0f, 4.0f), fn_8019412C(-0.0f, 0.0f));
            if (fn_801941C0(100) < 10) {
                r = Vec(0.0f, 0.0f, 0.0f);
            }
            Struct_800C1388_At at;
            at.unkC = 0xFFFFFFFF;
            at.unk0.unk0 = 0.0f;
            at.unk0.unk4 = 0.0f;
            at.unk0.unk8 = 0.0f;
            at.unk0 = fn_8001C858(c, "m_gun");
            at.unkC = fn_8014A850(c).unk0;
            Class_800683D4* p = fn_8000E4D0_inline();
            Vec target = p->fn_8014A2F0() + p->fn_8014A37C() * 0.5f;
            const Vec& d = target - c->fn_8014A2F0();
            Vec v((float)(d.unk0 + fn_8019412C(-8.0f, 8.0f)), d.unk4 + fn_8019412C(-8.0f, 8.0f), 20.0f);
            Vec g(0.0f, 0.0f, -50.0f);
            Class_800C1388* o = fn_800C2FE0(&lbl_8024B8C8, c, &at, &v, &g, 0, 0.0f);
            *(float*)((char*)o + 0xB4) = 0.25f;
            *(int*)((char*)o + 0xB8) = 1;
            if (o) {
                o->fn_800C1644(lbl_8024B8C8.unk0, 1, 0);
            }
        }
        unk10++;
        return 0;
    case 3:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

// The dragon lobs mortar shots
void fn_8003E3E8(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_800363DC);
}

// The dragon's fireballs
static Struct_800C2FE0 lbl_8024B8F4 = {
    "characters/aku_dragon_new/fx/fireball/fx_projectile",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    "characters/aku_dragon_new/fx/fireball/fx_wallhit",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    "characters/aku_dragon_new/fx/fireball/fx_groundhit",
    0,
    30.0f,
    0,
    0,
    "aku_fireball",
    0,
};

// The dragon breathes a fireball at the player
class Class_8003689C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8003689C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    fn_800363DC_inline(ai, c);
    switch (unk10) {
    case 0: {
        Struct_800683D4_Params* p = c->unk134;
        const char* n = "att_charge";
        c->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 4);
        unk10++;
        return 0;
    }
    case 1:
        if (ai->unk28->unk138->fn_800F4FBC() <= 0.727f) {
            return 3;
        }
        unk10++;
        return 0;
    case 2: {
        Struct_800C1388_At at;
        at.unk0.unk0 = 0.0f;
        at.unk0.unk4 = 0.0f;
        at.unk0.unk8 = 0.0f;
        at.unkC = 0xFFFFFFFF;
        at.unk0 = fn_8001C858(c, "m_gun");
        at.unkC = fn_8014A850(c).unk0;
        Vec v = fn_8000E4D0_inline()->fn_8014A2F0() - at.unk0;
        fn_vecops_inline2(v, 20.0f);
        Vec g(0.0f, 0.0f, 0.0f);
        Class_800C1388* o = fn_800C2FE0(&lbl_8024B8F4, c, &at, &v, &g, 0, 0.0f);
        *(int*)(0xB8 + ((char*)o)) = 1;
        *(float*)((char*)o + 0xB4) = 0.25f;
        if (o) {
            o->fn_800C1644(lbl_8024B8F4.unk0, 1, 0);
        }
        unk10++;
        return 0;
    }
    case 3:
        if (!ai->fn_800063C4()) {
            return 3;
        }
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

// The dragon breathes a fireball
void fn_8003E474(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_8003689C);
}

// The blob's messages: hits hurt it (five times as much), blade hits spark; when it dies it
// changes back into Aku's legs.
void fn_80036BFC(Class_80044144* ai, const int* msg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 36 of 260 instructions differ
    // (ours has 1 more), starting before the call to fn_801941C0.
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 3:
        if (msg[7] == 0x20) {
            if (fn_801941C0(100) < 5) {
                fn_80032AFC(c, -1, 0);
            }
            fn_8001C5D0(*(const Vec*)(msg + 2));
            break;
        }
        if (c->unk1B8 == 0) {
            c->fn_8006B58C((int)c->fn_800685B8((float)msg[6] * 5.0f, msg[7]));
            c->fn_8006B444(((const float*)msg)[5]);
        } else {
            c->fn_8006B444(((const float*)msg)[5] * 0.25f);
        }
        if (c->unk22C < 1) {
            // The sound's path has a typo ("aku_lags_new"), so the line is never heard
            const Vec& p = c->fn_8014A2F0();
            void* s = fn_8000E4A4("characters/aku_lags_new/sounds/dialog/aku_melt", 0);
            if (s) {
                fn_801451FC((const Struct_801500D4_Data*)s, 0x20, 0, p);
            }
            fn_80031AD0(ai, "morph_out", "aku_legs_new", 1);
        } else {
            Mat m;
            Mat t;
            fn_801952B0(t, *(const Vec*)(msg + 2));
            Mat s;
            PSMTX44Scale(s.unk0, 2.0f, 2.0f, 2.0f);
            m = fn_8001C964_inline2(s, t);
            Class_800FE1A0 fx;
            {
                Class_80107BB0_Vec4 cells(fn_8014A850(c));
                fx.fn_800FE2E8("characters/aku_legs_new/fx/fx_hit", &cells, 0, 0, &m, -1);
            }
            ai->fn_8004E558(new Class_8003A9B0);
        }
        break;
    case 0x1D:
    case 0x1E:
        break;
    case 0x24: {
        fn_8003AAAC(ai, msg[2], msg[3], 1.0f);
        break;
    }
    }
}

// Spawns blob minions around a point, facing the player
void fn_80037008(Class_800683D4* c, const Vec& at, int n)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 37 of 96 instructions differ
    // (ours has 8 more), starting before the call to __15Struct_8006C170.
    if (!c || n < 1) {
        return;
    }
    for (; n != 0; n--) {
        Struct_8006C170 d;
        d.unk8 = fn_8006C2DC("aku_minion");
        d.unkC = "aku_blob_minion";
        d.unk0 = c->unk17C.unk0;
        d.unk4 = c->unk184;
        d.unk38 = 0;
        Quat q;
        q = fn_800FC630(fn_800FCC50(fn_8000E4D0_inline()->fn_8014A2F0() - at), 0.0f, 0.0f);
        d.unk14 = at;
        d.unk20 = q;
        d.unk10 = c->unk78;
        Class_800683D4* o = d.fn_8006C204(0);
        o->fn_8006B464(300);
        o->unk1B8 = 0;
    }
}

// A blob spat by Aku's blob form: it flies, bounces off walls and characters, and turns into a
// minion where it lands
// Where a projectile is and its cell
struct Struct_80037168_At {
    Struct_80037168_At(const Vec& p, const Struct_800FB90C& c) : unk0(p), unkC(c.unk0) {}

    Vec unk0;
    unsigned long unkC;
};

class Class_80037168 : public Class_800FDA70, public Class_80191558 {
public:
    Class_80037168(Class_800683D4* owner, const Vec& p, const Vec& v, const Vec& a);
    ~Class_80037168()
    {
        if (fn_80191558_inline()) {
            if (fn_80191558_inline()) {  // the original tests it twice
                fn_801913F8();
            }
        }
    }
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_801916B8();
    void fn_8003E840(Mat& m);  // its matrix: facing where it flies
    void fn_8003E8F0();        // moves its effect
    int fn_80037364(Struct_80149624_Hit* hit);  // it hits something; whether it is gone

    Class_801960B8_Ref<Class_80149CAC> unk20;  // its owner
    Class_800FE1A0 unk28;  // its effect
    Vec unk34;  // velocity
    Struct_80037168_At unk40;  // where it is, and its cell
    Vec unk50;  // acceleration
    Vec unk5C;  // where it started
};

void Class_80037168::fn_800FDAF0(float* v)
{
}

void Class_80037168::fn_801916B8()
{
    // NON-MATCHING: 35 of 127 instructions differ (ours has 6 fewer), starting before the call to
    // fn_80149624.
    float dt = fn_80191558_inline5()->unk18;
    unk34 += unk50 * dt;
    Vec to = unk40.unk0 + unk34 * fn_80191558_inline5()->unk18;
    Struct_80149624_Hit hit;
    int n = fn_80149624((Class_8017D3F8*)lbl_803C020C->things, unk20.fn_801960B8_inline2(), unk40.unk0, to, 0.0f, 1.0f, 1.0f, 0x2010, &hit);
    unk40.unk0 = to;
    fn_8003E8F0();
    if (n) {
        unk40.unk0 = hit.unk0;
        if (fn_80037364(&hit)) {
            return;
        }
    }
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

int Class_80037168::fn_80037364(Struct_80149624_Hit* hit)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 25 of 167 instructions differ
    // (ours has 1 fewer), starting before the call to fn_801952B0.
    Class_80149CAC* o = hit->unk3C;
    if (o->fn_8014A3C8() || o->fn_8014A2D8() || hit->fn_80149624_inline()) {
        unk34 = -unk34 * 0.5f;
        return 0;
    }
    Mat m;
    fn_801952B0(m, unk40.unk0);
    Class_800FE1A0 fx;
    {
        Struct_800FB90C id;
        id.fn_800FB868_inline2(unk40.unkC);
        Class_80107BB0_Vec4 cells;
        if (id.fn_800FB868_inline()) {
            cells.fn_80107BB0_inline2(id);
        }
        fx.fn_800FE22C("characters/aku_blob/fx/aku_minion_spawn/fx_groundhit", &cells, 3, 0, &m, fn_80084FBC(),
                       5);
    }
    Vec at = unk40.unk0 + Vec(0.0f, 0.0f, 2.0f);
    fn_80037008((Class_800683D4*)unk20.fn_801960B8_inline2(), at, 1);
    delete this;
    return 1;
}

void Class_80037168::fn_v02(Class_80107BB0_Vec4& out)
{
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk40.unkC);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    out = cells;
}

int lbl_803BE3D8 = 0;  // how many blob minions there are

// A blob minion rises out of the ground, then fights as a sword minion
class Class_800376E4 : public Class_8000E4D0 {
public:
    Class_800376E4(Class_80044144* ai) : unk14(ai->Class_80191558::unk8), unk40(0.0f) {}
    ~Class_800376E4();
    virtual int fn_801849B8();

    Struct_8002B7C0_State unk14;
    float unk40;  // how far it has risen
};

int Class_800376E4::fn_801849B8()
{
    // NON-MATCHING: 36 of 206 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    ai->unk90.clear();
    ai->unk90.push_back(-1);
    c->fn_8014A8FC(c->unk88 | 0x1000);
    switch (unk10) {
    case 0: {
        ai->fn_80005318(c->fn_8014A354());
        Struct_800683D4_Params* p = c->unk134;
        if (fn_801941C0(100) < 0x32) {
            const char* n = "rise1";
            c->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        } else {
            const char* n = "rise2";
            c->fn_8006AFF4((int)fn_800D408C(p, n), fn_800D4114(p, n), 2);
        }
        unk10++;
        return 0;
    }
    case 1: {
        float dt = ai->Class_80191558::unk8->unk18;
        float t = dt + (unk40 + dt);
        float k = fn_aicombat_inline(t, 0.0f, 1.0f);
        unk40 = k;
        c->fn_8006AD64(k);
        if (unk40 >= 1.0f) {
            unk10++;
            return 0;
        }
        return 3;
    }
    case 2:
        ai->fn_80047BE4(1.0f, 0);
        unk10++;
        return 0;
    case 3:
        c->fn_8014A8FC(c->unk88 & ~0x1000);
        ai->unk90.clear();
        fn_8002B674(ai, "");
        unk10++;
        return 0;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

Class_800376E4::~Class_800376E4()
{
    lbl_803BE3D8--;
}

void fn_8003EA88(Class_80044144* ai, const char* arg)
{
    Class_800376E4* t = new Class_800376E4(ai);
    ai->unkA8 = (int*)&t->unk14;
    t->unk40 = 0.0f;
    ai->fn_8004E558(t);
}

void fn_8014928C(Class_8017D3F8* tree, const Class_80039DD0& box, Class_8017D3F8_Vec& out);  // what is in the box

// A segment test against an object (Class_80149CAC::fn_8014A8A4)
struct Struct_80037A1C_Seg {
    Class_800683D4* unk0;  // who asks
    float unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    unsigned long unk18;  // mask
    Vec unk1C;
    Vec unk28;
    Vec unk34;
    Vec unk40;
};

// The blob's shockwave: pushes the player away when something around it is hit
class Class_80037A1C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};

int Class_80037A1C::fn_801849B8()
{
    // NON-MATCHING: the original copies a struct field by field where ours copies words; 107 of 315
    // instructions differ (ours has 5 more), starting before the call to __14Class_80191A44Ul.
    Class_800683D4* p = fn_8000E4D0_inline();
    Class_800683D4* c = unkC->unk28;
    Vec d = p->fn_8014A2F0() - c->fn_8014A2F0();
    Class_8017D3F8_Vec found(0);
    Class_80039DD0 box;
    box.fn_8017EA60(c->fn_8014A2F0());
    box.fn_80039DD0_inline4(Vec(2.0f, 2.0f, 1.0f));
    fn_8014928C((Class_8017D3F8*)lbl_803C020C->things, box, found);
    if (found.unkC == 0) {
        return 3;
    }
    Struct_80037A1C_Seg seg;
    seg.unk0 = c;
    seg.unk4 = 0.0f;
    seg.unk28 = seg.unk1C = c->fn_8014A2F0();
    seg.unk8 = 2.0f;
    seg.unkC = 1.0f;
    seg.unk10 = 1.0f / 2.0f;
    seg.unk14 = 2.0f;
    seg.unk18 = 0x8000;
    seg.unk34.fn_80194800_inline4(seg.unk1C.unk0, seg.unk1C.unk4, seg.unk1C.unk8 + seg.unk1C.unk8);
    seg.unk40.fn_80194800_inline4(seg.unk28.unk0, seg.unk28.unk4, seg.unk28.unk8 + seg.unk28.unk8);
    for (unsigned long i = 0; i < found.unkC; i++) {
        Class_80149CAC* o = (Class_80149CAC*)found[i];
        if (o == c) {
            continue;
        }
        Struct_80149624_Hit hit;
        if (o->fn_8014A8A4(&seg, &hit)) {
            Vec a = d.fn_80194800_inline3();
            a.unk8 = 0.0f;
            Vec v = a.fn_80194800_inline3() * 16.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(500.0f));
            p->fn_8014A464(&Struct_8000E52C_Push(c, v, 0x14));
        }
    }
    return 3;
}

void Class_80037A1C::fn_80184D18()
{
    unk10 = 0;
}

int Class_80037A1C::fn_80184D1C(int msg)
{
    return 1;
}

inline Class_80037168::Class_80037168(Class_800683D4* owner, const Vec& p, const Vec& v, const Vec& a)
    : Class_80191558(lbl_803C020C->scheduler, 5), unk20(owner), unk34(v), unk40(p, fn_8014A850(fn_8000E4D0_inline())),
      unk50(a), unk5C(p)
{
    Mat m;
    fn_8003E840(m);
    Struct_800FB90C id;
    id.fn_800FB868_inline2(unk40.unkC);
    Class_80107BB0_Vec4 cells;
    if (id.fn_800FB868_inline()) {
        cells.fn_80107BB0_inline2(id);
    }
    unk28.fn_800FE22C("characters/aku_blob/fx/aku_minion_spawn/fx_projectile", &cells, 1, this, &m,
                      fn_80084FBC(), 5);
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

void Class_80037168::fn_8003E840(Mat& m)
{
    fn_801952B0(m, unk40.unk0);
    if (unk34 != Vec(0.0f, 0.0f, 0.0f)) {
        fn_800FCBB8(unk34, 0.0f).fn_8018ED5C(m);
    }
}

void Class_80037168::fn_8003E8F0()
{
    Mat m;
    fn_8003E840(m);
    unk28.fn_800FE454(m);
}

// Spits a blob that becomes a minion, if there aren't five already
class Class_80037EF4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);
};


int Class_80037EF4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk10) {
    case 0:
        if (lbl_803BE3D8 < 5) {
            ai->fn_80047BE4(1.0f, 0);
            unk10++;
            return 0;
        }
        return 3;
    case 1:
        lbl_803BE3D8++;
        Vec d = fn_8000E4D0_inline()->fn_8014A2F0() - c->fn_8014A2F0();
        float a = fn_800FCC50(d) + fn_8019412C(-0.7853982f, 0.7853982f);
        float r = fn_80194800_inline7(a, -3.1415927f, 3.1415927f);
        Vec dir = fn_800FCD74(r, 0.0f);
        Vec at = unkC->unk28->fn_8014A2F0();
        Vec v = dir * 7.5f + Vec(0.0f, 0.0f, 10.0f);
        Vec g(0.0f, 0.0f, -20.0f);
        new Class_80037168(c, Vec(at), Vec(v), Vec(g));
        unk10 = 0;
        return 0;
    }
    return 1;
}

void Class_80037EF4::fn_80184D18()
{
    unk10 = 0;
}

int Class_80037EF4::fn_80184D1C(int msg)
{
    return 1;
}

void fn_8003EDD4(Class_80044144* ai);

// Aku's blob form: morphs in, sends out a shockwave, spits blobs, fights until its timer runs
// out, then changes back into Aku's legs
class Class_800383A8 : public Class_8000E4D0 {
public:
    Class_800383A8(Class_80044144* ai) : unk14(ai->fn_80191558_inline5(), 5), unk38(ai->fn_80191558_inline5(), 5) {}
    ~Class_800383A8() {}
    virtual int fn_801849B8();
    virtual void fn_80184D18();
    virtual int fn_80184D1C(int msg);

    Class_800DFF98 unk14;  // how long it stays a blob
    Class_800DFF98 unk38;
};

int Class_800383A8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    ai->fn_80005318(c->fn_8014A354());
    if (c->unk224 != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->unk90.clear();
        ai->unk90.push_back(-1);
        fn_8003AC58(ai, "morph_in", 5, 0);
        unk10++;
        return 0;
    case 1:
        ai->fn_8004E558(new Class_80037A1C);
        unk10++;
        return 2;
    case 2:
        ai->fn_8004E558(new Class_80037EF4);
        unk10++;
        return 2;
    case 3:
        ai->unk90.clear();
        ai->fn_80006428(1, 2);
        fn_8003EDD4(ai);
        unk10++;
        return 0;
    case 4:
        unk14.fn_800E0068(15.0f);
        unk10++;
        return 0;
    case 5:
        if (unk14.unk20 == 3) {
            unk10 = 6;
            return 0;
        }
        return 3;
    case 6:
        ai->fn_801847B0();
        if (fn_801941C0(100) < 0x32) {
            fn_80032CA4(c, 3, 0);
        } else {
            fn_80032CA4(c, 1, 0);
        }
        fn_80031AD0(ai, "morph_out", "aku_legs_new", 1);
        return 1;
    default:
        return 1;
    }
    unk10++;
    return 0;
}

void Class_800383A8::fn_80184D18()
{
}

int Class_800383A8::fn_80184D1C(int msg)
{
    unk10 = 3;
    return 1;
}

void fn_8003EC84(Class_80044144* ai, const char* arg)
{
    ai->fn_8004E558(new Class_800383A8(ai));
    ai->unk28->fn_8014A8FC(ai->unk28->unk88 | 0x200);
}

// Walks back to the middle of the arena
class Class_80038754 : public Class_8000E4D0 {
public:
    Class_80038754(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 5) {}
    ~Class_80038754() {}
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    Class_800DFF98 unk14;
};

int Class_80038754::fn_801849B8()
{
    // NON-MATCHING: 67 of 105 instructions differ (ours has 1 fewer), starting before the call to
    // Class_80004D5C::fn_80006428.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* p = c->unk134;
    Vec to(0.0f, 0.0f, c->unk7C.unk8);
    Vec d = to - c->unk7C;
    if (ai->unk28->unk18C != 1) {
        ai->fn_80006428(1, 2);
    }
    if (d.fn_80194800_inline2() > 0.25f) {
        fn_vecops_inline2(d, p->unk110);
        int done;
        Quat q = fn_8003F3B0(p->unk120, c->fn_8014A354(), d, &done);
        ai->Class_8006BB78::unk0 = d;
        if (!ai->fn_80005404(ai->Class_80191558::unk8->unk18, q, d, 1, 0)) {
            return 1;
        }
        return 3;
    }
    return 1;
}

void Class_80038754::fn_80184D14()
{
}

void Class_80038754::fn_80184D18()
{
}

void fn_8003EDD4(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80038754(ai));
}

void fn_8003EFA0(Class_80044144* ai);

// The piranha: morphs in, charges a few times, then changes back into the blob
class Class_800388F8 : public Class_8000E4D0 {
public:
    Class_800388F8(Class_80044144* ai) : unk14(ai->Class_80191558::unk8, 5) {}
    ~Class_800388F8() { unk14.fn_800E01F8(); }
    virtual int fn_801849B8();

    Class_800DFF98 unk14;
};

int Class_800388F8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    c->unk1B8 = 1;
    ai->unk90.clear();
    ai->unk90.push_back(-1);
    if (c->unk224 != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->fn_80006428(0xEC, 5);
        unk10++;
        return 0;
    case 2:
        fn_8003EFA0(ai);
        unk10++;
        return 0;
    case 3:
        ai->fn_80006428(0xEE, 5);
        unk10++;
        return 0;
    case 1:
    case 4:
        ai->fn_80049D84();
        unk10++;
        return 0;
    default:
        fn_80031AD0(ai, "morph_out", "aku_blob", 1);
        return 1;
    }
}

void fn_8003EF04(Class_80044144* ai, const char* arg)
{
    ai->fn_8004E558(new Class_800388F8(ai));
}

// The piranha charges forward until it hits a wall (and is stunned, shaking the camera), an
// object (which gets a blast) or the player (who is hit and pushed)
class Class_80038B34 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_80038B34::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes smaller; 236 of 483 instructions
    // differ (ours has 13 more), starting before the call to Class_80004D5C::fn_80006428.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (c->unk224 != 1.0f) {
        return 3;
    }
    switch (unk10) {
    case 0:
        ai->fn_80006428(0xED, 2);
        unk10++;
        return 0;
    case 1: {
        Struct_80149624_Hit hit;
        Vec ctr = c->fn_8014A2F0();
        Vec fwd = c->fn_8014A354().fn_8018EF1C();
        fn_vecops_inline2(fwd, 4.0f);
        Class_8017D3F8* things = (Class_8017D3F8*)lbl_803C020C->things;
        Vec to = c->unk7C + ai->Class_8006BB78::unk0 * ai->fn_80191558_inline5()->unk18;
        if (fn_80149624(things, c, c->unk7C, to, 0.0f, c->fn_8014A3BC(), c->fn_8014A3BC(), 0x10, &hit)) {
            if (!hit.unk3C->fn_8014A2D8()) {
                if (hit.unk3C->fn_8014A3C8()) {
                    ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_8002550C_Msg(0x3C, 0.5f));
                    hit.unk3C->fn_8014A464(&Struct_8001C730_Msg((Class_800683D4*)hit.unk3C, Vec(hit.unk0)));
                } else {
                    if (hit.fn_80149624_inline()) {
                        ((Class_800683D4*)lbl_803C020C->cameraStack->fn_800F681C())->fn_8014A464(&Struct_8002550C_Msg(0x3C, 0.5f));
                        fn_8001C730(4.0f, unkC->unk28);
                        Vec p = c->fn_8014A2F0();
                        void* s = fn_8000E4A4("characters/aku_legs_new/sounds/dialog/aku_ouch_4", 0);
                        if (s) {
                            fn_801451FC((const Struct_801500D4_Data*)s, 0x20, 0, p);
                        }
                        unk10++;
                    }
                }
            } else if (hit.unk3C == fn_8000E4D0_inline()) {
                Vec n = (-Vec(fwd.unk0, fwd.unk4, 0.0f)).fn_80194800_inline3();
                Vec v = n * 30.0f + Vec(0.0f, 0.0f, fn_80194800_inline6(1000.0f));
                fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(c, Vec(c->unk7C), 1.0f, 0x14, -1, 0));
                fn_8000E4D0_inline()->fn_8014A464(&Struct_8000E52C_Push(c, v, 0x14));
            }
        }
        fn_vecops_inline2(fwd, 50.0f);
        fwd.unk8 = 0.0f;
        int done;
        Quat q = fn_8003F3B0(c->unk134->unk120, c->fn_8014A354(), fwd, &done);
        ai->Class_8006BB78::unk0 = fwd;
        float dt = ai->fn_80191558_inline5()->unk18;
        Vec np = c->fn_8014A2F0() + ai->Class_8006BB78::unk0 * ai->fn_80191558_inline5()->unk18;
        c->fn_800683D4(dt, np, q);
        return 3;
    }
    }
    return 1;
}

// The piranha charges
void fn_8003EFA0(Class_80044144* ai)
{
    ai->fn_8004E558(new Class_80038B34);
}

// The piranha's rocks
static Struct_800C2FE0 lbl_8024B920 = {
    "characters/aku_piranha_new/fx/fx_projectile",
    "characters/aku_piranha_new/fx/fx_targethit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    "characters/aku_piranha_new/fx/fx_groundhit",
    0,
    30.0f,
    0,
    1,
    "stalactite",
    0,
};

// The piranha drops five rocks near where the player will be (now and then right on the player)
void fn_8003928C(Class_8000E4D0* task)
{
    // NON-MATCHING: the original's stack frame is 0x30 bytes larger; 141 of 187 instructions differ
    // (ours has 13 fewer), starting before the call to fn_8019412C.
    Class_80044144* ai = task->unkC;
    for (int i = 5; i != 0; i--) {
        Class_800683D4* c = ai->unk28;
        Vec r(fn_8019412C(-4.0f, 4.0f), fn_8019412C(-4.0f, 4.0f), fn_8019412C(-0.0f, 0.0f));
        if (fn_801941C0(100) < 10) {
            r = Vec(0.0f, 0.0f, 0.0f);
        }
        Struct_800C1388_At at;
        at.unk0.fn_80194800_inline4(0.0f, 0.0f, 0.0f);
        at.unkC = 0xFFFFFFFF;
        Class_800683D4* p = fn_8000E4D0_inline();
        Vec ahead = p->fn_8014A2F0() + p->fn_8014A37C() * 45.0f * ai->Class_80191558::unk8->unk18;
        at.unk0 = r + (ahead + Vec(0.0f, 0.0f, 10.0f));
        at.unkC = fn_8014A850(fn_8000E4D0_inline()).unk0;
        Vec v(0.0f, 0.0f, 0.0f);
        Vec g(0.0f, 0.0f, -50.0f);
        Class_800C1388* o = fn_800C2FE0(&lbl_8024B920, c, &at, &v, &g, 0, 0.0f);
        *(int*)((char*)o + 0xB8) = 1;
        if (o) {
            o->fn_800C1644(lbl_8024B920.unk0, 1, 0);
        }
    }
}

// The piranha drops rocks, once
class Class_8003F02C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

int Class_8003F02C::fn_801849B8()
{
    if (fn_8000E4D0_inline()->unk22C < 1) {
        return 1;
    }
    if (unk10 == 0) {
        fn_8003928C(this);
        unk10++;
        return 0;
    }
    return 1;
}

// The behaviours of this file, and the level variables they set
JACK_BEHAVIOUR("hunter", fn_8002127C);
JACK_BEHAVIOUR("hunter_message", fn_80020DD0);
JACK_BEHAVIOUR("zombie_new_1", fn_8003B6B0);
JACK_BEHAVIOUR("zombie_new_1_message", fn_80022DA8);
JACK_BEHAVIOUR("zombie_new_3", fn_8003B974);
JACK_BEHAVIOUR("zombie_new_3_message", fn_80025978);
Class_801053E8 lbl_803BF9D0("disableForceField_1", 0.0f);
Class_801053E8 lbl_803BF9D4("disableForceField_2", 0.0f);
Class_801053E8 lbl_803BF9D8("disableForceField_3", 0.0f);
Class_801053E8 lbl_803BF9DC("spawnMadJack", 1.0f);
JACK_BEHAVIOUR("madjack", fn_8003BB7C);
JACK_BEHAVIOUR("madjack_message", fn_8002706C);
JACK_BEHAVIOUR("scotsman_new", fn_8003BE68);
JACK_BEHAVIOUR("scotsman_new_message", fn_80029228);
JACK_BEHAVIOUR("minion_new_sword", fn_8002B674);
JACK_BEHAVIOUR("minion_new_sword_message", fn_8002B288);
JACK_BEHAVIOUR("boss_rock", fn_8002E038);
JACK_BEHAVIOUR("boss_rock_message", fn_8002DD98);
JACK_BEHAVIOUR("madjackmachine", fn_800316E0);
JACK_BEHAVIOUR("madjackmachine_message", fn_80031274);
Class_801053E8 lbl_803BF9EC("aku_defeated", 0.0f);
JACK_BEHAVIOUR("aku_legs_new", fn_8003D89C);
JACK_BEHAVIOUR("aku_legs_new_message", fn_80033128);
JACK_BEHAVIOUR("aku_dragon_new", fn_800355B0);
JACK_BEHAVIOUR("aku_dragon_new_message", fn_8003543C);
JACK_BEHAVIOUR("aku_blob_minion", fn_8003EA88);
JACK_BEHAVIOUR("aku_blob", fn_8003EC84);
JACK_BEHAVIOUR("aku_blob_message", fn_80036BFC);
JACK_BEHAVIOUR("aku_piranha_new", fn_8003EF04);
JACK_BEHAVIOUR("aku_piranha_new_message", fn_80033128);

// Defined last: the earlier functions call them (they are the file's last deferred functions)
void Class_8003CEF4::fn_8003F208(int now)
{
    unk1C = 1.0f;
    if (!now) {
        unk20 = 1.0f;
    }
}

void Class_8003CEF4::fn_8003F224(int now)
{
    unk1C = 0.0f;
    if (!now) {
        unk20 = 0.0f;
    }
}

// The resource lookups' copies (the calls go to the first ones)
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource

inline void* fn_8000E4A4(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

#include "elem/unk_static88.h"
