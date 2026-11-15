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
};

// A chunk, 0x24 bytes
struct Struct_8016CF20_Chunk {
    char unk0[0x6];
    unsigned short unk6;  // flags
    char unk8[0x6];
    short unkE;  // origin
    short unk10;
    short unk12;
    char unk14[0x4];
    int unk18;  // the vertices (self-relative): three shorts each
    int unk1C;  // number of triangles
    int unk20;  // the triangles (self-relative): three vertices and the first triangle that can reach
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
    return (const short*)((const char*)&c->unk18 + c->unk18 + 6 * i);
}

static inline const unsigned char* fn_8016CF20_inline2(const Struct_8016CF20_Chunk* c, int i)  // a triangle
{
    return (const unsigned char*)&c->unk20 + c->unk20 + 4 * i;
}

static inline Vec fn_8016CF20_inline3(const Mat& m, const Vec& v)
{
    Vec o;
    fn_80195C18(m, v, o);
    return o;
}

int fn_8016E998(const Struct_8016CF20_Chunk* c, int key, int lo, int hi);

// The triangles of a chunk that can overlap a box along x
void fn_8016CF20(const Struct_8016CF20_Chunk* c, const Vec& lo, const Vec& hi, int* first, int* last)
{
    // NON-MATCHING: first draft
    int h = (int)floor((hi.unk0 - c->unkE) * 256.0f);
    int l = (int)floor((lo.unk0 - c->unkE) * 256.0f);
    int e;
    if (h + 1 >= 0x7FFF) {
        e = c->unk1C;
    } else {
        e = fn_8016E998(c, h + 1, 0, c->unk1C);
    }
    int b;
    if (l <= -32768) {
        b = 0;
    } else {
        b = fn_8016E998(c, l, 0, e);
    }
    if (b > 0) {
        b = fn_8016CF20_inline2(c, b - 1)[3];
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
    // NON-MATCHING: first draft
    Class_8017E668 q;
    q.unk0[0] = (int)floor(b.unk0.unk0);
    q.unk0[1] = (int)floor(b.unk0.unk4);
    q.unk0[3] = 0;
    q.unk0[2] = (int)floor(b.unk0.unk8);
    q.unk8[0] = (int)floor(b.unkC.unk0) + 1;
    q.unk8[1] = (int)floor(b.unkC.unk4) + 1;
    q.unk8[3] = 0;
    q.unk8[2] = (int)floor(b.unkC.unk8) + 1;
    fn_80174C70((const Struct_80174594*)((const char*)&t->unk8 + t->unk8), q, out);
    int n = out.unkC;
    for (int i = 0; i < n; i++) {
        int* p = out.fn_80191A44_inline2();
        p[i] = (int)((const char*)&t->unk4 + t->unk4 + p[i] * 0x24);
    }
}

// A sphere moving from one point to another
int fn_8016D1B0(float r, const Struct_8016CF20* t, const Vec& from, const Vec& to, const Struct_8016D1B0_Xform* xf,
                Struct_8016D1B0* out, unsigned short mask)
{
    // NON-MATCHING: first draft
    if (from.unk0 == to.unk0 && from.unk4 == to.unk4 && from.unk8 == to.unk8) {
        return 0;
    }
    Class_8016CF20_Vec v(0);
    Class_80039DD0 lb;
    Class_80039DD0 b;
    b.unk0.fn_80194800_inline4(std::min(from.unk0, to.unk0) - r, std::min(from.unk4, to.unk4) - r, std::min(from.unk8, to.unk8) - r);
    b.unkC = Vec(std::max(from.unk0, to.unk0) + r, std::max(from.unk4, to.unk4) + r,
                 std::max(from.unk8, to.unk8) + r);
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
            fn_80195D10(m, Vec(c->unkE, c->unk10, c->unk12), *(Vec4*)m[3]);
            fn_801953FC(m, 1.0f / 256.0f);
            for (int i = first; i < last; i++) {
                const unsigned char* k = fn_8016CF20_inline2(c, i);
                Struct_80187B8C tri;
                const short* s = fn_8016CF20_inline(c, k[0]);
                tri.unk0[0] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                s = fn_8016CF20_inline(c, k[1]);
                tri.unk0[1] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                s = fn_8016CF20_inline(c, k[2]);
                tri.unk0[2] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                const Vec* w = tri.unk0;
                if ((w[0].unk0 >= b.unk0.unk0 || b.unk0.unk0 <= w[1].unk0 || b.unk0.unk0 <= w[2].unk0) &&
                    (w[0].unk0 <= b.unkC.unk0 || w[1].unk0 <= b.unkC.unk0 || w[2].unk0 <= b.unkC.unk0) &&
                    (b.unk0.unk4 <= w[0].unk4 || b.unk0.unk4 <= w[1].unk4 || b.unk0.unk4 <= w[2].unk4) &&
                    (w[0].unk4 <= b.unkC.unk4 || w[1].unk4 <= b.unkC.unk4 || w[2].unk4 <= b.unkC.unk4) &&
                    (b.unk0.unk8 <= w[0].unk8 || b.unk0.unk8 <= w[1].unk8 || b.unk0.unk8 <= w[2].unk8) &&
                    (w[0].unk8 <= b.unkC.unk8 || w[1].unk8 <= b.unkC.unk8 || w[2].unk8 <= b.unkC.unk8) &&
                    fn_80189508(r, tmax, tri, from, d, out)) {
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
    // NON-MATCHING: first draft
    Class_80039DD0 lb;
    b.fn_8017EBC0(xf.unk40, lb);
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, lb, v);
    if (v.unkC) {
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
            fn_80195D10(m, Vec(c->unkE, c->unk10, c->unk12), *(Vec4*)m[3]);
            fn_801953FC(m, 1.0f / 256.0f);
            for (unsigned int i = first; i < last; i++) {
                const unsigned char* k = fn_8016CF20_inline2(c, i);
                Struct_80187B8C tri;
                const short* s = fn_8016CF20_inline(c, k[0]);
                tri.unk0[0] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                s = fn_8016CF20_inline(c, k[1]);
                tri.unk0[1] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                s = fn_8016CF20_inline(c, k[2]);
                tri.unk0[2] = fn_8016CF20_inline3(m, Vec(s[0], s[1], s[2]));
                const Vec* w = tri.unk0;
                if ((w[0].unk0 >= b.unk0.unk0 || b.unk0.unk0 <= w[1].unk0 || b.unk0.unk0 <= w[2].unk0) &&
                    (w[0].unk0 <= b.unkC.unk0 || w[1].unk0 <= b.unkC.unk0 || w[2].unk0 <= b.unkC.unk0) &&
                    (b.unk0.unk4 <= w[0].unk4 || b.unk0.unk4 <= w[1].unk4 || b.unk0.unk4 <= w[2].unk4) &&
                    (w[0].unk4 <= b.unkC.unk4 || w[1].unk4 <= b.unkC.unk4 || w[2].unk4 <= b.unkC.unk4) &&
                    (b.unk0.unk8 <= w[0].unk8 || b.unk0.unk8 <= w[1].unk8 || b.unk0.unk8 <= w[2].unk8) &&
                    (w[0].unk8 <= b.unkC.unk8 || w[1].unk8 <= b.unkC.unk8 || w[2].unk8 <= b.unkC.unk8)) {
                    Vec e1(w[1].unk0 - w[0].unk0, w[1].unk4 - w[0].unk4, w[1].unk8 - w[0].unk8);
                    Vec e2(w[2].unk0 - w[0].unk0, w[2].unk4 - w[0].unk4, w[2].unk8 - w[0].unk8);
                    out->unk20 = Struct_8016D1B0_Surface(c->unk6 | 0x8000);
                    Vec n(e2.unk8 * e1.unk4 - e1.unk8 * e2.unk4, e1.unk8 * e2.unk0 - e1.unk0 * e2.unk8,
                          e1.unk0 * e2.unk4 - e2.unk0 * e1.unk4);
                    out->unkC = n.fn_80194800_inline3();
                    out->unk0 = Vec((b.unk0.unk0 + b.unkC.unk0) * 0.5f, (b.unk0.unk4 + b.unkC.unk4) * 0.5f,
                                    (b.unk0.unk8 + b.unkC.unk8) * 0.5f);
                    out->unk1C = 0.0f;
                    out->unk18 = 0.0f;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// A vertical ray from a point: 1 when the ground was hit from above, -1 from below
int fn_8016E138(const Struct_8016CF20* t, const Vec& p, Struct_8016D1B0* out, unsigned long mask)
{
    // NON-MATCHING: first draft
    float tmax = 10000.0f;
    Class_80039DD0 b(p, Vec(p.unk0 + 0.0f, p.unk4 + 0.0f, p.unk8 + 10000.0f));
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, b, v);
    if (v.unkC) {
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
            Vec o(c->unkE, c->unk10, c->unk12);
            for (unsigned int i = first; i < last; i++) {
                Struct_80187B8C tri;
                const unsigned char* k = fn_8016CF20_inline2(c, i);
                for (int j = 0; j < 3; j++) {
                    const short* s = fn_8016CF20_inline(c, k[j]);
                    tri.unk0[j] = Vec(s[0] * (1.0f / 256.0f) + o.unk0, s[1] * (1.0f / 256.0f) + o.unk4,
                                      s[2] * (1.0f / 256.0f) + o.unk8);
                }
                const Vec* w = tri.unk0;
                if ((b.unk0.unk0 <= w[0].unk0 || w[1].unk0 >= b.unk0.unk0 || b.unk0.unk0 <= w[2].unk0) &&
                    (w[0].unk0 <= b.unkC.unk0 || w[1].unk0 <= b.unkC.unk0 || w[2].unk0 <= b.unkC.unk0) &&
                    (b.unk0.unk4 <= w[0].unk4 || b.unk0.unk4 <= w[1].unk4 || b.unk0.unk4 <= w[2].unk4) &&
                    (w[0].unk4 <= b.unkC.unk4 || w[1].unk4 <= b.unkC.unk4 || w[2].unk4 <= b.unkC.unk4) &&
                    (b.unk0.unk8 <= w[0].unk8 || b.unk0.unk8 <= w[1].unk8 || b.unk0.unk8 <= w[2].unk8) &&
                    (w[0].unk8 <= b.unkC.unk8 || w[1].unk8 <= b.unkC.unk8 || w[2].unk8 <= b.unkC.unk8)) {
                    float h;
                    if (fn_80187D50(p, Vec(0.0f, 0.0f, 1.0f), tri, &h, 0) && 0.0f < h && h < tmax) {
                        Vec e1(w[1].unk0 - w[0].unk0, w[1].unk4 - w[0].unk4, w[1].unk8 - w[0].unk8);
                        Vec e2(w[2].unk0 - w[0].unk0, w[2].unk4 - w[0].unk4, w[2].unk8 - w[0].unk8);
                        Vec n(e2.unk8 * e1.unk4 - e2.unk4 * e1.unk8, e1.unk8 * e2.unk0 - e1.unk0 * e2.unk8,
                              e1.unk0 * e2.unk4 - e1.unk4 * e2.unk0);
                        bn = n.fn_80194800_inline3();
                        b.unkC.unk8 = p.unk8 + h;
                        best = c;
                        tmax = h;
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
    }
    return 0;
}

static inline int fn_8016EAE4();

// The first triangle whose first vertex is past a key along x
int fn_8016E998(const Struct_8016CF20_Chunk* c, int key, int lo, int hi)
{
    // NON-MATCHING: first draft
    while (lo < hi) {
        int mid = (hi + lo) >> 1;
        if (fn_8016CF20_inline(c, fn_8016CF20_inline2(c, mid)[0])[fn_8016EAE4()] > key) {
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
    // NON-MATCHING: first draft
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
