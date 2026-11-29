#line 2 "c:/ad/jack/src/elem/mud/unk_80129D5C.cpp"
// Poly trails: a ribbon between two points that move (a sword's edge), kept as a ring of point
// pairs that are trimmed by length and age, subdivided between frames, and drawn as a strip that
// can face the camera. All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <string.h>
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/unk_801362A4.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/vallocator.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/unk_80183234.h"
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern Mat lbl_8038AE7C;  // identity
extern Vec lbl_8037F094;  // the camera's position
extern float lbl_803BF2F4;  // 0.5f
extern float lbl_803BF300;  // 3.0f

void fn_8018F144(const Mat& m, Mat& inv);
void fn_8016A9DC(const Mat& m, int a);  // loads the model matrix
unsigned long fn_801944E0(unsigned long n);  // the next power of two
void fn_800FB868(void* graph, Class_80133938* r, const unsigned short* cell);  // takes r out of a cell
void fn_800FB7C0(void* graph, Class_80133938* r, const unsigned short* cell);  // puts r in a cell

// Two planes' line (elem/bent/unk_8018D264.cpp; the plane is in elem/mud/unk_800F9224.h)
class Class_8018D264_Vec;  // that file's vector class (the same as Vec)
int fn_8018D4F8(const Struct_8018D264& a, const Struct_8018D264& b, Class_8018D264_Vec& p, Class_8018D264_Vec& d);

// A shader (elem/mud/gameshader.cpp)
class Class_801049C8 {
public:
    Class_801049C8();
    ~Class_801049C8() {}
    void fn_80103ECC(const Struct_80137210* p, int a);  // draws
    void fn_801041B8(const void* shader, Class_80133938* r);  // sets it up

    char unk0[0x100];
    int* unk100;
    char unk104[0x8];
    int unk10C;
    char unk110[0x8];
    Class_80107BB0_Vec<void*, 10> unk118;
};

// A point of the trail: both ends
struct Struct_8012A388 {
    Vec unk0[2];  // both ends
    float unk18;  // the length of the trail up to here
    float unk1C;  // time
};

// A vertex of the strip
struct Struct_8012B9B8 {
    Vec unk0;
    Vec unkC;  // normal
    unsigned long unk18;  // color
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
};

// A ring of T whose size is a power of two, from an allocator
template <class T>
class Class_8012A388_Ring {
public:
    Class_8012A388_Ring(Class_80194548* a) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unk10 = a;}
    ~Class_8012A388_Ring()
    {
        for (unsigned long i = 0; i < unk8; i++) {
            fn_8012A388_inline(i).~T();
        }
        unk10->fn_80194624(unk0);
    }
    T& fn_8012A388_inline(unsigned long i) const { return unk0[(unk4 + i) & (unkC - 1)]; }
    unsigned long fn_8012A388_inline2() const { return unk8; }  // its count
    T& fn_8012A388_inline3() const { return unk0[(unk4 + unk8 - 1) & (unkC - 1)]; }  // the last one
    void fn_8012A388_inline4() { unk8--; }  // drops the last one
    T& fn_8012A388_inline5() const { return unk0[unk4]; }  // the first one
    // Makes room for n, keeping the order; 0 if it can't
    int fn_8012A388_inline6(unsigned long n)
    {
        if (n <= unkC) {
            return 1;
        }
        {
            unsigned long size = fn_801944E0(unk8);
            T* q = (T*)unk10->allocate(size * sizeof(T));
            if (!q) {
                return 0;
            }
            unsigned long end = unk4 + unk8;
            if (end <= unkC) {
                std::uninitialized_copy(unk0 + unk4, unk0 + end, q);
            } else {
                std::uninitialized_copy(unk0 + unk4, unk0 + unkC, q);
                std::uninitialized_copy(unk0, unk0 + (unk4 + unk8 - unkC), q + (unkC - unk4));
            }
            for (unsigned long i = 0; i < unk8; i++) {
                fn_8012A388_inline(i).~T();
            }
            unk10->fn_80194624(unk0);
            unk0 = q;
            unkC = size;
            unk4 = 0;
        }
        return 1;
    }
    // Adds one at the front, dropping the last one if there's no room
    void fn_8012A388_inline7(const T& v)
    {
        if (!fn_8012A388_inline6(unk8 + 1)) {
            if (!unk8) {
                return;
            }
            unk8--;
        }
        unk4 = (unk4 - 1) & (unkC - 1);
        new (&unk0[unk4]) T(v);
        unk8++;
    }
    T* unk0;
    unsigned long unk4;  // first
    unsigned long unk8;  // count
    unsigned long unkC;  // size
    Class_80194548* unk10;
};

