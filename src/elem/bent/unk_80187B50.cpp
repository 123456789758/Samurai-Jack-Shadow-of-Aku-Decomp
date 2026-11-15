#line 2 "c:/ad/jack/src/elem/bent/unk_80187B50.cpp"
// Intersection tests: rays against triangles, spheres and cylinders, point-triangle distance,
// boxes against planes, and swept spheres and capsules. First drafts. All names are
// placeholders (see CLAUDE.md).
#include <new>

#include "elem/bent/unk_80194800.h"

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

static inline float fn_80187B50_inline3(float x)  // square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    const float r = x * (-(e * e * x - lbl_803BF300) * (e * lbl_803BF2F4));
    float s;
    asm("fsel %0,%1,%2,%3" : "=f"(s) : "f"(r), "f"(r), "f"(x));
    return s;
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

// NON-MATCHING: first draft (ray against the front of a triangle)
int fn_80187B8C(const Vec& o, const Vec& d, const Struct_80187B8C& tri, float* t, float* uv)
{
    Vec e1 = tri.unk0[1] - tri.unk0[0];
    Vec e2 = tri.unk0[2] - tri.unk0[0];
    Vec p = fn_80187B50_inline2(d, e2);
    float det = fn_80187B50_inline(e1, p);
    if (det > 0.000001f) {
        Vec s = o - tri.unk0[0];
        float u = fn_80187B50_inline(s, p);
        if (u >= 0.0f && u <= det) {
            Vec q = fn_80187B50_inline2(s, e1);
            float v = fn_80187B50_inline(d, q);
            if (v >= 0.0f && u + v <= det) {
                float inv = 1.0f / det;
                if (t != 0) {
                    *t = fn_80187B50_inline(e2, q) * inv;
                }
                if (uv != 0) {
                    uv[1] = v * inv;
                    uv[0] = u * inv;
                }
                return 1;
            }
        }
    }
    return 0;
}

// NON-MATCHING: first draft (ray against both sides of a triangle)
int fn_80187D50(const Vec& o, const Vec& d, const Struct_80187B8C& tri, float* t, float* uv)
{
    Vec e1 = tri.unk0[1] - tri.unk0[0];
    Vec e2 = tri.unk0[2] - tri.unk0[0];
    Vec p = fn_80187B50_inline2(d, e2);
    float det = fn_80187B50_inline(e1, p);
    if (det < -0.000001f || det > 0.000001f) {
        float inv = 1.0f / det;
        Vec s = o - tri.unk0[0];
        float u = inv * fn_80187B50_inline(s, p);
        if (u >= 0.0f && u <= 1.0f) {
            Vec q = fn_80187B50_inline2(s, e1);
            float v = fn_80187B50_inline(d, q) * inv;
            if (v >= 0.0f && u + v <= 1.0f) {
                if (t != 0) {
                    *t = fn_80187B50_inline(e2, q) * inv;
                }
                if (uv != 0) {
                    uv[1] = v;
                    uv[0] = u;
                }
                return 1;
            }
        }
    }
    return 0;
}

