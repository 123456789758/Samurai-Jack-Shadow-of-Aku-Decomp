#ifndef ELEM_MUD_POINTERREMAP_H
#define ELEM_MUD_POINTERREMAP_H
// A node graph's pointer remap: its own copies of shared resources, by the original's address
// (elem/mud/unk_80140190.cpp). The keys are pointers: the map's insert compares them unsigned.
#include <map>

typedef std::map<const void*, void*> PointerRemap;

void addRemap(PointerRemap& remap, const void* from, void* to);
const void* remapPointer(const PointerRemap& remap, const void* from);  // from itself if not there

#endif
