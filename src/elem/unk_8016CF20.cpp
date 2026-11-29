#line 2 "c:/ad/jack/src/elem/unk_8016CF20.cpp"
// Terrain collision: a terrain is a set of chunks of triangles (vertices in 1/256 units from the
// chunk's origin, triangles sorted along x) found through a spatial index; a swept sphere, a box
// and a vertical ray against it. All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include <stl/_algobase.h>
#include "elem/unk_80174594.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('tern', 6, 0x20);

void fn_801953FC(Mat& m, float s);
void fn_80195D10(const Mat& m, const Vec& p, Vec4& out);

// A triangle (elem/bent/unk_80187B50.cpp)
struct Struct_80187B8C {
    Vec unk0[3];
};

// A contact (elem/bent/unk_80187B50.cpp)
struct Struct_80188E88 {
    Vec unk0;     // point
    Vec unkC;     // normal
    float unk18;  // time
    float unk1C;  // depth
};

int fn_80187D50(const Vec& o, const Vec& d, const Struct_80187B8C& tri, float* t, float* uv);
int fn_80189508(float r, float tmax, const Struct_80187B8C& tri, const Vec& o, const Vec& d, Struct_80188E88* out);

// What was hit
struct Struct_8016D1B0_Surface {
    Struct_8016D1B0_Surface(unsigned long f): unk4(0.0f, 0.0f, 0.0f) {
        unk0 = f;
        unk10 = 0;}

    unsigned long unk0;  // the chunk's flags, | 0x8000 for terrain
    Vec unk4;
    int unk10;
};

struct Struct_8016D1B0 : Struct_80188E88 {
    Struct_8016D1B0_Surface unk20;
    char unk34[0xC];
};

// A table whose elements follow its offset (self-relative)
template <class T>
struct Struct_8016CF20_Table {
    int unk0;  // count
    int unk4;  // the elements, from here
    const T* fn_8016CF20_Table_inline() const { return (const T*)((const char*)&unk4 + unk4); }
};

// A chunk, 0x24 bytes
struct Struct_8016CF20_Chunk {
    char unk0[0x6];
    unsigned short unk6;  // flags
    char unk8[0x6];
    short unkE[3];  // origin
    Struct_8016CF20_Table<short> unk14;  // the vertices: three shorts each
    Struct_8016CF20_Table<unsigned char> unk1C;  // the triangles: three vertices and the first triangle that can reach
};

struct Struct_8016CF20 {
    int unk0;
    int unk4;  // the chunks (self-relative)
    int unk8;  // the spatial index (self-relative)
    Class_80039DD0 unkC;  // bounds
};

// A terrain's placement
struct Struct_8016D1B0_Xform {
    Mat unk0;   // to the world
    Mat unk40;  // from the world
};

typedef Class_80191A44_Vec<int> Class_8016CF20_Vec;

static inline const short* fn_8016CF20_inline(const Struct_8016CF20_Chunk* c, int i)  // a vertex
{
    return c->unk14.fn_8016CF20_Table_inline() + 3 * i;
}

static inline const unsigned char* fn_8016CF20_inline2(const Struct_8016CF20_Chunk* c, int i)  // a triangle
{
    return c->unk1C.fn_8016CF20_Table_inline() + 4 * i;
}

// A vertex as a vector
static inline Vec fn_8016CF20_inline7(const Struct_8016CF20_Chunk* c, int i)
{
    const short* s = fn_8016CF20_inline(c, i);
    return Vec(s[0], s[1], s[2]);
}

static inline Vec fn_8016CF20_inline3(const Mat& m, const Vec& v)
{
    Vec o;
    fn_80195C18(m, v, o);
    return o;
}

int fn_8016E998(const Struct_8016CF20_Chunk* c, int key, int lo, int hi);

static inline const float& fn_8016CF20_inline5(const Vec& v, int i) { return (&v.unk0)[i]; }
static inline const short& fn_8016CF20_inline6(const short* v, int i) { return v[i]; }