static std::vector<unsigned short> lbl_8035AE5C;  // the strip's indices
static std::vector<Struct_8012B9B8> lbl_8035AE6C;  // its vertices
static Class_80183234 lbl_803C0140("show polytrails", 1, 0, 2, 0);
static Class_80183234 lbl_803C0144("max polytrail subdivision", 2, 0, 4, 0);
static Class_80183234 lbl_803C0148("max polytrail length", 100, 0, 2000, 0);

class Class_80129D5C : public Class_8014A6C8 {
public:
    Class_80129D5C();
    virtual ~Class_80129D5C();
    virtual void fn_801916B8();
    virtual void fn_80133920(int what, const void* arg);  // draws it

    void fn_8012A224();  // trims it
    void fn_8012A388(const Vec& a, const Vec& b, float t);  // adds a point
    void fn_8012B4C8();  // adds this frame's points
    void fn_8012B8D0(const Class_80107BB0_Vec4& cells);
    void fn_8012D294(float w) { unk1FC = w * 0.5f; }
    void fn_8012D2A8(float l) { unk200 = l; }
    void fn_8012D2B0(float t) { unk204 = t; }
    void fn_8012D2B8(const Vec& c) { unk208 = c; }
    void fn_8012D2D8(const Vec& c) { unk214 = c; }
    void fn_8012D2F8(float d) { unk220 = d; }
    void fn_8012D300(unsigned char n) { unk239 = n; }
    void fn_8012D308(unsigned char b) { unk23A = b; }
    void fn_8012D310(const void* shader);
    void fn_8012D338(const Mat& m);
    void fn_8012D368(const Mat& m);
    void fn_8012D3FC(int axis);
    void fn_8012D414();  // its bounds

    Mat unk128;  // its matrix
    Mat unk168;  // its inverse
    Mat unk1A8;
    Class_8012A388_Ring<Struct_8012A388> unk1E8;
    float unk1FC;  // half width
    float unk200;  // the longest it gets
    float unk204;  // the oldest a point gets
    Vec unk208;  // color at the start
    Vec unk214;  // color at the end
    float unk220;  // the shortest step
    char unk224[0x4];
    Class_80107BB0_Vec4 unk228;  // the cells it is in
    char unk234[0x4];
    unsigned char unk238;  // what the texture runs along: 6 length, 7 time
    unsigned char unk239;  // subdivisions
    unsigned char unk23A;  // faces the camera
    unsigned long unk23C;  // the frame time starts at
    Class_801049C8 unk240;
};

// Runs the task next frame
static inline void fn_801916B8_inline(Class_80191558* task)
{
    task->unkC = task->fn_80191558_inline5()->unk0 + 1;
    task->fn_80191558_inline4(&task->fn_80191558_inline5()->unk31C[task->unkC & 63]);
}

Class_80129D5C::Class_80129D5C()
    : unk128(lbl_8038AE7C), unk168(lbl_8038AE7C), unk1A8(lbl_8038AE7C),
      unk1E8(lbl_803C020C->unkBC ? (Class_80194548*)lbl_803C020C->unkBC : 0), unk1FC(0.5f), unk200(0.0f), unk204(1.0f),
      unk208(1.0f, 1.0f, 1.0f), unk214(1.0f, 1.0f, 1.0f), unk220(0.001f), unk238(6), unk239(0), unk23A(0), unk23C(0)
{
    // NON-MATCHING: 72 of 211 instructions differ, starting before the call to __14Class_801049C8.
    fn_801916B8_inline(this);
    Class_80133938::unk78_r = 4;
    if (lbl_8035AE5C.empty()) {
        lbl_8035AE5C.resize(0xF0);
        for (int i = 0; i < 0xF0; i++) {
            lbl_8035AE5C[i] = i;
        }
        lbl_8035AE6C.resize(0xF0);
    }
}

Class_80129D5C::~Class_80129D5C()
{
    // NON-MATCHING: 10 of 95 instructions differ (ours has 1 fewer), starting before the call to
    // Class_800FB764::fn_800FB868.
    Struct_80142760_Renderer* r = lbl_803C020C->renderer;
    for (const Struct_800FB90C* p = unk228.unk0; p != unk228.unk8; p++) {
        Struct_800FB90C c = *p;
        ((Class_800FB764*)r->unk60)->fn_800FB868(this, &c);
    }
}

