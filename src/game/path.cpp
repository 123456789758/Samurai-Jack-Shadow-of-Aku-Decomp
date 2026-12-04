#line 2 "c:/ad/jack/src/game/path.cpp"
// The file name is made up (the original's isn't known).
// The paths by name (game/path.h). The names are made up, and the unmatched functions
// keep their address names.
#include <new>
#include <map>
#include <string.h>
#include "game/path.h"

struct CStrLess {
    bool operator()(const char* a, const char* b) const { return strcmp(a, b) < 0; }
};

std::map<const char*, Path*, CStrLess> g_paths;

// 0x800ECB38
void Path::registerPath(const char* name)
{
    g_paths[name] = this;
}

// 0x800ECC20
void Path::unregisterPath()
{
    std::map<const char*, Path*, CStrLess>::iterator it;
    for (it = g_paths.begin(); it != g_paths.end(); ++it) {
        if (it->second == this) {
            g_paths.erase(it);
            return;
        }
    }
}

// 0x800ECCE8
Path* findPath(const char* name)
{
    std::map<const char*, Path*, CStrLess>::const_iterator it = g_paths.find(name);
    if (it == g_paths.end()) {
        return 0;
    }
    return it->second;
}

// 0x800EDED0
Path::~Path()
{
    unregisterPath();
}
