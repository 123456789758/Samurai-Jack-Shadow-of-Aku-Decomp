#line 2 "c:/ad/jack/src/elem/terrain.cpp"
// The file name is made up (the original's isn't known).
// Terrain collision: a terrain is a set of chunks of triangles (vertices in 1/256 units from the
// chunk's origin, triangles sorted along x) found through a spatial index; a swept sphere, a box
// and a vertical ray against it. The names are made up; the helpers keep their address names.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <stl/_algobase.h>
#include "elem/terrainindex.h"
#include "elem/bent/intersect.h"
#include "elem/collisionhit.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

void scaleRows(Mat& m, float s);
void transformPoint4(const Mat& m, const Vec& p, Vec4& out);

// A table whose elements follow its offset (self-relative)
template <class T>
struct ChunkTable {
    /* 0x00 */ int mCount;
    /* 0x04 */ int mElements;  // self-relative
    const T* tableEntry() const { return (const T*)((const char*)&mElements + mElements); }
};

// A chunk, 0x24 bytes
struct TerrainChunk {
    /* 0x00 */ char unk0[0x6];
    /* 0x06 */ unsigned short mFlags;
    /* 0x08 */ char unk8[0x6];
    /* 0x0E */ short mOrigin[3];
    /* 0x14 */ ChunkTable<short> mVertices;  // three shorts each
    // three vertices each, and the first triangle that can reach it
    /* 0x1C */ ChunkTable<unsigned char> mTriangles;
};

struct Terrain {
    /* 0x00 */ int mChunkCount;
    /* 0x04 */ int mChunks;  // self-relative
    /* 0x08 */ int mIndex;  // the spatial index (self-relative)
    /* 0x0C */ AABox mBounds;
};

typedef ScratchVector<int> ChunkList;

static inline const short* vertexOf(const TerrainChunk* chunk, int i)  // a vertex
{
    return chunk->mVertices.tableEntry() + 3 * i;
}

static inline const unsigned char* triangleOf(const TerrainChunk* chunk, int i)  // a triangle
{
    return chunk->mTriangles.tableEntry() + 4 * i;
}

// A vertex as a vector
static inline Vec vertexVec(const TerrainChunk* chunk, int i)
{
    const short* coords = vertexOf(chunk, i);
    return Vec(coords[0], coords[1], coords[2]);
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

int findTriangleAfter(const TerrainChunk* c, int key, int lo, int hi);

static inline const float& coordOf(const Vec& v, int i) { return (&v.mX)[i]; }
static inline const short& shortCoordOf(const short* v, int i) { return v[i]; }

// A point's coordinate along an axis, in a chunk's units
static inline int chunkCoord(const TerrainChunk* chunk, const Vec& point, int axis)
{
    return (int)floor((coordOf(point, axis) - shortCoordOf(chunk->mOrigin, axis)) * 256.0f);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec crossOf(const Vec& left, const Vec& right)  // cross product
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - left.mY * right.mX);
}

// 0x8016CF20
// The triangles of a chunk that can overlap a box along x
static void findTrianglesAlongX(const TerrainChunk* chunk, const Vec& low, const Vec& high, int* first, int* last)
{
    // NON-MATCHING: 34 of 88 instructions differ (ours has 2 fewer), starting before the call to
    // floor.
    int highX = chunkCoord(chunk, high, 0) + 1;
    int lowX = chunkCoord(chunk, low, 0);
    int end;
    if (highX >= 0x7FFF) {
        end = chunk->mTriangles.mCount;
    } else {
        end = findTriangleAfter(chunk, highX, 0, chunk->mTriangles.mCount);
    }
    int begin;
    if (lowX <= -32768) {
        begin = 0;
    } else {
        begin = findTriangleAfter(chunk, lowX, 0, end);
    }
    if (begin > 0) {
        begin = triangleOf(chunk, begin)[-1];
    }
    if (first) {
        *first = begin;
    }
    if (last) {
        *last = end;
    }
}

