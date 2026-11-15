#line 2 "c:/ad/jack/src/elem/mud/unk_80129D5C.cpp"
// Poly trails: a ribbon between two points that move (a sword's edge), kept as a ring of point
// pairs that are trimmed by length and age, subdivided between frames, and drawn as a strip that
// can face the camera. All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <string.h>
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"
#include "elem/mud/unk_801362A4.h"
#include "elem/mud/sim.h"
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
int fn_8018D4F8(const Struct_8018D264& a, const Struct_8018D264& b, Vec& p, Vec& d);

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

// A simulated object that is drawn (elem/unk_8014928C.cpp)
class Class_8014A768 : public Class_80149CAC, public Class_80133938 {
public:
    virtual ~Class_8014A768();
    virtual void fn_8014A2CC(Struct_80132914_Zone* old, Struct_80132914_Zone* cell);
    virtual const Class_80039DD0* fn_v19();
};

// A point of the trail: both ends
struct Struct_8012A388 {
    Vec unk0;
    Vec unkC;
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
        unsigned long i;
        for (i = 0; unk8 > i; i++) {
        }
        unk10->fn_80194624(unk0);
    }
    T& fn_8012A388_inline(unsigned long i) const { return unk0[(unk4 + i) & (unkC - 1)]; }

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

class Class_80129D5C : public Class_8014A768 {
public:
    Class_80129D5C();
    virtual ~Class_80129D5C();
    virtual void fn_801916B8();
    virtual void fn_80133920(int what, const void* arg);  // draws it

    void fn_8012A224();  // trims it
    void fn_8012A388(const Vec& a, const Vec& b, float t);  // adds a point
    void fn_8012B4C8();  // adds this frame's points
    void fn_8012B8D0(const Class_80107BB0_Vec<unsigned short, 4>& cells);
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
    Class_80107BB0_Vec<unsigned short, 4> unk228;  // the cells it is in
    char unk234[0x4];
    unsigned char unk238;  // what the texture runs along: 6 length, 7 time
    unsigned char unk239;  // subdivisions
    unsigned char unk23A;  // faces the camera
    unsigned long unk23C;  // the frame time starts at
    Class_801049C8 unk240;
};

Class_80129D5C::Class_80129D5C() : unk1E8(lbl_803C020C->unkBC ? (Class_80194548*)lbl_803C020C->unkBC : 0)
{
    // NON-MATCHING: first draft
    unk23C = 0;
    unk128 = lbl_8038AE7C;
    unk168 = lbl_8038AE7C;
    unk1A8 = lbl_8038AE7C;
    unk1FC = 0.5f;
    unk200 = 50.0f;
    unk208.unk0 = 0.0f;
    unk208.unk8 = 0.0f;
    unk208.unk4 = 0.0f;
    unk214.unk0 = 0.0f;
    unk214.unk8 = 0.0f;
    unk214.unk4 = 0.0f;
    unk204 = 0.0f;
    unk220 = 0.1f;
    unk238 = 6;
    unk239 = 0;
    unk23A = 0;
    fn_80191558_inline2(this);
    Class_80133938::unk78_r = 4;
    if (lbl_8035AE5C.empty()) {
        lbl_8035AE5C.insert(lbl_8035AE5C.end(), 0xF0, 0);
        for (int i = 0; i < 0xF0; i++) {
            lbl_8035AE5C[i] = i;
        }
        lbl_8035AE6C.resize(0xF0);
    }
}

Class_80129D5C::~Class_80129D5C()
{
    // NON-MATCHING: first draft
    void* graph = ((Struct_80142760_Renderer*)lbl_803C020C->renderer)->unk60;
    for (const unsigned short* p = unk228.unk0; p != unk228.unk8; p++) {
        unsigned short c = *p;
        fn_800FB868(graph, this, &c);
    }
}

void Class_80129D5C::fn_8012A224()
{
    // NON-MATCHING: first draft
    if (unk200 > 0.0f && unk1E8.unk8 &&
        unk1E8.fn_8012A388_inline(unk1E8.unk8 - 1).unk18 - unk1E8.fn_8012A388_inline(0).unk18 > unk200) {
        do {
            unk1E8.unk8--;
        } while (unk200 < unk1E8.fn_8012A388_inline(unk1E8.unk8 - 1).unk18 - unk1E8.fn_8012A388_inline(0).unk18);
    }
    if (unk204 > 0.0f) {
        float now = (float)(fn_80191558_inline5()->unk0 - unk23C) * (float)(fn_80191558_inline5()->unk18);
        while (unk1E8.unk8 && unk1E8.fn_8012A388_inline(unk1E8.unk8 - 1).unk1C < now - unk204) {
            unk1E8.unk8--;
        }
    }
}

