#line 2 "c:/ad/jack/src/elem/mud/platform.cpp"
// Platforms: simulated objects made of level sectors and a collision mesh that follow a matrix
// (moving floors, doors, conveyors). Rays and points are tested in the platform's own space, and a
// hit on a moving platform gets the velocity of the hit point. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <map>
#include <string.h>
#include <stdlib.h>
#include "elem/mud/platform.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

extern "C" void PSMTX44Scale(float m[4][4], float x, float y, float z);
extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern Mat lbl_8038AE7C;  // identity
extern float lbl_803BF2F4;  // 0.5f
extern float lbl_803BF300;  // 3.0f

void fn_8018F144(const Mat& m, Mat& inv);
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
struct Struct_8016D1B0_Xform;  // to and from the world, like Struct_80126214_Pair
int fn_8016D1B0(const Struct_8016CF20* mesh, float r, const Vec& a, const Vec& b, const Struct_8016D1B0_Xform* m,
                Struct_8016D1B0* hit, unsigned long flags);
int fn_8016D994(const Struct_8016CF20* mesh, const Class_80039DD0& box, const Struct_8016D1B0_Xform& m, Struct_8016D1B0* out,
                unsigned long flags);
int fn_8016E138(const Struct_8016CF20* mesh, const Vec& p, Struct_8016D1B0* hit, unsigned long flags);
void fn_8016EA34(const Struct_8016CF20* mesh, Class_80039DD0& box);  // its bounds
Class_8012653C_Zone* fn_80143410(Class_80142760* sim, const Struct_800FB90C* id);

