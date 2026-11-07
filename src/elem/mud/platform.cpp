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
int fn_8016D1B0(const void* mesh, float r, const Vec& a, const Vec& b, float m[4][4], Struct_80126684_Hit* hit,
                unsigned long flags);
int fn_8016D994(const void* mesh, void* a, const Struct_80126214_Pair* m, void* out, unsigned long flags);
int fn_8016E138(const void* mesh, const Vec* p, Struct_80126684_Hit* hit, unsigned long flags);
void fn_8016EA34(const void* mesh, Class_80039DD0& box);  // its bounds
Class_8012653C_Zone* fn_80143410(Class_80142760* sim, const unsigned short* id);
void fn_8014A67C(Class_80149CAC* o, Class_8012653C_Zone* z);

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

struct Struct_80126064_Less {
    bool operator()(const Struct_80126064_Name& a, const Struct_80126064_Name& b) const
    {
        return strcmp(a.unk0, b.unk0) < 0;
    }
};

typedef std::map<Struct_80126064_Name, Func_80126214, Struct_80126064_Less> Map_80126064;

static Func_80126214 lbl_803C0128;  // the creator of all other platforms

template <class T, class A>
T* fn_8008D688(Class_80194548* a, const A* arg);

// The creators, by the first word of the surface name
static Map_80126064& fn_80126064()
{
    // NON-MATCHING: first draft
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
    : unk90(lbl_8038AE7C, lbl_8038AE7C), unk110(lbl_8038AE7C, lbl_8038AE7C)
{
    // NON-MATCHING: first draft
    unk198.unk0 = 0x8000;
    unk190 = 0;
    unk198.unk4 = unk198.unkC = unk198.unk8 = 0.0f;
    unk198.unk10 = 0;
    unk1B0 = 0.0f;
    unk1AC = 0;
    unk1B4 = 0;
    unk1BC = 0;
    unk1B8 = p->unk1C;
    unk1C0 = 0;
    Class_80181E2C scope("c:/ad/jack/src/elem/mud/platform.cpp", 75, "Platform");
    fn_801913F0(5);
    unk194 = p->unk10;
    unk1B4 = p->unk14;
    unk1AC = p->unk4;
    unk1BC = p->unk8;
    if (unk1BC) {
        unk1C0 = fn_80128A34<Class_8013830C>(unk1B8, unk1BC);
        if (!unk1C0) {
            unk1BC = 0;
        } else {
            for (int i = 0; i < unk1BC; i++) {
                unk1C0[i].fn_801366E4((const char*)p->unkC + i * 0x44, (Class_80133C4C*)lbl_803C020C->renderer,
                                      p->unk18 ^ 1);
            }
        }
    }
}

void Class_80126214::fn_8012653C(Class_801960B8* list)
{
    // NON-MATCHING: first draft
    if (list == unk1C4.unk0) {
        return;
    }
    int i;
    if (unk1C4.unk0) {
        for (i = 0; i < unk1BC; i++) {
            static_cast<Class_8012653C_Zone*>(unk1C4.unk0)->fn_v09(&unk1C0[i]);
        }
    }
    if (list) {
        for (i = 0; i < unk1BC; i++) {
            static_cast<Class_8012653C_Zone*>(list)->fn_v08(&unk1C0[i]);
        }
    }
    if (unk1C4.unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk1C4.unk0;
        while (*link != &unk1C4) {
            link = &(*link)->unk4;
        }
        *link = unk1C4.unk4;
    }
    if (!list) {
        unk1C4.unk4 = 0;
        unk1C4.unk0 = 0;
    } else {
        unk1C4.unk0 = list;
        unk1C4.unk4 = list->unk0;
        list->unk0 = &unk1C4;
    }
}

// The frame the previous matrix has to be from for the platform to count as moving
static inline int fn_80126214_inline(const Class_80126214* p)
{
    int f = p->fn_80191558_inline5()->unk0;
    if (f == p->fn_80191558_inline5()->unk4) {
        f--;
    }
    return f;
}

// 1 / sqrt(x)
static inline float fn_80126214_inline2(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    return -(e * e * x - lbl_803BF300) * e * lbl_803BF2F4;
}

int Class_80126214::fn_8014A8A4(const void* s, void* h)
{
    // NON-MATCHING: first draft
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
    PSMTX44Scale(sn, 1.0f, 1.0f, seg->unk14);
    PSMTX44Scale(sp, 1.0f, 1.0f, seg->unk10);
    Struct_80126214_Pair m;
    PSMTX44Concat(unk90.unk0.unk0, sn, m.unk0.unk0);
    PSMTX44Concat(sp, unk90.unk40.unk0, m.unk40.unk0);
    Struct_80126214_Pair m2 = m;
    int moving = 0;
    if (seg->unk4 != 0.0f) {
        moving = unk190 == fn_80126214_inline(this);
    }
    Vec a;
    if (!moving) {
        a = seg->unk34;
    } else {
        Vec t;
        fn_80195C18(unk110.unk40, seg->unk1C, t);
        a = t;
        fn_80195C18(m2.unk0, a, t);
        a = t;
    }
    if (!fn_8016D1B0(unk1B4, seg->unk8, a, seg->unk40, m2.unk0.unk0, hit, 0x8000)) {
        return 0;
    }
    hit->unk20 = unk198;
    if (moving) {
        Vec p;
        Vec q;
        fn_80195C18(m.unk40, hit->unk0, p);
        fn_80195C18(unk110.unk0, p, q);
        p = q;
        fn_80195C18(*(Mat*)sn, p, q);
        float k = 1.0f / fn_80191558_inline5()->unk18;
        hit->unk40 = Vec((hit->unk0.unk0 - q.unk0) * k, (hit->unk0.unk4 - q.unk4) * k, (hit->unk0.unk8 - q.unk8) * k);
    }
    hit->unk0.unk8 *= seg->unk10;
    hit->unk40.unk8 *= seg->unk10;
    hit->unkC.unk8 *= seg->unk14;
    float l = hit->unkC.unk8 * hit->unkC.unk8 + hit->unkC.unk0 * hit->unkC.unk0 + hit->unkC.unk4 * hit->unkC.unk4;
    if (l != 0.0f) {
        float k = fn_80126214_inline2(l);
        hit->unkC.unk0 *= k;
        hit->unkC.unk4 *= k;
        hit->unkC.unk8 *= k;
    }
    if (unk198.unk0 & 8) {
        if (unk1B0 == 0.0f) {
            Vec v;
            fn_80195E54(unk90.unk0, *(const Vec*)&unk198.unk4, v);
            *(Vec*)&hit->unk20.unk4 = v;
            const Vec& n = hit->unkC;
            Vec& w = *(Vec*)&hit->unk20.unk4;
            float d = (w.unk8 * n.unk8 + w.unk0 * n.unk0 + w.unk4 * n.unk4) /
                      (n.unk8 * n.unk8 + n.unk0 * n.unk0 + n.unk4 * n.unk4);
            hit->unk40.unk0 += w.unk0 - n.unk0 * d;
            hit->unk40.unk4 += w.unk4 - n.unk4 * d;
            hit->unk40.unk8 += w.unk8 - n.unk8 * d;
        } else {
            Vec d(a.unk0 - unk90.unk0.unk0[3][0], a.unk4 - unk90.unk0.unk0[3][1], 0.0f);
            float l2 = d.unk0 * d.unk0 + d.unk4 * d.unk4 + 0.0f;
            if (l2 >= 1e-6f) {
                float k = unk1B0 * fn_80126214_inline2(l2);
                d.unk8 = k * 0.0f;
                d.unk0 *= k;
                d.unk4 *= k;
            }
            *(Vec*)&hit->unk20.unk4 = d;
        }
    }
    return 1;
}

int Class_80126214::fn_8014A8B4(int a, void* b, int c, void* d)
{
    // NON-MATCHING: first draft
    Class_80149CAC* o = (Class_80149CAC*)a;
    const Vec& p = *(const Vec*)b;
    Struct_80126684_Hit* out = (Struct_80126684_Hit*)d;
    if (!(c & unk198.unk0) || !unk1B4 || (o && !(o->unk88 & unk194))) {
        return 0;
    }
    Vec q;
    fn_80195C18(unk90.unk40, p, q);
    Struct_80126684_Hit h;
    h.unk20.unk0 = 0x8000;
    h.unk20.unk4 = h.unk20.unk8 = h.unk20.unkC = 0.0f;
    h.unk20.unk10 = 0;
    if (fn_8016E138(unk1B4, &q, &h, 0x8000) <= 0) {
        return 0;
    }
    Vec t;
    fn_80195C18(unk90.unk0, h.unk0, t);
    out->unk0 = t;
    fn_80195E54(unk90.unk0, h.unkC, t);
    out->unkC = t;
    out->unk18 = h.unk18;
    out->unk1C = h.unk1C;
    out->unk20 = unk198;
    if (unk198.unk0 & 8) {
        if (unk1B0 == 0.0f) {
            fn_80195E54(unk90.unk0, *(const Vec*)&unk198.unk4, t);
            *(Vec*)&out->unk20.unk4 = t;
        } else {
            Vec v(p.unk0 - unk90.unk0.unk0[3][0], p.unk4 - unk90.unk0.unk0[3][1], 0.0f);
            float l2 = v.unk0 * v.unk0 + v.unk4 * v.unk4 + 0.0f;
            if (l2 >= 1e-6f) {
                float k = unk1B0 * fn_80126214_inline2(l2);
                v.unk8 = k * 0.0f;
                v.unk0 *= k;
                v.unk4 *= k;
            }
            *(Vec*)&out->unk20.unk4 = v;
        }
    }
    return 1;
}

void Class_80126214::fn_80126F84(const Mat& m)
{
    // NON-MATCHING: first draft
    int f = fn_80191558_inline5()->unk0;
    if (unk190 != f) {
        unk110 = unk90;
        unk190 = f;
    }
    unk90.unk0 = m;
    fn_8018F144(unk90.unk0, unk90.unk40);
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
    // NON-MATCHING: first draft
    if (unk190 == fn_80126214_inline(this)) {
        float k = 1.0f / fn_80191558_inline5()->unk18;
        return Vec((unk90.unk0.unk0[3][0] - unk110.unk0.unk0[3][0]) * k,
                   (unk90.unk0.unk0[3][1] - unk110.unk0.unk0[3][1]) * k,
                   (unk90.unk0.unk0[3][2] - unk110.unk0.unk0[3][2]) * k);
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

Vec Class_80126214::fn_8014A398(const Vec& p) const
{
    // NON-MATCHING: first draft
    Vec v(0.0f, 0.0f, 0.0f);
    if (unk198.unk0 & 8) {
        Vec t;
        fn_80195E54(unk90.unk0, *(const Vec*)&unk198.unk4, t);
        v = t;
    }
    if (unk190 == fn_80126214_inline(this)) {
        Vec a;
        Vec b;
        fn_80195C18(unk90.unk40, p, b);
        a = b;
        fn_80195C18(unk110.unk0, a, b);
        float k = 1.0f / fn_80191558_inline5()->unk18;
        return Vec((p.unk0 - b.unk0) * k + v.unk0, (p.unk4 - b.unk4) * k + v.unk4, (p.unk8 - b.unk8) * k + v.unk8);
    }
    return v;
}

Class_80126214* Class_80126214::fn_8012742C(const Struct_8012742C* p)
{
    // NON-MATCHING: first draft
    Func_80126214 f = 0;
    if (p->unk0) {
        const char* sp = strchr(p->unk0, ' ');
        Struct_80126064_Name n;
        if (!sp) {
            if (p->unk0) {
                fn_80191BC0(n.unk0, p->unk0, sizeof(n.unk0));
            } else {
                n.unk0[0] = 0;
            }
        } else {
            unsigned long len = sp + 1 - p->unk0;
            fn_80191BC0(n.unk0, p->unk0, len < sizeof(n.unk0) ? len : sizeof(n.unk0));
        }
        Map_80126064::iterator it = fn_80126064().find(Struct_80126064_Name(n.unk0));
        if (it != fn_80126064().end()) {
            f = (*it).second;
        }
    }
    if (!f && !(f = lbl_803C0128)) {
        return fn_8008D688<Class_80126214, Struct_8012742C>(p->unk1C, p);
    }
    return f(p);
}

Class_80126214::~Class_80126214()
{
    // NON-MATCHING: first draft
    fn_8012653C(0);
    fn_80128B0C(unk1B8, unk1C0, unk1BC);
}

void Class_80126214::fn_801283A0(const std::map<const void*, void*>& remap, int a)
{
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_80138284(remap);
    }
}

int Class_80126214::fn_8014A2CC()
{
    // a bare blr: returns nothing
}

void Class_80126214::fn_80128408(float f)
{
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_8013816C(f);
    }
}

void Class_80126214::fn_80128440(float f)
{
    // NON-MATCHING: first draft
    for (int i = 0; i < unk1BC; i++) {
        Class_80133938* s = &unk1C0[i];
        s->fn_80133860(f);
    }
}

void Class_80126214::fn_801284C0(float scale)
{
    // NON-MATCHING: first draft
    for (int i = 0; i < unk1BC; i++) {
        Class_80133938* s = &unk1C0[i];
        s->fn_80133864(scale);
    }
}

int Class_80126214::fn_8014A8AC(void* a, const Mat* m, unsigned long mask, void* out)
{
    // NON-MATCHING: first draft
    if (!(mask & unk198.unk0) || ((mask & 0x1000) && (unk88 & 0x10000000)) || !unk1B4) {
        return 0;
    }
    Struct_80126214_Pair t;
    PSMTX44Concat(unk90.unk0.unk0, m[1].unk0, t.unk0.unk0);
    PSMTX44Concat(m[0].unk0, unk90.unk40.unk0, t.unk40.unk0);
    Struct_80126214_Pair u = t;
    if (!fn_8016D994(unk1B4, a, &u, out, 0x8000)) {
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
    // NON-MATCHING: first draft
    const Class_80107BB0_Vec<unsigned short, 4>& ids = *(const Class_80107BB0_Vec<unsigned short, 4>*)z;
    Class_8012653C_Zone* zones[4];
    int n = 0;
    for (const unsigned short* p = ids.unk0; p != ids.unk8; p++) {
        if (*p != 0xFFFF) {
            unsigned short id = *p;
            zones[n++] = fn_80143410(lbl_803C020C, &id);
        }
    }
    for (int i = 0; i < unk1BC; i++) {
        unk1C0[i].fn_80136B88((Struct_80132914_Zone**)zones, n);
    }
    if (!n) {
        fn_8014A67C(this, 0);
    } else {
        fn_8014A67C(this, zones[0]);
    }
}

Vec Class_80126214::fn_8014A8BC(const Vec& p) const
{
    // NON-MATCHING: first draft
    Vec q;
    fn_80195C18(unk90.unk40, p, q);
    return q;
}

Vec Class_80126214::fn_8014A8DC(const Vec& p) const
{
    // NON-MATCHING: first draft
    Vec q;
    fn_80195C18(unk90.unk0, p, q);
    return q;
}

void Class_80126214::fn_8012883C(const Struct_8012883C* p)
{
    // NON-MATCHING: first draft
    unk198 = *p;
    Class_8017D3F8* tree = (Class_8017D3F8*)lbl_803C020C->things;
    if (!(p->unk0 & ~0x8005)) {
        if (((Class_8017DEF8*)this)->unk24) {
            tree->fn_8017E354((Class_8017DEF8*)this);
        }
    } else if (!((Class_8017DEF8*)this)->unk24) {
        tree->fn_8017D268((Class_8017DEF8*)this);
    }
    if (!(p->unk0 & 0x10)) {
        fn_8014A8FC(unk88 & ~0x20000000);
    } else {
        fn_8014A8FC(unk88 | 0x20000000);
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
    // NON-MATCHING: first draft
    for (int i = 0; i < unk1BC; i++) {
        Class_80133938* s = &unk1C0[i];
        if (s->fn_80133930()) {
            return 1;
        }
    }
    return 0;
}

// An array from an allocator
template <class T>
T* fn_80128A34(Class_80194548* a, int n)
{
    // NON-MATCHING: first draft
    T* p = (T*)a->allocate(n * sizeof(T));
    if (p) {
        for (T* q = p; q != p + n; q++) {
            new (q) T;
        }
    }
    return p;
}

template <class T, class A>
T* fn_8008D688(Class_80194548* a, const A* arg)
{
    // NON-MATCHING: first draft
    void* p = a->allocate(sizeof(T));
    if (!p) {
        return 0;
    }
    return new (p) T(arg);
}

template <class T>
void fn_80128B0C(Class_80194548* a, T* p, int n)
{
    // NON-MATCHING: first draft
    if (p) {
        for (T* q = p; q != p + n; q++) {
            q->~T();
        }
        a->fn_80194624(p);
    }
}

#include "elem/unk_static48.h"
