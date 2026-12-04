#ifndef ELEM_MUD_SHAREDVAR_H
#define ELEM_MUD_SHAREDVAR_H
// The file name is made up (the original's isn't known).
// A handle to a named shared variable (elem/mud/sharedvar.cpp; its setter is in
// elem/mud/sharedvarset.cpp)
#include "elem/mud/shared.h"

class SharedVarHandle {
public:
    SharedVarHandle();
    SharedVarHandle(const char* name);
    SharedVarHandle(const char* name, float value);
    SharedVarHandle(const SharedVarHandle& other);  // never defined: it makes the handle BLKmode, so a
                                              // temporary's address is used directly at each call
    void bind(const char* name, float value);  // if it isn't bound yet
    static void setNamed(const char* name, float value);
    float get();
    SharedVarHandle& set(float value);  // if it's bound

    /* 0x00 */ SharedVar* mVar;
};

#endif
