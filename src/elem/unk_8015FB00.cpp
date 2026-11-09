#line 2 "c:/ad/jack/src/elem/unk_8015FB00.cpp"
// Particles drawn as camera-facing quads: their color, alpha and size follow ramps over their
// age, and the vertices are written straight to the graphics FIFO. All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/unk_801641F0.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void GXBegin(int type, int fmt, unsigned short n);

void fn_8016ABFC(float a, const Vec& v);
void fn_80160FD0();
void fn_80165AD8(unsigned long n, int a, int b, int c);  // the vertex format
void fn_80194C2C(float m[4][4]);  // inverts it
Vec fn_80195E54(const float m[4][4], const Vec& v);  // a direction
extern float lbl_8037F130[4][4];  // the view
extern float lbl_8037F0F0[4][4];

union Union_CC008000 {
    float f;
    unsigned long u;
};

#define GX_FIFO (*(volatile Union_CC008000*)0xCC008000)

// How the particles look
struct Struct_8015FB00 {
    void* unk0;  // texture
    Vec unk4;    // color: from
    Vec unk10;   // to
    float unk1C;  // over these ages
    float unk20;
    float unk24;  // alpha: from
    float unk28;  // to
    float unk2C;
    float unk30;
    float unk34;  // size: from
    float unk38;  // to
    float unk3C;
    float unk40;
    int unk44;    // blend mode
    float unk48;  // the time since the update
};

// A particle
struct Struct_8015FB00_P {
    Vec unk0;   // position
    float unkC;
    Vec unk10;  // velocity
    float unk1C;
    float unk20;  // age
    float unk24;  // size
    char unk28[0x8];
};

static inline float fn_8015FB00_inline(float t, float t0, float t1)  // where t is in [t0, t1]
{
    float f = 0.0f;
    if (t0 < t) {
        f = 1.0f;
        if (t < t1) {
            f = (t - t0) / (t1 - t0);
        }
    }
    return f;
}

static inline int fn_8015FB00_inline2(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    if (i < 1) {
        return 0;
    }
    if (i < 0xFF) {
        return i;
    }
    return 0xFF;
}

static inline void fn_8015FB00_inline3(float x, float y, float z, unsigned long c, float u, float v)
{
    GX_FIFO.f = x;
    GX_FIFO.f = y;
    GX_FIFO.f = z;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 1.0f;
    GX_FIFO.u = c;
    GX_FIFO.f = u;
    GX_FIFO.f = v;
    GX_FIFO.f = 0.0f;
    GX_FIFO.f = 0.0f;
}