void Class_80129D5C::fn_8012A224()
{
    // NON-MATCHING: 36 of 89 instructions differ (ours has 1 fewer).
    if (unk200 > 0.0f && unk1E8.fn_8012A388_inline2() &&
        unk1E8.fn_8012A388_inline3().unk18 - unk1E8.fn_8012A388_inline5().unk18 > unk200) {
        do {
            unk1E8.unk8--;
        } while (unk1E8.fn_8012A388_inline3().unk18 - unk1E8.fn_8012A388_inline5().unk18 > unk200);
    }
    if (unk204 > 0.0f) {
        float now = (float)(fn_80191558_inline5()->unk0 - unk23C) * (float)(fn_80191558_inline5()->unk18);
        float oldest = now - unk204;
        while (unk1E8.fn_8012A388_inline2() && unk1E8.fn_8012A388_inline3().unk1C < oldest) {
            unk1E8.fn_8012A388_inline4();
        }
    }
}

// The distance between two points
static inline float fn_8012A388_inline(const Vec& a, const Vec& b)
{
    float x = a.unk0 - b.unk0;
    float y = a.unk4 - b.unk4;
    float z = a.unk8 - b.unk8;
    return fn_80194800_inline6(x * x + y * y + z * z);
}

void Class_80129D5C::fn_8012A388(const Vec& a, const Vec& b, float t)
{
    // NON-MATCHING: 13 of 289 instructions differ, starting before the call to fn_801944E0.
    Struct_8012A388 p;
    p.unk0[0] = a;
    p.unk0[1] = b;
    p.unk1C = t;
    p.unk18 = 0.0f;
    if (unk1E8.fn_8012A388_inline2()) {
        const Struct_8012A388& f = unk1E8.fn_8012A388_inline5();
        float d = (fn_8012A388_inline(p.unk0[0], f.unk0[0]) + fn_8012A388_inline(p.unk0[1], f.unk0[1])) * 0.5f;
        if (d < unk220) {
            return;
        }
        p.unk18 = f.unk18 - d;
    }
    if (unk1E8.fn_8012A388_inline2() > 119) {
        unk1E8.fn_8012A388_inline4();
    }
    unk1E8.fn_8012A388_inline7(p);
}

// This file's vector arithmetic (jackmain/vecops.h has the game's copies)
static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline float fn_8012A80C_inline(const Vec& a, const Vec& b)
{
    return a.unk8 * b.unk8 + a.unk0 * b.unk0 + a.unk4 * b.unk4;
}

static inline Vec fn_8012A80C_inline2(const Vec& a, const Vec& b)
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline Vec fn_8012A80C_inline3(const Vec& v)  // normalized
{
    float l = fn_8012A80C_inline(v, v);
    if (0.0f == l) {
        return v;
    }
    float k = fn_80194800_inline(l);
    return Vec(v.unk0 * k, v.unk4 * k, v.unk8 * k);
}

static inline Vec fn_8012A80C_inline4(const Vec& a, const Vec& b, float t)  // from a to b
{
    return a + (b - a) * t;
}

static inline Vec fn_8012A80C_inline5(const Vec& v, const Vec& n)  // v without its part along n
{
    float k = fn_8012A80C_inline(v, n) / fn_8012A80C_inline(n, n);
    return Vec(v.unk0 - n.unk0 * k, v.unk4 - n.unk4 * k, v.unk8 - n.unk8 * k);
}

static inline Vec fn_8012A80C_inline6(const Vec& p, const Vec& c, const Vec& n)  // p - c without its part along n
{
    float k = (((p.unk4 - c.unk4) * n.unk4) + ((p.unk0 - c.unk0) * n.unk0) + (p.unk8 - c.unk8) * n.unk8) / fn_8012A80C_inline(n, n);
    return Vec(p.unk0 - c.unk0 - k * n.unk0, p.unk4 - c.unk4 - k * n.unk4, p.unk8 - c.unk8 - n.unk8 * k);
}

// The plane halfway between two points, facing from y to x
static inline void fn_8012A80C_inline7(Struct_8018D264& p, const Vec& x, const Vec& y)
{
    Vec mid = (x + y) * 0.5f;
    Vec nrm = (x - y).fn_80194800_inline3();
    p.unk0.unk0 = nrm.unk0;
    p.unk0.unk4 = nrm.unk4;
    p.unk0.unk8 = nrm.unk8;
    p.unkC = -fn_8012A80C_inline(nrm, mid);
}

