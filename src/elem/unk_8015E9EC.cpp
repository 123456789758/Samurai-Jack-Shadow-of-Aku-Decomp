#line 2 "c:/ad/jack/src/elem/unk_8015E9EC.cpp"
// The matrix palette's setters: a 4x4 matrix is stored as its first three columns, optionally
// mirrored. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

extern float lbl_8037BAC8[256][4][3];  // the palette

void fn_8015E9EC(int i, const float m[4][4])
{
    // NON-MATCHING: first draft
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        d[r][0] = m[r][0];
        d[r][1] = m[r][1];
        d[r][2] = m[r][2];
    }
}

void fn_8015EA58(int i, const float a[4][4], const float b[4][4])
{
    // NON-MATCHING: first draft
    float ab[4][4];
    PSMTX44Concat(a, b, ab);
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        d[r][0] = ab[r][0];
        d[r][1] = (*(ab + r))[1];
        d[r][2] = (*(ab + r))[2];
    }
    lbl_8037BAC8[i][0][1] = -lbl_8037BAC8[i][0][1];
    lbl_8037BAC8[i][1][0] = -lbl_8037BAC8[i][1][0];
    lbl_8037BAC8[i][3][0] = -lbl_8037BAC8[i][3][0];
    lbl_8037BAC8[i][0][2] = -lbl_8037BAC8[i][0][2];
    lbl_8037BAC8[i][2][0] = -lbl_8037BAC8[i][2][0];
}

void fn_8015EB6C()
{
}

void fn_8015EB70(int i, const float a[4][4], const float b[4][4])
{
    // NON-MATCHING: first draft
    float ab[4][4];
    PSMTX44Concat(a, b, ab);
    float (*d)[3] = lbl_8037BAC8[i];
    for (int r = 0; r < 4; r++) {
        d[r][0] = ab[r][0];
        d[r][1] = ab[r][1];
        d[r][2] = ab[r][2];
    }
}

void fn_8015EBE8()
{
}

void fn_8015EBEC()
{
}
