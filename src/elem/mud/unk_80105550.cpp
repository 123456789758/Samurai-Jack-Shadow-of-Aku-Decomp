#line 2 "c:/ad/jack/src/elem/mud/unk_80105550.cpp"
// The shared float handle's setter, and a wrapper for setting up the collision group names. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_801053E8.h"

void fn_800FEC74();  // registers the collision group names (elem/mud/unk_800FEB80.cpp)

Class_801053E8& Class_801053E8::fn_80105550(float v)
{
    if (unk0) {
        unk0->fn_80140FD8_inline(v);
    }
    return *this;
}

void fn_801055A0()
{
    fn_800FEC74();
}