static inline Vec fn_8012A80C_inline9(const Vec& u, float len, const Vec& r)  // u * len - r
{
    return Vec(u.unk0 * len - r.unk0, u.unk4 * len - r.unk4, u.unk8 * len - r.unk8);
}

// A point between two: the ends turn around the axis the segments turn around
static void fn_8012A80C(float t, const Vec* a, const Vec* b, Vec* out)
{
    // NON-MATCHING: scheduling, and the second end's locals sit 0x10 lower than the original's
    Vec ea = a[1] - a[0];
    Vec eb = b[1] - b[0];
    Vec n = fn_8012A80C_inline2(ea, eb);
    if (fn_8012A80C_inline(n, n) < 0.01f) {
        out[0] = fn_8012A80C_inline4(a[0], b[0], t);
        out[1] = fn_8012A80C_inline4(a[1], b[1], t);
        return;
    }
    // the segments' ends in the plane through the origin across n
    Vec pa[2];
    Vec pb[2];
    pa[0] = fn_8012A80C_inline5(a[0], n);
    pa[1] = fn_8012A80C_inline5(a[1], n);
    pb[0] = fn_8012A80C_inline5(b[0], n);
    pb[1] = fn_8012A80C_inline5(b[1], n);
    Struct_8018D264 p0;
    fn_8012A80C_inline7(p0, pa[0], pb[0]);
    Struct_8018D264 p1;
    fn_8012A80C_inline7(p1, pa[1], pb[1]);
    Vec c;
    Vec d;
    if (!fn_8018D4F8(p0, p1, *(Class_8018D264_Vec*)&c, *(Class_8018D264_Vec*)&d)) {
        // moves the second ends sideways and tries again, with the same planes
        pb[1] += fn_8012A80C_inline2(n, pb[1] - pb[0]);
        pa[1] += fn_8012A80C_inline2(n, pa[1] - pa[0]);
        if (!fn_8018D4F8(p0, p1, *(Class_8018D264_Vec*)&c, *(Class_8018D264_Vec*)&d)) {
            out[0] = fn_8012A80C_inline4(a[0], b[0], t);
            out[1] = fn_8012A80C_inline4(a[1], b[1], t);
            return;
        }
    }
    Vec ra0 = fn_8012A80C_inline6(a[0], c, n);
    Vec rb0 = fn_8012A80C_inline6(b[0], c, n);
    Vec r0 = fn_8012A80C_inline4(ra0, rb0, t);
    Vec s0 = fn_8012A80C_inline9(r0.fn_80194800_inline3(), fn_80194800_inline6(fn_8012A80C_inline(ra0, ra0)), r0);
    const Vec lin0 = fn_8012A80C_inline4(a[0], b[0], t);
    out[0] = lin0 + s0;
    Vec ra1 = fn_8012A80C_inline6(a[1], c, n);
    Vec rb1 = fn_8012A80C_inline6(b[1], c, n);
    Vec r1 = fn_8012A80C_inline4(ra1, rb1, t);
    Vec s1 = fn_8012A80C_inline9(r1.fn_80194800_inline3(), fn_80194800_inline6(fn_8012A80C_inline(ra1, ra1)), r1);
    Vec lin1 = fn_8012A80C_inline4(a[1], b[1], t);
    out[1] = lin1 + s1;
}

// A point transformed by m
static inline Vec fn_8012B4C8_inline(const Mat& m, const Vec& v)
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

// n, at most hi and at least 0
static inline int fn_8012B4C8_inline2(int n, int hi)
{
    int r;
    if (n > 0) {
        r = hi;
        if (r > n) {
            r = n;
        }
    } else {
        r = 0;
    }
    return r;
}

