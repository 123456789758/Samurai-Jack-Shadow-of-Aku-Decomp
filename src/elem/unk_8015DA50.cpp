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

// Texture coordinates. The copy constructor makes it BLKmode: its temporaries get their stack
// slots when expanded, before an inlined callee's frame (fn_8015E4B4, fn_8015E614).
struct Struct_8015DA50_UV {
    Struct_8015DA50_UV() {}
    Struct_8015DA50_UV(float u, float v) : unk0(u), unk4(v) {}
    Struct_8015DA50_UV(const Struct_8015DA50_UV& o) : unk0(o.unk0), unk4(o.unk4) {}
    float unk0;
    float unk4;
};

// A vertex for fn_80166620
struct Struct_8015DA50_Vertex {
    Struct_8015DA50_Vertex() {}

    Vec unk0;  // position
    Vec unkC;
    unsigned long unk18;  // color
    Struct_8015DA50_UV unk1C;  // texture coordinates
    char unk24[0x8];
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
int lbl_803BF24C = 60;  // (jackmain/unk_8009166C.cpp sets it)
int lbl_803BF250 = 0;  // unreferenced
int lbl_803BF254 = 0;
int lbl_803BF258 = 0;
int lbl_803BF25C = 0;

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

void fn_8015DA50(const Vec4& color, void* tex, float a, int b, int alpha)
{
    fn_8015E3B8_inline();
    lbl_80379310.fn_801608F4();
    lbl_80379310.fn_801643E0(color);
    lbl_80379310.unk0 = 4;
    lbl_80379310.unk4 = 7;
    lbl_80379310.unk8 = 0.1f;
    lbl_80379310.unkC_f.b12 = 0;
    lbl_80379310.unkC_f.b7 = 0;
    lbl_80379310.unkC_f.b6 = 0;
    lbl_80379310.unkC_f.b5 = 0;
    lbl_80379310.unkC_f.b4 = 0;
    lbl_80379310.unkC_f.b4 = 1;
    lbl_80379310.unkC_f.b19 = 0;
    lbl_80379310.unkC_f.b18 = 0;
    lbl_80379310.unkC_f.b17 = 0;
    lbl_80379310.unkC_f.b16 = 0;
    lbl_80379310.unkC_f.b16 = 1;
    if (alpha) {
        lbl_80379310.unkC_f.b8 = 1;
    } else {
        lbl_80379310.unkC_f.b8 = 0;
    }
    lbl_80379310.unk104 = 1;
    lbl_80379310.fn_80164744(0, tex, 1, b);
    if (tex) {
        int i = 0;
        lbl_80379310.unk10C[i].unk0 = 3;
        lbl_80379310.unk10C[i].unk4 = 1;
        lbl_80379310.unk10C[i].unk8 = 4;
        lbl_80379310.unk18C[i].unk0 = 3;
        lbl_80379310.unk18C[i].unk4 = 1;
        lbl_80379310.unk18C[i].unk8 = 4;
    } else {
        int i = 0;
        lbl_80379310.unk104 = i;
        lbl_80379310.unk10C[i].unk0 = 3;
        lbl_80379310.unk10C[i].unk4 = 0x17;
        lbl_80379310.unk10C[i].unk8 = 4;
        lbl_80379310.unk18C[i].unk0 = 3;
        lbl_80379310.unk18C[i].unk4 = 0x17;
        lbl_80379310.unk18C[i].unk8 = 4;
    }
    lbl_80379310.unk64[0].unkC = a;
    lbl_80379310.fn_801614FC(0);
}

void fn_8015DC24(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1)
{
    fn_8015DC24_inline(2, 2, 2);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    int i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1;
    v[1].unk18 = 0xFFFFFFFF;
    lbl_803BF244 += 2;
    lbl_803BF248[0] = i;
    lbl_803BF248[1] = i + 1;
    lbl_803BF248 += 2;
}

void fn_8015DDB4(const Vec& p0, const Struct_8015DA50_UV& t0, const Vec& p1, const Struct_8015DA50_UV& t1,
                 const Vec& p2, const Struct_8015DA50_UV& t2)
{
    fn_8015DC24_inline(4, 3, 3);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    int i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1;
    v[1].unk18 = 0xFFFFFFFF;
    v[2].unk0 = p2;
    v[2].unk1C = t2;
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
    fn_8015DC24_inline(4, 4, 6);
    Struct_8015DA50_Vertex* v = lbl_803BF244;
    int i = v - lbl_80379610;
    v[0].unk0 = p0;
    v[0].unk1C = t0;
    v[0].unk18 = 0xFFFFFFFF;
    v[1].unk0 = p1;
    v[1].unk1C = t1;
    v[1].unk18 = 0xFFFFFFFF;
    v[2].unk0 = p2;
    v[2].unk1C = t2;
    v[2].unk18 = 0xFFFFFFFF;
    v[3].unk0 = p3;
    v[3].unk1C = t3;
    v[3].unk18 = 0xFFFFFFFF;
    lbl_803BF244 += 4;
    lbl_803BF248[0] = i;
    lbl_803BF248[1] = i + 1;
    lbl_803BF248[2] = i + 2;
    lbl_803BF248[3] = i + 2;
    lbl_803BF248[4] = i + 3;
    lbl_803BF248[5] = i;
    lbl_803BF248 += 6;
}

void fn_8015E3B8()
{
    fn_8015E3B8_inline();
}

void fn_8015E450(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1)
{
    fn_8015DC24(Vec(p0[0], p0[1], 0.0f), t0, Vec(p1[0], p1[1], 0.0f), t1);
}

void fn_8015E4B4(const float* p0, const float* p1)
{
    fn_8015E450(p0, Struct_8015DA50_UV(0.0f, 0.0f), p1, Struct_8015DA50_UV(1.0f, 0.0f));
}

void fn_8015E53C(const Vec& p0, const Vec& p1)
{
    fn_8015DC24(p0, Struct_8015DA50_UV(0.0f, 0.0f), p1, Struct_8015DA50_UV(1.0f, 0.0f));
}

void fn_8015E58C(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1,
                 const float* p2, const Struct_8015DA50_UV& t2)
{
    fn_8015DDB4(Vec(p0[0], p0[1], 0.0f), t0, Vec(p1[0], p1[1], 0.0f), t1, Vec(p2[0], p2[1], 0.0f), t2);
}

void fn_8015E614(const float* p0, const float* p1, const float* p2)
{
    fn_8015E58C(p0, Struct_8015DA50_UV(0.0f, 0.0f), p1, Struct_8015DA50_UV(1.0f, 0.0f), p2,
                Struct_8015DA50_UV(1.0f, 1.0f));
}

void fn_8015E6CC(const Vec& p0, const Vec& p1, const Vec& p2)
{
    fn_8015DDB4(p0, Struct_8015DA50_UV(0.0f, 0.0f), p1, Struct_8015DA50_UV(1.0f, 0.0f), p2,
                Struct_8015DA50_UV(1.0f, 1.0f));
}

void fn_8015E730(const float* p0, const Struct_8015DA50_UV& t0, const float* p1, const Struct_8015DA50_UV& t1,
                 const float* p2, const Struct_8015DA50_UV& t2, const float* p3, const Struct_8015DA50_UV& t3)
{
    fn_8015DF84(Vec(p0[0], p0[1], 0.9f), t0, Vec(p1[0], p1[1], 0.9f), t1, Vec(p2[0], p2[1], 0.9f), t2,
                Vec(p3[0], p3[1], 0.9f), t3);
}

void fn_8015E7D8(const Vec& p0, const Vec& p1, const Vec& p2, const Vec& p3)
{
    fn_8015DF84(p0, Struct_8015DA50_UV(0.0f, 0.0f), p1, Struct_8015DA50_UV(1.0f, 0.0f), p2,
                Struct_8015DA50_UV(1.0f, 1.0f), p3, Struct_8015DA50_UV(0.0f, 1.0f));
}

// Defined after fn_8015E7D8, which it inlines (both are emitted in the original's order: the
// functions from fn_8015E3B8 on are deferred)
void fn_8015E19C(const float* p0, const float* p1, const float* p2, const float* p3)
{
    fn_8015E7D8(Vec(p0[0], p0[1], 0.9f), Vec(p1[0], p1[1], 0.9f), Vec(p2[0], p2[1], 0.9f),
                Vec(p3[0], p3[1], 0.9f));
}

// A textured rectangle
void fn_8015E284(float x, float y, float w, float h)
{
    fn_8015DF84(Vec(x, y, 0.9f), Struct_8015DA50_UV(0.0f, 0.0f), Vec(x + w, y, 0.9f),
                Struct_8015DA50_UV(1.0f, 0.0f), Vec(x + w, y + h, 0.9f), Struct_8015DA50_UV(1.0f, 1.0f),
                Vec(x, y + h, 0.9f), Struct_8015DA50_UV(0.0f, 1.0f));
}

void fn_8015E858(float x, float y, float w, float h, float u0, float u1, float v0, float v1)
{
    fn_8015DF84(Vec(x, y, 0.9f), Struct_8015DA50_UV(u0, v0), Vec(x + w, y, 0.9f), Struct_8015DA50_UV(u1, v0),
                Vec(x + w, y + h, 0.9f), Struct_8015DA50_UV(u1, v1), Vec(x, y + h, 0.9f),
                Struct_8015DA50_UV(u0, v1));
}
