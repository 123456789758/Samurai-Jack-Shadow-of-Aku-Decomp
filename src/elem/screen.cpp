#line 2 "c:/ad/jack/src/elem/screen.cpp"
// The file name is made up (the original's isn't known).
// Screen-space drawing: a pixel orthographic projection, a transform for text aligned to the
// screen's sides, and the debug font (the first of a few that loads). The names are made up.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"
#include "elem/screen.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class ResourceSet;

// elem/rancid/gamecube/rancid.cpp
void getViewport(int* x, int* y, int* width, int* height);
void setOrtho(float left, float right, float bottom, float top, float near, float far);
void setViewTransform(const Quat& rotation, const Vec& pos);  // the camera
void setModelMatrix(const Mat& matrix, int unused);
void makeTranslation(Mat& matrix, const Vec& offset);
void scaleRows(Mat& matrix, const Vec& scale);
void* findFont(const char* name, ResourceSet* fileSet);  // a font
void* findResource(const char* name, unsigned long type, ResourceSet* fileSet);


// 0x8014B978
// A projection in pixels, with the origin at the screen's centre
void setupScreenProjection()
{
    Size2D size = getScreenSize();
    float halfWidth = floorf(size.mWidth * 0.5f);
    float halfHeight = floorf(size.mHeight * 0.5f);
    setOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, 1.0f, -1.0f);
    setViewTransform(Quat(0.0f, 0.0f, 0.0f, 1.0f), Vec(0.0f, 0.0f, 0.0f));
}

// 0x8014BA38
// align: 0xF horizontal, 0xF0 vertical
void begin2D(unsigned long align, const Size2D& scale)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 113 of 158 instructions differ
    // (ours has 11 fewer), starting before the call to getViewport.
    int left, top, width, height;
    getViewport(&left, &top, &width, &height);
    float widthF = width;
    float heightF = height;
    Vec offset(0.0f, 0.0f, 0.0f);
    float aspect;
    switch (align & 0xF) {
    case 0:
        goto vertical;
    case 3:
        aspect = -0.5f;
        break;
    case 1:
        aspect = -0.4f;
        break;
    case 2:
        aspect = 0.4f;
        break;
    case 4:
        aspect = 0.5f;
        break;
    default:
        goto vertical;
    }
    offset.mX = (int)floor(widthF * aspect + 0.5);
vertical:
    switch (align & 0xF0) {
    case 0x10:
        aspect = -0.4f;
        break;
    case 0x30:
        aspect = -0.5f;
        break;
    case 0x20:
        aspect = 0.4f;
        break;
    case 0x40:
        aspect = 0.5f;
        break;
    default:
        goto done;
    }
    offset.mY = (int)floor(aspect * heightF + 0.5f);
done:
    Mat matrix;
    makeTranslation(matrix, offset);
    scaleRows(matrix, Vec(scale.mWidth, scale.mHeight, 1.0f));
    setModelMatrix(matrix, 0);
}

// 0x8014BD20
Size2D getScreenSize()
{
    int left, top, width, height;
    getViewport(&left, &top, &width, &height);
    return Size2D(width, height);
}

static int s_debugFontTried = 0;
static void* s_debugFont = 0;  // the first of the fonts below that loads

// 0x8014BDB0
void* getDefaultFont()
{
    // NON-MATCHING: an if/else is laid out the other way round; 27 of 44 instructions differ (ours
    // has 3 more), starting before the call to findFont.
    if (!s_debugFontTried) {
        s_debugFontTried = 1;
        const char* names[] = {"interface/bookman old style14", "interface/courier18b", "interface/georgia14",
                               "interface/times new roman14", "interface/courier new14", 0};
        for (const char** name = names; *name; name++) {
            s_debugFont = findFont(*name, 0);
            if (s_debugFont) {
                return s_debugFont;
            }
            s_debugFont = 0;
        }
    }
    return s_debugFont;
}

// 0x8014BE54
// This file's copy of the font lookup (calls go to the first copy, findFont)
void* fn_8014BE54(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), fileSet);
}

#include "elem/unk_static48.h"
