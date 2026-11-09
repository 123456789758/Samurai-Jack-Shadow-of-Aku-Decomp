#line 2 "c:/ad/jack/src/elem/unk_801647CC.cpp"
// Texture formats: the engine's texture formats as GX texture, color index and palette formats.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

struct Struct_80164834;
extern Struct_80164834 lbl_8037F3BC;

Struct_80164834* fn_80164834()
{
    return &lbl_8037F3BC;
}

int fn_80164840(int fmt)
{
    // NON-MATCHING: first draft
    switch (fmt) {
    case 0:
        return 6;
    case 1:
        return 0;
    case 2:
        return 0xE;
    case 0x11:
        return 4;
    }
    return 6;
}

int fn_80164894(int fmt)
{
    // NON-MATCHING: first draft
    return 9;
}

int fn_801648A0(int fmt)
{
    switch (fmt) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 0;
    }
    return 1;
}
