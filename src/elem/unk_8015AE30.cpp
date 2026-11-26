#line 2 "c:/ad/jack/src/elem/unk_8015AE30.cpp"
// Debug drawing: lines, boxes, crosses and ellipsoids drawn at once or queued (lines for a number
// of frames, ellipsoids for one) and drawn with an unlit material, and 3D labels. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <math.h>
#include "elem/unk_801641F0.h"
#include "elem/bent/unk_80182A08.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

// A vertex for fn_80166620
struct Struct_8015AED4_Vertex {
    Struct_8015AED4_Vertex() : unkC(0.0f, 0.0f, 1.0f) {}
    Struct_8015AED4_Vertex(const Vec& p) : unk0(p), unkC(0.0f, 0.0f, 1.0f) {}
    Struct_8015AED4_Vertex(const Vec& p, const Vec& n) : unk0(p), unkC(n) {}

    Vec unk0;  // position
    Vec unkC;  // normal
    char unk18[0x14];
};

// A point transformed by m
static inline Vec fn_8015C718_inline(const Mat& m, const Vec& v)
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int a, int b,
                 int c);  // draws lines (elem/rancid)
void fn_80195C18(const Mat& m, const Vec& p, Vec& out);  // transforms a point
void fn_8016A9DC(const Mat& m, int a);  // the model matrix
std::vector<Class_80182A08_Entry>& fn_8018310C();  // the labels
extern Vec4 lbl_80389194;  // white
extern Mat lbl_80389224;

// A queued line
struct Struct_8015BC74 {
    Vec unk0;
    Vec unkC;
    Vec4 unk18;  // color
    int unk28;   // frames left
};

// A queued ellipsoid
struct Struct_8015C014 {
    Vec unk0;   // center
    Vec unkC;   // radii
    Vec4 unk18;  // color
};

Class_801641F0 lbl_80378FF0;  // the material
std::vector<Struct_8015BC74> lbl_803792F0;
std::vector<Struct_8015C014> lbl_80379300;

void fn_8015AE30()
{
    // NON-MATCHING: first draft
    lbl_80378FF0.fn_801608F4();
    lbl_80378FF0.fn_80164454(1);
    (*(lbl_80378FF0.unk18C + 0)).unk0 = 3;
    lbl_80378FF0.unk18C[0].unk4 = 0x17;
    lbl_80378FF0.unk18C[0].unk8 = 4;
    lbl_80378FF0.unk10C[0].unk0 = 3;
    lbl_80378FF0.unk10C[0].unk4 = 0x17;
    lbl_80378FF0.unk10C[0].unk8 = 4;
    *(int*)&lbl_80378FF0.unk20C[0x20] = 2;
    *(int*)&lbl_80378FF0.unk20C[0] = 0;
    lbl_80378FF0.fn_80164744(0, 0, 0, 0);
    lbl_80378FF0.fn_801643E0(lbl_80389194);
}

void fn_8015AED4(const Vec& a, const Vec& b, const Vec4& c)
{
    // NON-MATCHING: first draft
    lbl_80378FF0.fn_801643E0(c);
    Struct_8015AED4_Vertex v[2] = {a, b};
    unsigned short idx[2] = {0, 1};
    lbl_80378FF0.fn_801614FC(0);
    fn_80166620(2, idx, 2, v, 0, 2, 1);
}

void fn_8015AFBC(const Class_80039DD0& b, const Vec4& c, const Mat& m)
{
    // NON-MATCHING: first draft
    const Vec& lo = b.fn_80039DD0_inline2();
    const Vec& hi = b.fn_80039DD0_inline3();
    if (!b.fn_80039DD0_inline()) {
        lbl_80378FF0.fn_801643E0(c);
        Struct_8015AED4_Vertex v[8] = {
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, lo.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, lo.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, lo.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, lo.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, hi.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, hi.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, hi.unk8))),
            Struct_8015AED4_Vertex(fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, hi.unk8))),
        };
        unsigned short idx[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
        lbl_80378FF0.fn_801614FC(0);
        fn_80166620(0x18, idx, 8, v, 0, 2, 1);
    }
}

// a direction scaled by the radii, made a unit normal
static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, b.unk4 + a.unk4, a.unk8 + b.unk8);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // component by component
{
    return Vec(a.unk0 * b.unk0, b.unk4 * a.unk4, a.unk8 * b.unk8);
}

static inline Vec operator/(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 / b.unk0, a.unk4 / b.unk4, a.unk8 / b.unk8);
}

// The normal of the ellipsoid with radii r at the direction d
static inline Vec fn_8015B408_inline(Vec d, const Vec& r)
{
    return (d / r).fn_80194800_inline3();
}

void fn_8015B408(const Vec& c, const Vec& r, const Vec4& color)
{
    // NON-MATCHING: first draft
    unsigned short idx[3][32];
    Struct_8015AED4_Vertex v[3][16];
    for (unsigned int i = 0; i < 16; i++) {
        float a = 6.2831855f * ((float)i) * 0.0625f;
        float s = sinf(a);
        float co = cosf(a);
        int j = (i + 1) % 16;
        Vec d(co, s, 0.0f);
        v[0][i] = Struct_8015AED4_Vertex(c + d * r, fn_8015B408_inline(d, r));
        d = Vec(0.0f, co, s);
        v[1][i] = Struct_8015AED4_Vertex(c + d * r, fn_8015B408_inline(d, r));
        d = Vec(s, 0.0f, co);
        v[2][i] = Struct_8015AED4_Vertex(c + d * r, fn_8015B408_inline(d, r));
        idx[0][i * 2] = i;
        (*(idx + 0))[i * 2 + 1] = j;
        (*(idx + 1))[i * 2] = i + 16;
        idx[1][i * 2 + 1] = j + 16;
        idx[2][i * 2] = i + 32;
        idx[2][i * 2 + 1] = j + 32;
    }
    lbl_80378FF0.fn_801643E0(color);
    lbl_80378FF0.fn_801614FC(0);
    fn_80166620(0x60, idx[0], 0x30, v[0], 0, 2, 1);
}

