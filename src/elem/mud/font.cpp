#line 2 "c:/ad/jack/src/elem/mud/font.cpp"
// The file name is made up (the original's isn't known).
// A bitmap font resource ('font'): glyphs by character ranges, string widths and drawing a glyph
// as a quad (elem/mud/font.h).
#include "elem/macros.h"
#include <new>
#include "elem/mud/font.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

static Glyph s_noGlyph = {0.0f};  // for characters the font doesn't have

inline const Glyph& Font::findGlyph(int code)
{
    for (int i = 0; i < mRanges.mCount; i++) {
        const GlyphRange& range = ((const GlyphRange*)mRanges.begin())[i];
        int index = code - range.mFirst;
        if (0 > index) {
            return s_noGlyph;
        }
        if (index < range.mGlyphs.mCount) {
            return ((const Glyph*)range.mGlyphs.begin())[index];
        }
    }
    return s_noGlyph;
}

float Font::fn_800FFE88(const int* s)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 29 of 58 instructions differ
    // (ours has 3 more).
    float w = 0.0f;
    for (int c = *s++; c; c = *s++) {
        w += findGlyph(c).mAdvance;
    }
    return w;
}

float Font::fn_800FFF64(const int* s, int n)
{
    float w = 0.0f;
    while (n-- > 0) {
        w += findGlyph(*s++).mAdvance;
    }
    return w;
}

#include "elem/mud/material.h"  // TexCoordPair

void addQuad(const Vec& p0, const TexCoordPair& t0, const Vec& p1, const TexCoordPair& t1,
                 const Vec& p2, const TexCoordPair& t2, const Vec& p3, const TexCoordPair& t3);

// 0x80100058
// Draws a glyph at pos, with right and up as the axes of one texel
void drawGlyph(const Glyph& glyph, const Vec& pos, const Vec& up, const Vec& right)
{
    float x0 = glyph.mX;
    float y0 = glyph.mY;
    float x1 = glyph.mX + glyph.mWidth;
    float y1 = glyph.mY + glyph.mHeight;
    Vec p0 = pos + right * x0 + up * y0;
    Vec p1 = pos + right * x1 + up * y0;
    Vec p2 = pos + right * x1 + up * y1;
    Vec p3 = pos + right * x0 + up * y1;
    TexCoordPair t0(glyph.mU0, glyph.mV0);
    TexCoordPair t1(glyph.mU1, glyph.mV0);
    TexCoordPair t2(glyph.mU1, glyph.mV1);
    TexCoordPair t3(glyph.mU0, glyph.mV1);
    addQuad(p0, t0, p1, t1, p2, t2, p3, t3);
}

// A self-relative pointer
static inline void* relative(const int* ptr)
{
    return (char*)ptr + *ptr;
}

// The font's texture (none: 0)
static inline void* textureOf(const Font* font)
{
    return font->mTexture == 1 ? 0 : relative(&font->mTexture);
}

// 0x801002D4
// Selects the font's texture with a color
void selectFont(Font* font, const void* color)
{
    void setImmediateMaterial(const Vec4& color, void* texture, float, int, int);  // elem/immediate.cpp
    setImmediateMaterial(*(const Vec4*)color, textureOf(font), 0.0f, 0, 0);
}

// 0x80100324
// A char's code, unsigned
const Glyph& Font::getGlyph(char character)
{
    int code = character;
    if (code < 0) {
        code += 0x100;
    }
    return getGlyphByCode(code);
}

// 0x80100350
// The ranges are sorted: a code before a range has no glyph
const Glyph& Font::getGlyphByCode(int code)
{
    for (int i = 0; i < mRanges.mCount; i++) {
        const GlyphRange& range = ((const GlyphRange*)mRanges.begin())[i];
        int index = code - range.mFirst;
        if (0 > index) {
            return s_noGlyph;
        }
        if (index < range.mGlyphs.mCount) {
            return ((const Glyph*)range.mGlyphs.begin())[index];
        }
    }
    return s_noGlyph;
}

// 0x801003C8
float Font::getTextWidth(const char* text)
{
    float width = 0.0f;
    char character;
    for (; (character = *text) != 0; text++) {
        width += getGlyph(character).mAdvance;
    }
    return width;
}

// 0x80100474
float Font::getTextWidth(const char* text, int count)
{
    float width = 0.0f;
    const char* next = text;
    while (count-- > 0) {
        width += getGlyph(*next).mAdvance;
        next++;
    }
    return width;
}

#include "elem/unk_static88.h"
