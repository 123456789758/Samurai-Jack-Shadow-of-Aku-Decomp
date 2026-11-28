#line 2 "c:/ad/jack/src/elem/mud/unk_800FFE88.cpp"
// A bitmap font resource ('font'): glyphs by character ranges, string widths and drawing a glyph
// as a quad. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);

static Struct_80100058 lbl_802B0100 = {0.0f};

inline const Struct_80100058& Class_800FFE88::fn_800FFE88_inline(int c)
{
    for (int i = 0; i < unk18.unk0; i++) {
        const Struct_800FFE88_Range& r = ((const Struct_800FFE88_Range*)unk18.fn_800FFE88_inline2())[i];
        int j = c - r.unk0;
        if (0 > j) {
            return lbl_802B0100;
        }
        if (j < r.unk4.unk0) {
            return ((const Struct_80100058*)r.unk4.fn_800FFE88_inline2())[j];
        }
    }
    return lbl_802B0100;
}

float Class_800FFE88::fn_800FFE88(const int* s)
{
    // NON-MATCHING: first draft
    float w = 0.0f;
    for (int c = *s++; c; c = *s++) {
        w += fn_800FFE88_inline(c).unk18;
    }
    return w;
}

float Class_800FFE88::fn_800FFF64(const int* s, int n)
{
    // NON-MATCHING: first draft
    float w = 0.0f;
    for (int i = 0; i < n; i++, s++) {
        w += fn_800FFE88_inline(*s).unk18;
    }
    return w;
}

// A texture coordinate (elem/unk_8015DA50.cpp)
struct Struct_8015DA50_UV {
    Struct_8015DA50_UV() {}
    Struct_8015DA50_UV(float u, float v) : unk0(u), unk4(v) {}
    Struct_8015DA50_UV(const Struct_8015DA50_UV& o) : unk0(o.unk0), unk4(o.unk4) {}
    float unk0;
    float unk4;
};

void fn_8015DF84(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1,
                 const Vec& p2, const Struct_8015DA50_UV& t2, const Vec& p3, const Struct_8015DA50_UV& t3);

// Draws a glyph at pos, with right and up as the axes of one texel
void fn_80100058(const Struct_80100058& g, const Vec& pos, const Vec& up, const Vec& right)
{
    // NON-MATCHING: first draft
    float x0 = g.unk10;
    float y0 = g.unk12;
    float x1 = g.unk10 + g.unk14;
    float y1 = g.unk12 + g.unk16;
    Vec p0 = pos + right * x0 + up * y0;
    Vec p1 = pos + right * x1 + up * y0;
    Vec p2 = pos + right * x1 + up * y1;
    Vec p3 = pos + right * x0 + up * y1;
    Struct_8015DA50_UV t0(g.unk0, g.unk4);
    Struct_8015DA50_UV t1(g.unk8, g.unk4);
    Struct_8015DA50_UV t2(g.unk8, g.unkC);
    Struct_8015DA50_UV t3(g.unk0, g.unkC);
    fn_8015DF84(p0, t0, p1, t1, p2, t2, p3, t3);
}

// Selects the font's texture with a color
void fn_801002D4(Class_800FFE88* f, const void* color)
{
    // NON-MATCHING: first draft
    void fn_8015DA50(const void* color, void* tex, float a, int b, int c);
    void* tex = 0;
    if (f->unk0 != 1) {
        tex = (char*)f + f->unk0;
    }
    fn_8015DA50(color, tex, 0.0f, 0, 0);
}

const Struct_80100058& Class_800FFE88::fn_80100324(char c)
{
    int i = c;
    if (i < 0) {
        i += 0x100;
    }
    return fn_80100350(i);
}

const Struct_80100058& Class_800FFE88::fn_80100350(int c)
{
    // NON-MATCHING: first draft
    return fn_800FFE88_inline(c);
}

float Class_800FFE88::fn_801003C8(const char* s)
{
    // NON-MATCHING: first draft
    float w = 0.0f;
    while (*s) {
        w += fn_80100324(*s++).unk18;
    }
    return w;
}

float Class_800FFE88::fn_80100474(const char* s, int n)
{
    // NON-MATCHING: first draft
    float w = 0.0f;
    for (unsigned int i = 0; n > i; i++) {
        w += fn_80100324(*s++).unk18;
    }
    return w;
}
