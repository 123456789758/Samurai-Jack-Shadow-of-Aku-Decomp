#line 2 "c:/ad/jack/src/elem/unk_801697F4.cpp"
// The camera and projection: perspective and orthographic projections with their clip planes
// (also kept in view space), the camera's rotation and position, the model matrices, and the
// hardware lights for a draw. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" {
struct GXColor {
    unsigned char r, g, b, a;
};
struct GXLightObj {
    char unk0[0x40];
};
void PSMTX44Transpose(const float a[4][4], float t[4][4]);
void GXSetProjection(const float m[4][4], int type);
void GXSetNumChans(unsigned char n);
void GXInitLightColor(GXLightObj* l, GXColor c);
void GXInitLightPos(GXLightObj* l, float x, float y, float z);
void GXInitLightAttn(GXLightObj* l, float a0, float a1, float a2, float k0, float k1, float k2);
void GXLoadLightObjImm(const GXLightObj* l, unsigned long id);
void GXSetChanMatColor(int chan, GXColor c);
void GXSetChanAmbColor(int chan, GXColor c);
void GXSetChanCtrl(int chan, unsigned char enable, int amb, int mat, unsigned long mask, int diff, int attn);
}

void fn_80195940(Mat& m, float l, float r, float b, float t, float n, float f);  // a perspective
void fn_80195838(Mat& m, float l, float r, float b, float t, float n, float f);  // an orthographic
void fn_80195D10(const Mat& m, const Vec& p, Vec4& out);
void fn_80194CF0(const Mat& m, const Vec4& v, Vec4& out);

// Planes
struct Struct_803886CC_Plane : Vec4 {
    ~Struct_803886CC_Plane() {}
};

struct Struct_803886CC {
    Struct_803886CC() { unk100 = 0; }
    Struct_803886CC_Plane unk0[16];
    int unk100;
};

// A light (elem/unk_8015EC1C.cpp)
struct Struct_8016A194 {
    int unk0;  // 0 ambient, 1 point, 2 directional
    float unk4[4];  // color
    float unk14[3];  // position or direction
    float unk20[3];  // attenuation
};

extern Vec lbl_8037F094;  // the eye
extern Quat lbl_8037F0A0;  // the camera's rotation
extern Mat lbl_8037F0B0;  // the projection
extern Mat lbl_8037F0F0;  // the view
extern Mat lbl_8037F130[4];  // the model matrices
extern Vec lbl_8037F3B0;
Struct_803886CC lbl_803886CC;  // the clip planes
Struct_803886CC lbl_803887D0;  // in view space
Vec4 lbl_80388904;  // ambient
GXLightObj lbl_80388914[8];
Struct_8016A194* lbl_80388B14[8];
extern GXLightObj lbl_803B98B0[8];  // the loaded lights
extern unsigned char lbl_803C0924;  // number of channels
extern unsigned long lbl_803C2C20;  // white
extern unsigned long lbl_803C2C24;

static inline void fn_801697F4_inline(Vec4& p, float x, float y, float z, float w)
{
    p.unk0 = x;
    p.unk4 = y;
    p.unk8 = z;
    p.unkC = w;
}

void fn_8016A0B0();

void fn_801697F4(float l, float r, float b, float t, float n, float f)
{
    // NON-MATCHING: first draft
    Mat m;
    fn_80195940(m, l, r, b, t, n, f);
    memcpy(&lbl_8037F0B0, &m, sizeof(m));
    float p[4][4];
    memcpy(p, &lbl_8037F0B0, sizeof(p));
    PSMTX44Transpose(p, p);
    GXSetProjection(p, 0);
    Struct_803886CC& c = lbl_803886CC;
    fn_801697F4_inline(c.unk0[0], 0.0f, 0.0f, -1.0f, 0.0f);
    c.unk0[0].unk0 = 0.0f;
    fn_801697F4_inline(c.unk0[1], 0.0f, 0.0f, 1.0f, f);
    fn_801697F4_inline(c.unk0[2], n, 0.0f, -1.0f, 0.0f);
    fn_801697F4_inline(c.unk0[3], -l, 0.0f, -1.0f, 0.0f);
    fn_801697F4_inline(c.unk0[4], 0.0f, -b, -1.0f, 0.0f);
    fn_801697F4_inline(c.unk0[5], 0.0f, t, -1.0f, 0.0f);
    c.unk100 = 6;
    int count = c.unk100;
    for (int i = 0; i < count; i++) {
        Vec4& q = c.unk0[i];
        float x = q.unk0;
        float y = q.unk4;
        float z = q.unk8;
        float d = (z * z) + (x * x) + y * y;
        if (d != 0.0f) {
            float k = fn_80194800_inline(d);
            z *= k;
            x *= k;
            y *= k;
        }
        q.unk4 = y;
        q.unk8 = z;
        q.unk0 = x;
    }
}

