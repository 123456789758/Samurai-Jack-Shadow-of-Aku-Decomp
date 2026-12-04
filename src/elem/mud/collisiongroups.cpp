#line 2 "c:/ad/jack/src/elem/mud/collisiongroups.cpp"
// The file name is made up (the original's isn't known).
// Named categories (collision groups): a hash map from names to bits, and parsing a list of names.
// The built-in ones are set up by initCollisionGroups.
#include <new>
#include <string.h>
#include <hash_map>
#include "elem/bent/scratch.h"
#include "elem/bent/hash.h"

typedef std::hash_map<const char*, int, CStringHash, CStringEqual> CollisionGroupMap;

static CollisionGroupMap s_collisionGroups;

// 0x800FEB80
void addCollisionGroup(const char* name, unsigned long bits)
{
    s_collisionGroups[name] = bits;
}

// 0x800FEC74
void initCollisionGroups()
{
    s_collisionGroups["player"] = 0x1000000;
    s_collisionGroups["camera"] = 0x2000000;
    s_collisionGroups["thing"] = 0x4000000;
    s_collisionGroups["obstacle"] = 0x20000000;
    s_collisionGroups["none"] = 0;
    s_collisionGroups["all"] = 0x7FFFFFFF;
}

// 0x800FF15C
// The bits of a list of names separated by spaces (0x80000000 for an unknown name)
unsigned long parseCollisionGroups(const char* list)
{
    if (!list) {
        return 0;
    }
    unsigned long bits = 0;
    for (;;) {
        while (*list == ' ') {
            list++;
        }
        unsigned long length = strcspn(list, " ");
        if (length == 0) {
            break;
        }
        char name[0x104];
        char* namePtr = name;
        const char* next = list + length;
        unsigned long size = sizeof(name);
        strlcpy(namePtr, list, size <= length + 1 ? size : length + 1);
        list = next;
        CollisionGroupMap::iterator it = s_collisionGroups.find(name);
        if (it == s_collisionGroups.end()) {
            bits |= 0x80000000;
        } else {
            bits |= (*it).second;
        }
    }
    return bits;
}

#include "elem/unk_static88.h"
