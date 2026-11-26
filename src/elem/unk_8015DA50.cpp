#line 2 "c:/ad/jack/src/elem/unk_8015DA50.cpp"
// Immediate drawing: lines, triangles and quads (in 2D at a fixed depth, or in 3D) are added to a
// vertex and an index buffer and drawn together while the primitive type stays the same, with
// one textured material. Also the matrix palette (elem/unk_8015E9EC.cpp sets it). All names are
// placeholders (see CLAUDE.md).
#include <new>
#include "elem/unk_801641F0.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

// A vertex for fn_80166620
struct Struct_8015DA50_Vertex {
    Struct_8015DA50_Vertex() {}

    Vec unk0;  // position
    Vec unkC;
    unsigned long unk18;  // color
    float unk1C;  // texture coordinates
    float unk20;
    char unk24[0x8];
};

struct Struct_8015DA50_UV {
    float unk0;
    float unk4;
};

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int a,
                 int type, int c);  // draws (elem/rancid)

Class_801641F0 lbl_80379310;  // the material
Struct_8015DA50_Vertex lbl_80379610[200];
unsigned short lbl_8037B870[300];
float lbl_8037BAC8[256][4][3];  // the matrix palette
int lbl_803BF240 = -1;  // the primitive type, or -1
Struct_8015DA50_Vertex* lbl_803BF244 = lbl_80379610;
unsigned short* lbl_803BF248 = lbl_8037B870;
int lbl_803BF24C[5] = {60, 0, 0, 0, 0};

static inline void fn_8015E3B8_inline()  // draws what was added
{
    if (lbl_80379610 != lbl_803BF244 && lbl_803BF248 != lbl_8037B870 && lbl_803BF240 != -1) {
        fn_80166620(lbl_803BF248 - lbl_8037B870, lbl_8037B870, lbl_803BF244 - lbl_80379610, lbl_80379610, 0,
                    lbl_803BF240, 1);
    }
    lbl_803BF244 = lbl_80379610;
    lbl_803BF248 = lbl_8037B870;
    lbl_803BF240 = -1;
}

static inline void fn_8015DC24_inline(int type, int nv, int ni)  // makes room
{
    if (lbl_803BF244 + nv > (Struct_8015DA50_Vertex*)lbl_8037B870 ||
        (unsigned short*)lbl_8037BAC8 < lbl_803BF248 + ni || lbl_803BF240 != type) {
        fn_8015E3B8_inline();
        lbl_803BF240 = type;
    }
}

void fn_8015DA50(float a, const Vec4& color, void* tex, int b, int alpha)
{
    // NON-MATCHING: first draft
    fn_8015E3B8_inline();
    lbl_80379310.fn_801608F4();
    lbl_80379310.fn_801643E0(color);
    lbl_80379310.unk8 = 0.1f;
    lbl_80379310.unk0 = 4;
    lbl_80379310.unk4 = 7;
    if (alpha) {
        lbl_80379310.unkC = (lbl_80379310.unkC & 0xFFF0EF0F) | 0x10110;
    } else {
        lbl_80379310.unkC = (lbl_80379310.unkC & 0xFFF0EE0F) | 0x10010;
    }
    lbl_80379310.unk104 = 1;
    lbl_80379310.fn_80164744(0, tex, 1, b);
    if (!tex) {
        lbl_80379310.unk10C[0].unk4 = 0x17;
        lbl_80379310.unk104 = 0;
        lbl_80379310.unk18C[0].unk4 = 0x17;
    } else {
        lbl_80379310.unk18C[0].unk4 = 1;
        lbl_80379310.unk10C[0].unk4 = 1;
    }
    (*(lbl_80379310.unk18C + 0)).unk8 = 4;
    lbl_80379310.unk18C[0].unk0 = 3;
    lbl_80379310.unk10C[0].unk8 = 4;
    lbl_80379310.unk10C[0].unk0 = 3;
    lbl_80379310.unk64[0].unkC = a;
    lbl_80379310.fn_801614FC(0);
}

