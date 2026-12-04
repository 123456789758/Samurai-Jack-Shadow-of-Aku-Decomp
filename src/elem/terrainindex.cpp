#line 2 "c:/ad/jack/src/elem/terrainindex.cpp"
// The file name is made up (the original's isn't known).
// The spatial index of a terrain: walks of the node tree for a point, a box and an oriented box,
// and the bounds of the whole. The node tests give one bit per child it touches; with the node's
// leaf flags that decides which children are collected and which are walked. The names are made
// up; the unmatched walks keep their address names.
#include <new>
#include <stl/_algobase.h>
#include "elem/terrainindex.h"

typedef ScratchVector<int> ChunkIndexVector;

static void fn_80174594(const ChunkIndex* t, const short* p, unsigned int i, ChunkIndexVector& out)
{
    // NON-MATCHING: 36 of 186 instructions differ, starting before the call to contains.
    for (;;) {
        int stop = 0;
        const ChunkIndexNode* n = &t->mNodes[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(n->mLeafFlags | n->contains(p))) {
        case 3:
            i = n->mSecond;
            fn_80174594(t, p, n->mFirst, out);
            continue;
        case 1:
        case 9:
            i = n->mFirst;
            continue;
        case 2:
        case 6:
            i = n->mSecond;
            continue;
        case 5:
        case 13:
            stop = 1;
            first = 1;
            break;
        case 7:
            first = 1;
            i = n->mSecond;
            break;
        case 10:
            second = 1;
            stop = 1;
            break;
        case 14:
            second = 1;
            stop = 1;
            break;
        case 11:
            second = 1;
            i = n->mFirst;
            break;
        case 15:
            first = 1;
            second = 1;
            stop = 1;
            break;
        default:
            return;
        }
        if (first) {
            out.push_back(n->mFirst);
        }
        if (second) {
            out.push_back(n->mSecond);
        }
        if (stop) {
            return;
        }
    }
}

static void fn_8017487C(const ChunkIndex* t, const ShortBox& b, unsigned int i, ChunkIndexVector& out)
{
    // NON-MATCHING: 52 of 198 instructions differ (ours has 5 fewer), starting before the call to
    // overlaps.
    for (;;) {
        int stop = 0;
        const ChunkIndexNode* n = &t->mNodes[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(n->mLeafFlags | n->overlaps(b))) {
        case 1:
        case 9:
        case 0x11:
            i = n->mFirst;
            continue;
        case 2:
        case 6:
            i = n->mSecond;
            continue;
        case 3:
            i = n->mSecond;
            fn_8017487C(t, b, n->mFirst, out);
            continue;
        case 7:
            first = 1;
            i = n->mSecond;
            break;
        case 5:
        case 0xD:
        case 0x15:
            stop = 1;
            first = 1;
            break;
        case 0xA:
        case 0xE:
            second = 1;
            stop = 1;
            break;
        case 0xB:
            second = 1;
            i = n->mFirst;
            break;
        case 0xF:
            second = 1;
            stop = 1;
            first = 1;
            break;
        default:
            return;
        }
        if (first) {
            out.push_back(n->mFirst);
        }
        if (second) {
            out.push_back(n->mSecond);
        }
        if (stop) {
            return;
        }
    }
}

// The chunks that contain a point
// 0x80174B94
unsigned long findChunksAtPoint(const ChunkIndex* index, const short* point, ChunkIndexVector& out)
{
    out.clear();
    if (!index->mNodeCount) {
        return 0;
    }
    fn_80174594(index, point, 0, out);
    return out.mSize;
}

// The chunks that overlap a box
// 0x80174C70
unsigned long findChunksInBox(const ChunkIndex* index, const ShortBox& box, ChunkIndexVector& out)
{
    out.clear();
    if (!index->mNodeCount) {
        return 0;
    }
    fn_8017487C(index, box, 0, out);
    return out.mSize;
}

// Sets a box's corners
static inline void fn_80174D4C_inline(AABox& b, const Vec& lo, const Vec& hi)
{
    b.mMin = lo;
    b.mMax = hi;
}

void fn_80174D4C(const ChunkIndex* t, AABox& out)
{
    // NON-MATCHING: 56 of 126 instructions differ (ours has 6 more).
    if (t->mNodeCount) {
        const ChunkIndexNode& n = t->mNodes[0];
        fn_80174D4C_inline(out, Vec((n.mMin1[0] < n.mMin0[0] ? n.mMin1[0] : n.mMin0[0]), (n.mMin1[1] < n.mMin0[1] ? n.mMin1[1] : n.mMin0[1]),
                                 (n.mMin1[2] < n.mMin0[2] ? n.mMin1[2] : n.mMin0[2])),
                           Vec((n.mMax0[0] < n.mMax1[0] ? n.mMax1[0] : n.mMax0[0]), (n.mMax0[1] < n.mMax1[1] ? n.mMax1[1] : n.mMax0[1]),
                                 (n.mMax0[2] < n.mMax1[2] ? n.mMax1[2] : n.mMax0[2])));
    } else {
        out.makeEmpty();
    }
}

static void fn_80174F2C(const ChunkIndex* t, const OrientedBox& b, const ChunkIndexNode* n,
                        ChunkIndexVector& out)
{
    // NON-MATCHING: 8 of 137 instructions differ, starting before the call to fn_80174F2C.
    int m = b.fn_80180214(*n);
    if (m & 1) {
        if (n->mLeafFlags & 4) {
            out.push_back(n->mFirst);
        } else {
            fn_80174F2C(t, b, &t->mNodes[n->mFirst], out);
        }
    }
    if (m & 2) {
        if (n->mLeafFlags & 8) {
            out.push_back(n->mSecond);
        } else {
            fn_80174F2C(t, b, &t->mNodes[n->mSecond], out);
        }
    }
}

// 0x80175150
void setNodeCount(ChunkIndex* index, int count)
{
    index->mNodeCount = count;
}

// 0x80175158
ChunkIndexNode* getNodes(ChunkIndex* index)
{
    return index->mNodes;
}

// 0x80175160
// The chunks that an oriented box overlaps
unsigned long findChunksInOrientedBox(const ChunkIndex* index, const OrientedBox& box, ChunkIndexVector& out)
{
    fn_80174F2C(index, box, index->mNodes, out);
    return out.mSize;
}
