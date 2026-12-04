#pragma implementation "effecthost.h"
#line 2 "c:/ad/jack/src/elem/mud/effecthost.cpp"
// The file name is made up (the original's isn't known).
// The effect host's defaults (elem/mud/effecthost.h; they are all small, so they all follow the
// static initializer).
#include "elem/macros.h"
#include <new>
#include "elem/mud/effecthost.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// 0x800FDAD4
int EffectHost::findBone(const char* name)
{
    return 0;
}

// 0x800FDADC
void EffectHost::getBone(int bone, BoneInfo* out)
{
    out->mHasMatrix = 0;
    out->mValid = 0;
}

// 0x800FDAEC
void EffectHost::getMatrix(Mat& out)
{
}

// 0x800FDAF0
void EffectHost::getControls(float* out)
{
}

// 0x800FDAF4
void EffectHost::setControls(const float* values)
{
}