// 0x8016D080
// The chunks that overlap a box
void findChunks(const Terrain* terrain, const AABox& box, ChunkList& out)
{
    // NON-MATCHING: ours has an extra `lfs f1, 0x4(r29)`; the original has an extra `lfs f1,
    // 0x4(r29)` near the call to floor.
    ShortBox shortBox;
    const Vec& low = box.mMin;
    const Vec& high = box.mMax;
    shortBox.mMin[0] = (int)floor(low.mX);
    shortBox.mMin[1] = (int)floor(low.mY);
    shortBox.mMin[2] = (int)floor(low.mZ);
    shortBox.mMin[3] = 0;
    shortBox.mMax[0] = (int)floor(high.mX) + 1;
    shortBox.mMax[1] = (int)floor(high.mY) + 1;
    shortBox.mMax[2] = (int)floor(high.mZ) + 1;
    shortBox.mMax[3] = 0;
    const int* index = &terrain->mIndex;
    findChunksInBox((const ChunkIndex*)((const char*)index + *index), shortBox, out);
    int count = out.mSize;
    for (int i = 0; i < count; i++) {
        int* entry = out.begin() + i;
        *entry = (int)((const char*)&terrain->mChunks + terrain->mChunks + *entry * 0x24);
    }
}

static inline float smallerOf(float a, float b) { return a <= b ? a : b; }  // the smaller
static inline float largerOf(float a, float b) { return a >= b ? a : b; }  // the larger

// 0x8016D1B0
// A sphere moving from one point to another
int sweepSphereAt(const Terrain* terrain, float radius, const Vec& from, const Vec& to, const MatrixPair* transform,
                CollisionHit* out, unsigned long mask)
{
    // NON-MATCHING: an if/else is laid out the other way round; 101 of 507 instructions differ
    // (ours has 2 more), starting before the call to __14Class_80191A44Ul.
    if (from == to) {
        return 0;
    }
    ChunkList chunks(0);
    AABox localBox;
    AABox box;
    Vec low(smallerOf(from.mX, to.mX) - radius, smallerOf(from.mY, to.mY) - radius, smallerOf(from.mZ, to.mZ) - radius);
    Vec high(largerOf(from.mX, to.mX) + radius, largerOf(from.mY, to.mY) + radius,
           largerOf(from.mZ, to.mZ) + radius);
    box.mMin = low;
    box.mMax = high;
    box.transformBy(transform->mInverse, localBox);
    findChunks(terrain, localBox, chunks);
    if (chunks.mSize) {
        const TerrainChunk* best = 0;
        Vec delta(to.mX - from.mX, to.mY - from.mY, to.mZ - from.mZ);
        float tmax = 1.0f;
        int* it = chunks.begin();
        while (it != chunks.begin() + chunks.mSize) {
            const TerrainChunk* chunk = (const TerrainChunk*)*it++;
            int first;
            int last;
            if (!(chunk->mFlags & mask)) {
                continue;
            }
            findTrianglesAlongX(chunk, localBox.mMin, localBox.mMax, &first, &last);
            if (first >= last) {
                continue;
            }
            Mat matrix = transform->mMatrix;
            transformPoint4(matrix, Vec(chunk->mOrigin[0], chunk->mOrigin[1], chunk->mOrigin[2]), *(Vec4*)matrix[3]);
            scaleRows(matrix, 1.0f / 256.0f);
            for (int i = first; i < last; i++) {
                Vec verts[3] = {transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[0])),
                            transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[1])),
                            transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[2]))};
                if (!(verts[0].mX < box.mMin.mX && verts[1].mX < box.mMin.mX && verts[2].mX < box.mMin.mX) &&
                    !(verts[0].mX > box.mMax.mX && verts[1].mX > box.mMax.mX && verts[2].mX > box.mMax.mX) &&
                    !(verts[0].mY < box.mMin.mY && verts[1].mY < box.mMin.mY && verts[2].mY < box.mMin.mY) &&
                    !(verts[0].mY > box.mMax.mY && verts[1].mY > box.mMax.mY && verts[2].mY > box.mMax.mY) &&
                    !(verts[0].mZ < box.mMin.mZ && verts[1].mZ < box.mMin.mZ && verts[2].mZ < box.mMin.mZ) &&
                    !(verts[0].mZ > box.mMax.mZ && verts[1].mZ > box.mMax.mZ && verts[2].mZ > box.mMax.mZ) &&
                    sphereVsTriangle(radius, tmax, *(const Triangle*)verts, from, delta, out)) {
                    tmax = out->mTime;
                    radius -= out->mDepth;
                    best = chunk;
                }
            }
        }
        if (best) {
            out->mSurface = SurfaceInfo(best->mFlags | 0x8000);
            return 1;
        }
    }
    return 0;
}

