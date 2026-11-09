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

    Vec unk0;  // position
    Vec unkC;  // normal
    char unk18[0x14];
};

void fn_80166620(int nIndices, const short* indices, int nVertices, const Struct_8015AED4_Vertex* v, int a, int b,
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
    lbl_80378FF0.unk18C[0].unk0 = 3;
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
    Struct_8015AED4_Vertex v[2];
    v[0].unk0 = a;
    v[1].unk0 = b;
    short idx[2] = {0, 1};
    lbl_80378FF0.fn_801614FC(0);
    fn_80166620(2, idx, 2, v, 0, 2, 1);
}

void fn_8015AFBC(const Class_80039DD0& b, const Vec4& c, const Mat& m)
{
    // NON-MATCHING: first draft
    if (b.unk0.unk0 <= b.unkC.unk0) {
        lbl_80378FF0.fn_801643E0(c);
        Struct_8015AED4_Vertex v[8];
        fn_80195C18(m, Vec(b.unk0.unk0, b.unk0.unk4, b.unk0.unk8), v[0].unk0);
        fn_80195C18(m, Vec(b.unk0.unk0, b.unkC.unk4, b.unk0.unk8), v[1].unk0);
        fn_80195C18(m, Vec(b.unkC.unk0, b.unkC.unk4, b.unk0.unk8), v[2].unk0);
        fn_80195C18(m, Vec(b.unkC.unk0, b.unk0.unk4, b.unk0.unk8), v[3].unk0);
        fn_80195C18(m, Vec(b.unk0.unk0, b.unk0.unk4, b.unkC.unk8), v[4].unk0);
        fn_80195C18(m, Vec(b.unk0.unk0, b.unkC.unk4, b.unkC.unk8), v[5].unk0);
        fn_80195C18(m, Vec(b.unkC.unk0, b.unkC.unk4, b.unkC.unk8), v[6].unk0);
        fn_80195C18(m, Vec(b.unkC.unk0, b.unk0.unk4, b.unkC.unk8), v[7].unk0);
        short idx[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
        lbl_80378FF0.fn_801614FC(0);
        fn_80166620(0x18, idx, 8, v, 0, 2, 1);
    }
}

// a direction scaled by the radii, made a unit normal
static inline Vec fn_8015B408_inline(const Vec& d, const Vec& r)
{
    Vec n(d.unk0 / r.unk0, d.unk4 / r.unk4, d.unk8 / r.unk8);
    float l = n.unk8 * n.unk8 + n.unk0 * n.unk0 + n.unk4 * n.unk4;
    if (l == 0.0f) {
        return n;
    }
    float s = fn_80194800_inline(l);
    return Vec(n.unk0 * s, n.unk4 * s, n.unk8 * s);
}

void fn_8015B408(const Vec& c, const Vec& r, const Vec4& color)
{
    // NON-MATCHING: first draft
    Struct_8015AED4_Vertex v[3][16];
    short idx[3][32];
    for (int i = 0; i < 16; i++) {
        float a = (float)i * 6.2831855f * 0.0625f;
        float s = sinf(a);
        float co = cosf(a);
        int j = (i + 1) % 16;
        Vec d(co, s, 0.0f);
        v[0][i].unk0 = Vec(c.unk0 + d.unk0 * r.unk0, c.unk4 + d.unk4 * r.unk4, c.unk8 + d.unk8 * r.unk8);
        v[0][i].unkC = fn_8015B408_inline(d, r);
        d = Vec(0.0f, co, s);
        v[1][i].unk0 = Vec(c.unk0 + d.unk0 * r.unk0, c.unk4 + d.unk4 * r.unk4, c.unk8 + d.unk8 * r.unk8);
        v[1][i].unkC = fn_8015B408_inline(d, r);
        d = Vec(s, 0.0f, co);
        v[2][i].unk0 = Vec(c.unk0 + d.unk0 * r.unk0, c.unk4 + d.unk4 * r.unk4, c.unk8 + d.unk8 * r.unk8);
        v[2][i].unkC = fn_8015B408_inline(d, r);
        idx[0][i * 2] = i;
        idx[0][i * 2 + 1] = j;
        idx[1][i * 2] = i + 16;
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
    Struct_8015AED4_Vertex v[6];
    v[0].unk0 = Vec(p.unk0 - 0.05f, p.unk4, p.unk8);
    v[1].unk0 = Vec(p.unk0 + 0.05f, p.unk4, p.unk8);
    v[2].unk0 = Vec(p.unk0, p.unk4 - 0.05f, p.unk8);
    v[3].unk0 = Vec(p.unk0, p.unk4 + 0.05f, p.unk8);
    v[4].unk0 = Vec(p.unk0, p.unk4, p.unk8 - 0.05f);
    v[5].unk0 = Vec(p.unk0, p.unk4, p.unk8 + 0.05f);
    short idx[6] = {0, 1, 2, 3, 4, 5};
    lbl_80378FF0.fn_801614FC(0);
    fn_80166620(6, idx, 6, v, 0, 2, 0);
}

void fn_8015BC74(const Vec& a, const Vec& b, const Vec4& c, int frames)
{
    // NON-MATCHING: first draft
    Struct_8015BC74 l;
    l.unk0 = a;
    l.unkC = b;
    l.unk18 = c;
    l.unk28 = frames;
    lbl_803792F0.push_back(l);
}

void fn_8015C014(float r, const Vec& p, const Vec4& c)
{
    // NON-MATCHING: first draft
    Struct_8015C014 s;
    s.unk0 = p;
    s.unkC = Vec(r, r, r);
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
    float x0 = b.unk0.unk0;
    float x1 = b.unkC.unk0;
    if (x0 <= x1) {
        float z0 = b.unk0.unk8;
        float y0 = b.unk0.unk4;
        float y1 = b.unkC.unk4;
        float z1 = b.unkC.unk8;
        Vec p;
        Vec q;
        fn_80195C18(m, Vec(x0, y0, z0), p);
        fn_80195C18(m, Vec(x0, y0, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y0, z0), p);
        fn_80195C18(m, Vec(x0, y1, z0), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y0, z0), p);
        fn_80195C18(m, Vec(x1, y0, z0), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y0, z1), p);
        fn_80195C18(m, Vec(x0, y1, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y0, z1), p);
        fn_80195C18(m, Vec(x1, y0, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y1, z0), p);
        fn_80195C18(m, Vec(x0, y1, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y1, z0), p);
        fn_80195C18(m, Vec(x1, y1, z0), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x1, y0, z0), p);
        fn_80195C18(m, Vec(x1, y0, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x1, y0, z0), p);
        fn_80195C18(m, Vec(x1, y1, z0), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x0, y1, z1), p);
        fn_80195C18(m, Vec(x1, y1, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x1, y0, z1), p);
        fn_80195C18(m, Vec(x1, y1, z1), q);
        fn_8015BC74(p, q, c, frames);
        fn_80195C18(m, Vec(x1, y1, z0), p);
        fn_80195C18(m, Vec(x1, y1, z1), q);
        fn_8015BC74(p, q, c, frames);
    }
}

void fn_8015CE80(const Vec& p, const Vec4& c, int frames)
{
    // NON-MATCHING: first draft
    Vec d(0.05f, 0.0f, 0.0f);
    fn_8015BC74(Vec(p.unk0 - d.unk0, p.unk4 - d.unk4, p.unk8 - d.unk8),
                Vec(p.unk0 + d.unk0, p.unk4 + d.unk4, p.unk8 + d.unk8), c, frames);
    d = Vec(0.0f, 0.05f, 0.0f);
    fn_8015BC74(Vec(p.unk0 - d.unk0, p.unk4 - d.unk4, p.unk8 - d.unk8),
                Vec(p.unk0 + d.unk0, p.unk4 + d.unk4, p.unk8 + d.unk8), c, frames);
    d = Vec(0.0f, 0.0f, 0.05f);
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