void Class_80129D5C::fn_8012B4C8()
{
    // NON-MATCHING: 29 of 258 instructions differ (ours has 2 fewer), starting before the call to
    // fn_8012A80C.
    Vec cur[2] = {fn_8012B4C8_inline(unk1A8, Vec(0.0f, 0.0f, -unk1FC)), fn_8012B4C8_inline(unk1A8, Vec(0.0f, 0.0f, unk1FC))};
    float now = (float)(fn_80191558_inline5()->unk0 - unk23C) * fn_80191558_inline5()->unk18;
    Class_80039DD0 box(*(Class_80039DD0*)this);
    int n = (int)floor(unk239 * fn_80191558_inline5()->unk18 * 60.0f + 0.5);
    n = fn_8012B4C8_inline2(n, unk239);
    if (unk1E8.fn_8012A388_inline2() && n > 0) {
        float t0 = unk1E8.fn_8012A388_inline5().unk1C;
        Vec last[2] = {unk1E8.fn_8012A388_inline5().unk0[0], unk1E8.fn_8012A388_inline5().unk0[1]};
        Vec p[2];
        for (int i = 0; n > i;) {
            i++;
            float t = (float)i / ((float)n + 1.0f);
            fn_8012A80C(t, last, cur, p);
            fn_8012A388(p[0], p[1], t * (now - t0) + t0);
            box.fn_8017EA60(fn_8012B4C8_inline(unk128, p[0]));
            box.fn_8017EA60(fn_8012B4C8_inline(unk128, p[1]));
        }
    }
    fn_8012A388(cur[0], cur[1], now);
    box.fn_8017EA60(fn_8012B4C8_inline(unk128, cur[0]));
    box.fn_8017EA60(fn_8012B4C8_inline(unk128, cur[1]));
    ((Class_8017DEF8*)this)->fn_8017DEF8(box);
}

void Class_80129D5C::fn_8012B8D0(const Class_80107BB0_Vec4& cells)
{
    Struct_80142760_Renderer* r = lbl_803C020C->renderer;
    const Struct_800FB90C* p;
    Struct_800FB90C c;
    for (p = unk228.unk0; p != unk228.fn_80107BB0_inline5(); p++) {
        c = *p;
        ((Class_800FB764*)r->unk60)->fn_800FB868(this, &c);
    }
    unk228 = cells;
    for (p = unk228.unk0; p != unk228.fn_80107BB0_inline5(); p++) {
        c = *p;
        ((Class_800FB764*)r->unk60)->fn_800FB7C0(this, &c);
    }
}

// A color component
static inline unsigned long fn_8012B9B8_inline(float c)
{
    int i = (int)floor(c * 256.0f);
    int r;
    if (i > 0) {
        r = 0xFF;  // compared from a register in the original
        if (r > i) {
            r = i;
        }
    } else {
        r = 0;
    }
    return r;
}

// A color as a vector and an alpha
static inline Vec4 Vec4Of(const Vec& c, float a)
{
    return Vec4(c.unk0, c.unk4, c.unk8, a);
}

// Packs a color into RGBA8
static inline unsigned long fn_80133920_inline(const Vec4& c)
{
    return fn_8012B9B8_inline(c.unk0) << 24 | fn_8012B9B8_inline(c.unk4) << 16 | fn_8012B9B8_inline(c.unk8) << 8 |
           fn_8012B9B8_inline(c.unkC);
}


// Whether a shader's description moves
static inline int fn_80133920_inline2(const Class_801049C8& s)
{
    return s.unk100 && *s.unk100;
}

