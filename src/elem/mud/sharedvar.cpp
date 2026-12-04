#line 2 "c:/ad/jack/src/elem/mud/sharedvar.cpp"
// The file name is made up (the original's isn't known).
// A handle to a named shared variable (elem/mud/sharedvar.h).
#include <new>
#include "elem/mud/sharedvar.h"
#include "elem/unk_nodealloc.h"

// 0x801053E8
SharedVarHandle::SharedVarHandle()
{
    mVar = 0;
}

// 0x801053F4
SharedVarHandle::SharedVarHandle(const char* name)
{
    mVar = findSharedVar(name);
}

// 0x8010542C
SharedVarHandle::SharedVarHandle(const char* name, float value)
{
    mVar = findSharedVar(name);
    mVar->set(value);
}

// 0x80105488
void SharedVarHandle::bind(const char* name, float value)
{
    if (!mVar) {
        mVar = findSharedVar(name);
        mVar->set(value);
    }
}

// 0x801054EC
void SharedVarHandle::setNamed(const char* name, float value)
{
    findSharedVar(name)->set(value);
}

// 0x80105530
float SharedVarHandle::get()
{
    SharedVar* var = mVar;
    if (var) {
        return var->mValue;
    }
    return 0.0f;
}

#include "elem/unk_static88.h"