// A point's coordinate along an axis, in a chunk's units
static inline int fn_8016CF20_inline4(const Struct_8016CF20_Chunk* c, const Vec& p, int a)
{
    return (int)floor((fn_8016CF20_inline5(p, a) - fn_8016CF20_inline6(c->unkE, a)) * 256.0f);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec fn_8016E138_inline(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

// The triangles of a chunk that can overlap a box along x
static void fn_8016CF20(const Struct_8016CF20_Chunk* c, const Vec& lo, const Vec& hi, int* first, int* last)
{
    // NON-MATCHING: 34 of 88 instructions differ (ours has 2 fewer), starting before the call to
    // floor.
    int h = fn_8016CF20_inline4(c, hi, 0) + 1;
    int l = fn_8016CF20_inline4(c, lo, 0);
    int e;
    if (h >= 0x7FFF) {
        e = c->unk1C.unk0;
    } else {
        e = fn_8016E998(c, h, 0, c->unk1C.unk0);
    }
    int b;
    if (l <= -32768) {
        b = 0;
    } else {
        b = fn_8016E998(c, l, 0, e);
    }
    if (b > 0) {
        b = fn_8016CF20_inline2(c, b)[-1];
    }
    if (first) {
        *first = b;
    }
    if (last) {
        *last = e;
    }
}

// The chunks that overlap a box
void fn_8016D080(const Struct_8016CF20* t, const Class_80039DD0& b, Class_8016CF20_Vec& out)
{
    // NON-MATCHING: ours has an extra `lfs f1, 0x4(r29)`; the original has an extra `lfs f1,
    // 0x4(r29)` near the call to floor.
    Class_8017E668 q;
    const Vec& lo = b.unk0;
    const Vec& hi = b.unkC;
    q.unk0[0] = (int)floor(lo.unk0);
    q.unk0[1] = (int)floor(lo.unk4);
    q.unk0[2] = (int)floor(lo.unk8);
    q.unk0[3] = 0;
    q.unk8[0] = (int)floor(hi.unk0) + 1;
    q.unk8[1] = (int)floor(hi.unk4) + 1;
    q.unk8[2] = (int)floor(hi.unk8) + 1;
    q.unk8[3] = 0;
    const int* r = &t->unk8;
    fn_80174C70((const Struct_80174594*)((const char*)r + *r), q, out);
    int n = out.unkC;
    for (int i = 0; i < n; i++) {
        int* p = out.fn_80191A44_inline2() + i;
        *p = (int)((const char*)&t->unk4 + t->unk4 + *p * 0x24);
    }
}

static inline float fn_8016D1B0_inline(float a, float b) { return a <= b ? a : b; }  // the smaller
static inline float fn_8016D1B0_inline2(float a, float b) { return a >= b ? a : b; }  // the larger

// A sphere moving from one point to another
int fn_8016D1B0(const Struct_8016CF20* t, float r, const Vec& from, const Vec& to, const Struct_8016D1B0_Xform* xf,
                Struct_8016D1B0* out, unsigned long mask)
{
    // NON-MATCHING: an if/else is laid out the other way round; 101 of 507 instructions differ
    // (ours has 2 more), starting before the call to __14Class_80191A44Ul.
    if (from == to) {
        return 0;
    }
    Class_8016CF20_Vec v(0);
    Class_80039DD0 lb;
    Class_80039DD0 b;
    Vec lo(fn_8016D1B0_inline(from.unk0, to.unk0) - r, fn_8016D1B0_inline(from.unk4, to.unk4) - r, fn_8016D1B0_inline(from.unk8, to.unk8) - r);
    Vec hi(fn_8016D1B0_inline2(from.unk0, to.unk0) + r, fn_8016D1B0_inline2(from.unk4, to.unk4) + r,
           fn_8016D1B0_inline2(from.unk8, to.unk8) + r);
    b.unk0 = lo;
    b.unkC = hi;
    b.fn_8017EBC0(xf->unk40, lb);
    fn_8016D080(t, lb, v);
    if (v.unkC) {
        const Struct_8016CF20_Chunk* best = 0;
        Vec d(to.unk0 - from.unk0, to.unk4 - from.unk4, to.unk8 - from.unk8);
        float tmax = 1.0f;
        int* p = v.fn_80191A44_inline2();
        while (p != v.fn_80191A44_inline2() + v.unkC) {
            const Struct_8016CF20_Chunk* c = (const Struct_8016CF20_Chunk*)*p++;
            int first;
            int last;
            if (!(c->unk6 & mask)) {
                continue;
            }
            fn_8016CF20(c, lb.unk0, lb.unkC, &first, &last);
            if (first >= last) {
                continue;
            }
            Mat m = xf->unk0;
            fn_80195D10(m, Vec(c->unkE[0], c->unkE[1], c->unkE[2]), *(Vec4*)m[3]);
            fn_801953FC(m, 1.0f / 256.0f);
            for (int i = first; i < last; i++) {
                Vec w[3] = {fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[0])),
                            fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[1])),
                            fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[2]))};
                if (!(w[0].unk0 < b.unk0.unk0 && w[1].unk0 < b.unk0.unk0 && w[2].unk0 < b.unk0.unk0) &&
                    !(w[0].unk0 > b.unkC.unk0 && w[1].unk0 > b.unkC.unk0 && w[2].unk0 > b.unkC.unk0) &&
                    !(w[0].unk4 < b.unk0.unk4 && w[1].unk4 < b.unk0.unk4 && w[2].unk4 < b.unk0.unk4) &&
                    !(w[0].unk4 > b.unkC.unk4 && w[1].unk4 > b.unkC.unk4 && w[2].unk4 > b.unkC.unk4) &&
                    !(w[0].unk8 < b.unk0.unk8 && w[1].unk8 < b.unk0.unk8 && w[2].unk8 < b.unk0.unk8) &&
                    !(w[0].unk8 > b.unkC.unk8 && w[1].unk8 > b.unkC.unk8 && w[2].unk8 > b.unkC.unk8) &&
                    fn_80189508(r, tmax, *(const Struct_80187B8C*)w, from, d, out)) {
                    tmax = out->unk18;
                    r -= out->unk1C;
                    best = c;
                }
            }
        }
        if (best) {
            out->unk20 = Struct_8016D1B0_Surface(best->unk6 | 0x8000);
            return 1;
        }
    }
    return 0;
}

