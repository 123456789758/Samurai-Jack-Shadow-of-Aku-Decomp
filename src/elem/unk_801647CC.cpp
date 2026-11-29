#line 2 "c:/ad/jack/src/elem/unk_801647CC.cpp"
// Texture formats: the engine's texture formats as GX texture, color index and palette formats.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

// The static initializer ends with an empty counted loop of 10 and the file has no storage for
// it: ten objects of a size-0 class with an empty constructor.
struct Struct_801647CC {
    Struct_801647CC() {}

    char unk0[0];
};

static Struct_801647CC lbl_801647CC[10];

struct Struct_80164834;
extern Struct_80164834 lbl_8037F3BC;

Struct_80164834* fn_80164834()
{
    return &lbl_8037F3BC;
}

int fn_80164840(int fmt)
{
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
    // The original keeps the `cmpwi` with no branch: its two returns only became identical
    // after CSE (a value computed from `fmt`, known to be 3 there) and were merged after
    // reload. `fmt + 6` stands for whatever that value was; a literal 9 drops the test.
    switch (fmt) {
    case 3:
        return fmt + 6;
    }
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
