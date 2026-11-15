#line 2 "c:/ad/jack/src/elem/unk_8016F504.cpp"
// Joint transforms: a joint's matrix from its translation, rotation (Euler angles or a
// quaternion) and scale with its pivots, joint orientation and rotation axis, then a billboard
// mode that turns it towards the camera. All names are placeholders (see CLAUDE.md).
#include <new>
#include <math.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Identity(float m[4][4]);

void fn_801952B0(Mat& m, const Vec& t);  // a translation
void fn_8019546C(Mat& m, const Vec& s);  // scales it
void fn_80195368(Mat& m, const Vec& s);
void fn_801953FC(Mat& m, float s);
void fn_80185E28(const Vec& e, int order, Mat& m);  // a rotation from angles
Quat fn_80185EF4(const Vec& e, int order);
void fn_80195D10(const Mat& m, const Vec& p, Vec4& out);
void fn_80195E54(const Mat& m, const Vec& v, Vec& out);

// The camera, as the billboards see it
class Class_8016F7FC {
public:
    virtual void fn_v01(Mat& m);  // the view
    virtual void fn_v02(Vec& s);         // scale
    virtual void fn_v03(Vec& p);         // position
    virtual void fn_v04(Quat& q);        // rotation
    virtual void fn_v05(Vec& p);
    virtual void fn_v06(Quat& q);
};

// A joint
struct Struct_8016F504 {
    char unk0[0x20];
    Vec unk20;  // scale pivot
    Vec unk2C;  // scale pivot translation
    Vec unk38;  // rotate pivot
    Vec unk44;  // rotate pivot translation
    unsigned char unk50;  // billboard mode
    unsigned char unk51;  // rotation order
    char unk52[0x2];
    unsigned char unk54;  // compensates the parent's scale
    char unk55[0x3];
    Quat unk58;  // joint orientation
    Quat unk68;  // rotation axis
};

void fn_8016F504(const Struct_8016F504* j, const Vec& t, const Vec& r, const Vec& s, Mat& m)
{
    // NON-MATCHING: first draft
    Vec sp(-j->unk20.unk0, -j->unk20.unk4, -j->unk20.unk8);
    Vec a(j->unk20.unk0 + j->unk2C.unk0 - j->unk38.unk0, j->unk20.unk4 + j->unk2C.unk4 - j->unk38.unk4,
          j->unk20.unk8 + j->unk2C.unk8 - j->unk38.unk8);
    Vec b(j->unk38.unk0 + j->unk44.unk0, j->unk38.unk4 + j->unk44.unk4, j->unk38.unk8 + j->unk44.unk8);
    fn_801952B0(m, sp);
    fn_8019546C(m, s);
    m[3][0] += a.unk0;
    m[3][1] += a.unk4;
    m[3][2] += a.unk8;
    Mat rm;
    fn_80185E28(r, j->unk51, rm);
    PSMTX44Concat(m.unk0, rm.unk0, m.unk0);
    m[3][0] += t.unk0 + b.unk0;
    m[3][1] += t.unk4 + b.unk4;
    m[3][2] += b.unk8 + t.unk8;
}

void fn_8016F6C4(const Struct_8016F504* j, Class_8016F7FC* parent, const Vec& t, const Vec& r, const Vec& s,
                 Mat& m)
{
    // NON-MATCHING: first draft
    Quat q = j->unk68 * fn_80185EF4(r, j->unk51) * j->unk58;
    q.fn_8018DC18(m);
    if (j->unk54) {
        Vec ps;
        parent->fn_v02(ps);
        fn_8019546C(m, Vec(1.0f / ps.unk0, 1.0f / ps.unk4, 1.0f / ps.unk8));
    }
    m[3][1] = t.unk4;
    m[3][2] = t.unk8;
    m[3][0] = t.unk0;
    fn_80195368(m, s);
}

static inline void fn_8016F7FC_inline(Vec& v)  // normalizes in place
{
    float l = v.fn_80194800_inline2();
    if (l != 0.0f) {
        v *= fn_80194800_inline(l);
    }
}

