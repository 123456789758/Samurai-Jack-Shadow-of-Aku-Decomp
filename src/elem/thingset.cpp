#line 2 "c:/ad/jack/src/elem/thingset.cpp"
// The file name is made up (the original's isn't known).
// The sim objects to delete when the level is unloaded (elem/thingset.h). The names are made
// up.
#include "elem/macros.h"
#include <new>
#include <set>
#include "elem/thing.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

#include "elem/thingset.h"

// Defined first (deferred): its set templates come before the erase's.
// 0x8014B7DC
void ThingSet::addThing(Thing* thing)
{
    std::pair<std::set<Thing*>::iterator, bool> result;  // unused
    result = mThings.insert(thing);
}

// 0x8014AA04
void ThingSet::removeThing(Thing* thing)
{
    mThings.erase(mThings.find(thing));
}

// 0x8014B83C
void ThingSet::deleteAll()
{
    std::set<Thing*>::iterator it = mThings.begin();
    while (it != mThings.end()) {
        Thing* thing = *it;
        ++it;
        if (thing) {
            delete thing;
        }
    }
}

#include "elem/unk_static48.h"