// The name of a kind of platform
struct Struct_80126064_Name {
    Struct_80126064_Name() { unk0[0] = 0; }
    Struct_80126064_Name(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    Struct_80126064_Name(const Struct_80126064_Name& o)
    {
        if (o.unk0) {
            fn_80191BC0(unk0, o.unk0, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }

    char unk0[0x104];
};

struct Struct_80126064_Less : std::binary_function<Struct_80126064_Name, Struct_80126064_Name, bool> {
    bool operator()(const Struct_80126064_Name& a, const Struct_80126064_Name& b) const
    {
        if (strcmp(a.unk0, b.unk0) >= 0) {
            return 0;
        }
        return 1;
    }
};

typedef std::map<Struct_80126064_Name, Func_80126214, Struct_80126064_Less> Map_80126064;

static Func_80126214 lbl_803C0128;  // the creator of all other platforms

// The creators, by the first word of the surface name
static Map_80126064& fn_80126064()
{
    static Map_80126064 m;
    return m;
}

void fn_801260E4(const char* name, Func_80126214 f)
{
    if (name) {
        fn_80126064()[Struct_80126064_Name(name)] = f;
    } else {
        lbl_803C0128 = f;
    }
}

template <class T>
T* fn_80128A34(Class_80194548* a, int n);
template <class T>
void fn_80128B0C(Class_80194548* a, T* p, int n);

Class_80126214::Class_80126214(const Struct_8012742C* p)
    : unk90(lbl_8038AE7C, lbl_8038AE7C), unk110(lbl_8038AE7C, lbl_8038AE7C), unk190(0), unk198(0x8000), unk1AC(0),
      unk1B0(0.0f), unk1B4(0), unk1B8(p->unk1C), unk1BC(0), unk1C0(0)
{
    Class_80181E2C scope("c:/ad/jack/src/elem/mud/platform.cpp", 75, "Platform");
    fn_801913F0(5);
    unk194 = p->unk10;
    unk1B4 = p->unk14;
    unk1AC = p->unk4;
    unk1BC = p->unk8;
    if (unk1BC) {
        unk1C0 = fn_80128A34<Class_8013830C>(unk1B8, unk1BC);
        if (unk1C0) {
            for (int i = 0; i < unk1BC; i++) {
                unk1C0[i].fn_801366E4((const char*)p->unkC + i * 0x44, (Class_80133C4C*)lbl_803C020C->renderer,
                                      p->unk18 ^ 1);
            }
        } else {
            unk1BC = 0;
        }
    }
}

void Class_80126214::fn_8012653C(Class_801960B8* list)
{
    if (list == unk1C4.unk0) {
        return;
    }
    int i;
    if (unk1C4.unk0) {
        for (i = 0; i < unk1BC; i++) {
            unk1C4->fn_v09(&unk1C0[i]);
        }
    }
    if (list) {
        for (i = 0; i < unk1BC; i++) {
            static_cast<Class_8012653C_Zone*>(list)->fn_v08(&unk1C0[i]);
        }
    }
    unk1C4.fn_801960B8_inline3(list);
}

// The frame the previous matrix has to be from for the platform to count as moving
static inline int fn_80126214_inline(const Class_80126214* p)
{
    int f = p->fn_80191558_inline5()->unk0;
    int r = f != p->fn_80191558_inline5()->unk4;
    if (!r) {
        f--;
    }
    return f;
}

// 1 / sqrt(x)
static inline float fn_80126214_inline2(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    return lbl_803BF2F4 * (-(e * e * x - lbl_803BF300) * e);
}

static inline unsigned long fn_8012742C_inline(unsigned long a, unsigned long b)  // the smaller
{
    return b < a ? b : a;
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec fn_8014A398_inline(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    fn_80195E54(m, v, r);
    return r;
}

static inline Vec fn_8014A398_inline2(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

static inline Vec fn_8014A37C_inline(const Mat& m)  // its position
{
    return Vec(m.unk0[3][0], m.unk0[3][1], m.unk0[3][2]);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline void fn_8014A8A4_inline(float m[4][4], float x, float y, float z)
{
    PSMTX44Scale(m, x, y, z);
}

// The matrix pair with a scale applied on each side
static inline Struct_80126214_Pair fn_8014A8A4_inline2(const Struct_80126214_Pair& p, const float a[4][4], const float b[4][4])
{
    Struct_80126214_Pair r;
    PSMTX44Concat(p.unk0.unk0, a, r.unk0.unk0);
    PSMTX44Concat(b, p.unk40.unk0, r.unk40.unk0);
    return r;
}

int Class_80126214::fn_8014A8A4(const void* s, void* h)
{
    // NON-MATCHING: the original keeps `moving` in cr4 (a callee-saved CR field, one compare
    // for both tests); ours saves cr0 in a GPR around the calls. The turn speed's `d` and the
    // position temporary also take each other's stack slots.
    const Struct_80126684_Seg* seg = (const Struct_80126684_Seg*)s;
    Struct_80126684_Hit* hit = (Struct_80126684_Hit*)h;
    if (!(seg->unk18 & unk198.unk0)) {
        return 0;
    }
    if ((seg->unk18 & 0x1000) &&
        (unk194 != 0x7FFFFFFF || (seg->unk0 == lbl_803C020C->playerThing && (unk88 & 0x10000000)))) {
        return 0;
    }
    if (!unk1B4) {
        return 0;
    }
    if (seg->unk0 && !(seg->unk0->unk88 & unk194)) {
        return 0;
    }
    float sn[4][4];
    float sp[4][4];
    fn_8014A8A4_inline(sn, 1.0f, 1.0f, seg->unk14);
    fn_8014A8A4_inline(sp, 1.0f, 1.0f, seg->unk10);
    Struct_80126214_Pair m2 = fn_8014A8A4_inline2(unk90, sn, sp);
    int f = fn_80126214_inline(this);
    const int moving = seg->unk4 != 0.0f && unk190 == f;
    Vec a;
    if (moving) {
        a = fn_8014A398_inline2(unk110.unk40, seg->unk1C);
        a = fn_8014A398_inline2(m2.unk0, a);
    } else {
        a = seg->unk34;
    }
    if (!fn_8016D1B0(unk1B4, seg->unk8, a, seg->unk40, (const Struct_8016D1B0_Xform*)&m2, hit, 0x8000)) {
        return 0;
    }
    hit->unk20 = unk198;
    if (moving) {
        Vec p = fn_8014A398_inline2(m2.unk40, hit->unk0);
        p = fn_8014A398_inline2(unk110.unk0, p);
        p = fn_8014A398_inline2(*(Mat*)sn, p);
        hit->unk40 = (hit->unk0 - p) * (1.0f / fn_80191558_inline5()->unk18);
    }
    hit->unk0.unk8 *= seg->unk10;
    hit->unk40.unk8 *= seg->unk10;
    hit->unkC.unk8 *= seg->unk14;
    float l = hit->unkC.fn_80194800_inline2();
    if (l != 0.0f) {
        hit->unkC *= fn_80194800_inline(l);
    }
    if (unk198.unk0 & 8) {
        if (unk1B0 != 0.0f) {
            Vec d = a - fn_8014A37C_inline(unk90.unk0);
            d.unk8 = 0.0f;
            float l2 = d.fn_80194800_inline2();
            if (l2 >= 1e-6f) {
                d *= unk1B0 * fn_80194800_inline(l2);
            }
            hit->unk20.unk4 = d;
        } else {
            hit->unk20.unk4 = fn_8014A398_inline(unk90.unk0, unk198.unk4);
            const Vec& n = hit->unkC;
            Vec& w = hit->unk20.unk4;
            float d = (w.unk0 * n.unk0 + w.unk4 * n.unk4 + w.unk8 * n.unk8) / n.fn_80194800_inline2();
            hit->unk40 += Vec(w.unk0 - n.unk0 * d, w.unk4 - n.unk4 * d, w.unk8 - n.unk8 * d);
        }
    }
    return 1;
}

int Class_80126214::fn_8014A8B4(int a, void* b, int c, void* d)
{
    // NON-MATCHING: `v` and the position temporary take each other's stack slots (and
    // two saved registers are swapped)
    Class_80149CAC* o = (Class_80149CAC*)a;
    const Vec& p = *(const Vec*)b;
    Struct_80126684_Hit* out = (Struct_80126684_Hit*)d;
    if (!(c & unk198.unk0) || !unk1B4 || (o && !(o->unk88 & unk194))) {
        return 0;
    }
    Vec q = fn_8014A398_inline2(unk90.unk40, p);
    Struct_8016D1B0 h;
    h.unk20.unk0 = 0x8000;
    h.unk20.unk4.unk8 = h.unk20.unk4.unk4 = h.unk20.unk4.unk0 = 0.0f;
    h.unk20.unk10 = 0;
    if (fn_8016E138(unk1B4, q, &h, 0x8000) <= 0) {
        return 0;
    }
    out->unk0 = fn_8014A398_inline2(unk90.unk0, h.unk0);
    out->unkC = fn_8014A398_inline(unk90.unk0, h.unkC);
    out->unk18 = h.unk18;
    out->unk1C = h.unk1C;
    out->unk20 = unk198;
    if (8 & unk198.unk0) {
        if (unk1B0 != 0.0f) {
            Vec v = p - fn_8014A37C_inline(unk90.unk0);
            v.unk8 = 0.0f;
            float l2 = v.fn_80194800_inline2();
            if (l2 >= 1e-6f) {
                v *= unk1B0 * fn_80126214_inline2(l2);
            }
            out->unk20.unk4 = v;
        } else {
            out->unk20.unk4 = fn_8014A398_inline(unk90.unk0, unk198.unk4);
        }
    }
    return 1;
}

void Class_80126214::fn_80126F84(const Mat& m)
{
    int f = fn_80191558_inline5()->unk0;
    if (unk190 != f) {
        unk110 = unk90;
        unk190 = f;
    }
    Struct_80126214_Pair& t = unk90;
    t.unk0 = m;
    fn_8018F144(t.unk0, t.unk40);
    if (unk1B4) {
        Class_80039DD0 b;
        fn_8016EA34(unk1B4, b);
        b.fn_8017EBC0(unk90.unk0, b);
        ((Class_8017DEF8*)this)->fn_8017DEF8(b);
    }
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_801380DC(unk90.unk0);
    }
}

Vec Class_80126214::fn_8014A37C() const
{
    if (unk190 != fn_80126214_inline(this)) {
        return Vec(0.0f, 0.0f, 0.0f);
    }
    Vec d = fn_8014A37C_inline(unk90.unk0) - fn_8014A37C_inline(unk110.unk0);
    return d * (1.0f / fn_80191558_inline5()->unk18);
}

Vec Class_80126214::fn_8014A398(const Vec& p) const
{
    Vec v(0.0f, 0.0f, 0.0f);
    if (unk198.unk0 & 8) {
        v = fn_8014A398_inline(unk90.unk0, unk198.unk4);
    }
    if (unk190 != fn_80126214_inline(this)) {
        return v;
    }
    Vec b = fn_8014A398_inline2(unk110.unk0, fn_8014A398_inline2(unk90.unk40, p));
    return (p - b) * (1.0f / fn_80191558_inline5()->unk18) + v;
}

Class_80126214* Class_80126214::fn_8012742C(const Struct_8012742C* p)
{
    Func_80126214 f = 0;
    if (p->unk0) {
        const char* sp = strchr(p->unk0, ' ');
        Struct_80126064_Name n;
        if (sp) {
            fn_80191BC0(n.unk0, p->unk0, fn_8012742C_inline(sizeof(n.unk0), sp - p->unk0 + 1));
        } else {
            if (p->unk0) {
                fn_80191BC0(n.unk0, p->unk0, sizeof(n.unk0));
            } else {
                n.unk0[0] = 0;
            }
        }
        Map_80126064::iterator it = fn_80126064().find(Struct_80126064_Name(n.unk0));
        if (it != fn_80126064().end()) {
            f = (*it).second;
        }
    }
    if (f) {
        return f(p);
    }
    if (lbl_803C0128) {
        return lbl_803C0128(p);
    }
    return fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
}

Class_80126214::~Class_80126214()
{
    fn_8012653C(0);
    fn_80128B0C(unk1B8, unk1C0, unk1BC);
}

void Class_80126214::fn_801283A0(const std::map<const void*, void*>& remap, int a)
{
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_80138284(remap);
    }
}

void Class_80126214::fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell)
{
}

void Class_80126214::fn_80128408(float f)
{
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_8013816C(f);
    }
}

void Class_80126214::fn_80128440(float f)
{
    for (int i = 0; i < unk1BC; i++) {
        (&unk1C0[i])->fn_80133860(f);
    }
}

void Class_80126214::fn_801284C0(float scale)
{
    for (int i = 0; i < unk1BC; i++) {
        (&unk1C0[i])->fn_80133864(scale);
    }
}

int Class_80126214::fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out)
{
    if (!(mask & unk198.unk0) || ((mask & 0x1000) && (unk88 & 0x10000000)) || !unk1B4) {
        return 0;
    }
    Struct_80126214_Pair u = fn_8014A8A4_inline2(unk90, m[1].unk0, m[0].unk0);
    if (!fn_8016D994(unk1B4, *(const Class_80039DD0*)a, (const Struct_8016D1B0_Xform&)u, (Struct_8016D1B0*)out, 0x8000)) {
        return 0;
    }
    return 1;
}

void Class_80126214::fn_8014A464(const void* e)
{
    if (unk1AC) {
        unk1AC->fn_v01((const Struct_8012988C*)e);
    }
}

void Class_80126214::fn_80128690(const void* z)
{
    const Class_80107BB0_Vec4& ids = *(const Class_80107BB0_Vec4*)z;
    Class_8012653C_Zone* zones[4];
    int n = 0;
    int c = ids.fn_80107BB0_inline4();
    for (int i = 0; i < c; i++) {
        const Struct_800FB90C& c = ids.unk0[i];
        if (c.fn_800FB868_inline()) {
            Struct_800FB90C id = c;
            zones[n++] = fn_80143410(lbl_803C020C, &id);
        }
    }
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_80136B88((Struct_80132914_Zone**)zones, n);
    }
    if (n) {
        fn_8014A67C((Struct_80132914_Zone*)zones[0]);
    } else {
        fn_8014A67C(0);
    }
}