int fn_8015FB00(Struct_8015FB00* s, unsigned long count, Struct_8015FB00_P* p)
{
    // NON-MATCHING: first draft
    static Class_801641F0 lbl_8037EAE8;
    fn_8016ABFC(1.0f, Vec(0.0f, 0.0f, 0.0f));
    fn_80160FD0();
    if (count) {
        void* tex = s->unk0;
        if (!tex) {
            lbl_8037EAE8.unk18C[0].unk4 = 0x16;
            lbl_8037EAE8.unk10C[0].unk0 = 1;
            lbl_8037EAE8.unk10C[0].unk4 = 0x16;
            lbl_8037EAE8.unk18C[0].unk0 = 1;
        } else {
            lbl_8037EAE8.fn_80164744(0, tex, 1, 0);
            lbl_8037EAE8.unk18C[0].unk0 = 3;
            lbl_8037EAE8.unk10C[0].unk0 = 3;
            lbl_8037EAE8.unk10C[0].unk4 = 1;
            lbl_8037EAE8.unk18C[0].unk4 = 1;
        }
        lbl_8037EAE8.unk104 = tex != 0;
        lbl_8037EAE8.unk18C[0].unk8 = 1;
        lbl_8037EAE8.unk10C[0].unk8 = 1;
        lbl_8037EAE8.unk0 = s->unk44;
        lbl_8037EAE8.fn_80164454(1);
        lbl_8037EAE8.unkC &= ~0x1001;
        lbl_8037EAE8.unk4 = 0;
        lbl_8037EAE8.unk8 = 0.0f;
        lbl_8037EAE8.fn_801614FC(0);
        float m[4][4];
        PSMTX44Concat(lbl_8037F130, lbl_8037F0F0, m);
        fn_80194C2C(m);
        Vec r = fn_80195E54(m, Vec(1.0f, 0.0f, 0.0f));
        Vec u = fn_80195E54(m, Vec(0.0f, 1.0f, 0.0f));
        float l = r.unk8 * r.unk8 + r.unk0 * r.unk0 + r.unk4 * r.unk4;
        if (l != 0.0f) {
            float k = fn_80194800_inline(l);
            r = Vec(r.unk0 * k, r.unk4 * k, r.unk8 * k);
        }
        l = u.unk8 * u.unk8 + u.unk0 * u.unk0 + u.unk4 * u.unk4;
        if (l != 0.0f) {
            float k = fn_80194800_inline(l);
            u = Vec(u.unk0 * k, u.unk4 * k, u.unk8 * k);
        }
        int n = (int)(count << 4) >> 4;
        fn_80165AD8(count, 0, 0, 1);
        GXBegin(0x90, 0, n * 6);
        for (; n > 0; n--, p++) {
            float t = p->unk20 + s->unk48;
            float size = ((s->unk38 - s->unk34) * fn_8015FB00_inline(t, s->unk3C, s->unk40) + s->unk34) * p->unk24;
            float f = fn_8015FB00_inline(t, s->unk1C, s->unk20);
            Vec c(s->unk4.unk0 + (s->unk10.unk0 - s->unk4.unk0) * f, s->unk4.unk4 + (s->unk10.unk4 - s->unk4.unk4) * f,
                  s->unk4.unk8 + (s->unk10.unk8 - s->unk4.unk8) * f);
            float a = (s->unk28 - s->unk24) * fn_8015FB00_inline(t, s->unk2C, s->unk30) + s->unk24;
            unsigned long col = fn_8015FB00_inline2(c.unk0) << 24 | fn_8015FB00_inline2(c.unk4) << 16 |
                                fn_8015FB00_inline2(c.unk8) << 8 | fn_8015FB00_inline2(a);
            Vec q(p->unk10.unk0 * s->unk48 + p->unk0.unk0, p->unk10.unk4 * s->unk48 + p->unk0.unk4,
                  p->unk10.unk8 * s->unk48 + p->unk0.unk8);
            Vec dr(r.unk0 * size, r.unk4 * size, r.unk8 * size);
            Vec du(u.unk0 * size, u.unk4 * size, u.unk8 * size);
            fn_8015FB00_inline3(q.unk0 - dr.unk0 - du.unk0, q.unk4 - dr.unk4 - du.unk4, q.unk8 - dr.unk8 - du.unk8, col,
                                0.0f, 0.0f);
            fn_8015FB00_inline3(q.unk0 + dr.unk0 - du.unk0, q.unk4 + dr.unk4 - du.unk4, q.unk8 + dr.unk8 - du.unk8, col,
                                1.0f, 0.0f);
            fn_8015FB00_inline3(q.unk0 - dr.unk0 + du.unk0, q.unk4 - dr.unk4 + du.unk4, q.unk8 - dr.unk8 + du.unk8, col,
                                0.0f, 1.0f);
            fn_8015FB00_inline3(q.unk0 - dr.unk0 + du.unk0, q.unk4 - dr.unk4 + du.unk4, q.unk8 - dr.unk8 + du.unk8, col,
                                0.0f, 1.0f);
            fn_8015FB00_inline3(q.unk0 + dr.unk0 - du.unk0, q.unk4 + dr.unk4 - du.unk4, q.unk8 + dr.unk8 - du.unk8, col,
                                1.0f, 0.0f);
            fn_8015FB00_inline3(q.unk0 + dr.unk0 + du.unk0, q.unk4 + dr.unk4 + du.unk4, q.unk8 + dr.unk8 + du.unk8, col,
                                1.0f, 1.0f);
        }
    }
    return 0;
}

// A material
class Class_80160590 : public Class_801641F0 {
public:
    Class_80160590() {}
};

void fn_801605C0()
{
}

void fn_801605C4()
{
}
