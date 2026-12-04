#line 2 "c:/ad/jack/src/elem/unk_8016CF20.cpp"
// Terrain collision: a terrain is a set of chunks of triangles (vertices in 1/256 units from the
// chunk's origin, triangles sorted along x) found through a spatial index; a swept sphere, a box
// and a vertical ray against it. The names are made up; the helpers keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <stl/_algobase.h>
#include "elem/unk_80174594.h"
#include "elem/bent/unk_80187B50.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

void scaleRows(Mat& m, float s);
void transformPoint4(const Mat& m, const Vec& p, Vec4& out);

// What was hit
struct Struct_8016D1B0_Surface {
    Struct_8016D1B0_Surface(unsigned long f): unk4(0.0f, 0.0f, 0.0f) {
        unk0 = f;
        unk10 = 0;}

    unsigned long unk0;  // the chunk's flags, | 0x8000 for terrain
    Vec unk4;
    int unk10;
};

struct Struct_8016D1B0 : Contact {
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
struct TerrainChunk {
    /* 0x00 */ char unk0[0x6];
    /* 0x06 */ unsigned short mFlags;
    /* 0x08 */ char unk8[0x6];
    /* 0x0E */ short mOrigin[3];
    /* 0x14 */ Struct_8016CF20_Table<short> mVertices;  // three shorts each
    // three vertices each, and the first triangle that can reach it
    /* 0x1C */ Struct_8016CF20_Table<unsigned char> mTriangles;
};

struct Terrain {
    /* 0x00 */ int mChunkCount;
    /* 0x04 */ int mChunks;  // self-relative
    /* 0x08 */ int mIndex;  // the spatial index (self-relative)
    /* 0x0C */ AABox mBounds;
};

// A terrain's placement (MatrixPair in elem/mud/platform.h)
struct MatrixPair {
    /* 0x00 */ Mat mMatrix;  // to the world
    /* 0x40 */ Mat mInverse;  // from the world
};

typedef ScratchVector<int> Class_8016CF20_Vec;

static inline const short* fn_8016CF20_inline(const TerrainChunk* c, int i)  // a vertex
{
    return c->mVertices.fn_8016CF20_Table_inline() + 3 * i;
}

static inline const unsigned char* fn_8016CF20_inline2(const TerrainChunk* c, int i)  // a triangle
{
    return c->mTriangles.fn_8016CF20_Table_inline() + 4 * i;
}

// A vertex as a vector
static inline Vec fn_8016CF20_inline7(const TerrainChunk* c, int i)
{
    const short* s = fn_8016CF20_inline(c, i);
    return Vec(s[0], s[1], s[2]);
}

static inline Vec fn_8016CF20_inline3(const Mat& m, const Vec& v)
{
    Vec o;
    transformPoint(m, v, o);
    return o;
}

int findTriangleAfter(const TerrainChunk* c, int key, int lo, int hi);

static inline const float& fn_8016CF20_inline5(const Vec& v, int i) { return (&v.mX)[i]; }
static inline const short& fn_8016CF20_inline6(const short* v, int i) { return v[i]; }

// A point's coordinate along an axis, in a chunk's units
static inline int fn_8016CF20_inline4(const TerrainChunk* c, const Vec& p, int a)
{
    return (int)floor((fn_8016CF20_inline5(p, a) - fn_8016CF20_inline6(c->mOrigin, a)) * 256.0f);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec fn_8016E138_inline(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ, a.mX * b.mY - a.mY * b.mX);
}

// The triangles of a chunk that can overlap a box along x
static void fn_8016CF20(const TerrainChunk* c, const Vec& lo, const Vec& hi, int* first, int* last)
{
    // NON-MATCHING: 34 of 88 instructions differ (ours has 2 fewer), starting before the call to
    // floor.
    int h = fn_8016CF20_inline4(c, hi, 0) + 1;
    int l = fn_8016CF20_inline4(c, lo, 0);
    int e;
    if (h >= 0x7FFF) {
        e = c->mTriangles.unk0;
    } else {
        e = findTriangleAfter(c, h, 0, c->mTriangles.unk0);
    }
    int b;
    if (l <= -32768) {
        b = 0;
    } else {
        b = findTriangleAfter(c, l, 0, e);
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
void fn_8016D080(const Terrain* t, const AABox& b, Class_8016CF20_Vec& out)
{
    // NON-MATCHING: ours has an extra `lfs f1, 0x4(r29)`; the original has an extra `lfs f1,
    // 0x4(r29)` near the call to floor.
    ShortBox q;
    const Vec& lo = b.mMin;
    const Vec& hi = b.mMax;
    q.mMin[0] = (int)floor(lo.mX);
    q.mMin[1] = (int)floor(lo.mY);
    q.mMin[2] = (int)floor(lo.mZ);
    q.mMin[3] = 0;
    q.mMax[0] = (int)floor(hi.mX) + 1;
    q.mMax[1] = (int)floor(hi.mY) + 1;
    q.mMax[2] = (int)floor(hi.mZ) + 1;
    q.mMax[3] = 0;
    const int* r = &t->mIndex;
    findChunksInBox((const ChunkIndex*)((const char*)r + *r), q, out);
    int n = out.mSize;
    for (int i = 0; i < n; i++) {
        int* p = out.begin() + i;
        *p = (int)((const char*)&t->mChunks + t->mChunks + *p * 0x24);
    }
}

static inline float fn_8016D1B0_inline(float a, float b) { return a <= b ? a : b; }  // the smaller
static inline float fn_8016D1B0_inline2(float a, float b) { return a >= b ? a : b; }  // the larger

// A sphere moving from one point to another
int fn_8016D1B0(const Terrain* t, float r, const Vec& from, const Vec& to, const MatrixPair* xf,
                Struct_8016D1B0* out, unsigned long mask)
{
    // NON-MATCHING: an if/else is laid out the other way round; 101 of 507 instructions differ
    // (ours has 2 more), starting before the call to __14Class_80191A44Ul.
    if (from == to) {
        return 0;
    }
    Class_8016CF20_Vec v(0);
    AABox lb;
    AABox b;
    Vec lo(fn_8016D1B0_inline(from.mX, to.mX) - r, fn_8016D1B0_inline(from.mY, to.mY) - r, fn_8016D1B0_inline(from.mZ, to.mZ) - r);
    Vec hi(fn_8016D1B0_inline2(from.mX, to.mX) + r, fn_8016D1B0_inline2(from.mY, to.mY) + r,
           fn_8016D1B0_inline2(from.mZ, to.mZ) + r);
    b.mMin = lo;
    b.mMax = hi;
    b.fn_8017EBC0(xf->mInverse, lb);
    fn_8016D080(t, lb, v);
    if (v.mSize) {
        const TerrainChunk* best = 0;
        Vec d(to.mX - from.mX, to.mY - from.mY, to.mZ - from.mZ);
        float tmax = 1.0f;
        int* p = v.begin();
        while (p != v.begin() + v.mSize) {
            const TerrainChunk* c = (const TerrainChunk*)*p++;
            int first;
            int last;
            if (!(c->mFlags & mask)) {
                continue;
            }
            fn_8016CF20(c, lb.mMin, lb.mMax, &first, &last);
            if (first >= last) {
                continue;
            }
            Mat m = xf->mMatrix;
            transformPoint4(m, Vec(c->mOrigin[0], c->mOrigin[1], c->mOrigin[2]), *(Vec4*)m[3]);
            scaleRows(m, 1.0f / 256.0f);
            for (int i = first; i < last; i++) {
                Vec w[3] = {fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[0])),
                            fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[1])),
                            fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[2]))};
                if (!(w[0].mX < b.mMin.mX && w[1].mX < b.mMin.mX && w[2].mX < b.mMin.mX) &&
                    !(w[0].mX > b.mMax.mX && w[1].mX > b.mMax.mX && w[2].mX > b.mMax.mX) &&
                    !(w[0].mY < b.mMin.mY && w[1].mY < b.mMin.mY && w[2].mY < b.mMin.mY) &&
                    !(w[0].mY > b.mMax.mY && w[1].mY > b.mMax.mY && w[2].mY > b.mMax.mY) &&
                    !(w[0].mZ < b.mMin.mZ && w[1].mZ < b.mMin.mZ && w[2].mZ < b.mMin.mZ) &&
                    !(w[0].mZ > b.mMax.mZ && w[1].mZ > b.mMax.mZ && w[2].mZ > b.mMax.mZ) &&
                    fn_80189508(r, tmax, *(const Triangle*)w, from, d, out)) {
                    tmax = out->mTime;
                    r -= out->mDepth;
                    best = c;
                }
            }
        }
        if (best) {
            out->unk20 = Struct_8016D1B0_Surface(best->mFlags | 0x8000);
            return 1;
        }
    }
    return 0;
}

