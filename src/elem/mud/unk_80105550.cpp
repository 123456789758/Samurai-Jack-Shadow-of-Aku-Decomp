#line 2 "c:/ad/jack/src/elem/mud/unk_80105550.cpp"
// The shared variable handle's setter, and a wrapper for setting up the collision group names.
#include <new>
#include "elem/mud/unk_801053E8.h"

void initCollisionGroups();  // registers the collision group names (elem/mud/unk_800FEB80.cpp)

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
