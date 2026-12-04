#ifndef ELEM_MUD_POINTERREMAP_H
#define ELEM_MUD_POINTERREMAP_H
// The file name is made up (the original's isn't known).
// A node graph's pointer remap: its own copies of shared resources, by the original's address
// (elem/mud/pointerremap.cpp). The keys are pointers: the map's insert compares them unsigned.
#include <map>

typedef std::map<const void*, void*> PointerRemap;

void addRemap(PointerRemap& remap, const void* from, void* to);
const void* remapPointer(const PointerRemap& remap, const void* from);  // from itself if not there

#endif