void fn_80169BA0(float l, float r, float b, float t, float n, float f)
{
    // NON-MATCHING: first draft
    fn_80195838(lbl_8037F0B0, l, r, b, t, n, f);
    PSMTX44Transpose(lbl_8037F0B0.unk0, lbl_8037F0B0.unk0);
    GXSetProjection(lbl_8037F0B0.unk0, 1);
    Struct_803886CC& c = lbl_803886CC;
    fn_801697F4_inline(c.unk0[0], 0.0f, 0.0f, -1.0f, n);
    fn_801697F4_inline(c.unk0[1], 0.0f, 0.0f, 1.0f, -f);
    fn_801697F4_inline(c.unk0[2], 0.0f, 0.0f, 0.0f, 0.0f);
    fn_801697F4_inline(c.unk0[3], -1.0f, 0.0f, 0.0f, -l);
    fn_801697F4_inline(c.unk0[4], 1.0f, 0.0f, 0.0f, r);
    fn_801697F4_inline(c.unk0[5], 0.0f, -1.0f, 0.0f, -b);
    c.unk0[6].unk4 = 1.0f;
    c.unk0[6].unk8 = 0.0f;
    c.unk0[6].unkC = t;
    c.unk100 = 6;
    c.unk0[6].unk0 = 0.0f;
}

void fn_80169DC8(const Quat& q, const Vec& p)
{
    // NON-MATCHING: first draft
    lbl_8037F094 = Vec(-p.unk0, -p.unk4, -p.unk8);
    float k = -(1.0f / ((q.unk8 * q.unk8) + (q.unkC * q.unkC) + q.unk0 * q.unk0 + q.unk4 * q.unk4));
    lbl_8037F0A0.unkC = -q.unkC * k;
    lbl_8037F0A0.unk0 = k * q.unk0;
    lbl_8037F0A0.unk4 = q.unk4 * k;
    lbl_8037F0A0.unk8 = q.unk8 * k;
    lbl_8037F0A0.fn_8018DC18(lbl_8037F0F0);
    fn_80195D10(lbl_8037F0F0, p, *(Vec4*)lbl_8037F0F0[3]);
    fn_8016A0B0();
}

void fn_80169F34(const Quat& q, const Vec& p)
{
    // NON-MATCHING: first draft
    lbl_8037F094 = p;
    lbl_8037F0A0.unk0 = q.unk0;
    lbl_8037F0A0.unk4 = q.unk4;
    lbl_8037F0A0.unk8 = q.unk8;
    lbl_8037F0A0.unkC = q.unkC;
    float k = -(1.0f / (q.unkC * q.unkC + q.unk8 * q.unk8 + q.unk0 * q.unk0 + q.unk4 * q.unk4));
    Quat c(k * q.unk0, q.unk4 * k, k * q.unk8, k * (-q.unkC));
    c.fn_8018DC18(lbl_8037F0F0);
    fn_80195D10(lbl_8037F0F0, Vec(-p.unk0, -p.unk4, -p.unk8), *(Vec4*)lbl_8037F0F0[3]);
    fn_8016A0B0();
}

void fn_8016A0B0()
{
    // NON-MATCHING: first draft
    lbl_803887D0.unk100 = 0;
    for (unsigned int i = 0; i < (int)(lbl_803886CC.unk100); i++) {
        Vec4 v;
        fn_80194CF0(lbl_8037F0F0, lbl_803886CC.unk0[i], v);
        (Vec4&)lbl_803887D0.unk0[lbl_803887D0.unk100++] = v;
    }
}

