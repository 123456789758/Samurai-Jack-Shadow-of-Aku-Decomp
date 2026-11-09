#line 2 "c:/ad/jack/src/elem/twig/table.cpp"
// Config tables ('tabl' resources): rows of cells under column labels, the first column naming
// the row; a cell is empty, a number (its bits shifted right, the top two bits differing) or a
// string (self-relative). Placeholder names except where the assertion texts give the real ones
// (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('tabl', 4, 0x20);

// A self-relative array
template <class T>
struct Struct_80174228_Array {
    int size() const { return unk0; }
    const T& operator[](int i) const { return ((const T*)((const char*)&unk4 + unk4))[i]; }

    int unk0;
    int unk4;
};

// A self-relative string
struct Struct_80174228_Str {
    const char* fn_80174228_inline() const { return (const char*)this + unk0; }

    int unk0;
};

class Class_80174228 {
public:
    float fn_8017404C(int row, int col, const float& def) const;  // a number
    const char* fn_80174228(int row, int col, const char* def) const;  // a string
    int fn_80174450(const char* name) const;  // the row with this name
    int fn_801744E0(const char* name) const;  // the column with this label

    Struct_80174228_Array<Struct_80174228_Str> columnLabels;
    int nrows;
    Struct_80174228_Array<unsigned long> unkC;  // the cells
};

static const float error_double = 0.0f;
static const char error_char = 0;

float Class_80174228::fn_8017404C(int row, int col, const float& def) const
{
    // NON-MATCHING: first draft
    if (row < 0 || col < 0) {
#line 56
        ELEM_ASSERT_MSG(&def!=&error_double, "missing entry in config table");
        return def;
    }
#line 60
    ELEM_ASSERT(row < nrows);
    ELEM_ASSERT(col < columnLabels.size());
    const unsigned long& w = unkC[row * columnLabels.size() + col];
    if (w == 0) {
        return def;
    }
    unsigned long bits = w << 1;
    if ((w & 0x80000000) == (bits & 0x80000000)) {
        fn_801969F4("expecting number for %s/%s (%d/%d)\ngot '%s'\n", fn_80174228(row, 0, &error_char),
                    columnLabels[col].fn_80174228_inline(), row, col, (const char*)&w + w);
    }
    return *(float*)&bits;
}

const char* Class_80174228::fn_80174228(int row, int col, const char* def) const
{
    // NON-MATCHING: first draft
    if (row < 0 || col < 0) {
#line 84
        ELEM_ASSERT_MSG(def!=&error_char, "missing entry in config table");
        return def;
    }
#line 88
    ELEM_ASSERT(row < nrows);
    ELEM_ASSERT(col < columnLabels.size());
    const unsigned long& w = unkC[row * columnLabels.size() + col];
    if (w == 0) {
        if (def == &error_char) {
            def = "";
        }
        return def;
    }
    if ((w & 0x80000000) != (w & 0x40000000) << 1) {
        unsigned long bits = w << 1;
        fn_801969F4("expecting string for %s/%s (%d/%d)\ngot %g\n", fn_80174228(row, 0, &error_char),
                    columnLabels[col].fn_80174228_inline(), row, col, *(float*)&bits);
    }
    return (const char*)&w + w;
}

int Class_80174228::fn_80174450(const char* name) const
{
    // NON-MATCHING: first draft
    if (name && *name) {
        for (int i = 0; i < nrows; i++) {
            if (!strcmp(fn_80174228(i, 0, &error_char), name)) {
                return i;
            }
        }
    }
    return -1;
}

int Class_80174228::fn_801744E0(const char* name) const
{
    for (int i = 0; i < columnLabels.size(); i++) {
        if (!strcmp(columnLabels[i].fn_80174228_inline(), name)) {
            return i;
        }
    }
    return -1;
}
