#pragma implementation "pcomponents.h"
#line 2 "c:/ad/jack/src/elem/mud/pcomponents.cpp"
// The particle system's components. The emitters spread the particles of a frame over the time
// since the last one, moving them along with the emitter's matrix (interpolated from the last
// frame's). All names are placeholders (see CLAUDE.md).
#include <new>
#include <algorithm>
#include "elem/mud/pcomponents.h"
#include "elem/mud/unk_80130518.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

static inline void fn_80120A78_concat(Mat& r, const Mat& a, const Mat& b)
{
    PSMTX44Concat(a.unk0, b.unk0, r.unk0);
}
void fn_8016A9DC(const Mat& m, int a);
void fn_8015AFBC(const Class_80039DD0& box, const Vec4& color, const Mat& m);  // a debug box
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void fn_801948A8(Mat& m, const Vec& axis, float angle);   // a rotation
Vec fn_80194800(const Vec& v);                            // a vector perpendicular to v
float fn_8019412C(float lo, float hi);                    // a random number
unsigned long fn_801941C0(unsigned long n);               // a random number below n
int fn_801941FC(int lo, int hi);
void fn_801202C0(Struct_80130518& p, const Mat& m);       // moves a particle by a matrix
void fn_80120270(Struct_80130518* b, Struct_80130518* e, const Mat& m);

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec fn_80121594_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

static inline Mat fn_80120A78_sub(const Mat& a, const Mat& b)
{
    Mat r = a;
    for (int i = 0; 16 > i; i++) {
        (&(*(r.unk0 + 0))[0])[i] -= (&b.unk0[0][0])[i];
    }
    return r;
}

static inline Mat fn_80120A78_add(const Mat& a, const Mat& b)
{
    Mat r = a;
    for (int i = 0; 16 > i; i++) {
        (&(*(r.unk0 + 0))[0])[i] += (&b.unk0[0][0])[i];
    }
    return r;
}

static inline Vec4 operator*(const Vec4& v, float s)
{
    return Vec4(v.unk0 * s, v.unk4 * s, v.unk8 * s, v.unkC * s);
}

static inline Mat fn_80120A78_mul(const Mat& a, float s)
{
    Mat r;
    r.fn_80194CF0_inline3(0, a.fn_80194CF0_inline2(0) * s);
    r.fn_80194CF0_inline3(1, a.fn_80194CF0_inline2(1) * s);
    r.fn_80194CF0_inline3(2, a.fn_80194CF0_inline2(2) * s);
    r.fn_80194CF0_inline3(3, a.fn_80194CF0_inline2(3) * s);
    return r;
}

// A random number generator for std::random_shuffle
struct Struct_80125F18 {
    unsigned long operator()(unsigned long n) { return fn_801941C0(n); }
};

// What the sinks kill: the particles older than an age
struct Struct_801245DC {
    float unk0;
    bool operator()(const Struct_80130518& p) const
    {
        if (p.unk20 > unk0) {
            return 1;
        }
        return 0;
    }
};

// ... in a sphere
struct Struct_8012471C {
    Struct_8012471C(float a, float r2, const Vec& c) : unk0(a), unk4(r2), unk8(c) {}
    float unk0;  // age
    float unk4;  // radius squared
    Vec unk8;    // center
    bool operator()(const Struct_80130518& p) const
    {
        bool in = false;
        if (p.unk20 > unk0) {
            float d = (p.unk0 - unk8).fn_80194800_inline2();
            if (d <= unk4) {
                in = true;
            }
        }
        return in;
    }
};

// ... in a box
struct Struct_80124A80 {
    Struct_80124A80(const Mat& m, const Class_80039DD0& b) : unk0(m), unk40(b) {}

    Mat unk0;  // to the box's space
    Class_80039DD0 unk40;
    int operator()(const Struct_80130518& p) const
    {
        return unk40.fn_8017E7B0(fn_80121594_inline(unk0, p.unk0));
    }
};

