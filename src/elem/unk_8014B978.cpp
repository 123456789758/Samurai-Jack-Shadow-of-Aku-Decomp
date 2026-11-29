#line 2 "c:/ad/jack/src/elem/unk_8014B978.cpp"
// Screen-space drawing: a pixel orthographic projection, a transform for text aligned to the
// screen's sides, and the debug font (the first of a few that loads). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

class Class_8013EA5C;

// elem/rancid/gamecube/rancid.cpp
void fn_801692D0(int* x, int* y, int* w, int* h);  // the viewport
void fn_80169BA0(float l, float r, float b, float t, float n, float f);  // orthographic projection
void fn_80169DC8(const Quat& q, const Vec& p);  // the camera
void fn_8016A9DC(const Mat& m, int a);  // the model matrix
void fn_801952B0(Mat& m, const Vec& t);  // a translation
void fn_80195368(Mat& m, const Vec& s);  // scales it
void* fn_800625E8(const char* name, Class_8013EA5C* a);  // a font
void* fn_8013C9B0(const char* name, unsigned long type, Class_8013EA5C* a);


void fn_8014B978()
{
    Struct_8014BD20 s = fn_8014BD20();
    float w = floorf(s.unk0 * 0.5f);
    float h = floorf(s.unk4 * 0.5f);
    fn_80169BA0(-w, w, -h, h, 1.0f, -1.0f);
    fn_80169DC8(Quat(0.0f, 0.0f, 0.0f, 1.0f), Vec(0.0f, 0.0f, 0.0f));
}

// align: 0xF horizontal, 0xF0 vertical
void fn_8014BA38(unsigned long align, const Struct_8014BD20& scale)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 113 of 158 instructions differ
    // (ours has 11 fewer), starting before the call to fn_801692D0.
    int x, y, w, h;
    fn_801692D0(&x, &y, &w, &h);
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
    t.unk0 = (int)floor(fw * f + 0.5);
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
    t.unk4 = (int)floor(f * fh + 0.5f);
done:
    Mat m;
    fn_801952B0(m, t);
    fn_80195368(m, Vec(scale.unk0, scale.unk4, 1.0f));
    fn_8016A9DC(m, 0);
}

Struct_8014BD20 fn_8014BD20()
{
    int x, y, w, h;
    fn_801692D0(&x, &y, &w, &h);
    return Struct_8014BD20(w, h);
}

static int lbl_803BF1A0 = 0;
static void* lbl_803BF1A4 = 0;

void* fn_8014BDB0()
{
    // NON-MATCHING: an if/else is laid out the other way round; 27 of 44 instructions differ (ours
    // has 3 more), starting before the call to fn_800625E8.
    if (!lbl_803BF1A0) {
        lbl_803BF1A0 = 1;
        const char* names[] = {"interface/bookman old style14", "interface/courier18b", "interface/georgia14",
                               "interface/times new roman14", "interface/courier new14", 0};
        for (const char** p = names; *p; p++) {
            lbl_803BF1A4 = fn_800625E8(*p, 0);
            if (lbl_803BF1A4) {
                return lbl_803BF1A4;
            }
            lbl_803BF1A4 = 0;
        }
    }
    return lbl_803BF1A4;
}

void* fn_8014BE54(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'font', a);
}

#include "elem/unk_static48.h"
