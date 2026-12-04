#line 2 "c:/ad/jack/src/elem/twig/table.cpp"
// Config tables ('tabl' resources): rows of cells under column labels, the first column naming
// the row; a cell is empty, a number (its bits shifted right, the top two bits differing) or a
// string (self-relative). Table follows the file name; columnLabels, nrows, error_double and
// error_char are real (assertion texts), the other names are made up in their style.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('t', 'a', 'b', 'l'), 4, 0x20);

// A self-relative array
template <class T>
struct TableArray {
    int size() const { return mCount; }
    const T& operator[](int i) const { return ((const T*)((const char*)&mOffset + mOffset))[i]; }

    /* 0x0 */ int mCount;
    /* 0x4 */ int mOffset;  // self-relative
};

// A self-relative string
struct TableString {
    const char* get() const { return (const char*)this + mOffset; }

    /* 0x0 */ int mOffset;
};

class Table {
public:
    float getNumber(int row, int col, const float& def) const;
    const char* getString(int row, int col, const char* def) const;
    int findRow(const char* name) const;  // the row with this name (in the first column)
    int findColumn(const char* name) const;  // the column with this label

    /* 0x0 */ TableArray<TableString> columnLabels;  // real (assert)
    /* 0x8 */ int nrows;  // real (assert)
    /* 0xC */ TableArray<unsigned long> cells;  // nrows rows of columnLabels.size() cells
};

static const float error_double = 0.0f;  // real (assert): no default
static const char error_char = 0;  // real (assert)

// 0x8017404C
float Table::getNumber(int row, int col, const float& def) const
{
    if (row < 0 || col < 0) {
        ELEM_ASSERT_MSG(56, &def!=&error_double, "missing entry in config table");
        return def;
    }
    ELEM_ASSERT(60, row < nrows);
    ELEM_ASSERT(61, col < columnLabels.size());
    const unsigned long& cell = cells[row * columnLabels.size() + col];
    if (cell == 0) {
        return def;
    }
    int num = (cell & 0x80000000) != ((cell << 1) & 0x80000000);
    unsigned long bits = cell << 1;
    if (!num) {
        fatalError("expecting number for %s/%s (%d/%d)\ngot '%s'\n", getString(row, 0, &error_char),
                    columnLabels[col].get(), row, col, (const char*)&cell + cell);
    }
    return *(float*)&bits;
}

// A number's bits read as a float
static inline float numberBits(const unsigned long& bits)
{
    return *(const float*)&bits;
}

// 0x80174228
const char* Table::getString(int row, int col, const char* def) const
{
    if (row < 0 || col < 0) {
        ELEM_ASSERT_MSG(84, def!=&error_char, "missing entry in config table");
        return def;
    }
    ELEM_ASSERT(88, row < nrows);
    ELEM_ASSERT(89, col < columnLabels.size());
    const unsigned long& cell = cells[row * columnLabels.size() + col];
    if (cell == 0) {
        return def != &error_char ? def : "";
    }
    if ((cell & 0x80000000) != (cell & 0x40000000) << 1) {
        fatalError("expecting string for %s/%s (%d/%d)\ngot %g\n", getString(row, 0, &error_char),
                    columnLabels[col].get(), row, col, numberBits(cell << 1));
    }
    return (const char*)&cell + cell;
}

// 0x80174450
int Table::findRow(const char* name) const
{
    if (!name || !*name) {
        return -1;
    }
    for (int i = 0; i < nrows; i++) {
        if (!strcmp(getString(i, 0, &error_char), name)) {
            return i;
        }
    }
    return -1;
}

// 0x801744E0
int Table::findColumn(const char* name) const
{
    for (int i = 0; i < columnLabels.size(); i++) {
        if (!strcmp(columnLabels[i].get(), name)) {
            return i;
        }
    }
    return -1;
}