// A matrix whose third row is a direction
static inline Vec fn_80120838_inline2(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline void fn_80120838_inline(Mat& m, const Vec4& a, const Vec4& b, const Vec4& c, const Vec4& d)
{
    m.fn_80194CF0_inline3(0, a);
    m.fn_80194CF0_inline3(1, b);
    m.fn_80194CF0_inline3(2, c);
    m.fn_80194CF0_inline3(3, d);
}

static void fn_80120838(const Vec& dir, Mat& m)
{
    Vec z = dir.fn_80194800_inline3();
    Vec x = fn_80194800(z).fn_80194800_inline3();
    Vec y = fn_80120838_inline2(z, x);
    fn_80120838_inline(m, Vec4(x, 0.0f), Vec4(y, 0.0f), Vec4(z, 0.0f), Vec4(0.0f, 0.0f, 0.0f, 1.0f));
}

void Class_80124E80::fn_v03(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0x90 bytes larger; the original copies a struct
    // field by field where ours copies words; 387 of 621 instructions differ (ours has 10 fewer),
    // starting before the call to Class_8011FDF4::fn_801204C4.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Mat prev;
    if (!unk10C) {
        unk10C = psys;
        unk98 = m;
        prev = m;
    } else if (unk10C == psys) {
        prev = unk98;
        unk98 = m;
    } else {
        prev = m;
    }
    float dt = psys->fn_80132440();
    int n = unkD8.fn_8012518C_inline(dt);
    Struct_80130518* b;
    Struct_80130518* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return;
    }
    int count = e - b;
    const Vec& pos = fn_80120394();
    float t = psys->fn_80132484();
    float t0 = t - dt;
    const Struct_80124E80_Range& range = unk104;
    if (!(range.unk0 >= range.unk4)) {
        psys->unkF4 = range.unk4;
    } else {
        psys->unkF4 = range.unk0;
    }
    for (int i = 0; i < count; i++) {
        Vec p(0.0f, 0.0f, 0.0f);
        Vec v(0.0f, 0.0f, 0.0f);
        Struct_80130518& q = b[i];
        float f = (float)(i + 1) / (float)count;
        float age = f * (t - t0) + t0;
        for (unsigned int k = 0; k < 3; k++) {
            v[k] = unkEC[k] + fn_8019412C(-unkF8[k], unkF8[k]);
            p[k] = fn_8019412C(-unkE0[k], unkE0[k]) + pos[k] - v[k] * age;
        }
        q.unk0 = p;
        q.unk10 = v;
        q.unk20 = -age;
        q.unk24 = fn_8019412C(range.unk0, range.unk4);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        fn_801202C0(q, it);
    }
    if (unk110 != 0.0f) {
        Vec p1 = fn_80121594_inline(m, pos);
        Vec p0 = fn_80121594_inline(prev, pos);
        Vec d = (p1 - p0) * (unk110 / dt);
        for (int i = 0; i < count; i++) {
            b[i].unk10 += d;
        }
    }
}

void Class_8012518C::fn_v03(void* h, void* ps)
{
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    if (unkF4 <= 0) {
        return;
    }
    float dt = psys->fn_80132440();
    int n = unk98.fn_8012518C_inline(dt);
    if (!n) {
        return;
    }
    int budget = unkA4;
    const Vec& pos = fn_80120394();
    Class_8011FDF4** t = unkF0;
    int nt = unkF4;
    fn_80121594(0.0f, r, &budget, pos, t, nt, (int)((int)floor(fn_8019412C(unkC0.unk0, unkC0.unk4) + 0.5)));
    Struct_80130518* end = r->unkC;
    Struct_80130518* first = end - (unkA4 - budget);
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    fn_80120270(first, end, m);
}

