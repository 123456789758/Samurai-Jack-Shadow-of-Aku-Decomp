#ifndef ELEM_RANCID_MESHBATCH_H
#define ELEM_RANCID_MESHBATCH_H
// The file name is made up (the original's isn't known).
// A draw call: what a material draws (elem/rancid/gamecube/rancid.cpp's fn_80166508). Sectors
// (elem/mud/sector.cpp), shadows, poly trails and the game's models fill one in. The header
// and the names are made up.
#include "elem/bent/vecmath.h"

struct MeshBatch {
    /* 0x00 */ unsigned short mFlags;  // 1 skinned, 2 a display list, 4 direct
    /* 0x02 */ short mPrimitive;  // an index into g_primitiveTypes
    /* 0x04 */ int mIndexCount;  // the number of indices, or the display list's size
    /* 0x08 */ int mVertexCount;  // the number of vertices
    /* 0x0C */ int mVertexFormat;
    /* 0x10 */ const void* mIndices;  // or the display list
    /* 0x14 */ const void* mVertices;
    /* 0x18 */ const Mat* mMatrices;
    /* 0x1C */ const float* mLevelData;  // the detail level's data
};

#endif