// The distance between two points
static inline float fn_8012A388_inline(const Vec& a, const Vec& b)
{
    float z = a.unk8 - b.unk8;
    const float x = a.unk0 - b.unk0;
    float y = a.unk4 - b.unk4;
    return sqrtf(z * z + x * x + y * y);
}

void Class_80129D5C::fn_8012A388(const Vec& a, const Vec& b, float t)
{
    // NON-MATCHING: first draft
    Struct_8012A388 p;
    p.unkC = b;
    p.unk1C = t;
    p.unk18 = 0.0f;
    p.unk0 = a;
    if (unk1E8.unk8) {
        const Struct_8012A388& f = unk1E8.fn_8012A388_inline(0);
        float d = (fn_8012A388_inline(a, f.unk0) + fn_8012A388_inline(b, f.unkC)) * 0.5f;
        if (d < unk220) {
            return;
        }
        p.unk18 = f.unk18 - d;
    }
    if (unk1E8.unk8 >= 120) {
        unk1E8.unk8--;
    }
    int ok = 1;
    if (unk1E8.unk8 + 1 > unk1E8.unkC) {
        unsigned long n = fn_801944E0(unk1E8.unk8 + 1);
        Struct_8012A388* q = (Struct_8012A388*)unk1E8.unk10->allocate(n * sizeof(Struct_8012A388));
        if (!q) {
            ok = 0;
        } else {
            int count = unk1E8.unk8;
            for (unsigned long i = 0; i < count; i++) {
                new (&q[i]) Struct_8012A388(unk1E8.fn_8012A388_inline(i));
            }
            unk1E8.unk10->fn_80194624(unk1E8.unk0);
            unk1E8.unk0 = q;
            unk1E8.unkC = n;
            unk1E8.unk4 = 0;
        }
    }
    if (!ok) {
        if (!unk1E8.unk8) {
            return;
        }
        unk1E8.unk8--;
    }
    unk1E8.unk4 = (unk1E8.unk4 - 1) & (unk1E8.unkC - 1);
    new (&unk1E8.unk0[unk1E8.unk4]) Struct_8012A388(p);
    unk1E8.unk8++;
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
    float k = 1.0f / sqrtf(l);
    return Vec(v.unk0 * k, v.unk4 * k, v.unk8 * k);
}

static inline Vec fn_8012A80C_inline4(const Vec& a, const Vec& b, float t)
{
    return Vec(a.unk0 + (b.unk0 - a.unk0) * t, a.unk4 + (b.unk4 - a.unk4) * t, a.unk8 + (b.unk8 - a.unk8) * t);
}

