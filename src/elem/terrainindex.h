#ifndef ELEM_TERRAININDEX_H
#define ELEM_TERRAININDEX_H
// The file name is made up (the original's isn't known).
// The spatial index of a terrain (elem/terrainindex.cpp): a tree of node pairs whose leaves are the
// terrain's chunks; queries collect the chunks' indices into a scratch vector and return how many
// there are. The names are made up; the unmatched walks keep their address names.
#include "elem/bent/boxtree.h"

// A node: the bounds of its two children, which may be leaves
struct ChunkIndexNode : ShortBoxPair {
    /* 0x00 ShortBoxPair */
    /* 0x18 */ unsigned short mFirst;  // child: a node, or a leaf's chunk
    /* 0x1A */ unsigned short mSecond;
    /* 0x1C */ unsigned char mLeafFlags;  // 4: the first is a leaf, 8: the second
    /* 0x1D */ char unk1D[3];
};

struct ChunkIndex {
    /* 0x0 */ int mNodeCount;  // 0 when empty
    /* 0x4 */ int unk4;
    /* 0x8 */ ChunkIndexNode mNodes[1];  // the root first
};

unsigned long findChunksAtPoint(const ChunkIndex* index, const short* point, ScratchVector<int>& out);
unsigned long findChunksInBox(const ChunkIndex* index, const ShortBox& box, ScratchVector<int>& out);
void fn_80174D4C(const ChunkIndex* index, AABox& out);  // the bounds
unsigned long findChunksInOrientedBox(const ChunkIndex* index, const OrientedBox& box, ScratchVector<int>& out);

#endif