// NON-MATCHING: first draft (squared distance from a point to a triangle, and the closest point's
// parameters along the two edges from v0)
float fn_80187F40(const Vec& p, const Vec& v0, const Vec& v1, const Vec& v2, float* st)
{
    Vec e0 = v1 - v0;
    Vec e1 = v2 - v0;
    Vec diff = v0 - p;
    float a = fn_80187B50_inline(e0, e0);
    float b = fn_80187B50_inline(e0, e1);
    float c = fn_80187B50_inline(e1, e1);
    float d = fn_80187B50_inline(e0, diff);
    float e = fn_80187B50_inline(e1, diff);
    float f = fn_80187B50_inline(diff, diff);
    float det = fn_80194800_inline5(a * c - b * b);
    float s = e * b - c * d;
    float t = b * d - a * e;
    float sqr;
    unsigned int region = ((t + s - det) < 0.0f ? 1 : 0) | (s < 0.0f ? 2 : 0) | (t < 0.0f ? 4 : 0);
    switch (region) {
    case 3:  // s = 0 edge
        s = 0.0f;
        if (!(e >= 0.0f)) {
            if (-e < c) {
            t = -e / c;
            sqr = e * t;
        } else {
            t = 1.0f;
            sqr = c + e + e;
        }
        } else {
            t = 0.0f;
            sqr = f;
        }
        break;
    case 1: {  // inside
        float inv = 1.0f / det;
        s *= inv;
        t *= inv;
        sqr = s * (a * s + b * t + d + d) + t * (b * s + c * t + e + e);
        break;
    }
    case 5:  // t = 0 edge
        t = 0.0f;
        if (d >= 0.0f) {
            s = 0.0f;
            sqr = 0.0f;
        } else if (-d >= a) {
            s = 1.0f;
            sqr = a + d + d;
        } else {
            s = -d / a;
            sqr = d * s;
        }
        break;
    case 7:  // vertex 0
        if (!(d < 0.0f)) {
            s = 0.0f;
            if (e >= 0.0f) {
                t = 0.0f;
                sqr = 0.0f;
            } else if (-e >= c) {
                t = 1.0f;
                sqr = c + e + e;
            } else {
                t = -e / c;
                sqr = e * t;
            }
        } else {
            t = 0.0f;
            if (-d >= a) {
                s = 1.0f;
                sqr = a + d + d;
            } else {
                s = -d / a;
                sqr = d * s;
            }
        }
        break;
    case 0: {  // s + t = 1 edge
        float numer = c + e - b - d;
        if (numer <= 0.0f) {
            s = 0.0f;
            t = 1.0f;
            sqr = c + e + e;
        } else {
            float denom = a - b - b + c;
            if (numer >= denom) {
                s = 1.0f;
                t = 0.0f;
                sqr = a + d + d;
            } else {
                s = numer / denom;
                t = 1.0f - s;
                sqr = s * (a * s + b * t + d + d) + t * (b * s + c * t + e + e);
            }
        }
        break;
    }
    case 2: {  // vertex 2
        float tmp0 = b + d;
        float tmp1 = c + e;
        if (tmp1 > tmp0) {
            float numer = tmp1 - tmp0;
            float denom = a - b - b + c;
            if (numer >= denom) {
                s = 1.0f;
                t = 0.0f;
                sqr = a + d + d;
            } else {
                s = numer / denom;
                t = 1.0f - s;
                sqr = s * (a * s + b * t + d + d) + t * (b * s + c * t + e + e);
            }
        } else {
            s = 0.0f;
            if (tmp1 <= 0.0f) {
                t = 1.0f;
                sqr = c + e + e;
            } else if (e >= 0.0f) {
                t = 0.0f;
                sqr = 0.0f;
            } else {
                t = -e / c;
                sqr = e * t;
            }
        }
        break;
    }
    case 4:
    case 6: {  // vertex 1
        float tmp0 = b + e;
        float tmp1 = a + d;
        if (tmp1 > tmp0) {
            float numer = tmp1 - tmp0;
            float denom = a - b - b + c;
            if (numer >= denom) {
                t = 1.0f;
                s = 0.0f;
                sqr = c + e + e;
            } else {
                t = numer / denom;
                s = 1.0f - t;
                sqr = s * (a * s + b * t + d + d) + t * (b * s + c * t + e + e);
            }
        } else {
            t = 0.0f;
            if (tmp1 <= 0.0f) {
                s = 1.0f;
                sqr = a + d + d;
            } else if (d >= 0.0f) {
                s = 0.0f;
                sqr = 0.0f;
            } else {
                s = -d / a;
                sqr = d * s;
            }
        }
        break;
    }
    default:
        return 0.0f;
    }
    if (st != 0) {
        st[1] = t;
        st[0] = s;
    }
    return fn_80194800_inline5(sqr + f);
}

// NON-MATCHING: first draft (ray against a sphere: both crossing times)
int fn_80188534(float r, const Vec& o, const Vec& d, const Vec& c, float* t)
{
    float a = fn_80187B50_inline(d, d);
    a = a + a;
    if (a >= 0.000001f) {
        Vec m = o - c;
        float b = fn_80187B50_inline(m, d);
        b = b + b;
        float disc = b * b - (a + a) * (fn_80187B50_inline(m, m) - r * r);
        if (disc >= 0.0f) {
            if (t != 0) {
                float s = fn_80187B50_inline3(disc);
                float inv = 1.0f / a;
                t[1] = (-b + s) * inv;
                t[0] = (-b - s) * inv;
            }
            return 1;
        }
    }
    return 0;
}