// A point between two: the ends turn around the axis the segments turn around
static void fn_8012A80C(float t, const Struct_8012A388& a, const Struct_8012A388& b, Struct_8012A388& out)
{
    // NON-MATCHING: first draft
    Vec ea(a.unkC.unk0 - a.unk0.unk0, a.unkC.unk4 - a.unk0.unk4, a.unkC.unk8 - a.unk0.unk8);
    Vec eb(b.unkC.unk0 - b.unk0.unk0, b.unkC.unk4 - b.unk0.unk4, b.unkC.unk8 - b.unk0.unk8);
    Vec n = fn_8012A80C_inline2(ea, eb);
    float nn = fn_8012A80C_inline(n, n);
    if (nn < 1e-6f) {
        out.unk0 = fn_8012A80C_inline4(Vec(a.unk0), b.unk0, t);
        out.unkC = fn_8012A80C_inline4(a.unkC, b.unkC, t);
        return;
    }
    // the planes halfway between the segments' starts and ends
    Struct_8018D264 p1;
    Struct_8018D264 p0;
    Vec pa0(a.unk0.unk0 - n.unk0 * fn_8012A80C_inline(a.unk0, n) / nn, a.unk0.unk4 - n.unk4 * fn_8012A80C_inline(a.unk0, n) / nn,
            a.unk0.unk8 - n.unk8 * fn_8012A80C_inline(a.unk0, n) / nn);
    Vec pb0(b.unk0.unk0 - n.unk0 * fn_8012A80C_inline(b.unk0, n) / nn, b.unk0.unk4 - n.unk4 * fn_8012A80C_inline(b.unk0, n) / nn,
            b.unk0.unk8 - n.unk8 * fn_8012A80C_inline(b.unk0, n) / nn);
    Vec pa1(a.unkC.unk0 - n.unk0 * fn_8012A80C_inline(a.unkC, n) / nn, a.unkC.unk4 - n.unk4 * fn_8012A80C_inline(a.unkC, n) / nn,
            a.unkC.unk8 - n.unk8 * fn_8012A80C_inline(a.unkC, n) / nn);
    Vec pb1(b.unkC.unk0 - n.unk0 * fn_8012A80C_inline(b.unkC, n) / nn, b.unkC.unk4 - n.unk4 * fn_8012A80C_inline(b.unkC, n) / nn,
            b.unkC.unk8 - n.unk8 * fn_8012A80C_inline(b.unkC, n) / nn);
    p0.unk0 = fn_8012A80C_inline3(Vec(pa0.unk0 - pb0.unk0, pa0.unk4 - pb0.unk4, pa0.unk8 - pb0.unk8));
    p0.unkC = -fn_8012A80C_inline(p0.unk0, Vec((pa0.unk0 + pb0.unk0) * 0.5f, (pa0.unk4 + pb0.unk4) * 0.5f,
                                               (pa0.unk8 + pb0.unk8) * 0.5f));
    p1.unk0 = fn_8012A80C_inline3(Vec(pa1.unk0 - pb1.unk0, pa1.unk4 - pb1.unk4, pa1.unk8 - pb1.unk8));
    p1.unkC = -fn_8012A80C_inline(p1.unk0, Vec((pa1.unk0 + pb1.unk0) * 0.5f, (pa1.unk4 + pb1.unk4) * 0.5f,
                                               (pa1.unk8 + pb1.unk8) * 0.5f));
    Vec c;
    Vec d;
    if (!fn_8018D4F8(p0, p1, c, d)) {
        out.unk0 = fn_8012A80C_inline4(a.unk0, b.unk0, t);
        out.unkC = fn_8012A80C_inline4(a.unkC, b.unkC, t);
        return;
    }
    // each end turns around the center c
    const Vec* ends[2][2] = {{&a.unk0, &b.unk0}, {&a.unkC, &b.unkC}};
    Vec* outs[2] = {&out.unk0, &out.unkC};
    for (unsigned int e = 0; e < 2; e++) {
        const Vec& x = *ends[e][0];
        const Vec& y = *(*(ends + e))[1];
        float kx = fn_8012A80C_inline(Vec(x.unk0 - c.unk0, x.unk4 - c.unk4, x.unk8 - c.unk8), n) / nn;
        float ky = fn_8012A80C_inline(Vec(y.unk0 - c.unk0, y.unk4 - c.unk4, y.unk8 - c.unk8), n) / nn;
        Vec rx(x.unk0 - c.unk0 - n.unk0 * kx, x.unk4 - c.unk4 - n.unk4 * kx, x.unk8 - c.unk8 - n.unk8 * kx);
        Vec ry(y.unk0 - c.unk0 - n.unk0 * ky, y.unk4 - c.unk4 - n.unk4 * ky, y.unk8 - c.unk8 - n.unk8 * ky);
        Vec r = fn_8012A80C_inline4(rx, ry, t);
        Vec u = fn_8012A80C_inline3(r);
        float len = sqrtf(fn_8012A80C_inline(rx, rx));
        Vec lin = fn_8012A80C_inline4(x, y, t);
        *outs[e] = Vec(lin.unk0 + (u.unk0 * len - r.unk0), lin.unk4 + (u.unk4 * len - r.unk4),
                       lin.unk8 + (u.unk8 * len - r.unk8));
    }
}