void fn_8015BA64(const Vec& p)
{
    // NON-MATCHING: first draft
    lbl_80378FF0.fn_801643E0(lbl_80389194);
    Struct_8015AED4_Vertex v[6] = {
        Vec(p.unk0 - 0.05f, p.unk4, p.unk8), Vec(p.unk0 + 0.05f, p.unk4, p.unk8),
        Vec(p.unk0, p.unk4 - 0.05f, p.unk8), Vec(p.unk0, p.unk4 + 0.05f, p.unk8),
        Vec(p.unk0, p.unk4, p.unk8 - 0.05f), Vec(p.unk0, p.unk4, p.unk8 + 0.05f),
    };
    unsigned short idx[6] = {0, 1, 2, 3, 4, 5};
    lbl_80378FF0.fn_801614FC(0);
    fn_80166620(6, idx, 6, v, 0, 2, 0);
}

void fn_8015BC74(const Vec& a, const Vec& b, const Vec4& c, int frames)
{
    // NON-MATCHING: first draft
    Struct_8015BC74 l;
    l.unkC = b;
    l.unk18 = c;
    l.unk28 = frames;
    l.unk0 = a;
    lbl_803792F0.push_back(l);
}

void fn_8015C014(float r, const Vec& p, const Vec4& c)
{
    // NON-MATCHING: first draft
    Struct_8015C014 s;
    s.unk0 = p;
    s.unkC.fn_80194800_inline4(r, r, r);
    s.unk18 = c;
    lbl_80379300.push_back(s);
}

void fn_8015C39C(const Vec& p, const Vec& r, const Vec4& c)
{
    // NON-MATCHING: first draft
    Struct_8015C014 s;
    s.unk0 = p;
    s.unkC = r;
    s.unk18 = c;
    lbl_80379300.push_back(s);
}

void fn_8015C718(const Class_80039DD0& b, const Vec4& c, const Mat& m, int frames)
{
    // NON-MATCHING: first draft
    if (b.unk0.unk0 > b.unkC.unk0) {
        return;
    }
    Vec lo(b.unk0);
    Vec hi(b.unkC);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, lo.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, lo.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, hi.unk8)), fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, lo.unk4, hi.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, lo.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, lo.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(lo.unk0, hi.unk4, hi.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(hi.unk0, lo.unk4, hi.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, hi.unk8)), c, frames);
    fn_8015BC74(fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, lo.unk8)), fn_8015C718_inline(m, Vec(hi.unk0, hi.unk4, hi.unk8)), c, frames);
}

void fn_8015CE80(const Vec& p, const Vec4& c, int frames)
{
    // NON-MATCHING: first draft
    Vec d(0.05f, 0.0f, 0.0f);
    fn_8015BC74(Vec(p.unk0 - d.unk0, p.unk4 - d.unk4, p.unk8 - d.unk8),
                Vec(p.unk0 + d.unk0, p.unk4 + d.unk4, p.unk8 + d.unk8), c, frames);
    d.fn_80194800_inline4(0.0f, 0.05f, 0.0f);
    fn_8015BC74(Vec(p.unk0 - d.unk0, p.unk4 - d.unk4, p.unk8 - d.unk8),
                Vec(p.unk0 + d.unk0, d.unk4 + p.unk4, d.unk8 + p.unk8), c, frames);
    d.fn_80194800_inline4(0.0f, 0.0f, 0.05f);
    fn_8015BC74(Vec(p.unk0 - d.unk0, p.unk4 - d.unk4, p.unk8 - d.unk8),
                Vec(p.unk0 + d.unk0, p.unk4 + d.unk4, p.unk8 + d.unk8), c, frames);
}

void fn_8015D060()
{
    // NON-MATCHING: first draft
    Struct_8015BC74* out = lbl_803792F0.begin();
    for (Struct_8015BC74* p = lbl_803792F0.begin(); p != lbl_803792F0.end(); p++) {
        if (--p->unk28 > 0) {
            *out = *p;
            out++;
        }
    }
    lbl_803792F0.erase(out, lbl_803792F0.end());
    lbl_80379300.erase(lbl_80379300.begin(), lbl_80379300.end());
}

void fn_8015D4E4(float r, const Vec& p, const Vec4& c)
{
    fn_8015B408(p, Vec(r, r, r), c);
}

void fn_8015D51C(const Vec& p, const Class_80182A08_Color& c, const char* text)
{
    fn_80182A08(fn_8018310C(), p, text, c, lbl_80389224);
}

void fn_8015D568()
{
    // NON-MATCHING: first draft
    lbl_80378FF0.unkC &= ~0x1000;
    fn_8016A9DC(lbl_8038AE7C, 0);
    for (Struct_8015BC74* l = lbl_803792F0.begin(); l != lbl_803792F0.end(); l++) {
        fn_8015AED4(l->unk0, l->unkC, l->unk18);
    }
    for (Struct_8015C014* s = lbl_80379300.begin(); s != lbl_80379300.end(); s++) {
        fn_8015B408(s->unk0, s->unkC, s->unk18);
    }
}


