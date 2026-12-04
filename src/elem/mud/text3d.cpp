#line 2 "c:/ad/jack/src/elem/mud/text3d.cpp"
// The file name is made up (the original's isn't known).
// Drawing text with a font in 3D: a cursor that moves along the right axis, and down the up axis
// for new lines (elem/mud/text3d.h).
#include "elem/macros.h"
#include <new>
#include <stdarg.h>
#include "elem/mud/font.h"
#include "elem/mud/text3d.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

extern "C" int vsnprintf(char* buf, unsigned int size, const char* fmt, va_list args);

static inline float dotProduct(const Vec& first, const Vec& second)
{
    return first.mX * second.mX + first.mY * second.mY + first.mZ * second.mZ;
}

static inline Vec operator+(const Vec& first, const Vec& second)
{
    return Vec(first.mX + second.mX, first.mY + second.mY, first.mZ + second.mZ);
}

static inline Vec operator-(const Vec& first, const Vec& second)
{
    return Vec(first.mX - second.mX, first.mY - second.mY, first.mZ - second.mZ);
}

// 0x80156398
// Moves the cursor to a column (to the next line first if it's past it and wrap is set)
static void moveToColumn(TextCursor& cursor, int wrap, float column)
{
    if (wrap) {
        if (dotProduct(cursor.mPosition - cursor.mLineStart, cursor.mRight) > column * cursor.mRight.lengthSquared()) {
            newLines(cursor, 1);
        }
    }
    cursor.mPosition = cursor.mLineStart + cursor.mRight * column;
}

// 0x801568EC
// Moves the cursor down some lines (deferred, so emitted after the varargs printer; the loops
// below inline it, moveToColumn calls it)
void newLines(TextCursor& cursor, int count)
{
    cursor.mLineStart -= cursor.mUp * (float)(cursor.mFont->mHeight + cursor.mFont->mLineGap) * (float)count;
    cursor.mPosition = cursor.mLineStart;
}

// 0x801564CC
void drawText3D(TextCursor& cursor, const char* text)
{
    for (;;) {
        const char* lineEnd = text;
        while (*lineEnd && *lineEnd != '\n') {
            lineEnd++;
        }
        cursor.mPosition = drawGlyphs(cursor.mFont, cursor.mPosition, cursor.mUp, cursor.mRight, text, lineEnd);
        if (!*lineEnd) {
            break;
        }
        text = lineEnd + 1;
        newLines(cursor, 1);
    }
}

// 0x80156628
void drawWideText3D(TextCursor& cursor, const int* text)
{
    for (;;) {
        const int* lineEnd = text;
        while (*lineEnd && *lineEnd != '\n') {
            lineEnd++;
        }
        cursor.mPosition = drawWideGlyphs(cursor.mFont, cursor.mPosition, cursor.mUp, cursor.mRight, text, lineEnd);
        if (!*lineEnd) {
            break;
        }
        text = lineEnd + 1;
        newLines(cursor, 1);
    }
}

// 0x8015677C
void printText3D(TextCursor& cursor, const char* format, ...)
{
    char buf[256];
    va_list args;
    va_start(args, format);  // both calls use it (a retry gets a used list)
    if (vsnprintf(buf, sizeof(buf), format, args) < 0) {
        char* big;
        unsigned long size = 0x200;
        for (;;) {
            big = new char[size];
            if (vsnprintf(big, size, format, args) >= 0) {
                break;
            }
            size *= 2;
            delete big;
        }
        drawText3D(cursor, big);
        delete big;
    } else {
        drawText3D(cursor, buf);
    }
}

// 0x801569D8
Vec drawGlyphs(Font* font, const Vec& position, const Vec& up, const Vec& right, const char* begin,
                const char* end)
{
    Vec cursor = position;
    while (begin != end) {
        const Glyph& glyph = font->getGlyph(*begin++);
        drawGlyph(glyph, cursor, up, right);
        cursor += right * (float)glyph.mAdvance;
    }
    return cursor;
}

// 0x80156B04
Vec drawWideGlyphs(Font* font, const Vec& position, const Vec& up, const Vec& right, const int* begin,
                const int* end)
{
    Vec cursor = position;
    while (begin != end) {
        const Glyph& glyph = font->getGlyphByCode(*begin++);
        drawGlyph(glyph, cursor, up, right);
        cursor += right * (float)glyph.mAdvance;
    }
    return cursor;
}
