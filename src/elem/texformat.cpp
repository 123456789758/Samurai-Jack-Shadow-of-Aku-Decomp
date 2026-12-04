#line 2 "c:/ad/jack/src/elem/texformat.cpp"
// The file name is made up (the original's isn't known).
// Texture formats: the engine's texture formats as GX texture, color index and palette formats.
// The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

// The static initializer ends with an empty counted loop of 10 and the file has no storage for
// it: ten objects of a size-0 class with an empty constructor.
struct Struct_801647CC {
    Struct_801647CC() {}

    /* 0x00 */ char unk0[0];
};

static Struct_801647CC lbl_801647CC[10];

struct DrawStats;
extern DrawStats g_drawStats;

// 0x80164834
DrawStats* getDrawStats()
{
    return &g_drawStats;
}

// 0x80164840
int gxTextureFormat(int format)
{
    switch (format) {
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

// 0x80164894
int gxColorIndexFormat(int format)
{
    // The original keeps the `cmpwi` with no branch: its two returns only became identical
    // after CSE (a value computed from `format`, known to be 3 there) and were merged after
    // reload. `format + 6` stands for whatever that value was; a literal 9 drops the test.
    switch (format) {
    case 3:
        return format + 6;
    }
    return 9;
}

// 0x801648A0
int gxPaletteFormat(int format)
{
    switch (format) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 0;
    }
    return 1;
}