// The GX color channel shadows (the same inlines as elem/unk_801605F4.cpp's: a shared header in
// the original)
struct Struct_803B9770 {  // a color channel
    GXColor unk0;  // ambient
    unsigned char unk4;  // the ambient color is stale
    unsigned char unk5;  // the material color is
    GXColor unk6;  // material
    unsigned char unkA;  // enabled
    int unkC;   // ambient source
    int unk10;  // material source
    int unk14;  // lights
    int unk18;  // diffuse function
    int unk1C;  // attenuation function
};
extern Struct_803B9770 lbl_803B9770[9];

static inline void fn_8016A194_inline3(int chan, GXColor c)  // ambient color
{
    if (lbl_803B9770[chan].unk0.r != c.r || lbl_803B9770[chan].unk0.g != c.g || lbl_803B9770[chan].unk0.b != c.b || lbl_803B9770[chan].unk0.a != c.a || 0 != lbl_803B9770[chan].unk4) {
        lbl_803B9770[chan].unk4 = 0;
        lbl_803B9770[chan].unk0 = c;
        GXSetChanAmbColor(chan, c);
    }
}

static inline void fn_8016A194_inline4(int chan, GXColor c)  // material color
{
    if (lbl_803B9770[chan].unk6.r != c.r || lbl_803B9770[chan].unk6.g != c.g || lbl_803B9770[chan].unk6.b != c.b || lbl_803B9770[chan].unk6.a != c.a || 0 != lbl_803B9770[chan].unk5) {
        lbl_803B9770[chan].unk5 = 0;
        lbl_803B9770[chan].unk6 = c;
        GXSetChanMatColor(chan, c);
    }
}

static inline void fn_8016A194_inline5(int chan, int amb, unsigned long mask)  // a lit channel
{
    if (lbl_803B9770[chan].unkA != 1 || lbl_803B9770[chan].unkC != amb || lbl_803B9770[chan].unk10 != 0 || lbl_803B9770[chan].unk14 != mask || 2 != lbl_803B9770[chan].unk18 || 1 != lbl_803B9770[chan].unk1C) {
        (*(lbl_803B9770 + chan)).unk1C = 1;
        lbl_803B9770[chan].unk10 = 0;
        (*(lbl_803B9770 + chan)).unk18 = 2;
        lbl_803B9770[chan].unkA = 1;
        lbl_803B9770[chan].unkC = amb;
        lbl_803B9770[chan].unk14 = mask;
        GXSetChanCtrl(chan, 1, amb, 0, mask, 2, 1);
    }
}

static inline unsigned char fn_8016A194_inline(float c)  // a color component as a byte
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

// A color as bytes
static inline GXColor fn_8016A194_inline6(Vec4 v)
{
    GXColor c;
    c.r = fn_8016A194_inline(v.unk0);
    c.g = fn_8016A194_inline(v.unk4);
    c.b = fn_8016A194_inline(v.unk8);
    c.a = fn_8016A194_inline(v.unkC);
    return c;
}

static inline Vec4 fn_8016A194_inline7(const Vec4& a, const Vec4& b)  // component products
{
    return Vec4(a.unk0 * b.unk0, a.unk4 * b.unk4, a.unk8 * b.unk8, a.unkC * b.unkC);
}

static inline Vec fn_8016A194_inline8(const Mat& m, const Vec& p)  // a point transformed
{
    Vec w;
    fn_80195C18(m, p, w);
    return w;
}