// Emits a line from `from` to the middle of the targets; branches to groups of them from there
bool Class_8012518C::fn_80121594(float carry, Class_80131D94* r, int* budget, const Vec& from,
                                 Class_8011FDF4** targets, int n, int segments)
{
    // NON-MATCHING: register allocation and spills; the original also keeps the 16-byte slot at
    // 0x28 in use through the lerp, so its tangent arrays sit 0x10 higher
    float c = carry;
    Vec sum(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < n; i++) {
        Vec p = targets[i]->fn_80120394();
        p = fn_80121594_inline(targets[i]->fn_801204C4(), p);
        sum += p;
    }
    sum *= 1.0f / n;
    sum = fn_80121594_inline(fn_801204C8(), sum);
    unsigned int s;
    if (n > 1) {
        float f = fn_8019412C(unkE0.unk0, unkE0.unk4);
        s = (int)floor(f * segments + 0.5);
        sum = from + (sum - from) * f;
    } else {
        s = segments;
    }
    if (s > 0) {
        const Struct_80124E80_Range& jitter = unkD8;
        Vec p[3];  // points
        Vec t[3];  // tangents out of them
        Vec u[3];  // tangents into the next
        p[0] = from;
        p[1] = fn_80121F50(0, s, from, sum);
        u[0] = p[1] - p[0];
        t[1] = u[0];
        for (int i = 1; s > i; i++) {
            p[2] = fn_80121F50(i, s, from, sum);
            u[1] = p[2] - p[1];
            t[2] = u[1];
            float k = fn_8019412C(jitter.unk0, jitter.unk4);
            Vec m((t[1].unk0 + u[1].unk0) * 0.5f, (t[1].unk4 + u[1].unk4) * 0.5f, (t[1].unk8 + u[1].unk8) * 0.5f);
            t[1] = t[1] + (m - t[1]) * k;
            u[1] = u[1] + (m - u[1]) * k;
            if (!fn_80122240(r, budget, p[0], u[0], p[1], t[1], &c)) {
                return false;
            }
            p[0] = p[1];
            p[1] = p[2];
            u[0] = u[1];
            t[1] = t[2];
        }
        p[2] = sum;
        u[1] = p[2] - p[1];
        t[2] = u[1];
        float k = fn_8019412C(jitter.unk0, jitter.unk4);
        Vec m((t[1].unk0 + u[1].unk0) * 0.5f, (t[1].unk4 + u[1].unk4) * 0.5f, (t[1].unk8 + u[1].unk8) * 0.5f);
        t[1] = t[1] + (m - t[1]) * k;
        u[1] = u[1] + (m - u[1]) * k;
        if (!fn_80122240(r, budget, p[0], u[0], p[1], t[1], &c)) {
            return false;
        }
        fn_80122240(r, budget, p[1], u[1], p[2], t[2], &c);
    } else {
        Vec d = sum - from;
        fn_80122240(r, budget, from, d, sum, d, &c);
    }
    if (n > 1 && *budget > 0) {
        Struct_80125F18 rng;
        std::random_shuffle(targets, targets + n, rng);
        int k = (int)floor(fn_8019412C(unkE8.unk0, unkE8.unk4) + 0.5);
        if (k > n) {
            k = n;
        }
        int j = 0;
        int rest = segments - s;
        for (int b = 1; b < k; b++) {
            const int e = fn_801941FC(j + 1, n - k + b + 1);
            if (!fn_80121594(c, r, budget, sum, targets + j, e - j, rest)) {
                return false;
            }
            j = e;
        }
        fn_80121594(c, r, budget, sum, targets + j, n - j, rest);
    }
    return *budget > 0;
}

static inline Quat fn_80121F50_inline(const Vec& axis, float ang)  // a rotation about an axis
{
    float l = axis.fn_80194800_inline2();
    if (fabsf(l * ang) < 1.17549435e-38f) {
        return Quat(0.0f, 0.0f, 0.0f, 1.0f);
    }
    float h = ang * 0.5f;
    float s = sinf(h);
    Vec v = axis * (s * fn_80194800_inline(l));
    return Quat(v.unk0, v.unk4, v.unk8, cosf(h));
}

Vec Class_8012518C::fn_80121F50(int i, int n, const Vec& a, const Vec& b)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 89 of 188 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8019412C.
    float j = fn_8019412C(unkD0.unk0, unkD0.unk4) * 0.5f / (float)(n + 1);
    j = fn_8019412C(-j, j);
    float f = (float)(i + 1) / (float)(n + 1) + j;
    Vec p = a + (b - a) * f;
    Vec d = b - a;
    float ang = fn_8019412C(0.0f, 6.2831855f);
    Quat q;
    q = fn_80121F50_inline(d, ang);
    Vec o = fn_80194800(d);
    q.fn_8018E92C(o, o);
    float rr = fn_8019412C(unkC8.unk0, unkC8.unk4);
    float l = o.fn_80194800_inline2();
    if (l != 0.0f) {
        o *= fn_80194800_inline(l) * rr;
    }
    p += o;
    return p;
}