// 0x8016D994
// A box
int findInBox(const Terrain* terrain, const AABox& box, const MatrixPair& transform, CollisionHit* out,
                unsigned long mask)
{
    // NON-MATCHING: 69 of 489 instructions differ, starting before the call to
    // AABox::makeEmpty.
    AABox localBox;
    box.transformBy(transform.mInverse, localBox);
    ChunkList chunks(0);
    findChunks(terrain, localBox, chunks);
    if (!chunks.mSize) {
        return 0;
    }
    int* it = chunks.begin();
    for (; it != chunks.begin() + chunks.mSize; it++) {
        const TerrainChunk* chunk = (const TerrainChunk*)*it;
        int first;
        int last;
        if (!(chunk->mFlags & mask)) {
            continue;
        }
        findTrianglesAlongX(chunk, localBox.mMin, localBox.mMax, &first, &last);
        if (first >= last) {
            continue;
        }
        Mat matrix = transform.mMatrix;
        transformPoint4(matrix, Vec(chunk->mOrigin[0], chunk->mOrigin[1], chunk->mOrigin[2]), *(Vec4*)matrix[3]);
        scaleRows(matrix, 1.0f / 256.0f);
        for (int i = first; i < last; i++) {
            Vec verts[3] = {transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[0])),
                        transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[1])),
                        transformedPoint(matrix, vertexVec(chunk, triangleOf(chunk, i)[2]))};
            if (!(verts[0].mX < box.mMin.mX && verts[1].mX < box.mMin.mX && verts[2].mX < box.mMin.mX) &&
                !(box.mMax.mX < verts[0].mX && verts[1].mX > box.mMax.mX && verts[2].mX > box.mMax.mX) &&
                !(verts[0].mY < box.mMin.mY && verts[1].mY < box.mMin.mY && verts[2].mY < box.mMin.mY) &&
                !(verts[0].mY > box.mMax.mY && verts[1].mY > box.mMax.mY && verts[2].mY > box.mMax.mY) &&
                !(verts[0].mZ < box.mMin.mZ && verts[1].mZ < box.mMin.mZ && verts[2].mZ < box.mMin.mZ) &&
                !(verts[0].mZ > box.mMax.mZ && verts[1].mZ > box.mMax.mZ && verts[2].mZ > box.mMax.mZ)) {
                out->mSurface = SurfaceInfo(chunk->mFlags | 0x8000);
                out->mNormal = crossOf(verts[1] - verts[0], verts[2] - verts[0]).normalized();
                out->mPoint = (box.mMax + box.mMin) * 0.5f;
                out->mTime = 0.0f;
                out->mDepth = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// 0x8016E138
// A vertical ray from a point: 1 when the ground was hit from above, -1 from below
int castDown(const Terrain* terrain, const Vec& point, CollisionHit* out, unsigned long mask)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 237 of 514 instructions differ
    // (ours has 8 more), starting before the call to __14Class_80191A44Ul.
    float tmax = 10000.0f;
    AABox box(point, point + Vec(0.0f, 0.0f, 10000.0f));
    ChunkList chunks(0);
    findChunks(terrain, box, chunks);
    if (!chunks.mSize) {
        return 0;
    }
    const TerrainChunk* best = 0;
    Vec bestNormal(0.0f, 0.0f, 0.0f);
    int* it = chunks.begin();
    while (it != chunks.begin() + chunks.mSize) {
        const TerrainChunk* chunk = (const TerrainChunk*)*it++;
        int first;
        int last;
        if (!(chunk->mFlags & mask)) {
            continue;
        }
        findTrianglesAlongX(chunk, box.mMin, box.mMax, &first, &last);
        Vec origin(chunk->mOrigin[0], chunk->mOrigin[1], chunk->mOrigin[2]);
        for (int i = first; i < last; i++) {
            Triangle tri;
            const short* vertex = vertexOf(chunk, triangleOf(chunk, i)[0]);
            tri.mVertices[0] = Vec(vertex[0] * (1.0f / 256.0f) + origin.mX, vertex[1] * (1.0f / 256.0f) + origin.mY, vertex[2] * (1.0f / 256.0f) + origin.mZ);
            vertex = vertexOf(chunk, triangleOf(chunk, i)[1]);
            tri.mVertices[1] = Vec(vertex[0] * (1.0f / 256.0f) + origin.mX, vertex[1] * (1.0f / 256.0f) + origin.mY, vertex[2] * (1.0f / 256.0f) + origin.mZ);
            vertex = vertexOf(chunk, triangleOf(chunk, i)[2]);
            tri.mVertices[2] = Vec(vertex[0] * (1.0f / 256.0f) + origin.mX, vertex[1] * (1.0f / 256.0f) + origin.mY, vertex[2] * (1.0f / 256.0f) + origin.mZ);
            const Vec* verts = tri.mVertices;
            if (!(verts[0].mX < box.mMin.mX && verts[1].mX < box.mMin.mX && verts[2].mX < box.mMin.mX) &&
                !(verts[0].mX > box.mMax.mX && verts[1].mX > box.mMax.mX && verts[2].mX > box.mMax.mX) &&
                !(verts[0].mY < box.mMin.mY && verts[1].mY < box.mMin.mY && verts[2].mY < box.mMin.mY) &&
                !(verts[0].mY > box.mMax.mY && verts[1].mY > box.mMax.mY && verts[2].mY > box.mMax.mY) &&
                !(verts[0].mZ < box.mMin.mZ && verts[1].mZ < box.mMin.mZ && verts[2].mZ < box.mMin.mZ) &&
                !(verts[0].mZ > box.mMax.mZ && verts[1].mZ > box.mMax.mZ && verts[2].mZ > box.mMax.mZ)) {
                float height;
                if (rayTriangle(point, Vec(0.0f, 0.0f, 1.0f), tri, &height, 0)) {
                    if (height > 0.0f && height < tmax) {
                        tmax = height;
                        best = chunk;
                        bestNormal = crossOf(verts[1] - verts[0], verts[2] - verts[0]).normalized();
                        box.mMax.mZ = point.mZ + height;
                    }
                }
            }
        }
    }
    if (best) {
        out->mSurface = SurfaceInfo(best->mFlags | 0x8000);
        out->mNormal = bestNormal;
        out->mTime = tmax;
        return bestNormal.mZ < 0.0f ? 1 : -1;
    }
    return 0;
}

static inline int sortAxis();

// 0x8016E998
// The first triangle whose first vertex is past a key along x
int findTriangleAfter(const TerrainChunk* chunk, int key, int low, int high)
{
    while (low < high) {
        int mid = (low + high) >> 1;
        if (shortCoordOf(vertexOf(chunk, triangleOf(chunk, mid)[0]), sortAxis()) > key) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }
    return low;
}

// 0x8016EA34
void getTerrainBounds(const Terrain* terrain, AABox& bounds)
{
    bounds = terrain->mBounds;
}

// 0x8016EA6C
// The chunks that a query of the index finds
void findTerrainChunks(const Terrain* terrain, const OrientedBox& box, ChunkList& out)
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