Vec4* fn_8016A194(Vec4* out, int n, Struct_8016A194** lights, const Vec4& scale, const Vec4& ambScale,
                  const Vec4& ambAdd, int vtxColor)
{
    // NON-MATCHING: first draft
    if (lbl_803C0924 != 1) {
        lbl_803C0924 = 1;
        GXSetNumChans(1);
    }
    unsigned long mask = 0;
    fn_801697F4_inline(lbl_80388904, 0.0f, 0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < n; i++) {
        Struct_8016A194* l = lights[i];
        lbl_80388B14[i] = l;
        GXLightObj* o = &lbl_80388914[i];
        GXInitLightColor(o, fn_8016A194_inline6(fn_8016A194_inline7(*(const Vec4*)l->unk4, scale)));
        Vec p(l->unk14[0], l->unk14[1], l->unk14[2]);
        if (l->unk0 == 0) {
            lbl_80388904.unk0 += l->unk4[0];
            lbl_80388904.unk4 += l->unk4[1];
            lbl_80388904.unk8 += l->unk4[2];
            lbl_80388904.unkC += l->unk4[3];
            continue;
        }
        if (l->unk0 == 2) {
            float d = (p.unk0 * p.unk0) + (p.unk8 * p.unk8) + p.unk4 * p.unk4;
            if (d != 0.0f) {
                float k = fn_80194800_inline(d) * 1000.0f;
                p.unk0 = p.unk0 * k;
                p.unk4 = p.unk4 * k;
                p.unk8 = p.unk8 * k;
            }
            Vec w;
            w = fn_8016A194_inline8(lbl_8037F0F0, p);
            GXInitLightPos(o, w.unk0, w.unk4, w.unk8);
            GXInitLightAttn(o, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
        } else {
            Vec w;
            w = fn_8016A194_inline8(lbl_8037F0F0, p);
            GXInitLightPos(o, w.unk0, w.unk4, w.unk8);
            GXInitLightAttn(o, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, l->unk20[2]);
        }
        if (memcmp(&lbl_803B98B0[i], o, sizeof(GXLightObj))) {
            lbl_803B98B0[i] = *o;
            GXLoadLightObjImm(o, 1 << i);
        }
        mask |= 1 << i;
    }
    lbl_80388904.unk0 *= ambScale.unk0;
    lbl_80388904.unk4 *= ambScale.unk4;
    lbl_80388904.unk8 *= ambScale.unk8;
    lbl_80388904.unkC *= ambScale.unkC;
    lbl_80388904.unk0 += ambAdd.unk0;
    lbl_80388904.unk4 += ambAdd.unk4;
    lbl_80388904.unk8 += ambAdd.unk8;
    lbl_80388904.unkC = 1.0f;
    fn_8016A194_inline4(4, *(GXColor*)&lbl_803C2C20);
    fn_8016A194_inline3(4, *(GXColor*)&lbl_803C2C24);
    fn_8016A194_inline5(4, vtxColor != 0, mask);
    *out = lbl_80388904;
    return out;
}

void fn_8016A9DC(const Mat& m, int i)
{
    memcpy(&lbl_8037F130[i], &m, sizeof(Mat));
}

void fn_8016AA54(const Mat& m)
{
    memcpy(&lbl_8037F0F0, &m, sizeof(lbl_8037F0F0));
}

void fn_8016AAC4(const Mat& m, int ortho)
{
    // NON-MATCHING: first draft
    memcpy(&lbl_8037F0B0, &m, sizeof(lbl_8037F0B0));
    float p[4][4];
    memcpy(p, &lbl_8037F0B0, sizeof(p));
    PSMTX44Transpose(p, p);
    GXSetProjection(p, ortho != 0);
}

void fn_8016ABFC(float a, const Vec& v)
{
    lbl_8037F3B0 = v;
}

void fn_8016AC20(float fovX, float fovY, float aspect, float n, float f)
{
    // NON-MATCHING: first draft
    float tx = tanf(fovX * 0.5f * 0.017453292f);
    float ty = tanf(fovY * 0.5f * 0.017453292f);
    float x = ty * aspect;
    if (tx <= x) {
        ty = tx / aspect;
        x = tx;
    }
    fn_801697F4(-x, x, -ty, ty, n, f);
}

Struct_803886CC* fn_8016ACE0()
{
    return &lbl_803886CC;
}

Struct_803886CC* fn_8016ACEC()
{
    return &lbl_803887D0;
}

Struct_803886CC* fn_8016ACF8()
{
    return &lbl_803887D0;
}
