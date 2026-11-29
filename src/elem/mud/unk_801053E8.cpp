#line 2 "c:/ad/jack/src/elem/mud/unk_801053E8.cpp"
// A handle to a named shared float variable. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_801053E8.h"
#include "elem/unk_nodealloc.h"

Class_801053E8::Class_801053E8()
{
    unk0 = 0;
}

Class_801053E8::Class_801053E8(const char* name)
{
    unk0 = fn_80141108(name);
}

Class_801053E8::Class_801053E8(const char* name, float v)
{
    unk0 = fn_80141108(name);
    unk0->fn_80140FD8_inline(v);
}

void Class_801053E8::fn_80105488(const char* name, float v)
{
    if (!unk0) {
        unk0 = fn_80141108(name);
        unk0->fn_80140FD8_inline(v);
    }
}

void Class_801053E8::fn_801054EC(const char* name, float v)
{
    fn_80141108(name)->fn_80140FD8_inline(v);
}

float Class_801053E8::fn_80105530()
{
    Class_80140FD8* v = unk0;
    if (v) {
        return v->unk0;
    }
    return 0.0f;
}

#include "elem/unk_static88.h"
