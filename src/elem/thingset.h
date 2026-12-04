#ifndef ELEM_THINGSET_H
#define ELEM_THINGSET_H
// The file name is made up (the original's isn't known).
// The sim objects to delete when the level is unloaded (Sim::thingsToDelete,
// elem/thingset.cpp): things that add themselves when they are made and take themselves
// out when they are deleted. The names are made up.
#include <set>

class Thing;

class ThingSet {
public:
    // 0x800847B4: the implicit constructor
    void removeThing(Thing* thing);
    void addThing(Thing* thing);
    void deleteAll();

    /* 0x00 */ std::set<Thing*> mThings;
};

#endif