void fn_8015DC24(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1)
{
    // NON-MATCHING: first draft
    fn_8015DC24_inline(2, 2, 2);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    unsigned short i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0.unk0;
    v[0].unk20 = t0.unk4;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1.unk0;
    v[1].unk20 = t1.unk4;
    v[1].unk18 = 0xFFFFFFFF;
    lbl_803BF244 += 2;
    lbl_803BF248[0] = i;
    lbl_803BF248[1] = i + 1;
    lbl_803BF248 += 2;
}

void fn_8015DDB4(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1,
                 const Vec& p2, const Struct_8015DA50_UV& t2)
{
    // NON-MATCHING: first draft
    fn_8015DC24_inline(4, 3, 3);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    unsigned short i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0.unk0;
    v[0].unk20 = t0.unk4;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1.unk0;
    v[1].unk20 = t1.unk4;
    v[1].unk18 = 0xFFFFFFFF;
    v[2].unk0 = p2;
    v[2].unk1C = t2.unk0;
    v[2].unk20 = t2.unk4;
    v[2].unk18 = 0xFFFFFFFF;
    lbl_803BF244 += 3;
    lbl_803BF248[0] = i;
    lbl_803BF248[1] = i + 1;
    lbl_803BF248[2] = i + 2;
    lbl_803BF248 += 3;
}

void fn_8015DF84(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1,
                 const Vec& p2, const Struct_8015DA50_UV& t2, const Vec& p3, const Struct_8015DA50_UV& t3)
{
    // NON-MATCHING: first draft
    fn_8015DC24_inline(4, 4, 6);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    unsigned short i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0.unk0;
    v[0].unk20 = t0.unk4;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1.unk0;
    v[1].unk20 = t1.unk4;
    v[1].unk18 = 0xFFFFFFFF;
    v[2].unk0 = p2;
    v[2].unk1C = t2.unk0;
    v[2].unk20 = t2.unk4;
    v[2].unk18 = 0xFFFFFFFF;
    v[3].unk0 = p3;
    v[3].unk1C = t3.unk0;
    v[3].unk20 = t3.unk4;
    v[3].unk18 = 0xFFFFFFFF;
    lbl_803BF244 += 4;
    lbl_803BF248[2] = i + 2;
    lbl_803BF248[0] = i;
    lbl_803BF248[1] = i + 1;
    lbl_803BF248[3] = i + 2;
    lbl_803BF248[4] = i + 3;
    lbl_803BF248[5] = i;
    lbl_803BF248 += 6;
}

static inline Vec fn_8015E19C_inline(const float* p, float z)  // a 2D point at a depth
{
    return Vec((*(p + 0)), p[1], z);
}

static inline Struct_8015DA50_UV fn_8015E19C_inline2(float u, float v)
{
    Struct_8015DA50_UV t;
    t.unk0 = u;
    t.unk4 = v;
    return t;
}

void fn_8015E19C(const float* p0, const float* p1, const float* p2, const float* p3)
{
    // NON-MATCHING: first draft
    fn_8015DF84(fn_8015E19C_inline(p0, 0.9f), fn_8015E19C_inline2(0.0f, 0.0f), fn_8015E19C_inline(p1, 0.9f),
                fn_8015E19C_inline2(1.0f, 0.0f), fn_8015E19C_inline(p2, 0.9f), fn_8015E19C_inline2(1.0f, 1.0f),
                fn_8015E19C_inline(p3, 0.9f), fn_8015E19C_inline2(0.0f, 1.0f));
}

// A textured rectangle
void fn_8015E284(float x, float y, float w, float h)
{
    // NON-MATCHING: first draft
    fn_8015DF84(Vec(x, y, 0.9f), fn_8015E19C_inline2(0.0f, 0.0f), Vec(x + w, y, 0.9f),
                fn_8015E19C_inline2(1.0f, 0.0f), Vec(x + w, y + h, 0.9f), fn_8015E19C_inline2(1.0f, 1.0f),
                Vec(x, y + h, 0.9f), fn_8015E19C_inline2(0.0f, 1.0f));
}

