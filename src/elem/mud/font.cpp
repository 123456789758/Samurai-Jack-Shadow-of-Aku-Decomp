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

// 0x800FFE88
float Font::getWideTextWidth(const int* text)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 29 of 58 instructions differ
    // (ours has 3 more).
    float width = 0.0f;
    for (int chr = *text++; chr; chr = *text++) {
        width += findGlyph(chr).mAdvance;
    }
    return width;
}

// 0x800FFF64
float Font::getWideTextWidthN(const int* text, int count)
{
    float width = 0.0f;
    while (count-- > 0) {
        width += findGlyph(*text++).mAdvance;
    }
    return width;
}

#include "elem/mud/material.h"  // TexCoordPair

void addQuad(const Vec& point0, const TexCoordPair& uv0, const Vec& point1, const TexCoordPair& uv1,
                 const Vec& point2, const TexCoordPair& uv2, const Vec& point3, const TexCoordPair& uv3);

// 0x80100058
// Draws a glyph at pos, with right and up as the axes of one texel
void drawGlyph(const Glyph& glyph, const Vec& pos, const Vec& up, const Vec& right)
{
    float leftX = glyph.mX;
    float bottomY = glyph.mY;
    float rightX = glyph.mX + glyph.mWidth;
    float topY = glyph.mY + glyph.mHeight;
    Vec corner0 = pos + right * leftX + up * bottomY;
    Vec corner1 = pos + right * rightX + up * bottomY;
    Vec corner2 = pos + right * rightX + up * topY;
    Vec corner3 = pos + right * leftX + up * topY;
    TexCoordPair uv0(glyph.mU0, glyph.mV0);
    TexCoordPair uv1(glyph.mU1, glyph.mV0);
    TexCoordPair uv2(glyph.mU1, glyph.mV1);
    TexCoordPair uv3(glyph.mU0, glyph.mV1);
    addQuad(corner0, uv0, corner1, uv1, corner2, uv2, corner3, uv3);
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
