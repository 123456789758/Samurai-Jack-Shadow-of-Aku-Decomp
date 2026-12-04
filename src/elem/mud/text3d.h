#ifndef ELEM_MUD_TEXT3D_H
#define ELEM_MUD_TEXT3D_H
// The file name is made up (the original's isn't known).
// Text drawn with a font in 3D (elem/mud/text3d.cpp)
#include "elem/bent/vecmath.h"

class Font;  // a font (elem/mud/font.h)

// Where the next character goes: it moves along mRight, and down mUp for new lines
struct TextCursor {
    TextCursor(Font* font, const Vec& start)  // facing the screen
        : mFont(font), mLineStart(start), mPosition(start), mUp(0.0f, 1.0f, 0.0f), mRight(1.0f, 0.0f, 0.0f)
    {
    }
    TextCursor(Font* font, const Vec& lineStart, const Vec& position, const Vec& up, const Vec& right)
        : mFont(font), mLineStart(lineStart), mPosition(position), mUp(up), mRight(right)
    {
    }

    /* 0x00 */ Font* mFont;
    /* 0x04 */ Vec mLineStart;
    /* 0x10 */ Vec mPosition;
    /* 0x1C */ Vec mUp;     // one texel
    /* 0x28 */ Vec mRight;  // one texel
};

void drawText3D(TextCursor& cursor, const char* text);
void drawWideText3D(TextCursor& cursor, const int* text);
void printText3D(TextCursor& cursor, const char* format, ...);
void newLines(TextCursor& cursor, int count);
Vec drawGlyphs(Font* font, const Vec& position, const Vec& up, const Vec& right, const char* begin,
               const char* end);
Vec drawWideGlyphs(Font* font, const Vec& position, const Vec& up, const Vec& right, const int* begin,
                   const int* end);

#endif
