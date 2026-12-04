#ifndef ELEM_UNK_8014AA04_H
#define ELEM_UNK_8014AA04_H
// The sim objects to delete when the level is unloaded (Sim::thingsToDelete,
// elem/unk_8014AA04.cpp): things that add themselves when they are made and take themselves
// out when they are deleted. The names are made up.
#include <set>

class Thing;

class ThingSet {
public:
    void removeThing(Thing* thing);
    void addThing(Thing* thing);
    void deleteAll();

    /* 0x00 */ std::set<Thing*> mThings;
};

#endif
