#line 2 "c:/ad/jack/src/elem/mud/unk_80140190.cpp"
// A remapping of pointers (a shared resource to an instance's own copy, e.g. shaders) kept in a
// map. All names are placeholders (see CLAUDE.md).
#include <new>
#include <map>

typedef std::map<const void*, void*> Map_80140190;

void fn_80140190(Map_80140190& m, const void* from, void* to)
{
    m[from] = to;
}

// What from maps to (from itself if nothing)
const void* fn_80140264(const Map_80140190& m, const void* from)
{
    Map_80140190::const_iterator it = m.find(from);
    if (it != m.end()) {
        return (*it).second;
    }
    return from;
}