Vec Class_80126214::fn_8014A8BC(const Vec& p) const
{
    return fn_8014A398_inline2(unk90.unk40, p);
}

Vec Class_80126214::fn_8014A8DC(const Vec& p) const
{
    return fn_8014A398_inline2(unk90.unk0, p);
}

void Class_80126214::fn_8012883C(const Struct_8012883C* p)
{
    unk198 = *p;
    if (p->unk0 & ~0x8005) {
        if (!((Class_8017DEF8*)this)->unk24) {
            ((Class_8017D3F8*)lbl_803C020C->things)->fn_8017D268((Class_8017DEF8*)this);
        }
    } else if (((Class_8017DEF8*)this)->unk24) {
        ((Class_8017D3F8*)lbl_803C020C->things)->fn_8017E354((Class_8017DEF8*)this);
    }
    if (p->unk0 & 0x10) {
        fn_8014A8FC(unk88 | 0x20000000);
    } else {
        fn_8014A8FC(unk88 & ~0x20000000);
    }
}

int Class_80126214::fn_8014A3C8()
{
    return 1;
}

void Class_80126214::fn_8012891C()
{
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_801380A0();
    }
}

int Class_80126214::fn_80128958()
{
    for (int i = 0; i < unk1BC; i++) {
        if ((Class_80133938*)(&unk1C0[i])->fn_80133930()) {
            return 1;
        }
    }
    return 0;
}

// An array from an allocator
template <class T>
T* fn_80128A34(Class_80194548* a, int n)
{
    T* p = (T*)a->allocate(n * sizeof(T));
    if (p) {
        T* e = p + n;
        for (T* q = p; q != e; q++) {
            new (q) T;
        }
    }
    return p;
}

template <class T>
void fn_80128B0C(Class_80194548* a, T* p, int n)
{
    if (p) {
        T* e = p + n;
        for (T* q = p; q != e; q++) {
            q->~T();
        }
        a->fn_80194624(p);
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
