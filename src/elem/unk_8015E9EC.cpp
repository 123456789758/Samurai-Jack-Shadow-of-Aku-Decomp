#line 2 "c:/ad/jack/src/elem/unk_8015E9EC.cpp"
// The matrix palette's setters: a 4x4 matrix is stored as its first three columns, optionally
// mirrored. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

extern float lbl_8037BAC8[256][4][3];  // the palette

// NON-MATCHING (file): in the original this and fn_8015EA58 are too big to be inlinable (they come
// before the static initializer), and this one is static (the _GLOBAL_.I stub is keyed to
// fn_8015EA58); here both are deferred, and a static deferred function nothing calls is dropped
void fn_8015E9EC(int i, const float m[4][4])
{
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        // the third column through the matrix's by-value row (a stack copy of the row)
        d[r][0] = m[r][0];
        d[r][1] = m[r][1];
        d[r][2] = ((const Mat*)m)->fn_80194CF0_inline2(r)[2];
    }
}

void fn_8015EA58(int i, const float a[4][4], const float b[4][4])
{
    float ab[4][4];
    const float (*p)[4] = ab;
    PSMTX44Concat(a, b, ab);
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        d[r][0] = p[r][0];
        d[r][1] = p[r][1];
        d[r][2] = p[r][2];
    }
    // mirrored
    d[0][1] = -d[0][1];
    d[1][0] = -d[1][0];
    d[0][2] = -d[0][2];
    d[2][0] = -d[2][0];
    d[3][0] = -d[3][0];
}

void fn_8015EB6C(int n)  // n (the joint count) is unused
{
}

void fn_8015EB70(int i, const float a[4][4], const float b[4][4])
{
    float ab[4][4];
    const float (*p)[4] = ab;
    PSMTX44Concat(a, b, ab);
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        d[r][0] = p[r][0];
        d[r][1] = p[r][1];
        d[r][2] = p[r][2];
    }
}

void fn_8015EBE8()
{
}

void fn_8015EBEC()
{
}