// Emits particles along the Hermite curve from p0 to p1, from where the last curve left off
bool Class_8012518C::fn_80122240(Class_80131D94* r, int* budget, const Vec& p0, const Vec& t0,
                                 const Vec& p1, const Vec& t1, float* carry)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 197 of 296 instructions differ
    // (ours has 6 more), starting before the call to floor.
    Vec d = p1 - p0;
    float len = fn_80194800_inline6(d.fn_80194800_inline2());
    if (len == 0.0) {
        return true;
    }
    float u = *carry * (1.0f / len);
    float step = unkA0 * (1.0f / len);
    int n = (int)floor((1.0f - u) / step);
    if (n > *budget) {
        n = *budget;
    }
    Struct_80130518* b;
    Struct_80130518* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return false;
    }
    Struct_80130518* p = b;
    Vec A = -d + -d + t0 + t1;
    Vec B = d * 3.0f - (t0 + t0) - t1;
    if (u <= 1.0f) {
        do {
            float u2 = u * u;
            float u3 = u2 * u;
            Vec pos = A * u3 + B * u2 + t0 * u + p0;
            Vec v(unkA8.unk0 + fn_8019412C(-unkB4.unk0, unkB4.unk0), unkA8.unk4 + fn_8019412C(-unkB4.unk4, unkB4.unk4),
                  unkA8.unk8 + fn_8019412C(-unkB4.unk8, unkB4.unk8));
            p->unk0 = pos;
            p->unk10 = v;
            p->unk20 = 0.0f;
            p->unk24 = 1.0f;
            p++;
            if (p == e) {
                break;
            }
            u += step;
        } while (u <= 1.0f);
    }
    r->unkC = p;
    *budget -= p - b;
    *carry = (u - 1.0f) * len;
    bool ok = false;
    if (*budget > 0) {
        ok = e - b == n;
    }
    return ok;
}

void Class_801253DC::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: 33 of 154 instructions differ (ours has 3 fewer), starting before the call to
    // Class_801320B0::fn_80132484.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Vec dir(m.unk0[2][0], m.unk0[2][1], m.unk0[2][2]);
    if (unkA0 <= 0.0f) {
        dir *= unk98 * dt;
        do {
            p->unk10 += dir;
            p++;
        } while (p != e);
    } else {
        float r2 = unkA0 * unkA0;
        const Vec& c = fn_80121594_inline(m, fn_80120394());
        dir *= dt;
        do {
            float d2 = (p->unk0 - c).fn_80194800_inline2();
            if (d2 <= r2) {
                p->unk10 += dir * (fn_80194800_inline6(d2) / unkA0 * (unk9C - unk98) + unk98);
            }
            p++;
        } while (p != e);
    }
}

void Class_8012549C::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: 31 of 141 instructions differ (ours has 4 fewer), starting before the call to
    // Class_801320B0::fn_80132484.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Vec c = fn_80121594_inline(m, fn_80120394());
    float k = dt * unk98;
    if (unk9C <= 0.0f) {
        do {
            Vec d = c - p->unk0;
            p->unk10 += d * (k / (d.fn_80194800_inline2() + 0.001f));
            p++;
        } while (p != e);
    } else {
        float r2 = unk9C * unk9C;
        do {
            Vec d = c - p->unk0;
            float d2 = d.fn_80194800_inline2();
            if (d2 <= r2) {
                p->unk10 += d * (k / (d2 + 0.001f));
            }
            p++;
        } while (p != e);
    }
}

Class_80125544::Class_80125544(float bounce, float friction, const Struct_80122B64_Plane& pl)
    : unk98(bounce), unk9C(friction)
{
    // NON-MATCHING: the original's stack frame is 0x20 bytes larger; 39 of 67 instructions differ
    // (ours has 12 fewer), starting before the call to __14Class_8011FDF4.
    Mat m;
    fn_80120838(Vec(pl.unk0), m);
    Vec t(pl.unk0.unk0 * -pl.unk10, pl.unk0.unk4 * -pl.unk10, pl.unk0.unk8 * -pl.unk10);
    m.unk0[3][0] = t.unk0;
    m.unk0[3][1] = t.unk4;
    m.unk0[3][2] = t.unk8;
    m.unk0[3][3] = 1.0f;
    fn_8012039C(m);
}

