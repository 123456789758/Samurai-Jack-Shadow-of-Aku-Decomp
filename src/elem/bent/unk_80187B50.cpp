#line 2 "c:/ad/jack/src/elem/bent/unk_80187B50.cpp"
// Intersection tests: rays against triangles, spheres and cylinders, point-triangle distance,
// boxes against planes, and swept spheres and capsules. First drafts. All names are
// placeholders (see CLAUDE.md).
#include <new>

#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8017E22C.h"

// Header of a variable-length record: four bytes, then unk0 words of data
class Class_80187B50 {
public:
    unsigned char fn_80187B50() const;
    unsigned char fn_80187B58() const;
    unsigned char fn_80187B60() const;
    unsigned char fn_80187B68() const;
    const unsigned long* fn_80187B70() const;
    const Class_80187B50* fn_80187B78() const;

    unsigned char unk0;  // number of data words
    unsigned char unk1;
    unsigned char unk2;
    unsigned char unk3;
};

// Triangle
struct Struct_80187B8C {
    Vec unk0[3];
};

// Contact
struct Struct_80188E88 {
    Vec unk0;     // point
    Vec unkC;     // normal
    float unk18;  // time
    float unk1C;  // depth
};

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline float fn_80187B50_inline(const Vec& a, const Vec& b)  // dot product
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline Vec fn_80187B50_inline2(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

unsigned char Class_80187B50::fn_80187B50() const
{
    return unk0;
}

unsigned char Class_80187B50::fn_80187B58() const
{
    return unk1;
}

unsigned char Class_80187B50::fn_80187B60() const
{
    return unk2;
}

unsigned char Class_80187B50::fn_80187B68() const
{
    return unk3;
}

const unsigned long* Class_80187B50::fn_80187B70() const
{
    return (const unsigned long*)(this + 1);
}

const Class_80187B50* Class_80187B50::fn_80187B78() const
{
    return (const Class_80187B50*)((const unsigned long*)(this + 1) + unk0);
}

// Ray against the front of a triangle
int fn_80187B8C(const Vec& o, const Vec& d, const Struct_80187B8C& tri, float* t, float* uv)
{
    Vec e1 = tri.unk0[1] - tri.unk0[0];
    Vec e2 = tri.unk0[2] - tri.unk0[0];
    Vec p = fn_80187B50_inline2(d, e2);
    float det = fn_80187B50_inline(e1, p);
    if (det <= 0.000001f) {
        return 0;
    }
    Vec s = o - tri.unk0[0];
    float u = fn_80187B50_inline(s, p);
    if (u < 0.0f || u > det) {
        return 0;
    }
    Vec q = fn_80187B50_inline2(s, e1);
    float v = fn_80187B50_inline(d, q);
    if (v < 0.0f || u + v > det) {
        return 0;
    }
    float inv = 1.0f / det;
    if (t != 0) {
        *t = fn_80187B50_inline(e2, q) * inv;
    }
    if (uv != 0) {
        uv[0] = u * inv;
        uv[1] = v * inv;
    }
    return 1;
}

// Ray against both sides of a triangle
int fn_80187D50(const Vec& o, const Vec& d, const Struct_80187B8C& tri, float* t, float* uv)
{
    Vec e1 = tri.unk0[1] - tri.unk0[0];
    Vec e2 = tri.unk0[2] - tri.unk0[0];
    Vec p = fn_80187B50_inline2(d, e2);
    float det = fn_80187B50_inline(e1, p);
    if (det >= -0.000001f && det <= 0.000001f) {
        return 0;
    }
    float inv = 1.0f / det;
    Vec s = o - tri.unk0[0];
    float u = fn_80187B50_inline(s, p) * inv;
    if (u < 0.0f || u > 1.0f) {
        return 0;
    }
    Vec q = fn_80187B50_inline2(s, e1);
    float v = fn_80187B50_inline(d, q) * inv;
    if (v < 0.0f || u + v > 1.0f) {
        return 0;
    }
    if (t != 0) {
        *t = fn_80187B50_inline(e2, q) * inv;
    }
    if (uv != 0) {
        uv[0] = u;
        uv[1] = v;
    }
    return 1;
}

static inline unsigned int fn_80187F40_inline(float a, float b)  // sign bit of a - b
{
    float x = a - b;
    return *(unsigned int*)&x >> 31;
}

static inline void fn_80187F40_inline2(float* st, float s, float t)
{
    if (st != 0) {
        st[0] = s;
        st[1] = t;
    }
}

// NON-MATCHING: squared distance from a point to a triangle, and the closest point's parameters
// along the two edges from v0
float fn_80187F40(const Vec& p, const Vec& v0, const Vec& v1, const Vec& v2, float* st)
{
    Vec diff;
    Vec e0;
    Vec e1;
    e0 = v1 - v0;
    e1 = v2 - v0;
    diff = v0 - p;
    float a = fn_80187B50_inline(e0, e0);
    float b = fn_80187B50_inline(e0, e1);
    float c = fn_80187B50_inline(e1, e1);
    float d = fn_80187B50_inline(e0, diff);
    float e = fn_80187B50_inline(e1, diff);
    float f = fn_80187B50_inline(diff, diff);
    float det = fn_80194800_inline5(a * c - b * b);
    float s = b * e - c * d;
    float t = b * d - a * e;
    float tmp0;
    float tmp1;
    float numer;
    float denom;
    switch (fn_80187F40_inline(s + t, det) | fn_80187F40_inline(s, 0.0f) << 1 | fn_80187F40_inline(t, 0.0f) << 2) {
    case 7:  // vertex 0
        if (d < 0.0f) {
            t = 0.0f;
            if (-d >= a) {
                s = 1.0f;
                fn_80187F40_inline2(st, s, t);
                return fn_80194800_inline5(a + 2.0f * d + f);
            }
            s = -d / a;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(d * s + f);
        }
        s = 0.0f;
        if (e >= 0.0f) {
            t = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(f);
        }
        if (-e >= c) {
            t = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(c + 2.0f * e + f);
        }
        t = -e / c;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(e * t + f);
    case 3:  // s = 0 edge
        s = 0.0f;
        if (e >= 0.0f) {
            t = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(f);
        }
        if (-e >= c) {
            t = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(c + 2.0f * e + f);
        }
        t = -e / c;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(e * t + f);
    case 5:  // t = 0 edge
        t = 0.0f;
        if (d >= 0.0f) {
            s = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(f);
        }
        if (-d >= a) {
            s = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(a + 2.0f * d + f);
        }
        s = -d / a;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(d * s + f);
    case 1: {  // inside
        float inv = 1.0f / det;
        s *= inv;
        t *= inv;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(s * (a * s + b * t + 2.0f * d) + t * (b * s + c * t + 2.0f * e) + f);
    }
    case 2:
    case 6: {  // vertex 2
        tmp0 = b + d;
        tmp1 = c + e;
        if (tmp1 > tmp0) {
            numer = tmp1 - tmp0;
            denom = a - 2.0f * b + c;
            if (numer >= denom) {
                s = 1.0f;
                t = 0.0f;
                fn_80187F40_inline2(st, s, t);
                return fn_80194800_inline5(a + 2.0f * d + f);
            }
            s = numer / denom;
            t = 1.0f - s;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(s * (a * s + b * t + 2.0f * d) + t * (b * s + c * t + 2.0f * e) + f);
        }
        s = 0.0f;
        if (tmp1 <= 0.0f) {
            t = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(c + 2.0f * e + f);
        }
        if (e >= 0.0f) {
            t = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(f);
        }
        t = -e / c;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(e * t + f);
    }
    case 4: {  // vertex 1
        tmp0 = b + e;
        tmp1 = a + d;
        if (tmp1 > tmp0) {
            numer = tmp1 - tmp0;
            denom = a - 2.0f * b + c;
            if (numer >= denom) {
                t = 1.0f;
                s = 0.0f;
                fn_80187F40_inline2(st, s, t);
                return fn_80194800_inline5(c + 2.0f * e + f);
            }
            t = numer / denom;
            s = 1.0f - t;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(s * (a * s + b * t + 2.0f * d) + t * (b * s + c * t + 2.0f * e) + f);
        }
        t = 0.0f;
        if (tmp1 <= 0.0f) {
            s = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(a + 2.0f * d + f);
        }
        if (d >= 0.0f) {
            s = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(f);
        }
        s = -d / a;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(d * s + f);
    }
    case 0: {  // s + t = 1 edge
        numer = c + e - b - d;
        if (numer <= 0.0f) {
            s = 0.0f;
            t = 1.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(c + 2.0f * e + f);
        }
        denom = a - 2.0f * b + c;
        if (numer >= denom) {
            s = 1.0f;
            t = 0.0f;
            fn_80187F40_inline2(st, s, t);
            return fn_80194800_inline5(a + 2.0f * d + f);
        }
        s = numer / denom;
        t = 1.0f - s;
        fn_80187F40_inline2(st, s, t);
        return fn_80194800_inline5(s * (a * s + b * t + 2.0f * d) + t * (b * s + c * t + 2.0f * e) + f);
    }
    }
    return 0.0f;
}

// Ray against a sphere: both crossing times
int fn_80188534(float r, const Vec& o, const Vec& d, const Vec& c, float* t)
{
    float a = 2.0f * fn_80187B50_inline(d, d);
    if (a < 0.000001f) {
        return 0;
    }
    Vec m = o - c;
    float b = 2.0f * fn_80187B50_inline(m, d);
    float disc = b * b - (a + a) * (fn_80187B50_inline(m, m) - r * r);
    if (disc < 0.0f) {
        return 0;
    }
    if (t != 0) {
        float s = fn_80194800_inline6(disc);
        float inv = 1.0f / a;
        t[0] = (-b - s) * inv;
        t[1] = (-b + s) * inv;
    }
    return 1;
}

// Ray against an infinite cylinder: crossing times and heights along the axis
int fn_80188648(float r, const Vec& o, const Vec& d, const Vec& c, const Vec& axis, float* t, float* h)
{
    Vec m = o - c;
    Vec an = axis * (1.0f / fn_80187B50_inline(axis, axis));
    Vec dp = d - an * fn_80187B50_inline(axis, d);
    Vec mp = m - an * fn_80187B50_inline(axis, m);
    float a = fn_80187B50_inline(dp, dp);
    float b = fn_80187B50_inline(dp, mp);
    float disc = b * b - a * (fn_80187B50_inline(mp, mp) - r * r);
    if (disc < 0.0f) {
        return 0;
    }
    float ia = 1.0f / a;
    float s = fn_80194800_inline6(disc);
    float t0 = (-b - s) * ia;
    float t1 = (-b + s) * ia;
    if (t != 0) {
        t[0] = t0;
        t[1] = t1;
    }
    if (h != 0) {
        float hd = fn_80187B50_inline(an, d);
        float hm = fn_80187B50_inline(an, m);
        h[0] = t0 * hd + hm;
        h[1] = t1 * hd + hm;
    }
    return 1;
}

static inline float fn_80188878_inline(const Vec4& plane, const Vec& p)  // signed distance of a point
{
    return fn_80187B50_inline(Vec(plane.unk0, plane.unk4, plane.unk8), p) + plane.unkC;
}

// Distance of a box's lowest corner above a plane
float fn_80188878(const Vec4& plane, const Class_80039DD0& box)
{
    Vec p;
    Vec lo(box.fn_80039DD0_inline2());
    Vec hi(box.fn_80039DD0_inline3());
    if (plane.unk0 > 0.0f) {
        p[0] = lo.unk0;
    } else {
        p[0] = hi.unk0;
    }
    if (plane.unk4 > 0.0f) {
        p[1] = lo.unk4;
    } else {
        p[1] = hi.unk4;
    }
    if (plane.unk8 > 0.0f) {
        p[2] = lo.unk8;
    } else {
        p[2] = hi.unk8;
    }
    return fn_80188878_inline(plane, p);
}

// -1 if a box is behind a plane, 1 if in front, 0 if it straddles it
float fn_80188960(const Vec4& plane, const Class_80039DD0& box)
{
    Vec p;  // the corner farthest in front
    Vec q;  // the corner farthest behind
    Vec lo(box.fn_80039DD0_inline2());
    Vec hi(box.fn_80039DD0_inline3());
    if (plane.unk0 > 0.0f) {
        p[0] = hi.unk0;
        q[0] = lo.unk0;
    } else {
        p[0] = lo.unk0;
        q[0] = hi.unk0;
    }
    if (plane.unk4 > 0.0f) {
        p[1] = hi.unk4;
        q[1] = lo.unk4;
    } else {
        p[1] = lo.unk4;
        q[1] = hi.unk4;
    }
    if (plane.unk8 > 0.0f) {
        p[2] = hi.unk8;
        q[2] = lo.unk8;
    } else {
        p[2] = lo.unk8;
        q[2] = hi.unk8;
    }
    if (fn_80188878_inline(plane, p) < 0.0f) {
        return -1.0f;
    }
    if (fn_80188878_inline(plane, q) > 0.0f) {
        return 1.0f;
    }
    return 0.0f;
}

int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Struct_80188E88* out);

