#line 2 "c:/ad/jack/src/elem/unk_8015FB00.cpp"
// Particles drawn as camera-facing quads: their color, alpha and size follow ramps over their
// age, and the vertices are written straight to the graphics FIFO. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/unk_801641F0.h"
#include "elem/unk_8015FB00.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void GXBegin(int type, int fmt, unsigned short n);

void fn_8016ABFC(float a, const Vec& v);
void fn_80160FD0();
void fn_80165AD8(int n, int a, const void* b, int c);  // the vertex format
void fn_80194C2C(Mat& m);  // inverts it
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
extern float lbl_8037F130[4][4];  // the view
extern float lbl_8037F0F0[4][4];

union Union_CC008000 {
    float f;
    unsigned long u;
};

// the graphics FIFO, as a member of the processor interface's registers
struct Struct_CC000000 {
    char pad[0x8000];
    Union_CC008000 unk8000;
};

#define GX_FIFO (((volatile Struct_CC000000*)0xCC000000)->unk8000)

static inline float fn_8015FB00_inline(float t, float t0, float t1)  // where t is in [t0, t1]
{
    if (t <= t0) {
        return 0.0f;
    }
    if (t >= t1) {
        return 1.0f;
    }
    return (t - t0) / (t1 - t0);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec fn_8015FB00_inline4(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    fn_80195E54(m, v, r);
    return r;
}

inline Vec Struct_8015FB00_Color::fn_8015FB00_inline2(float t) const
{
    return unk0[0] + (unk0[1] - unk0[0]) * ::fn_8015FB00_inline(t, unk18, unk1C);
}

inline float Struct_8015FB00_Ramp::fn_8015FB00_inline2(float t) const
{
    return (unk4 - unk0) * ::fn_8015FB00_inline(t, unk8, unkC) + unk0;
}

static inline int fn_8015FB00_inline2(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    if (i > 0) {
        int r = 0xFF;  // compared from a register in the original
        if (r > i) {
            r = i;
        }
        return r;
    }
    return 0;
}

static inline unsigned long fn_8015FB00_inline6(const Vec4& c)  // as RGBA bytes
{
    return fn_8015FB00_inline2(c.unk0) << 24 | fn_8015FB00_inline2(c.unk4) << 16 |
           fn_8015FB00_inline2(c.unk8) << 8 | fn_8015FB00_inline2(c.unkC);
}

static inline void fn_8015FB00_inline3(const Vec& p, unsigned long c, float u, float v)
{
    GX_FIFO.f = p.unk0;
    GX_FIFO.f = p.unk4;
    GX_FIFO.f = p.unk8;
    GX_FIFO.f = GX_FIFO.f = 0.0f;
    GX_FIFO.f = 1.0f;
    GX_FIFO.u = c;
    GX_FIFO.f = u;
    GX_FIFO.f = v;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 0.0f;
}

int fn_8015FB00(float a, Struct_8015FB00* s, unsigned long count, Struct_8012D5A8* p, int mode, void* arg)
{
    // NON-MATCHING: the age ramps' loads and the vertex writes are scheduled differently, and the
    // reciprocal square root computes e * 0.5 last (as one expression; fn_80194800_inline's form
    // matches more of the other units)
    fn_8016ABFC(1.0f, Vec(0.0f, 0.0f, 0.0f));
    fn_80160FD0();
    static Class_801641F0 lbl_8037EAE8;
    if (count) {
        void* tex = s->unk0;
        int i = 0;
        if (tex) {
            lbl_8037EAE8.fn_80164744(i, tex, 1, 0);
            lbl_8037EAE8.unk104 = 1;
            lbl_8037EAE8.unk10C[i].unk0 = 3;
            lbl_8037EAE8.unk10C[i].unk4 = 1;
            lbl_8037EAE8.unk10C[i].unk8 = 1;
            lbl_8037EAE8.unk18C[i].unk0 = 3;
            lbl_8037EAE8.unk18C[i].unk4 = 1;
            lbl_8037EAE8.unk18C[i].unk8 = 1;
        } else {
            lbl_8037EAE8.unk104 = 0;
            lbl_8037EAE8.unk10C[i].unk0 = 1;
            lbl_8037EAE8.unk10C[i].unk4 = 0x16;
            lbl_8037EAE8.unk10C[i].unk8 = 1;
            lbl_8037EAE8.unk18C[i].unk0 = 1;
            lbl_8037EAE8.unk18C[i].unk4 = 0x16;
            lbl_8037EAE8.unk18C[i].unk8 = 1;
        }
        lbl_8037EAE8.unk0 = s->unk44;
        lbl_8037EAE8.fn_80164454(1);
        lbl_8037EAE8.unkC_f.b0 = 0;
        lbl_8037EAE8.unkC_f.b12 = 0;
        lbl_8037EAE8.unk4 = 0;
        lbl_8037EAE8.unk8 = 0.0f;
        lbl_8037EAE8.fn_801614FC(0);
        // the camera's right and up axes in the world
        Vec r(1.0f, 0.0f, 0.0f);
        Vec u(0.0f, 1.0f, 0.0f);
        {
            Mat m;
            PSMTX44Concat(lbl_8037F130, lbl_8037F0F0, m.unk0);
            fn_80194C2C(m);
            r = fn_8015FB00_inline4(m, r);
            u = fn_8015FB00_inline4(m, u);
        }
        float l = r.fn_80194800_inline2();
        if (l != 0.0f) {
            r *= fn_80194800_inline(l);
        }
        l = u.fn_80194800_inline2();
        if (l != 0.0f) {
            u *= fn_80194800_inline(l);
        }
        unsigned int n = (int)(count << 4) >> 4;
        fn_80165AD8(count, 0, 0, 1);
        GXBegin(0x90, 0, n * 6);
        for (; n > 0; n--, p++) {
            float t = p->unk20 + s->unk48;
            float size = s->unk34.fn_8015FB00_inline2(t) * p->unk24;
            unsigned long col = fn_8015FB00_inline6(Vec4(s->unk4.fn_8015FB00_inline2(t), s->unk24.fn_8015FB00_inline2(t)));
            Vec q(p->unk10.unk0 * s->unk48 + p->unk0.unk0, p->unk10.unk4 * s->unk48 + p->unk0.unk4,
                  p->unk10.unk8 * s->unk48 + p->unk0.unk8);
            Vec dr = r * size;
            Vec du = u * size;
            Vec v;
            v = q - dr - du;
            fn_8015FB00_inline3(v, col, 0.0f, 0.0f);
            v = q + dr - du;
            fn_8015FB00_inline3(v, col, 1.0f, 0.0f);
            v = q - dr + du;
            fn_8015FB00_inline3(v, col, 0.0f, 1.0f);
            v = q - dr + du;
            fn_8015FB00_inline3(v, col, 0.0f, 1.0f);
            v = q + dr - du;
            fn_8015FB00_inline3(v, col, 1.0f, 0.0f);
            v = q + dr + du;
            fn_8015FB00_inline3(v, col, 1.0f, 1.0f);
        }
    }
    return 0;
}

// A material
class Class_80160590 : public Class_801641F0 {
public:
    Class_80160590();
};

Class_80160590::Class_80160590()
{
}

void fn_801605C0()
{
}

void fn_801605C4()
{
}
