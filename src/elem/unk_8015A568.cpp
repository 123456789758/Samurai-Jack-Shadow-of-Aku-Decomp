#line 2 "c:/ad/jack/src/elem/unk_8015A568.cpp"
// Tests on what a platform tells its listener (elem/mud/platform.h). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include "elem/mud/platform.h"

int fn_8015A568(const Struct_8012988C* e)
{
    return e->unk8 > 0.0f;
}

int fn_8015A584(const Struct_8012988C* e)
{
    int r = 0;
    if (fn_8015A568(e) && e->unkC.i != 0) {
        r = 1;
    }
    return r;
}

int fn_8015A5C0(const Struct_8012988C* e)
{
    int r = 0;
    if (!(e->unk8 > 0.0f) && e->unkC.i != 0) {
        r = 1;
    }
    return r;
}
