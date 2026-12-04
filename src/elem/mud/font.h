#ifndef ELEM_MUD_FONT_H
#define ELEM_MUD_FONT_H
// The file name is made up (the original's isn't known).
// A bitmap font resource ('font', elem/mud/font.cpp)
#include "elem/bent/vecmath.h"

// Where drawn text ends (what elem/mud/menus.cpp's text drawing returns)
struct TextEnd {
    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
};

struct Glyph {
    /* 0x00 */ float mU0;  // texture coordinates
    /* 0x04 */ float mV0;
    /* 0x08 */ float mU1;
    /* 0x0C */ float mV1;
    /* 0x10 */ short mX;  // in texels
    /* 0x12 */ short mY;
    /* 0x14 */ short mWidth;
    /* 0x16 */ short mHeight;
    /* 0x18 */ short mAdvance;
    /* 0x1A */ char unk1A[0x6];
};

// A self-relative array: its number of elements and where they are
struct FontArray {
    const char* begin() const { return (const char*)&mOffset + mOffset; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;  // self-relative
};

// The glyphs of a run of characters
struct GlyphRange {
    /* 0x00 */ unsigned short mFirst;  // the first character
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ FontArray mGlyphs;
};

class Font {
public:
    float getWideTextWidth(const int* text);  // the width of a wide string
    float getWideTextWidthN(const int* text, int count);
    const Glyph& getGlyph(char c);
    const Glyph& getGlyphByCode(int code);
    float getTextWidth(const char* text);
    float getTextWidth(const char* text, int count);  // of the first count characters

    inline const Glyph& findGlyph(int code);

    /* 0x00 */ int mTexture;  // self-relative, 1 for none
    /* 0x04 */ int mHeight;  // a line is mHeight + mLineGap
    /* 0x08 */ int mBaseline;  // where the first line starts, below the top
    /* 0x0C */ char unkC[0x8];
    /* 0x14 */ int mLineGap;
    /* 0x18 */ FontArray mRanges;  // of GlyphRange, by character
};

void drawGlyph(const Glyph& glyph, const Vec& pos, const Vec& up, const Vec& right);
void selectFont(Font* font, const void* color);

#endif