static inline float fn_80125544_inline(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline float fn_80125544_inline2(const Vec4& pl, const Vec& q)  // distance to a plane
{
    return fn_80125544_inline(Vec(pl.unk0, pl.unk4, pl.unk8), q) + pl.unkC;
}

void Class_80125544::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: 24 of 155 instructions differ (ours has 2 fewer), starting before the call to
    // Class_801320B0::fn_80132484.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Vec n(m.unk0[2][0], m.unk0[2][1], m.unk0[2][2]);
    Vec c = fn_80121594_inline(m, fn_80120394());
    Vec4 plane(n, -fn_80125544_inline(n, c));
    do {
        float vd = fn_80125544_inline(n, p->unk10);
        if (vd < 0.0f) {
            if (fn_80125544_inline2(plane, p->unk0 + p->unk10 * dt) <= 0.0f) {
                Vec vn = n * vd;
                Vec t = p->unk10 - vn;
                p->unk10 = t * unk9C + -vn * unk98;
            }
        }
        p++;
    } while (p != e);
}

void Class_80125650::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: the original copies the end pointer for the loop too (r6), and its first loads
    // come in another register order
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Vec c = fn_80121594_inline(m, fn_80120394());
    float r2 = unk98 * unk98;
    Struct_80130518* q = p;
    do {
        Vec d = q->unk0 + q->unk10 * dt - c;
        float vd = fn_80125544_inline(d, q->unk10);
        if (vd < 0.0f) {
            float d2 = fn_80125544_inline(d, d);
            if (d2 <= r2) {
                d *= vd / d2;
                Vec t = q->unk10 - d;
                q->unk10 = t * unkA0 + -d * unk9C;
            }
        }
        q++;
    } while (q != e);
}

static inline Vec fn_80125790_inline(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    fn_80195E54(m, v, r);
    return r;
}

void Class_80125790::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; an if/else is laid out the
    // other way round; 81 of 237 instructions differ (ours has 1 fewer), starting before the call
    // to Class_8011FDF4::fn_801204C4.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Vec axis = fn_80125790_inline(m, Vec(0.0f, 0.0f, 1.0f));
    Vec c = fn_80121594_inline(m, fn_80120394());
    float dt = psys->fn_80132484();
    float r2;
    if (unk98 > 0.0f) {
        r2 = unk98 * unk98;
    } else {
        r2 = 3.4028235e38f;
    }
    for (; p != e; p++) {
        Vec d = p->unk0 - c;
        Vec rad = d - axis * fn_80125544_inline(axis, d);
        float l2 = fn_80125544_inline(rad, rad);
        if (l2 > 1e-06f && l2 <= r2) {
            Vec t = fn_80120838_inline2(axis, rad);
            float w = fn_80125544_inline(p->unk10, t) / l2;
            d += (p->unk10 - t * w) * dt;
            Mat rot;
            fn_801948A8(rot, axis, w * dt);
            d = fn_80125790_inline(rot, d);
            p->unk10 = fn_80125790_inline(rot, p->unk10);
            p->unk0 = c + d - p->unk10 * dt;
        }
    }
}

void Class_80125824::fn_v04(void* h, void* ps)
{
    // NON-MATCHING: 10 of 180 instructions differ, starting before the call to find_if.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* b = r->unk8;
    Struct_80130518* e = r->unkC;
    Struct_80130518* ne;
    if (unk9C <= 0.0f) {
        Struct_801245DC pr;
        pr.unk0 = unk98;
        ne = std::remove_if(b, e, pr);
    } else {
        Mat m;
        fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
        Vec c = fn_80121594_inline(m, fn_80120394());
        ne = std::remove_if(b, e, Struct_8012471C(unk98, unk9C * unk9C, c));
    }
    int k = e - ne;
    unkA0 = k;
    unkA4 += k;
    r->unkC = ne;
}

void Class_801258E8::fn_v04(void* h, void* ps)
{
    // NON-MATCHING: 8 of 239 instructions differ (ours has 1 more), starting before the call to
    // Class_8011FDF4::fn_801204C4.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* b = r->unk8;
    Struct_80130518* e = r->unkC;
    Mat m;
    fn_80120A78_concat(m, psys->fn_801204C4(), fn_801204C8());
    Class_80039DD0 box(unk98 * -0.5f, unk98 * 0.5f);
    Struct_80130518* ne = std::remove_if(b, e, Struct_80124A80(m, box));
    int k = e - ne;
    unkA4 = k;
    unkA8 += k;
    r->unkC = ne;
}

