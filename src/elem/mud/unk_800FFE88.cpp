#line 2 "c:/ad/jack/src/elem/mud/unk_800FFE88.cpp"
// A bitmap font resource ('font'): glyphs by character ranges, string widths and drawing a glyph
// as a quad. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FFE88.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);

static Struct_80100058 lbl_802B0100 = {0.0f};

inline const Struct_80100058& Class_800FFE88::fn_800FFE88_inline(int c)
{
    Struct_800FFE88_Range* r = (Struct_800FFE88_Range*)((char*)&unk1C + unk1C + 4);
    for (int i = 0; i < unk18; i++, r++) {
        int j = c - r->unk0;
        if (j < 0) {
            return lbl_802B0100;
        }
        if (j < r->unk4) {
            return ((Struct_80100058*)((char*)&r->unk8 + r->unk8 + 4))[j];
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

// Draws a glyph at pos, with right and up as the axes of one texel
void fn_80100058(const Struct_80100058& g, const Vec& pos, const Vec& up, const Vec& right)
{
    // NON-MATCHING: first draft
    float x0 = g.unk10;
    float y0 = g.unk12;
    float x1 = g.unk14 + g.unk10;
    float y1 = g.unk12 + g.unk16;
    Vec a(pos.unk0 + right.unk0 * x0, pos.unk4 + right.unk4 * x0, pos.unk8 + right.unk8 * x0);
    Vec b(pos.unk0 + right.unk0 * x1, pos.unk4 + right.unk4 * x1, pos.unk8 + right.unk8 * x1);
    Vec u0 = up * y0;
    Vec u1 = up * y1;
    Vec p0(a.unk0 + u0.unk0, u0.unk4 + a.unk4, a.unk8 + u0.unk8);
    Vec p1(u0.unk0 + b.unk0, b.unk4 + u0.unk4, b.unk8 + u0.unk8);
    Vec p2(b.unk0 + u1.unk0, u1.unk4 + b.unk4, b.unk8 + u1.unk8);
    Vec p3(u1.unk0 + a.unk0, a.unk4 + u1.unk4, a.unk8 + u1.unk8);
    Struct_80100058_UV t0 = {g.unk0, g.unk4};
    Struct_80100058_UV t1 = {g.unk8, g.unk4};
    Struct_80100058_UV t2 = {g.unk8, g.unkC};
    Struct_80100058_UV t3 = {g.unk0, g.unkC};
    void fn_8015DF84(const Vec& p0, const Struct_80100058_UV& t0, const Vec& p1, const Struct_80100058_UV& t1,
                     const Vec& p2, const Struct_80100058_UV& t2, const Vec& p3, const Struct_80100058_UV& t3);
    fn_8015DF84(p0, t0, p1, t1, p2, t2, p3, t3);
}

// Selects the font's texture with a color
void fn_801002D4(Class_800FFE88* f, const void* color)
{
    // NON-MATCHING: first draft
    void fn_8015DA50(float a, const void* color, void* tex, int b, int c);
    void* tex = 0;
    if (f->unk0 != 1) {
        tex = (char*)f + f->unk0;
    }
    fn_8015DA50(0.0f, color, tex, 0, 0);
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
