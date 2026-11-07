#line 2 "c:/ad/jack/src/elem/mud/unk_800FC630.cpp"
// Rotations from angles and directions (the angles themselves are in elem/mud/unk_800FCC7C.cpp).
// All names are placeholders (see CLAUDE.md).
#include "elem/mud/unk_800FCC7C.h"

// Heading about Z, then pitch about X, then roll about Y
Quat fn_800FC630(float heading, float pitch, float roll)
{
    // NON-MATCHING: first draft (the original isn't inlined into its callers)
    float h = heading * 0.5f;
    float p = pitch * 0.5f;
    float r = roll * 0.5f;
    float s = sinf(h);
    Quat qh(0.0f, 0.0f, s, cosf(h));
    s = sinf(p);
    Quat qp(s, 0.0f, 0.0f, cosf(p));
    s = sinf(r);
    Quat qr(0.0f, s, 0.0f, cosf(r));
    return qh * qp * qr;
}

static inline void fn_800FC738_inline(Vec& v)  // normalizes in place
{
    float l = v.fn_80194800_inline2();
    if (l != 0.0f) {
        v *= fn_80194800_inline(l);
    }
}

static inline Vec fn_800FC738_inline2(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec fn_800FC738_inline3(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8,
               a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

// Turns q's Z axis towards up (by the half-way vector)
static inline Quat fn_800FC738_inline4(const Quat& q, const Vec& up)
{
    Vec a = q.fn_8018EF6C();
    fn_800FC738_inline(a);
    Vec b = up;
    fn_800FC738_inline(b);
    Vec c = fn_800FC738_inline2(a, b).fn_80194800_inline3();
    Vec axis = fn_800FC738_inline3(a, c);
    Quat d(axis.unk0, axis.unk4, axis.unk8, a.unk0 * c.unk0 + a.unk4 * c.unk4 + a.unk8 * c.unk8);
    return d * q;
}

// Looks along dir with up as the Z axis
Quat fn_800FC738(const Vec& dir, const Vec& up)
{
    // NON-MATCHING: first draft
    float t = (up.unk0 * dir.unk0 + up.unk4 * dir.unk4 + up.unk8 * dir.unk8) / dir.fn_80194800_inline2();
    Vec u(up.unk0 - dir.unk0 * t, up.unk4 - dir.unk4 * t, up.unk8 - dir.unk8 * t);
    Quat q = fn_800FC630(fn_800FCC50(dir), fn_800FCCB4(dir), 0.0f);
    return fn_800FC738_inline4(q, u);
}

Quat fn_800FC9C4(const Quat& q, const Vec& up)
{
    // NON-MATCHING: first draft
    return fn_800FC738_inline4(q, up);
}

Quat fn_800FCBB8(const Vec& dir, float roll)
{
    // NON-MATCHING: first draft
    return fn_800FC630(fn_800FCC50(dir), fn_800FCCB4(dir), roll);
}

float fn_800FCC24(const Vec& v)
{
    return atan2f(-v.unk0, v.unk4);
}

float fn_800FCC50(const Vec& v)
{
    return atan2f(-v.unk0, v.unk4);
}
