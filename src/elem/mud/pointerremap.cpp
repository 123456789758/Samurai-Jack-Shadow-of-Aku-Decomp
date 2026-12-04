#line 2 "c:/ad/jack/src/elem/mud/pointerremap.cpp"
// The file name is made up (the original's isn't known).
// A remapping of pointers (a shared resource to an instance's own copy, e.g. shaders) kept in a
// map.
#include <new>
#include <map>
#include "elem/mud/pointerremap.h"


// 0x80140190
void addRemap(PointerRemap& remap, const void* from, void* to)
{
    remap[from] = to;
}

// 0x80140264
// What from maps to (from itself if nothing)
const void* remapPointer(const PointerRemap& remap, const void* from)
{
    PointerRemap::const_iterator it = remap.find(from);
    if (it != remap.end()) {
        return (*it).second;
    }
    return from;
}
