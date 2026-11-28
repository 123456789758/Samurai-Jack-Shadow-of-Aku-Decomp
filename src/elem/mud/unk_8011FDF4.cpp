#line 2 "c:/ad/jack/src/elem/mud/unk_8011FDF4.cpp"
// The base of the particle system's components: a matrix (with its inverse kept on demand) and a
// position; and a point component that draws a small cross. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/mud/unk_8011FDF4.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void fn_8016A9DC(const Mat& m, int a);
void fn_8018F144(const Mat& in, Mat& out);  // inverse
int fn_80196058(const Mat& a, const Mat& b);  // equal
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void fn_80195D10(const Mat& m, const Vec& in, Vec4& out);
void fn_8015AED4(const Vec& a, const Vec& b, const Vec4& color);  // a debug line
void fn_8015AFBC(const Class_80039DD0& box, const Vec4& color, const Mat& m);  // a debug box

// A point and a direction
static inline Vec fn_801202C0_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

static inline Vec fn_801202C0_inline2(const Mat& m, const Vec& v)  // rotates a vector
{
    Vec r;
    fn_80195E54(m, v, r);
    return r;
}

struct Struct_801202C0 {
    Vec unk0;
    char unkC[0x4];
    Vec unk10;
    char unk1C[0x14];
};

Class_8011FDF4::Class_8011FDF4()
{
    unk0 = lbl_8038AE7C;
    unk40 = lbl_8038AE7C;
    Vec& r = unk80;
    r.unk0 = 0.0f;
    r.unk4 = 0.0f;
    r.unk8 = 0.0f;
    unk8C = 0;
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

void Class_801201F0::fn_v01(const void* color)
{
    fn_8016A9DC(unk0, 0);
    Vec d(0.05f, 0.05f, 0.05f);
    fn_8015AFBC(Class_80039DD0(unk80 - d, unk80 + d), *(const Vec4*)color, lbl_8038AE7C);
    fn_8015AED4(unk80, unk80 + Vec(0.5f, 0.0f, 0.0f), Vec4(1.0f, 0.0f, 0.0f, 1.0f));
    fn_8015AED4(unk80, unk80 + Vec(0.0f, 0.5f, 0.0f), Vec4(0.0f, 1.0f, 0.0f, 1.0f));
    fn_8015AED4(unk80, unk80 + Vec(0.0f, 0.0f, 0.5f), Vec4(0.0f, 0.0f, 1.0f, 1.0f));
}

void Class_801201F0::fn_v02(void* h, void* psys)
{
}

void Class_801201F0::fn_v03(void* h, void* psys)
{
}

void Class_801201F0::fn_v04(void* h, void* psys)
{
}

int Class_801201F0::fn_v05()
{
    return 0;
}

int Class_801201F0::fn_v06()
{
    return 0;
}

int Class_801201F0::fn_v07()
{
    return 0;
}

int Class_801201F0::fn_v08()
{
    return 0;
}

void Class_801201F0::fn_80120260(int on)
{
    unk94 = on;
}

int Class_801201F0::fn_80120268()
{
    return unk94;
}

void fn_801202C0(Struct_801202C0& p, const Mat& m);

void fn_80120270(Struct_801202C0* b, Struct_801202C0* e, const Mat& m)
{
    for (Struct_801202C0* p = b; p != e; p++) {
        fn_801202C0(*p, m);
    }
}

void fn_801202C0(Struct_801202C0& p, const Mat& m)
{
    p.unk0 = fn_801202C0_inline(m, p.unk0);
    p.unk10 = fn_801202C0_inline2(m, p.unk10);
}

void Class_8011FDF4::fn_80120374(const Vec& p)
{
    unk80 = p;
}

const Vec& Class_8011FDF4::fn_80120394()
{
    return unk80;
}

void Class_8011FDF4::fn_8012039C(const Mat& m)
{
    if (unk8C) {
        unk0 = m;
    } else {
        if (fn_80196058(unk0, m) != 1) {
            unk0 = m;
            unk8C = 1;
        }
    }
}

const Mat& Class_8011FDF4::fn_801204C4()
{
    return unk0;
}

const Mat& Class_8011FDF4::fn_801204C8()
{
    if (unk8C) {
        unk40 = unk0;
        fn_8018F144(unk40, unk40);
        unk8C = 0;
    }
    return unk40;
}

void Class_8011FDF4::fn_8012057C(const Vec& d)
{
    // NON-MATCHING: first draft
    bool moved = false;
    if (d.unk0 != 0.0f || d.unk4 != 0.0f || d.unk8 != 0.0f) {
        moved = true;
    }
    if (moved) {
        unk0.unk0[3][0] += d.unk0;
        unk0.unk0[3][1] += d.unk4;
        unk8C = 1;
        unk0.unk0[3][2] += d.unk8;
    }
}

void Class_8011FDF4::fn_80120610(const Vec& d)
{
    bool moved = false;
    if (d.unk0 != 0.0f || d.unk4 != 0.0f || d.unk8 != 0.0f) {
        moved = true;
    }
    if (moved) {
        fn_80195D10(unk0, d, *(Vec4*)unk0.unk0[3]);
        unk8C = 1;
    }
}

void Class_8011FDF4::fn_8012069C(const Quat& q)
{
    bool turned = false;
    if (q.unk0 != 0.0f || q.unk4 != 0.0f || q.unk8 != 0.0f || q.unkC != 1.0f) {
        turned = true;
    }
    if (turned) {
        Mat r;
        q.fn_8018DC18(r);
        PSMTX44Concat(unk0.unk0, r.unk0, unk0.unk0);
        unk8C = 1;
    }
}

void Class_8011FDF4::fn_80120754(const Quat& q)
{
    bool turned = false;
    if (q.unk0 != 0.0f || q.unk4 != 0.0f || q.unk8 != 0.0f || q.unkC != 1.0f) {
        turned = true;
    }
    if (turned) {
        Mat r;
        q.fn_8018DC18(r);
        PSMTX44Concat(r.unk0, unk0.unk0, unk0.unk0);
        unk8C = 1;
    }
}
