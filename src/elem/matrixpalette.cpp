#line 2 "c:/ad/jack/src/elem/matrixpalette.cpp"
// The file name is made up (the original's isn't known).
// The matrix palette's setters: a 4x4 matrix is stored as its first three columns, optionally
// mirrored. The names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/bent/vecmath.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

extern float g_matrixPalette[256][4][3];  // elem/immediate.cpp

// NON-MATCHING (file): in the original this and setPaletteProductMirrored are too big to be inlinable (they come
// before the static initializer), and this one is static (the _GLOBAL_.I stub is keyed to
// setPaletteProductMirrored); here both are deferred, and a static deferred function nothing calls is dropped
// 0x8015E9EC
void setPaletteMatrix(int index, const float matrix[4][4])
{
    float (*out)[3] = g_matrixPalette[index];
    for (int row = 0; row < 4; row++) {
        // the third column through the matrix's by-value row (a stack copy of the row)
        out[row][0] = matrix[row][0];
        out[row][1] = matrix[row][1];
        out[row][2] = ((const Mat*)matrix)->getRow(row)[2];
    }
}

// 0x8015EA58
// A joint's matrix through its bind matrix, mirrored
void setPaletteProductMirrored(int index, const float bind[4][4], const float matrix[4][4])
{
    float product[4][4];
    const float (*rows)[4] = product;
    PSMTX44Concat(bind, matrix, product);
    float (*out)[3] = g_matrixPalette[index];
    for (int row = 0; row < 4; row++) {
        out[row][0] = rows[row][0];
        out[row][1] = rows[row][1];
        out[row][2] = rows[row][2];
    }
    // mirrored
    out[0][1] = -out[0][1];
    out[1][0] = -out[1][0];
    out[0][2] = -out[0][2];
    out[2][0] = -out[2][0];
    out[3][0] = -out[3][0];
}

// 0x8015EB6C
void beginPalette(int count)  // the joint count (unused)
{
}

// 0x8015EB70
// A joint's matrix through its bind matrix
void setPaletteProduct(int index, const float bind[4][4], const float matrix[4][4])
{
    float product[4][4];
    const float (*rows)[4] = product;
    PSMTX44Concat(bind, matrix, product);
    float (*out)[3] = g_matrixPalette[index];
    for (int row = 0; row < 4; row++) {
        out[row][0] = rows[row][0];
        out[row][1] = rows[row][1];
        out[row][2] = rows[row][2];
    }
}

// 0x8015EBE8
void endPalette()
{
}

// 0x8015EBEC
void fn_8015EBEC()
{
}
