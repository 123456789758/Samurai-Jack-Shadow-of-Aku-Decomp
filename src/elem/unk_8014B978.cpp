#line 2 "c:/ad/jack/src/elem/unk_8014B978.cpp"
// Screen-space drawing: a pixel orthographic projection, a transform for text aligned to the
// screen's sides, and the debug font (the first of a few that loads). The names are made up.
#include "elem/macros.h"
#include <new>
#include <math.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

class ResourceSet;

// elem/rancid/gamecube/rancid.cpp
void getViewport(int* x, int* y, int* width, int* height);  // the viewport
void fn_80169BA0(float left, float right, float bottom, float top, float near, float far);
void setViewTransform(const Quat& rotation, const Vec& pos);  // the camera
void setModelMatrix(const Mat& matrix, int unused);  // the model matrix
void makeTranslation(Mat& matrix, const Vec& offset);
void scaleRows(Mat& matrix, const Vec& scale);
void* fn_800625E8(const char* name, ResourceSet* fileSet);  // a font
void* findResource(const char* name, unsigned long type, ResourceSet* fileSet);


// 0x8014B978
// A projection in pixels, with the origin at the screen's centre
void setupScreenProjection()
{
    Size2D size = getScreenSize();
    float halfWidth = floorf(size.mWidth * 0.5f);
    float halfHeight = floorf(size.mHeight * 0.5f);
    fn_80169BA0(-halfWidth, halfWidth, -halfHeight, halfHeight, 1.0f, -1.0f);
    setViewTransform(Quat(0.0f, 0.0f, 0.0f, 1.0f), Vec(0.0f, 0.0f, 0.0f));
}

// align: 0xF horizontal, 0xF0 vertical
void fn_8014BA38(unsigned long align, const Size2D& scale)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 113 of 158 instructions differ
    // (ours has 11 fewer), starting before the call to getViewport.
    int x, y, w, h;
    getViewport(&x, &y, &w, &h);
    float fw = w;
    float fh = h;
    Vec t(0.0f, 0.0f, 0.0f);
    float f;
    switch (align & 0xF) {
    case 0:
        goto vertical;
    case 3:
        f = -0.5f;
        break;
    case 1:
        f = -0.4f;
        break;
    case 2:
        f = 0.4f;
        break;
    case 4:
        f = 0.5f;
        break;
    default:
        goto vertical;
    }
    t.mX = (int)floor(fw * f + 0.5);
vertical:
    switch (align & 0xF0) {
    case 0x10:
        f = -0.4f;
        break;
    case 0x30:
        f = -0.5f;
        break;
    case 0x20:
        f = 0.4f;
        break;
    case 0x40:
        f = 0.5f;
        break;
    default:
        goto done;
    }
    t.mY = (int)floor(f * fh + 0.5f);
done:
    Mat m;
    makeTranslation(m, t);
    scaleRows(m, Vec(scale.mWidth, scale.mHeight, 1.0f));
    setModelMatrix(m, 0);
}

// 0x8014BD20
Size2D getScreenSize()
{
    int x, y, width, height;
    getViewport(&x, &y, &width, &height);
    return Size2D(width, height);
}

static int s_debugFontTried = 0;
static void* s_debugFont = 0;  // the first of the fonts below that loads

void* fn_8014BDB0()
{
    // NON-MATCHING: an if/else is laid out the other way round; 27 of 44 instructions differ (ours
    // has 3 more), starting before the call to fn_800625E8.
    if (!s_debugFontTried) {
        s_debugFontTried = 1;
        const char* names[] = {"interface/bookman old style14", "interface/courier18b", "interface/georgia14",
                               "interface/times new roman14", "interface/courier new14", 0};
        for (const char** p = names; *p; p++) {
            s_debugFont = fn_800625E8(*p, 0);
            if (s_debugFont) {
                return s_debugFont;
            }
            s_debugFont = 0;
        }
    }
    return s_debugFont;
}

// 0x8014BE54
// This file's copy of the font lookup (calls go to the first copy, fn_800625E8)
void* fn_8014BE54(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), fileSet);
}

#include "elem/unk_static48.h"
