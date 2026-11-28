#line 2 "c:/ad/jack/src/elem/mud/unk_800FD5E0.cpp"
// Draws the 3D label list (elem/bent/unk_80182A08.cpp) as camera-facing text, sized by distance.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80182A08.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('font', 1, 0x20);

class Class_800FFE88;  // a font (elem/mud/unk_800FFE88.h)

struct Struct_801564CC {
    Struct_801564CC(Class_800FFE88* font, const Vec& a, const Vec& b, const Vec& c, const Vec& d)
        : unk0(font), unk4(a), unk10(b), unk1C(c), unk28(d)
    {
    }

    Class_800FFE88* unk0;
    Vec unk4;
    Vec unk10;
    Vec unk1C;  // up
    Vec unk28;  // right
};

extern Mat lbl_8037F0F0;  // the camera's view matrix
extern Vec lbl_8037F094;  // the camera's position

void fn_8016A9DC(const Mat& m, int a);
void fn_8018F144(const Mat& in, Mat& out);  // inverse
Class_800FFE88* fn_8014BDB0();              // the default font
void fn_801002D4(Class_800FFE88* f, const void* color);  // sets the colour
void fn_801564CC(Struct_801564CC& q, const char* text);
void fn_8015E3B8();

static int lbl_803BEF94 = 0;
static Class_800FFE88* lbl_803C0044;

static inline float fn_800FD5E0_inline(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

// Square root, 0 for 0
static inline float fn_800FD5E0_inline2(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float h = e * lbl_803BF2F4;
    float r = (-(e * e * x - lbl_803BF300) * h) * x;
    float s;
    asm("fsel %0,%1,%2,%3" : "=f"(s) : "f"(r), "f"(r), "f"(x));
    return s;
}

void fn_800FD5E0()
{
    // NON-MATCHING: register allocation in the distance and its square root (the original's
    // first difference has x in f12 and z in f13)
    std::vector<Class_80182A08_Entry>& list = fn_8018310C();
    if (!lbl_803BEF94) {
        lbl_803C0044 = fn_8014BDB0();
        lbl_803BEF94 = 1;
    }
    if (lbl_803C0044) {
        fn_8016A9DC(lbl_8038AE7C, 0);
        Mat m0 = lbl_8037F0F0;
        Mat& m = m0;
        fn_8018F144(m, m);
        Vec right(m.unk0[0][0], m.unk0[0][1], m.unk0[0][2]);
        Vec up(m.unk0[1][0], m.unk0[1][1], m.unk0[1][2]);
        Vec eye(lbl_8037F094);
        int n = list.size();
        for (int i = 0; i != n; i++) {
            Class_80182A08_Entry& e = list[i];
            float dx = e.unk0.unk0 - eye.unk0;
            const float dy = e.unk0.unk4 - eye.unk4;
            float dz = e.unk0.unk8 - eye.unk8;
            float d = fn_800FD5E0_inline2(dx * dx + dy * dy + dz * dz);
            float s = fn_800FD5E0_inline(d, 1.0f, 15.0f) * 0.003125f;
            fn_801002D4(lbl_803C0044, &e.unkC);
            Struct_801564CC q(lbl_803C0044, e.unk0, e.unk0, up * s, right * s);
            fn_801564CC(q, e.unk1C.unk0);
        }
        fn_8015E3B8();
    }
}

void fn_800FD8BC()
{
    fn_8018310C().clear();
}