void Class_80129D5C::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: 322 of 536 instructions differ (ours has 5 fewer), starting before the call to
    // Class_80129D5C::fn_8012A224.
    fn_8012A224();
    if (!lbl_803C0140.fn_80183234_inline()) {
        lbl_8035AE6C.resize(0);
        lbl_8035AE5C.resize(0);
        return;
    }
    unsigned long count = unk1E8.fn_8012A388_inline2();
    if (count <= 1) {
        return;
    }
    int axis = unk238;
    float s0 = ((float*)&unk1E8.fn_8012A388_inline5())[axis];
    float k = ((float*)&unk1E8.fn_8012A388_inline3())[axis] - s0;
    if (k != 0.0f) {
        k = 1.0f / k;
    } else {
        k = 1.0f;
    }
    unsigned int last = count - 1;
    int j = (count << 1) - 2;
    for (int i = last; i >= 0; i--, j -= 2) {
        const Struct_8012A388& p = unk1E8.fn_8012A388_inline(i);
        float u = (((const float*)&p)[axis] - s0) * k;
        unsigned long rgba;
        {
            Vec col = unk208 + (unk214 - unk208) * u;
            rgba = fn_80133920_inline(Vec4(col, 1.0f));
        }
        int ni = i + 1;
        if (ni > last) {
            ni = last;
        }
        int pi = i - 1;
        if (pi < 0) {
            pi = 0;
        }
        const Struct_8012A388& next = unk1E8.fn_8012A388_inline(ni);
        const Struct_8012A388& prev = unk1E8.fn_8012A388_inline(pi);
        Vec a = next.unk0[0] + next.unk0[1];
        Vec b = prev.unk0[0] + prev.unk0[1];
        Vec along = a - b;
        Vec across = p.unk0[1] - p.unk0[0];
        Struct_8012B9B8* v = &lbl_8035AE6C[j];
        if (unk23A) {
            Vec mid = (p.unk0[0] + p.unk0[1]) * 0.5f;
            Vec eye = mid - lbl_8037F094;
            float half = fn_80194800_inline6(across.fn_80194800_inline2()) * 0.5f;
            across = fn_8012A80C_inline2(eye, along);
            float l = across.fn_80194800_inline2();
            if (l != 0.0f) {
                across *= half * fn_80194800_inline(l);
            }
            v[0].unk0 = mid - across;
            v[1].unk0 = mid + across;
        } else {
            v[0].unk0 = p.unk0[0];
            v[1].unk0 = p.unk0[1];
        }
        Vec nrm = fn_8012A80C_inline2(across, along);
        float nl = nrm.fn_80194800_inline2();
        if (nl != 0.0f) {
            nrm *= fn_80194800_inline(nl);
        }
        v[0].unkC = nrm;
        v[0].unk18 = rgba;
        v[0].unk1C = u;
        v[0].unk20 = 0.0f;
        v[0].unk24 = u;
        v[0].unk28 = 0.0f;
        v[1].unkC = nrm;
        v[1].unk18 = rgba;
        v[1].unk1C = u;
        v[1].unk20 = 1.0f;
        v[1].unk24 = u;
        v[1].unk28 = 1.0f;
    }
    fn_8016A9DC(unk128, 0);
    Struct_80137210 d;
    d.unk0 = 4;
    d.unk8 = count * 2;
    d.unkC = 0;
    d.unk2 = 5;
    d.unk10 = &lbl_8035AE5C[0];
    d.unk14 = &lbl_8035AE6C[0];
    d.unk4 = count * 2;
    if (fn_80133920_inline2(unk240)) {
        unk240.unk10C = 0;
    }
    unk240.fn_80103ECC(&d, fn_80133748());
}

void Class_80129D5C::fn_8012D310(const void* shader)
{
    unk240.fn_801041B8(shader, this);
}

void Class_80129D5C::fn_8012D338(const Mat& m)
{
    PSMTX44Concat(m.unk0, unk168.unk0, unk1A8.unk0);
}

void Class_80129D5C::fn_8012D368(const Mat& m)
{
    // The matrix and its inverse through one pointer (the original addresses the inverse from it)
    Mat* v = &unk128;
    v[0] = m;
    fn_8018F144(v[0], v[1]);
}

void Class_80129D5C::fn_8012D3FC(int axis)
{
    switch (axis) {
    case 6:
    case 7:
        unk238 = axis;
        break;
    }
}

void Class_80129D5C::fn_8012D414()
{
    Class_80039DD0 box;
    int n = unk1E8.fn_8012A388_inline2();
    for (int i = 0; i < n; i++) {
        box.fn_8017EA60(unk1E8.fn_8012A388_inline(i).unk0[0]);
        box.fn_8017EA60(unk1E8.fn_8012A388_inline(i).unk0[1]);
    }
    box.fn_8017EBC0(unk128, box);
    ((Class_8017DEF8*)this)->fn_8017DEF8(box);
}

void Class_80129D5C::fn_801916B8()
{
    fn_801916B8_inline(this);
    fn_8012A224();
    fn_8012D414();
    if (unk1E8.fn_8012A388_inline2()) {
        float s = unk1E8.fn_8012A388_inline5().unk18;
        int n = unk1E8.fn_8012A388_inline2();
        for (int i = 0; i < n; i++) {
            unk1E8.fn_8012A388_inline(i).unk18 -= s;
        }
    }
    unsigned long f = fn_80191558_inline5()->unk0;
    if (f - unk23C > 0xF00) {
        float t = (float)(f - unk23C) * (1.0f / 60.0f);
        int n = unk1E8.fn_8012A388_inline2();
        for (int i = 0; i < n; i++) {
            unk1E8.fn_8012A388_inline(i).unk1C -= t;
        }
        unk23C = f;
    }
}

#include "elem/unk_static48.h"