// Ray against a sphere: the first crossing ahead. NON-MATCHING: 9 of 31 instructions differ (ours
// has 1 more), starting before the call to fn_80188534.
int fn_8018A1D8(float r, const Vec& o, const Vec& d, const Vec& c, float* out)
{
    float t[2];
    if (fn_80188534(r, o, d, c, t)) {
        float x = t[0];
        if (x >= 0.0f || (x = t[1], x >= 0.0f)) {
            if (out != 0) {
                *out = x;
            }
            return 1;
        }
    }
    return 0;
}

// Ray against a cylinder of unit height along axis
int fn_8018A250(float r, const Vec& o, const Vec& d, const Vec& c, const Vec& axis, float* out_t, float* out_h)
{
    float t[4];
    if (fn_80188648(r, o, d, c, axis, t, t + 2) && t[0] >= 0.0f && t[2] >= 0.0f && t[2] <= 1.0f) {
        if (out_t != 0) {
            *out_t = t[0];
        }
        if (out_h != 0) {
            *out_h = t[2];
        }
        return 1;
    }
    return 0;
}

// Moving sphere against a moving upright capsule. NON-MATCHING: 50 of 240 instructions differ (ours
// has 1 fewer), starting before the call to fn_80188E88.
int fn_80188AC8(float r0, float h0, float r1, float h1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Struct_80188E88* out)
{
    float h = (h0 - r0) + (h1 - r1);
    if (h <= 0.0f) {
        return fn_80188E88(r0, r1, a0, a1, b0, b1, out);
    }
    Vec rel = (a1 - a0) - (b1 - b0);
    Vec base(b0.unk0, b0.unk4, b0.unk8 - h);
    float tt;
    if (fn_8018A250(r0 + r1, a0, rel, base, Vec(0.0f, 0.0f, h + h), &tt, 0)) {
        Vec p(rel.unk0 * tt + a0.unk0, rel.unk4 * tt + a0.unk4, rel.unk8 * tt + a0.unk8);
        Vec n = b0 - p;
        n.unk8 = 0.0f;
        out->unk18 = tt;
        out->unkC = n.fn_80194800_inline3();
        out->unk0 = p - out->unkC * r0;
        out->unk1C = 0.0f;
        return 1;
    }
    if (!fn_80188E88(r0, r1, a0, a0 + rel, base, base, out)) {
        Vec top(b0.unk0, b0.unk4, b0.unk8 + h);
        return fn_80188E88(r0, r1, a0, a0 + rel, top, top, out) != 0;
    }
    return 1;
}
// NON-MATCHING: two moving spheres: the first contact
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Struct_80188E88* out)
{
    float rr = r0 + r1;
    Vec v = (a1 - a0) - (b1 - b0);
    float a = fn_80187B50_inline(v, v);
    Vec m = a0 - b0;
    float c = fn_80187B50_inline(m, m);
    float b = fn_80187B50_inline(v, m);
    if (c < rr * rr && b <= 0.0f) {
        if (c > 0.00001f) {
            out->unkC = m.fn_80194800_inline3();
        } else {
            out->unkC.fn_80194800_inline4(0.0f, 0.0f, 1.0f);
        }
        float f = r0 / rr;
        out->unk0 = a0 + (b0 - a0) * f;
        float dist = fn_80194800_inline6(c);
        out->unk18 = 0.0f;
        out->unk1C = rr - dist;
        return 1;
    }
    float disc = b * b - a * (c - rr * rr);
    if (disc <= 0.0f) {
        return 0;
    }
    float t = (-b - fn_80194800_inline6(disc)) / a;
    if (t >= 0.0f && t < 1.0f) {
        Vec pa = a0 + (a1 - a0) * t;
        Vec pb = b0 + (b1 - b0) * t;
        out->unkC = (pa - pb).fn_80194800_inline3();
        float f = r0 / rr;
        out->unk1C = 0.0f;
        out->unk18 = t;
        out->unk0 = ((pb - pa) * f) + pa;
        return 1;
    }
    return 0;
}
// Whether two moving spheres meet
int fn_80189358(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1)
{
    float rr = r0 + r1;
    Vec v = (a1 - a0) - (b1 - b0);
    float a = fn_80187B50_inline(v, v);
    Vec m = a0 - b0;
    if (a == 0.0f) {
        return fn_80187B50_inline(m, m) < rr * rr;
    }
    float b = fn_80187B50_inline(v, m);
    float disc = b * b - a * (fn_80187B50_inline(m, m) - rr * rr);
    if (disc <= 0.0f) {
        return 0;
    }
    float t0 = (-b - fn_80194800_inline6(disc)) / a;
    float t1 = (-b + fn_80194800_inline6(disc)) / a;
    return t0 <= 1.0f && t1 >= 0.0f;
}