// NON-MATCHING: first draft (ray against an infinite cylinder: crossing times and heights along
// the axis)
int fn_80188648(float r, const Vec& o, const Vec& d, const Vec& c, const Vec& axis, float* t, float* h)
{
    float inv = 1.0f / fn_80187B50_inline(axis, axis);
    Vec an = axis * inv;
    float dd = fn_80187B50_inline(axis, d);
    Vec dp = d - an * dd;
    Vec m = o - c;
    float md = fn_80187B50_inline(axis, m);
    Vec mp = m - an * md;
    float a = fn_80187B50_inline(dp, dp);
    float b = fn_80187B50_inline(dp, mp);
    float disc = b * b - (fn_80187B50_inline(mp, mp) - r * r) * a;
    if (disc >= 0.0f) {
        float ia = 1.0f / a;
        float s = fn_80187B50_inline3(disc);
        float t1 = (s + (-b)) * ia;
        float t0 = (-b - s) * ia;
        if (t != 0) {
            t[1] = t1;
            t[0] = t0;
        }
        if (h != 0) {
            float hm = fn_80187B50_inline(an, m);
            float hd = fn_80187B50_inline(an, d);
            h[1] = t1 * hd + hm;
            h[0] = t0 * hd + hm;
        }
        return 1;
    }
    return 0;
}

// NON-MATCHING: first draft (distance of a box's lowest corner above a plane)
float fn_80188878(const Vec4& plane, const float* box)
{
    float x = box[3];
    float z = box[5];
    float y = box[4];
    if (plane.unk0 > 0.0f) {
        x = box[0];
    }
    if (plane.unk4 > 0.0f) {
        y = box[1];
    }
    if (plane.unk8 > 0.0f) {
        z = box[2];
    }
    return x * plane.unk0 + plane.unk4 * y + plane.unk8 * z + plane.unkC;
}

// NON-MATCHING: first draft (-1 if a box is behind a plane, 1 if in front, 0 if it straddles it)
float fn_80188960(const Vec4& plane, const float* box)
{
    float lx = box[3];
    float hz = box[2];
    float ly = box[4];
    float hx = box[0];
    if (plane.unk0 > 0.0f) {
        hx = box[3];
        lx = box[0];
    }
    float hy = box[1];
    if (plane.unk4 > 0.0f) {
        hy = box[4];
        ly = box[1];
    }
    float lz = box[5];
    if (plane.unk8 > 0.0f) {
        lz = box[2];
        hz = box[5];
    }
    if ((plane.unk4 * hy) + (plane.unk0 * hx) + hz * plane.unk8 + plane.unkC < 0.0f) {
        return -1.0f;
    }
    if (plane.unk0 * lx + plane.unk4 * ly + lz * plane.unk8 + plane.unkC > 0.0f) {
        return 1.0f;
    }
    return 0.0f;
}

int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Struct_80188E88* out);

// NON-MATCHING: first draft (moving sphere against a moving upright capsule)
int fn_80188AC8(float r0, float h0, float r1, float h1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Struct_80188E88* out)
{
    float h = (h0 - r0) + (h1 - r1);
    if (h > 0.0f) {
        Vec axis(0.0f, 0.0f, h + h);
        Vec bd = b1 - b0;
        Vec base(b0.unk0, b0.unk4, b0.unk8 - h);
        Vec rel = (a1 - a0) - bd;
        float t[2];
        float s[2];
        bool ok = false;
        if (fn_80188648(r0 + r1, a0, rel, base, axis, t, s) && t[0] >= 0.0f && s[0] >= 0.0f && s[0] <= 1.0f) {
            ok = true;
        }
        if (ok) {
            float tt = t[0];
            Vec p(rel.unk0 * tt + a0.unk0, rel.unk4 * tt + a0.unk4, rel.unk8 * tt + a0.unk8);
            Vec n(b0.unk0 - p.unk0, b0.unk4 - p.unk4, 0.0f);
            out->unk18 = tt;
            n = n.fn_80194800_inline3();
            out->unkC = n;
            out->unk0 = p - n * r0;
            out->unk1C = 0.0f;
            return 1;
        }
        Vec e = rel + a0;
        if (fn_80188E88(r0, r1, a0, e, base, base, out)) {
            return 1;
        }
        Vec top(b0.unk0, b0.unk4, b0.unk8 + h);
        return fn_80188E88(r0, r1, a0, e, top, top, out) != 0;
    }
    return fn_80188E88(r0, r1, a0, a1, b0, b1, out);
}

