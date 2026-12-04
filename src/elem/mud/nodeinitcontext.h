#ifndef ELEM_MUD_NODEINITCONTEXT_H
#define ELEM_MUD_NODEINITCONTEXT_H
// The file name is made up (the original's isn't known).
// What a node's init and postInit get (elem/mud/nodegraph.cpp builds it). Not in nodegraph.h,
// which is #pragma interface: nodegraph.cpp would emit the constructor.
#include <map>
#include "elem/mud/nodegraph.h"

struct NodeInitContext {
    NodeInitContext(int parent, PointerRemap* remap, const CellList& cells, NodeAllocator* allocator)
        : mParent((void*)parent), mRemap(remap), mCells(cells), mAllocator(allocator)
    {
    }

    /* 0x00 */ void* mParent;  // what the graph belongs to (an effect graph's parent, a body)
    /* 0x04 */ PointerRemap* mRemap;  // the graph's pointer remap (only for init, not postInit)
    /* 0x08 */ CellList mCells;
    /* 0x14 */ char unk14[0x4];
    /* 0x18 */ NodeAllocator* mAllocator;
};

#endif