void Class_80125000::fn_v03(void* h, void* ps)
{
    // NON-MATCHING: the original's stack frame is 0xc0 bytes larger; an if/else is laid out the
    // other way round; 430 of 674 instructions differ (ours has 8 fewer), starting before the call
    // to Class_8011FDF4::fn_801204C4.
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Mat m;
    fn_80120A78_concat(m, fn_801204C4(), psys->fn_801204C8());
    Mat prev;
    if (!unk110) {
        unk110 = psys;
        unk98 = m;
        prev = m;
    } else if (unk110 == psys) {
        prev = unk98;
        unk98 = m;
    } else {
        prev = m;
    }
    float dt = psys->fn_80132440();
    int n = unkDC.fn_8012518C_inline(dt);
    int nb = unk118->fn_v06();
    Struct_80130518* b;
    Struct_80130518* e;
    r->fn_80130518(n, b, e);
    if (b == e) {
        return;
    }
    int count = e - b;
    const Vec& pos = fn_80120394();
    int base = unk118->fn_v07();
    int idx = unkD8;
    float t = psys->fn_80132484();
    float t0 = t - dt;
    const Struct_80124E80_Range& range = unk108;
    psys->unkF4 = range.unk0 >= range.unk4 ? range.unk0 : range.unk4;
    for (int i = 0; i < count; i++) {
        if (idx >= nb) {
            idx = 0;
        }
        Vec p(0.0f, 0.0f, 0.0f);
        Vec v(0.0f, 0.0f, 0.0f);
        Struct_80130518& q = b[i];
        float f = (float)(i + 1) / (float)count;
        float age = f * (t - t0) + t0;
        Mat bm;
        unk118->fn_v05(idx + base, bm);
        p = fn_80121594_inline(bm, p);
        for (int k = 0; k < 3; k++) {
            v[k] = unkF0[k] + fn_8019412C(-unkFC[k], unkFC[k]);
            p[k] = p[k] + fn_8019412C(-unkE4[k], unkE4[k]) - v[k] * age;
        }
        q.unk0 = p;
        q.unk10 = v;
        q.unk20 = -age;
        q.unk24 = fn_8019412C(range.unk0, range.unk4);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        fn_801202C0(q, it);
        idx++;
    }
    unkD8 = idx;
    if (unk114 != 0.0f) {
        Vec p1 = fn_80121594_inline(m, pos);
        Vec p0 = fn_80121594_inline(prev, pos);
        Vec d = (p1 - p0) * (unk114 / dt);
        for (int i = 0; i < count; i++) {
            b[i].unk10 += d;
        }
    }
}

void Class_80124E80::fn_v01(const void* color)
{
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    fn_8015AFBC(Class_80039DD0(-unkE0, unkE0), Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_8038AE7C);
}

int Class_8012518C::fn_80125AC8(int n)
{
    if (n > 0) {
        unkF0 = new Class_8011FDF4*[n];
        if (!unkF0) {
            return 0;
        }
        unkF8 = n;
        unkF4 = 0;
    }
    return 1;
}

void Class_8012518C::fn_80125B24(Class_8011FDF4* t)
{
    unkF0[unkF4] = t;
    unkF4++;
}

void Class_80125364::fn_v02(void* h, void* ps)
{
    Class_80131D94* r = (Class_80131D94*)h;
    float dt = ((Class_801320B0*)ps)->fn_80132484();
    Struct_80130518* e = r->unkC;
    for (Struct_80130518* p = r->unk8; p != e; p++) {
        p->unk0 += p->unk10 * dt;
        p->unk20 += dt;
    }
}

Class_801253DC::Class_801253DC(float s) : unk98(s), unk9C(s), unkA0(0.0f)
{
}

Class_801253DC::Class_801253DC(const Vec& a) : unkA0(0.0f)
{
    Mat m;
    fn_80120838(a, m);
    fn_8012039C(m);
    float l = fn_80194800_inline6(a.fn_80194800_inline2());
    unk98 = unk9C = l;
}

Class_8012549C::Class_8012549C(float s, const Vec& p) : unk98(s), unk9C(0.0f)
{
    fn_8012057C(p);
}

void Class_801258E8::fn_v01(const void* color)
{
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    fn_8015AFBC(Class_80039DD0(unk98 * -0.5f, unk98 * 0.5f), *(const Vec4*)color, lbl_8038AE7C);
}

void Class_80125000::fn_v01(const void* color)
{
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    fn_8015AFBC(Class_80039DD0(-unkE4, unkE4), Vec4(1.0f, 1.0f, 1.0f, 1.0f), lbl_8038AE7C);
}