// A box
int fn_8016D994(const Struct_8016CF20* t, const Class_80039DD0& b, const Struct_8016D1B0_Xform& xf, Struct_8016D1B0* out,
                unsigned long mask)
{
    // NON-MATCHING: 69 of 489 instructions differ, starting before the call to
    // Class_80039DD0::fn_80039DD0.
    Class_80039DD0 lb;
    b.fn_8017EBC0(xf.unk40, lb);
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, lb, v);
    if (!v.unkC) {
        return 0;
    }
    int* p = v.fn_80191A44_inline2();
    for (; p != v.fn_80191A44_inline2() + v.unkC; p++) {
        const Struct_8016CF20_Chunk* c = (const Struct_8016CF20_Chunk*)*p;
        int first;
        int last;
        if (!(c->unk6 & mask)) {
            continue;
        }
        fn_8016CF20(c, lb.unk0, lb.unkC, &first, &last);
        if (first >= last) {
            continue;
        }
        Mat m = xf.unk0;
        fn_80195D10(m, Vec(c->unkE[0], c->unkE[1], c->unkE[2]), *(Vec4*)m[3]);
        fn_801953FC(m, 1.0f / 256.0f);
        for (int i = first; i < last; i++) {
            Vec w[3] = {fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[0])),
                        fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[1])),
                        fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[2]))};
            if (!(w[0].unk0 < b.unk0.unk0 && w[1].unk0 < b.unk0.unk0 && w[2].unk0 < b.unk0.unk0) &&
                !(b.unkC.unk0 < w[0].unk0 && w[1].unk0 > b.unkC.unk0 && w[2].unk0 > b.unkC.unk0) &&
                !(w[0].unk4 < b.unk0.unk4 && w[1].unk4 < b.unk0.unk4 && w[2].unk4 < b.unk0.unk4) &&
                !(w[0].unk4 > b.unkC.unk4 && w[1].unk4 > b.unkC.unk4 && w[2].unk4 > b.unkC.unk4) &&
                !(w[0].unk8 < b.unk0.unk8 && w[1].unk8 < b.unk0.unk8 && w[2].unk8 < b.unk0.unk8) &&
                !(w[0].unk8 > b.unkC.unk8 && w[1].unk8 > b.unkC.unk8 && w[2].unk8 > b.unkC.unk8)) {
                out->unk20 = Struct_8016D1B0_Surface(c->unk6 | 0x8000);
                out->unkC = fn_8016E138_inline(w[1] - w[0], w[2] - w[0]).fn_80194800_inline3();
                out->unk0 = (b.unkC + b.unk0) * 0.5f;
                out->unk18 = 0.0f;
                out->unk1C = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// A vertical ray from a point: 1 when the ground was hit from above, -1 from below
int fn_8016E138(const Struct_8016CF20* t, const Vec& p, Struct_8016D1B0* out, unsigned long mask)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 514 instructions differ
    // (ours has 8 more), starting before the call to __14Class_80191A44Ul.
    float tmax = 10000.0f;
    Class_80039DD0 b(p, p + Vec(0.0f, 0.0f, 10000.0f));
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, b, v);
    if (!v.unkC) {
        return 0;
    }
    const Struct_8016CF20_Chunk* best = 0;
    Vec bn(0.0f, 0.0f, 0.0f);
    int* q = v.fn_80191A44_inline2();
    while (q != v.fn_80191A44_inline2() + v.unkC) {
        const Struct_8016CF20_Chunk* c = (const Struct_8016CF20_Chunk*)*q++;
        int first;
        int last;
        if (!(c->unk6 & mask)) {
            continue;
        }
        fn_8016CF20(c, b.unk0, b.unkC, &first, &last);
        Vec o(c->unkE[0], c->unkE[1], c->unkE[2]);
        for (int i = first; i < last; i++) {
            Struct_80187B8C tri;
            const short* s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[0]);
            tri.unk0[0] = Vec(s[0] * (1.0f / 256.0f) + o.unk0, s[1] * (1.0f / 256.0f) + o.unk4, s[2] * (1.0f / 256.0f) + o.unk8);
            s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[1]);
            tri.unk0[1] = Vec(s[0] * (1.0f / 256.0f) + o.unk0, s[1] * (1.0f / 256.0f) + o.unk4, s[2] * (1.0f / 256.0f) + o.unk8);
            s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[2]);
            tri.unk0[2] = Vec(s[0] * (1.0f / 256.0f) + o.unk0, s[1] * (1.0f / 256.0f) + o.unk4, s[2] * (1.0f / 256.0f) + o.unk8);
            const Vec* w = tri.unk0;
            if (!(w[0].unk0 < b.unk0.unk0 && w[1].unk0 < b.unk0.unk0 && w[2].unk0 < b.unk0.unk0) &&
                !(w[0].unk0 > b.unkC.unk0 && w[1].unk0 > b.unkC.unk0 && w[2].unk0 > b.unkC.unk0) &&
                !(w[0].unk4 < b.unk0.unk4 && w[1].unk4 < b.unk0.unk4 && w[2].unk4 < b.unk0.unk4) &&
                !(w[0].unk4 > b.unkC.unk4 && w[1].unk4 > b.unkC.unk4 && w[2].unk4 > b.unkC.unk4) &&
                !(w[0].unk8 < b.unk0.unk8 && w[1].unk8 < b.unk0.unk8 && w[2].unk8 < b.unk0.unk8) &&
                !(w[0].unk8 > b.unkC.unk8 && w[1].unk8 > b.unkC.unk8 && w[2].unk8 > b.unkC.unk8)) {
                float h;
                if (fn_80187D50(p, Vec(0.0f, 0.0f, 1.0f), tri, &h, 0)) {
                    if (h > 0.0f && h < tmax) {
                        tmax = h;
                        best = c;
                        bn = fn_8016E138_inline(w[1] - w[0], w[2] - w[0]).fn_80194800_inline3();
                        b.unkC.unk8 = p.unk8 + h;
                    }
                }
            }
        }
    }
    if (best) {
        out->unk20 = Struct_8016D1B0_Surface(best->unk6 | 0x8000);
        out->unkC = bn;
        out->unk18 = tmax;
        return bn.unk8 < 0.0f ? 1 : -1;
    }
    return 0;
}

static inline int fn_8016EAE4();

// The first triangle whose first vertex is past a key along x
int fn_8016E998(const Struct_8016CF20_Chunk* c, int key, int lo, int hi)
{
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (fn_8016CF20_inline6(fn_8016CF20_inline(c, fn_8016CF20_inline2(c, mid)[0]), fn_8016EAE4()) > key) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}

// A terrain's bounds
void fn_8016EA34(const Struct_8016CF20* t, Class_80039DD0& b)
{
    b = t->unkC;
}

// The chunks that a query of the index finds
void fn_8016EA6C(const Struct_8016CF20* t, const Class_8017FBE4& q, Class_8016CF20_Vec& out)
{
    const int* r = &t->unk8;
    fn_80175160((const Struct_80174594*)((const char*)r + *r), q, out);
    int n = out.unkC;
    for (int i = 0; i < n; i++) {
        int* p = out.fn_80191A44_inline2() + i;
        *p = (int)((const char*)&t->unk4 + t->unk4 + *p * 0x24);
    }
}

// The axis the triangles are sorted on
static inline int fn_8016EAE4()
{
    return 0;
}

#include "elem/unk_static48.h"