void Class_80129D5C::fn_8012B4C8()
{
    // NON-MATCHING: first draft
    Struct_8012A388 cur;
    fn_80195C18(unk1A8, Vec(0.0f, 0.0f, -unk1FC), cur.unk0);
    fn_80195C18(unk1A8, Vec(0.0f, 0.0f, unk1FC), cur.unkC);
    Class_80039DD0 box(*(Class_80039DD0*)this);
    Class_80192DE8* m = fn_80191558_inline5();
    float now = (float)(m->unk0 - unk23C) * m->unk18;
    int n = (int)floor(unk239 * m->unk18 * 60.0f + 0.5);
    if (n >= 1) {
        if (n > unk239) {
        n = unk239;
    }
    } else {
        n = 0;
    }
    if (unk1E8.unk8 && n > 0) {
        Struct_8012A388 last = unk1E8.fn_8012A388_inline(0);
        float t0 = last.unk1C;
        for (unsigned int i = 1; i <= n; i++) {
            float t = (float)i / ((float)n + 1.0f);
            Struct_8012A388 p;
            fn_8012A80C(t, last, cur, p);
            fn_8012A388(p.unk0, p.unkC, t * (now - t0) + t0);
            Vec w;
            fn_80195C18(unk128, p.unk0, w);
            box.fn_8017EA60(w);
            fn_80195C18(unk128, p.unkC, w);
            box.fn_8017EA60(w);
        }
    }
    fn_8012A388(cur.unk0, cur.unkC, now);
    Vec w;
    fn_80195C18(unk128, Vec(cur.unk0), w);
    box.fn_8017EA60(w);
    fn_80195C18(unk128, cur.unkC, w);
    box.fn_8017EA60(w);
    ((Class_8017DEF8*)this)->fn_8017DEF8(box);
}

void Class_80129D5C::fn_8012B8D0(const Class_80107BB0_Vec<unsigned short, 4>& cells)
{
    // NON-MATCHING: first draft
    void* graph = ((Struct_80142760_Renderer*)lbl_803C020C->renderer)->unk60;
    const unsigned short* p;
    for (p = unk228.unk0; p != unk228.unk8; p++) {
        unsigned short c = *p;
        fn_800FB868(graph, this, &c);
    }
    unk228 = cells;
    for (p = unk228.unk0; p != unk228.unk8; p++) {
        unsigned short c = *p;
        fn_800FB7C0(graph, this, &c);
    }
}

// A color component
static inline unsigned long fn_8012B9B8_inline(float c)
{
    int i = (int)floor(c * 255.0f);
    if (i < 1) {
        return 0;
    }
    return (i < 0xFF ? i : 0xFF);
}

