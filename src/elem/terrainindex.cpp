#line 2 "c:/ad/jack/src/elem/terrainindex.cpp"
// The file name is made up (the original's isn't known).
// The spatial index of a terrain: walks of the node tree for a point, a box and an oriented box,
// and the bounds of the whole. The node tests give one bit per child it touches; with the node's
// leaf flags that decides which children are collected and which are walked. The names are made
// up.
#include <new>
#include <stl/_algobase.h>
#include "elem/terrainindex.h"

typedef ScratchVector<int> ChunkIndexVector;

// 0x80174594
static void findAtPoint(const ChunkIndex* index, const short* point, unsigned int i, ChunkIndexVector& out)
{
    // NON-MATCHING: 36 of 186 instructions differ, starting before the call to contains.
    for (;;) {
        int stop = 0;
        const ChunkIndexNode* node = &index->mNodes[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(node->mLeafFlags | node->contains(point))) {
        case 3:
            i = node->mSecond;
            findAtPoint(index, point, node->mFirst, out);
            continue;
        case 1:
        case 9:
            i = node->mFirst;
            continue;
        case 2:
        case 6:
            i = node->mSecond;
            continue;
        case 5:
        case 13:
            stop = 1;
            first = 1;
            break;
        case 7:
            first = 1;
            i = node->mSecond;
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
            i = node->mFirst;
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
            out.push_back(node->mFirst);
        }
        if (second) {
            out.push_back(node->mSecond);
        }
        if (stop) {
            return;
        }
    }
}

// 0x8017487C
static void findInShortBox(const ChunkIndex* index, const ShortBox& box, unsigned int i, ChunkIndexVector& out)
{
    // NON-MATCHING: 52 of 198 instructions differ (ours has 5 fewer), starting before the call to
    // overlaps.
    for (;;) {
        int stop = 0;
        const ChunkIndexNode* node = &index->mNodes[i];
        int first = 0;
        int second = 0;
        switch ((unsigned int)(node->mLeafFlags | node->overlaps(box))) {
        case 1:
        case 9:
        case 0x11:
            i = node->mFirst;
            continue;
        case 2:
        case 6:
            i = node->mSecond;
            continue;
        case 3:
            i = node->mSecond;
            findInShortBox(index, box, node->mFirst, out);
            continue;
        case 7:
            first = 1;
            i = node->mSecond;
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
            i = node->mFirst;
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
            out.push_back(node->mFirst);
        }
        if (second) {
            out.push_back(node->mSecond);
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
    findAtPoint(index, point, 0, out);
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
    findInShortBox(index, box, 0, out);
    return out.mSize;
}

// Sets a box's corners
static inline void setCorners(AABox& box, const Vec& low, const Vec& high)
{
    box.mMin = low;
    box.mMax = high;
}

// 0x80174D4C
void getBounds(const ChunkIndex* index, AABox& out)
{
    // NON-MATCHING: 56 of 126 instructions differ (ours has 6 more).
    if (index->mNodeCount) {
        const ChunkIndexNode& root = index->mNodes[0];
        setCorners(out, Vec((root.mMin1[0] < root.mMin0[0] ? root.mMin1[0] : root.mMin0[0]), (root.mMin1[1] < root.mMin0[1] ? root.mMin1[1] : root.mMin0[1]),
                                 (root.mMin1[2] < root.mMin0[2] ? root.mMin1[2] : root.mMin0[2])),
                           Vec((root.mMax0[0] < root.mMax1[0] ? root.mMax1[0] : root.mMax0[0]), (root.mMax0[1] < root.mMax1[1] ? root.mMax1[1] : root.mMax0[1]),
                                 (root.mMax0[2] < root.mMax1[2] ? root.mMax1[2] : root.mMax0[2])));
    } else {
        out.makeEmpty();
    }
}

// 0x80174F2C
static void findInOrientedBox(const ChunkIndex* index, const OrientedBox& box, const ChunkIndexNode* node,
                        ChunkIndexVector& out)
{
    // NON-MATCHING: 8 of 137 instructions differ, starting before the call to findInOrientedBox.
    int which = box.whichOverlaps(*node);
    if (which & 1) {
        if (node->mLeafFlags & 4) {
            out.push_back(node->mFirst);
        } else {
            findInOrientedBox(index, box, &index->mNodes[node->mFirst], out);
        }
    }
    if (which & 2) {
        if (node->mLeafFlags & 8) {
            out.push_back(node->mSecond);
        } else {
            findInOrientedBox(index, box, &index->mNodes[node->mSecond], out);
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
    findInOrientedBox(index, box, index->mNodes, out);
    return out.mSize;
}
