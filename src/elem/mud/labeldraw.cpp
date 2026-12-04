#line 2 "c:/ad/jack/src/elem/mud/labeldraw.cpp"
// The file name is made up (the original's isn't known).
// Draws the 3D label list (elem/bent/labels.cpp) as camera-facing text, sized by distance.
#include "elem/macros.h"
#include <new>
#include "elem/bent/labels.h"
#include "elem/mud/text3d.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class Font;  // a font (elem/mud/font.h)

extern Mat g_view;  // the camera's view matrix
extern Vec g_eye;  // the camera's position

void setModelMatrix(const Mat& m, int a);
void invertMatrix(const Mat& in, Mat& out);  // inverse
Font* getDefaultFont();              // the default font
void selectFont(Font* f, const void* color);  // sets the colour
void flushImmediate();

static int s_fontLoaded = 0;
static Font* s_labelFont;

static inline float clampBetween(float value, float low, float high)
{
    return value > low ? (value < high ? value : high) : low;
}

// 0x800FD5E0
void drawLabels()
{
    std::vector<Label>& list = getLabels();
    if (!s_fontLoaded) {
        s_labelFont = getDefaultFont();
        s_fontLoaded = 1;
    }
    if (s_labelFont) {
        setModelMatrix(g_identity, 0);
        Mat view = g_view;
        Mat& viewRef = view;
        invertMatrix(viewRef, viewRef);
        Vec right(viewRef.mValues[0][0], viewRef.mValues[0][1], viewRef.mValues[0][2]);
        Vec up(viewRef.mValues[1][0], viewRef.mValues[1][1], viewRef.mValues[1][2]);
        Vec eye(g_eye);
        int count = list.size();
        for (int i = 0; i != count; i++) {
            Label& label = list[i];
            float deltaX = label.mPosition.mX - eye.mX;
            const float deltaY = label.mPosition.mY - eye.mY;
            float deltaZ = label.mPosition.mZ - eye.mZ;
            float distance = fastSqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
            float scale = clampBetween(distance, 1.0f, 15.0f) * 0.003125f;
            selectFont(s_labelFont, &label.mColor);
            TextCursor quad(s_labelFont, label.mPosition, label.mPosition, up * scale, right * scale);
            drawText3D(quad, label.mText.mText);
        }
        flushImmediate();
    }
}

// 0x800FD8BC
void clearLabels()
{
    getLabels().clear();
}

#include "elem/unk_static88.h"