void Class_80129D5C::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: first draft
    fn_8012A224();
    if (!lbl_803C0140.fn_80183234_inline()) {
        lbl_8035AE6C.clear();
        lbl_8035AE5C.clear();
        return;
    }
    long count = unk1E8.unk8;
    if (count < 2) {
        return;
    }
    int axis = unk238;
    float s0 = ((float*)&unk1E8.fn_8012A388_inline(0))[axis];
    float span = ((float*)&unk1E8.fn_8012A388_inline(count - 1))[axis] - s0;
    float k = span != 0.0f ? 1.0f / span : 1.0f;
    for (int i = count - 1; i >= 0; i--) {
        const Struct_8012A388& p = unk1E8.fn_8012A388_inline(i);
        float u = (((const float*)&p)[axis] - s0) * k;
        Vec c(unk208.unk0 + (unk214.unk0 - unk208.unk0) * u, unk208.unk4 + (unk214.unk4 - unk208.unk4) * u,
              unk208.unk8 + (unk214.unk8 - unk208.unk8) * u);
        unsigned long rgba = fn_8012B9B8_inline(c.unk0) << 24 | fn_8012B9B8_inline(c.unk4) << 16 |
                             fn_8012B9B8_inline(c.unk8) << 8 | fn_8012B9B8_inline(1.0f);
        const Struct_8012A388& next = unk1E8.fn_8012A388_inline(i + 1 > count - 1 ? count - 1 : i + 1);
        const Struct_8012A388& prev = unk1E8.fn_8012A388_inline(i - 1 < 0 ? 0 : i - 1);
        Vec along(next.unk0.unk0 + next.unkC.unk0 - prev.unk0.unk0 - prev.unkC.unk0,
                  next.unk0.unk4 + next.unkC.unk4 - prev.unk0.unk4 - prev.unkC.unk4,
                  next.unk0.unk8 + next.unkC.unk8 - prev.unk0.unk8 - prev.unkC.unk8);
        Vec across(p.unkC.unk0 - p.unk0.unk0, p.unkC.unk4 - p.unk0.unk4, p.unkC.unk8 - p.unk0.unk8);
        Struct_8012B9B8* v = &lbl_8035AE6C[i * 2];
        if (unk23A) {
            Vec mid((p.unk0.unk0 + p.unkC.unk0) * 0.5f, (p.unk0.unk4 + p.unkC.unk4) * 0.5f,
                    (p.unk0.unk8 + p.unkC.unk8) * 0.5f);
            Vec eye(mid.unk0 - lbl_8037F094.unk0, mid.unk4 - lbl_8037F094.unk4, mid.unk8 - lbl_8037F094.unk8);
            across = fn_8012A80C_inline2(eye, along);
            float half = sqrtf(fn_8012A80C_inline(Vec(p.unkC.unk0 - p.unk0.unk0, p.unkC.unk4 - p.unk0.unk4,
                                                      p.unkC.unk8 - p.unk0.unk8),
                                                  Vec(p.unkC.unk0 - p.unk0.unk0, p.unkC.unk4 - p.unk0.unk4,
                                                      p.unkC.unk8 - p.unk0.unk8))) *
                         0.5f;
            float l = fn_8012A80C_inline(across, across);
            if (l != 0.0f) {
                float s = half / sqrtf(l);
                across.fn_80194800_inline4(across.unk0 * s, s * across.unk4, across.unk8 * s);
            }
            v[0].unk0 = Vec(mid.unk0 - across.unk0, mid.unk4 - across.unk4, mid.unk8 - across.unk8);
            v[1].unk0 = Vec(across.unk0 + mid.unk0, mid.unk4 + across.unk4, mid.unk8 + across.unk8);
        } else {
            v[0].unk0 = p.unk0;
            v[1].unk0 = p.unkC;
        }
        Vec nrm = fn_8012A80C_inline3(fn_8012A80C_inline2(across, along));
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
    d.unk2 = 0;
    d.unk4 = count * 2;
    d.unk8 = count * 2;
    d.unkC = 0;
    d.unk10 = &lbl_8035AE5C[0];
    d.unk14 = &lbl_8035AE6C[0];
    if (unk240.unk100 && *unk240.unk100) {
        unk240.unk10C = 0;
    }
    unk240.fn_80103ECC(&d, (Class_80133938::unk78_r & 0x1000000) != 0);
}

void Class_80129D5C::fn_801916B8()
{
    // NON-MATCHING: first draft
    fn_80191558_inline2(this);
    fn_8012A224();
    fn_8012D414();
    if (unk1E8.unk8) {
        float s = unk1E8.fn_8012A388_inline(0).unk18;
        int n = unk1E8.unk8;
        for (unsigned long i = 0; i < n; i++) {
            unk1E8.fn_8012A388_inline(i).unk18 -= s;
        }
    }
    unsigned long f = fn_80191558_inline5()->unk0;
    if (f - unk23C > 0xF00) {
        float t = (float)(f - unk23C) * (1.0f / 60.0f);
        for (unsigned long i = 0; i < unk1E8.unk8; i++) {
            unk1E8.fn_8012A388_inline(i).unk1C -= t;
        }
        unk23C = f;
    }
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
    // NON-MATCHING: first draft
    unk128 = m;
    fn_8018F144(unk128, unk168);
}

void Class_80129D5C::fn_8012D3FC(int axis)
{
    // NON-MATCHING: first draft
    if (axis > 7 || axis < 6) {
        return;
    }
    unk238 = axis;
}

void Class_80129D5C::fn_8012D414()
{
    // NON-MATCHING: first draft
    Class_80039DD0 box;
    int n = unk1E8.unk8;
    for (unsigned long i = 0; i < n; i++) {
        box.fn_8017EA60(unk1E8.fn_8012A388_inline(i).unk0);
        box.fn_8017EA60(unk1E8.fn_8012A388_inline(i).unkC);
    }
    box.fn_8017EBC0(unk128, box);
    ((Class_8017DEF8*)this)->fn_8017DEF8(box);
}

#include "elem/unk_static48.h"