static inline Vec fn_8016F7FC_inline2(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec fn_8016F7FC_inline3(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8,
               a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

void fn_8016F7FC(const Struct_8016F504* j, Class_8016F7FC* cam, const Vec& t, Mat& m)
{
    // NON-MATCHING: first draft
    switch (j->unk50) {
    case 0:
        cam->fn_v01(m);
        break;
    case 9:
        PSMTX44Identity(m.unk0);
        break;
    case 1: {
        cam->fn_v01(m);
        Vec p(j->unk38.unk0 + t.unk0, j->unk38.unk4 + t.unk4, j->unk38.unk8 + t.unk8);
        Vec w;
        fn_80195C18(m, p, w);
        fn_801952B0(m, Vec(w.unk0 - p.unk0, w.unk4 - p.unk4, w.unk8 - p.unk8));
        break;
    }
    case 2: {
        cam->fn_v01(m);
        Vec p(j->unk38.unk0 + t.unk0, j->unk38.unk4 + t.unk4, j->unk38.unk8 + t.unk8);
        Quat q(m);
        Quat c(-q.unk0, -q.unk4, -q.unk8, q.unkC);
        Vec d = c.fn_8018EF6C();
        // turns the Z axis towards it (by the half-way vector)
        Vec a(0.0f, 0.0f, 1.0f);
        fn_8016F7FC_inline(a);
        Vec b = d;
        fn_8016F7FC_inline(b);
        Vec h = fn_8016F7FC_inline2(a, b).fn_80194800_inline3();
        Vec axis = fn_8016F7FC_inline3(a, h);
        c.fn_8018DD74_inline3(axis.unk0, axis.unk4, axis.unk8, a.unk0 * h.unk0 + a.unk4 * h.unk4 + a.unk8 * h.unk8);
        Vec w;
        Quat r = q * c;
        fn_80195C18(m, p, w);
        Vec o;
        r.fn_8018E92C(p, o);
        m[3][0] = w.unk0 - o.unk0;
        m[3][1] = w.unk4 - o.unk4;
        m[3][2] = w.unk8 - o.unk8;
        r.fn_8018ED5C(m);
        break;
    }
    case 4: {
        cam->fn_v01(m);
        Vec p(j->unk38.unk0 + t.unk0, j->unk38.unk4 + t.unk4, j->unk38.unk8 + t.unk8);
        Vec w;
        fn_80195C18(m, p, w);
        Vec e;
        cam->fn_v03(e);
        Vec d(e.unk0 - w.unk0, e.unk4 - w.unk4, e.unk8 - w.unk8);
        Vec z(m[2][0], m[2][1], m[2][2]);
        Vec x(z.unk4 * d.unk8 - z.unk8 * d.unk4, z.unk8 * d.unk0 - z.unk0 * d.unk8, z.unk0 * d.unk4 - z.unk4 * d.unk0);
        Vec y(z.unk4 * x.unk8 - z.unk8 * x.unk4, z.unk8 * x.unk0 - z.unk0 * x.unk8, z.unk0 * x.unk4 - z.unk4 * x.unk0);
        float sx = fn_80194800_inline6(m[0][2] * m[0][2] + m[0][0] * m[0][0] + m[0][1] * m[0][1]);
        float l = (x.unk8 * x.unk8) + (x.unk0 * x.unk0) + x.unk4 * x.unk4;
        if (l != 0.0f) {
            float k = sx * fn_80194800_inline(l);
            x.fn_80194800_inline4(x.unk0 * k, x.unk4 * k, x.unk8 * k);
        }
        float sy = fn_80194800_inline6(m[1][2] * m[1][2] + m[1][0] * m[1][0] + m[1][1] * m[1][1]);
        l = y.unk8 * y.unk8 + y.unk0 * y.unk0 + y.unk4 * y.unk4;
        if (l != 0.0f) {
            float k = sy * fn_80194800_inline(l);
            y = Vec(y.unk0 * k, y.unk4 * k, y.unk8 * k);
        }
        m[0][0] = x.unk0;
        m[0][1] = x.unk4;
        m[0][2] = x.unk8;
        m[1][0] = y.unk0;
        m[1][1] = y.unk4;
        m[1][2] = y.unk8;
        Vec o;
        fn_80195E54(m, p, o);
        m[3][0] = w.unk0 - o.unk0;
        m[3][1] = w.unk4 - o.unk4;
        m[3][2] = w.unk8 - o.unk8;
        break;
    }
    case 3: {
        cam->fn_v01(m);
        Vec p(j->unk38.unk0 + t.unk0, j->unk38.unk4 + t.unk4, j->unk38.unk8 + t.unk8);
        Quat q;
        cam->fn_v04(q);
        float l = m[0][2] * m[0][2] + m[0][0] * m[0][0] + m[0][1] * m[0][1];
        float s = fn_80194800_inline6(l);
        Quat c(q.unk4, -q.unk0, q.unkC, -q.unk8);
        Vec w;
        fn_80195C18(m, p, w);
        Vec o;
        c.fn_8018E92C(p, o);
        m[3][1] = w.unk4 - o.unk4 * s;
        m[3][2] = w.unk8 - o.unk8 * s;
        m[3][0] = w.unk0 - o.unk0 * s;
        c.fn_8018ED5C(m);
        fn_801953FC(m, s);
        break;
    }
    case 5: {
        cam->fn_v01(m);
        Vec e;
        cam->fn_v03(e);
        m[3][2] = e.unk8 - j->unk38.unk8;
        m[3][1] = e.unk4 - j->unk38.unk4;
        m[3][0] = e.unk0 - j->unk38.unk0;
        break;
    }
    case 7: {
        cam->fn_v01(m);
        Vec e;
        Quat q;
        cam->fn_v05(e);
        cam->fn_v06(q);
        q.fn_8018DC18(m);
        fn_80195D10(m, Vec(-j->unk38.unk0, -j->unk38.unk4, -j->unk38.unk8), *(Vec4*)m[3]);
        m[3][0] += e.unk0;
        m[3][1] += e.unk4;
        m[3][2] += e.unk8;
        break;
    }
    case 8: {
        cam->fn_v01(m);
        Vec e;
        Quat q;
        cam->fn_v03(e);
        cam->fn_v04(q);
        q.fn_8018DC18(m);
        fn_80195D10(m, Vec(-j->unk38.unk0, -j->unk38.unk4, -j->unk38.unk8), *(Vec4*)m[3]);
        m[3][0] += e.unk0;
        m[3][1] += e.unk4;
        m[3][2] += e.unk8;
        break;
    }
    case 6: {
        cam->fn_v01(m);
        Vec p(j->unk38.unk0 + t.unk0, j->unk38.unk4 + t.unk4, j->unk38.unk8 + t.unk8);
        float l = m[2][2] * m[2][2] + m[2][0] * m[2][0] + m[2][1] * m[2][1];
        if (fabsf(l - 1.0f) <= 0.001f) {
            break;
        }
        float k = fn_80194800_inline(l);
        fn_80195D10(m, p, *(Vec4*)m[3]);
        fn_801953FC(m, k);
        fn_80195D10(m, Vec(-p.unk0, -p.unk4, -p.unk8), *(Vec4*)m[3]);
        break;
    }
    }
}

void fn_80170494(const Struct_8016F504* j, Class_8016F7FC* cam, const Vec& t, const Vec& r, const Vec& s,
                 Mat& m, Mat& out)
{
    Mat b;
    fn_8016F504(j, t, r, s, m);
    fn_8016F7FC(j, cam, t, b);
    PSMTX44Concat(m.unk0, b.unk0, out.unk0);
}

void fn_80170504(const Struct_8016F504* j, Class_8016F7FC* cam, const Vec& t, const Vec& r, const Vec& s,
                 Mat& m, Mat& out)
{
    // NON-MATCHING: first draft
    Mat b;
    fn_8016F6C4(j, cam, t, r, s, m);
    fn_8016F7FC(j, cam, t, b);
    PSMTX44Concat(m.unk0, b.unk0, out.unk0);
}