void fn_8015E3B8()
{
    fn_8015E3B8_inline();
}

void fn_8015E450(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1)
{
    // NON-MATCHING: first draft
    fn_8015DC24(fn_8015E19C_inline(p0, 0.0f), t0, fn_8015E19C_inline(p1, 0.0f), t1);
}

void fn_8015E4B4(const float* p0, const float* p1)
{
    // NON-MATCHING: first draft
    fn_8015DC24(fn_8015E19C_inline(p0, 0.0f), fn_8015E19C_inline2(0.0f, 0.0f), fn_8015E19C_inline(p1, 0.0f),
                fn_8015E19C_inline2(1.0f, 0.0f));
}

void fn_8015E53C(const Vec& p0, const Vec& p1)
{
    // NON-MATCHING: first draft
    fn_8015DC24(p0, fn_8015E19C_inline2(0.0f, 0.0f), p1, fn_8015E19C_inline2(1.0f, 0.0f));
}

void fn_8015E58C(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1,
                 const float* p2, const Struct_8015DA50_UV& t2)
{
    // NON-MATCHING: first draft
    fn_8015DDB4(fn_8015E19C_inline(p0, 0.0f), t0, fn_8015E19C_inline(p1, 0.0f), t1, fn_8015E19C_inline(p2, 0.0f),
                t2);
}

void fn_8015E614(const float* p0, const float* p1, const float* p2)
{
    // NON-MATCHING: first draft
    fn_8015DDB4(fn_8015E19C_inline(p0, 0.0f), fn_8015E19C_inline2(0.0f, 0.0f), fn_8015E19C_inline(p1, 0.0f),
                fn_8015E19C_inline2(1.0f, 0.0f), fn_8015E19C_inline(p2, 0.0f), fn_8015E19C_inline2(1.0f, 1.0f));
}

void fn_8015E6CC(const Vec& p0, const Vec& p1, const Vec& p2)
{
    // NON-MATCHING: first draft
    fn_8015DDB4(p0, fn_8015E19C_inline2(0.0f, 0.0f), p1, fn_8015E19C_inline2(1.0f, 0.0f), p2,
                fn_8015E19C_inline2(1.0f, 1.0f));
}

void fn_8015E730(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1,
                 const float* p2, const Struct_8015DA50_UV& t2, const float* p3, const Struct_8015DA50_UV& t3)
{
    // NON-MATCHING: first draft
    fn_8015DF84(fn_8015E19C_inline(p0, 0.9f), t0, fn_8015E19C_inline(p1, 0.9f), t1, fn_8015E19C_inline(p2, 0.9f), t2,
                fn_8015E19C_inline(p3, 0.9f), t3);
}

void fn_8015E7D8(const Vec& p0, const Vec& p1, const Vec& p2, const Vec& p3)
{
    // NON-MATCHING: first draft
    fn_8015DF84(p0, fn_8015E19C_inline2(0.0f, 0.0f), p1, fn_8015E19C_inline2(1.0f, 0.0f), p2,
                fn_8015E19C_inline2(1.0f, 1.0f), p3, fn_8015E19C_inline2(0.0f, 1.0f));
}

void fn_8015E858(float x, float y, float w, float h, float u0, float v0, float u1, float v1)
{
    // NON-MATCHING: first draft
    fn_8015DF84(Vec(x, y, 0.9f), fn_8015E19C_inline2(u0, v1), Vec(x + w, y, 0.9f), fn_8015E19C_inline2(u1, v1),
                Vec(x + w, y + h, 0.9f), fn_8015E19C_inline2(u1, v0), Vec(x, y + h, 0.9f),
                fn_8015E19C_inline2(u0, v0));
}
