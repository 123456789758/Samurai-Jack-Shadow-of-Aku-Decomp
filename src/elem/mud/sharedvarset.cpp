#line 2 "c:/ad/jack/src/elem/mud/sharedvarset.cpp"
// The file name is made up (the original's isn't known).
// The shared variable handle's setter, and a wrapper for setting up the collision group names.
#include <new>
#include "elem/mud/sharedvar.h"

void initCollisionGroups();  // registers the collision group names (elem/mud/collisiongroups.cpp)

// 0x80105550
SharedVarHandle& SharedVarHandle::set(float value)
{
    if (mVar) {
        mVar->set(value);
    }
    return *this;
}

// 0x801055A0
void setupCollisionGroups()
{
    initCollisionGroups();
}