// A sphere moving along d against a triangle. NON-MATCHING: a float test the original has in the
// bso form (cror + bso; unsolved, see CLAUDE.md); the original's stack frame is 0x10 bytes smaller;
// 566 of 827 instructions differ (ours has 7 more).
int fn_80189508(float r, float tmax, const Struct_80187B8C& tri, const Vec& o, const Vec& d, Struct_80188E88* out)
{
    const Vec* v = tri.unk0;
    Vec n = fn_80187B50_inline2(v[1] - v[0], v[2] - v[1]).fn_80194800_inline3();
    Vec q = (o - v[0]) + d;
    if (fn_80187B50_inline(q, n) >= r) {
        return 0;
    }
    float dn = fn_80187B50_inline(d, n);
    if (dn >= 0.0f) {
        return 0;
    }
    if (r == 0.0f) {
        float t;
        if (tmax != 0.0f && fn_80187B8C(o, d, tri, &t, 0) && t >= 0.0f && t < tmax) {
            out->unkC = n;
            out->unk0 = o + d * t;
            if (t < 0.0f) {
                t = 0.0f;
            }
            out->unk1C = 0.0f;
            out->unk18 = t;
            return 1;
        }
        return 0;
    }
    float rr = r + 0.001f;
    float dsq;
    float st[2];
    if (fn_80187B50_inline(o - v[0], n) < rr && (dsq = fn_80187F40(o, v[0], v[1], v[2], st), dsq < (rr * rr))) {
        // already touching it
        Vec cp = ((v[2] - v[0]) * st[1]) + (v[0] + (v[1] - v[0]) * st[0]);
        Vec m = o - cp;
        if (fn_80187B50_inline(d, m) > 0.0f) {
            return 0;
        }
        float l = fn_80187B50_inline(m, m);
        out->unk0 = cp;
        if (l > 0.0f) {
            m = m.fn_80194800_inline3();
        } else {
            m.unk4 = n.unk4;
            m.unk8 = n.unk8;
            m.unk0 = n.unk0;
        }
        float dist = fn_80194800_inline6(dsq);
        out->unkC = m;
        out->unk18 = 0.0f;
        float depth = rr - dist;
        if (depth < 0.0f) {
            depth = 0.0f;
        }
        out->unk1C = depth;
        return 1;
    }
    if (dn == 0.0f || tmax == 0.0f) {
        return 0;
    }
    Vec off = n * r;
    float t;
    if (fn_80187B8C(o - off, d, tri, &t, 0) && t >= 0.0f && t < tmax) {
        out->unkC = n;
        out->unk0 = (d * t - off) + o;
        if (t < 0.0f) {
            t = 0.0f;
        }
        out->unk1C = 0.0f;
        out->unk18 = t;
        return 1;
    }
    // the vertices
    int any = 0;
    Vec hp(0.0f, 0.0f, 0.0f);
    Vec hn;
    float a = fn_80187B50_inline(d, d);
    int i;
    for (i = 0; i < 3; i++) {
        Vec m = o - v[i];
        float c = fn_80187B50_inline(m, m) - r * r;
        float b = fn_80187B50_inline(d, m);
        float disc = b * b - a * c;
        if (disc > 0.0f) {
            float tt;
            if (b < 0.0f) {
                tt = c / (-b + fn_80194800_inline6(disc));
            } else {
                tt = (-b - fn_80194800_inline6(disc)) / a;
            }
            if (tt >= 0.0f && tt < tmax) {
                hp = v[i];
                any = 1;
                hn = (m + d * tt).fn_80194800_inline3();
                tmax = tt;
            }
        }
    }
    // the edges
    int j = 2;
    for (i = 0; i < 3; i++) {
        Vec m = o - v[i];
        Vec e = v[j] - v[i];
        float de = fn_80187B50_inline(d, e);
        float ee = fn_80187B50_inline(e, e);
        float me = fn_80187B50_inline(m, e);
        float aa = a * ee - de * de;
        float cc = (fn_80187B50_inline(m, m) * ee - me * me) - r * r * ee;
        float bb = (ee + ee) * fn_80187B50_inline(m, d) - (me + me) * de;
        float disc = bb * bb - aa * 4.0f * cc;
        if (disc > 0.0f) {
            float tt;
            if (bb < 0.0f) {
                tt = (cc + cc) / (-bb + fn_80194800_inline6(disc));
            } else {
                tt = (-bb - fn_80194800_inline6(disc)) / (aa + aa);
            }
            if (tt >= 0.0f && tt < tmax) {
                float s = (tt * de + me) / ee;
                if (s > 0.0f && s < 1.0f) {
                    any = 1;
                    hp = v[i] + e * s;
                    hn = ((d * tt - e * s) + m).fn_80194800_inline3();
                    tmax = tt;
                }
            }
        }
        j = i;
    }
    if (any == 0) {
        return 0;
    }
    if (fn_80187B50_inline(hn, d) < 0.0f) {
        out->unk0 = hp;
        out->unkC = hn;
        out->unk1C = 0.0f;
        out->unk18 = tmax;
        return any;
    }
    return 0;
}

#include "elem/unk_static88.h"