// A box
int fn_8016D994(const Terrain* t, const AABox& b, const MatrixPair& xf, Struct_8016D1B0* out,
                unsigned long mask)
{
    // NON-MATCHING: 69 of 489 instructions differ, starting before the call to
    // AABox::makeEmpty.
    AABox lb;
    b.fn_8017EBC0(xf.mInverse, lb);
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, lb, v);
    if (!v.mSize) {
        return 0;
    }
    int* p = v.begin();
    for (; p != v.begin() + v.mSize; p++) {
        const TerrainChunk* c = (const TerrainChunk*)*p;
        int first;
        int last;
        if (!(c->mFlags & mask)) {
            continue;
        }
        fn_8016CF20(c, lb.mMin, lb.mMax, &first, &last);
        if (first >= last) {
            continue;
        }
        Mat m = xf.mMatrix;
        transformPoint4(m, Vec(c->mOrigin[0], c->mOrigin[1], c->mOrigin[2]), *(Vec4*)m[3]);
        scaleRows(m, 1.0f / 256.0f);
        for (int i = first; i < last; i++) {
            Vec w[3] = {fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[0])),
                        fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[1])),
                        fn_8016CF20_inline3(m, fn_8016CF20_inline7(c, fn_8016CF20_inline2(c, i)[2]))};
            if (!(w[0].mX < b.mMin.mX && w[1].mX < b.mMin.mX && w[2].mX < b.mMin.mX) &&
                !(b.mMax.mX < w[0].mX && w[1].mX > b.mMax.mX && w[2].mX > b.mMax.mX) &&
                !(w[0].mY < b.mMin.mY && w[1].mY < b.mMin.mY && w[2].mY < b.mMin.mY) &&
                !(w[0].mY > b.mMax.mY && w[1].mY > b.mMax.mY && w[2].mY > b.mMax.mY) &&
                !(w[0].mZ < b.mMin.mZ && w[1].mZ < b.mMin.mZ && w[2].mZ < b.mMin.mZ) &&
                !(w[0].mZ > b.mMax.mZ && w[1].mZ > b.mMax.mZ && w[2].mZ > b.mMax.mZ)) {
                out->unk20 = Struct_8016D1B0_Surface(c->mFlags | 0x8000);
                out->mNormal = fn_8016E138_inline(w[1] - w[0], w[2] - w[0]).normalized();
                out->mPoint = (b.mMax + b.mMin) * 0.5f;
                out->mTime = 0.0f;
                out->mDepth = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// A vertical ray from a point: 1 when the ground was hit from above, -1 from below
int fn_8016E138(const Terrain* t, const Vec& p, Struct_8016D1B0* out, unsigned long mask)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 514 instructions differ
    // (ours has 8 more), starting before the call to __14Class_80191A44Ul.
    float tmax = 10000.0f;
    AABox b(p, p + Vec(0.0f, 0.0f, 10000.0f));
    Class_8016CF20_Vec v(0);
    fn_8016D080(t, b, v);
    if (!v.mSize) {
        return 0;
    }
    const TerrainChunk* best = 0;
    Vec bn(0.0f, 0.0f, 0.0f);
    int* q = v.begin();
    while (q != v.begin() + v.mSize) {
        const TerrainChunk* c = (const TerrainChunk*)*q++;
        int first;
        int last;
        if (!(c->mFlags & mask)) {
            continue;
        }
        fn_8016CF20(c, b.mMin, b.mMax, &first, &last);
        Vec o(c->mOrigin[0], c->mOrigin[1], c->mOrigin[2]);
        for (int i = first; i < last; i++) {
            Triangle tri;
            const short* s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[0]);
            tri.mVertices[0] = Vec(s[0] * (1.0f / 256.0f) + o.mX, s[1] * (1.0f / 256.0f) + o.mY, s[2] * (1.0f / 256.0f) + o.mZ);
            s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[1]);
            tri.mVertices[1] = Vec(s[0] * (1.0f / 256.0f) + o.mX, s[1] * (1.0f / 256.0f) + o.mY, s[2] * (1.0f / 256.0f) + o.mZ);
            s = fn_8016CF20_inline(c, fn_8016CF20_inline2(c, i)[2]);
            tri.mVertices[2] = Vec(s[0] * (1.0f / 256.0f) + o.mX, s[1] * (1.0f / 256.0f) + o.mY, s[2] * (1.0f / 256.0f) + o.mZ);
            const Vec* w = tri.mVertices;
            if (!(w[0].mX < b.mMin.mX && w[1].mX < b.mMin.mX && w[2].mX < b.mMin.mX) &&
                !(w[0].mX > b.mMax.mX && w[1].mX > b.mMax.mX && w[2].mX > b.mMax.mX) &&
                !(w[0].mY < b.mMin.mY && w[1].mY < b.mMin.mY && w[2].mY < b.mMin.mY) &&
                !(w[0].mY > b.mMax.mY && w[1].mY > b.mMax.mY && w[2].mY > b.mMax.mY) &&
                !(w[0].mZ < b.mMin.mZ && w[1].mZ < b.mMin.mZ && w[2].mZ < b.mMin.mZ) &&
                !(w[0].mZ > b.mMax.mZ && w[1].mZ > b.mMax.mZ && w[2].mZ > b.mMax.mZ)) {
                float h;
                if (rayTriangle(p, Vec(0.0f, 0.0f, 1.0f), tri, &h, 0)) {
                    if (h > 0.0f && h < tmax) {
                        tmax = h;
                        best = c;
                        bn = fn_8016E138_inline(w[1] - w[0], w[2] - w[0]).normalized();
                        b.mMax.mZ = p.mZ + h;
                    }
                }
            }
        }
    }
    if (best) {
        out->unk20 = Struct_8016D1B0_Surface(best->mFlags | 0x8000);
        out->mNormal = bn;
        out->mTime = tmax;
        return bn.mZ < 0.0f ? 1 : -1;
    }
    return 0;
}

static inline int sortAxis();

// 0x8016E998
// The first triangle whose first vertex is past a key along x
int findTriangleAfter(const TerrainChunk* chunk, int key, int lo, int hi)
{
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (fn_8016CF20_inline6(fn_8016CF20_inline(chunk, fn_8016CF20_inline2(chunk, mid)[0]), sortAxis()) > key) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}

// 0x8016EA34
void getTerrainBounds(const Terrain* terrain, AABox& bounds)
{
    bounds = terrain->mBounds;
}

// 0x8016EA6C
// The chunks that a query of the index finds
void findTerrainChunks(const Terrain* terrain, const OrientedBox& box, Class_8016CF20_Vec& out)
{
    const int* index = &terrain->mIndex;
    findChunksInOrientedBox((const ChunkIndex*)((const char*)index + *index), box, out);
    int count = out.mSize;
    for (int i = 0; i < count; i++) {
        int* entry = out.begin() + i;
        *entry = (int)((const char*)&terrain->mChunks + terrain->mChunks + *entry * 0x24);
    }
}

// 0x8016EAE4
// The axis the triangles are sorted on
static inline int sortAxis()
{
    return 0;
}

#include "elem/unk_static48.h"