// NON-MATCHING: first draft (two moving spheres: the first contact)
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1, Struct_80188E88* out)
{
    float rr = r0 + r1;
    Vec m = a0 - b0;
    Vec v = (a1 - a0) - (b1 - b0);
    float c = fn_80187B50_inline(m, m);
    float a = fn_80187B50_inline(v, v);
    float b = fn_80187B50_inline(v, m);
    if (rr * rr <= c || b > 0.0f) {
        float disc = b * b - a * (c - rr * rr);
        if (disc > 0.0f) {
            float t = (-b - fn_80187B50_inline3(disc)) / a;
            if (t >= 0.0f && t < 1.0f) {
                Vec pa = (a1 - a0) * t + a0;
                Vec pb = b0 + (b1 - b0) * t;
                Vec n = (pa - pb).fn_80194800_inline3();
                float f = r0 / rr;
                out->unkC = n;
                out->unk1C = 0.0f;
                out->unk18 = t;
                out->unk0 = pa + (pb - pa) * f;
                return 1;
            }
        }
        return 0;
    }
    if (c > 0.00001f) {
        out->unkC = m.fn_80194800_inline3();
    } else {
        out->unkC.unk0 = 0.0f;
        out->unkC.unk4 = 0.0f;
        out->unkC.unk8 = 1.0f;
    }
    float f = r0 / rr;
    out->unk18 = 0.0f;
    float dist = fn_80187B50_inline3(c);
    out->unk0 = a0 + (b0 - a0) * f;
    out->unk1C = rr - dist;
    return 1;
}

// NON-MATCHING: first draft (whether two moving spheres meet)
int fn_80189358(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1)
{
    float rr = r0 + r1;
    Vec m = a0 - b0;
    Vec v = (a1 - a0) - (b1 - b0);
    float a = fn_80187B50_inline(v, v);
    if (a == 0.0f) {
        return fn_80187B50_inline(m, m) < rr * rr;
    }
    float b = fn_80187B50_inline(v, m);
    float disc = b * b - a * (fn_80187B50_inline(m, m) - rr * rr);
    if (disc > 0.0f) {
        float s = fn_80187B50_inline3(disc);
        return (-b - s) / a <= 1.0f && (-b + s) / a >= 0.0f;
    }
    return 0;
}

// NON-MATCHING: first draft (a sphere moving along d against a triangle)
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
    if (fn_80187B50_inline(o - v[0], n) < rr && (dsq = fn_80187F40(o, v[0], v[1], v[2], st), rr * rr > dsq)) {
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
        float dist = fn_80187B50_inline3(dsq);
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
        out->unk0 = o + (d * t - off);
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
            if (!(b < 0.0f)) {
                tt = (-b - fn_80187B50_inline3(disc)) / a;
            } else {
                tt = c / (-b + fn_80187B50_inline3(disc));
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
            if (bb >= 0.0f) {
                tt = (-bb - fn_80187B50_inline3(disc)) / (aa + aa);
            } else {
                tt = (cc + cc) / (-bb + fn_80187B50_inline3(disc));
            }
            if (tt >= 0.0f && tt < tmax) {
                float s = (tt * de + me) / ee;
                if (s > 0.0f && s < 1.0f) {
                    any = 1;
                    hp = v[i] + e * s;
                    hn = (m + (d * tt - e * s)).fn_80194800_inline3();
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
        out->unk18 = tmax;
        out->unk0 = hp;
        out->unkC = hn;
        out->unk1C = 0.0f;
        return any;
    }
    return 0;
}

// NON-MATCHING: first draft (ray against a sphere: the first crossing ahead)
int fn_8018A1D8(float r, const Vec& o, const Vec& d, const Vec& c, float* out)
{
    float t[2];
    if (fn_80188534(r, o, d, c, t) && (t[0] >= 0.0f || (t[0] = t[1], t[1] >= 0.0f))) {
        if (out != 0) {
            *out = t[0];
        }
        return 1;
    }
    return 0;
}

// Ray against a cylinder of unit height along axis
int fn_8018A250(float r, const Vec& o, const Vec& d, const Vec& c, const Vec& axis, float* out_t, float* out_h)
{
    float t[2];
    float h[2];
    if (fn_80188648(r, o, d, c, axis, t, h) && t[0] >= 0.0f && h[0] >= 0.0f && h[0] <= 1.0f) {
        if (out_t != 0) {
            *out_t = t[0];
        }
        if (out_h != 0) {
            *out_h = h[0];
        }
        return 1;
    }
    return 0;
}
