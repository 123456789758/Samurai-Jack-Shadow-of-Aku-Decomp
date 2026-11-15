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
void fn_8016A9DC(const Mat& m, int a);
void fn_8015AFBC(const Class_80039DD0& box, const void* color, const Mat& m);  // a debug box
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void fn_801948A8(Mat& m, const Vec& axis, float angle);   // a rotation
Vec fn_80194800(const Vec& v);                            // a vector perpendicular to v
float fn_8019412C(float lo, float hi);                    // a random number
unsigned long fn_801941C0(unsigned long n);               // a random number below n
int fn_801941FC(int lo, int hi);
void fn_801202C0(Struct_80130518& p, const Mat& m);       // moves a particle by a matrix
void fn_80120270(Struct_80130518* b, Struct_80130518* e, const Mat& m);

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

static inline Mat fn_80120A78_mul(const Mat& a, float s)
{
    Mat r;
    for (int i = 0; 4 > i; i++) {
        for (unsigned int j = 0; j < 4; j++) {
            (*(r.unk0 + i))[j] = a.unk0[i][j] * s;
        }
    }
    return r;
}

// A random number generator for std::random_shuffle
struct Struct_80125F18 {
    unsigned long operator()(unsigned long n) { return fn_801941C0(n); }
};

// What the sinks kill: the particles older than an age
struct Struct_801245DC {
    float unk0;
    bool operator()(const Struct_80130518& p) const { if (p.unk20 <= unk0) {
        return 0;
    }
    return 1; }
};

// ... in a sphere
struct Struct_8012471C {
    float unk0;  // age
    float unk4;  // radius squared
    Vec unk8;    // center
    bool operator()(const Struct_80130518& p) const
    {
        bool in = false;
        if (p.unk20 > unk0 && ((p.unk0.unk0 - unk8.unk0) * (p.unk0.unk0 - unk8.unk0)) + ((p.unk0.unk8 - unk8.unk8) * (p.unk0.unk8 - unk8.unk8)) +
                                      (p.unk0.unk4 - unk8.unk4) * (p.unk0.unk4 - unk8.unk4) <=
                                  unk4) {
            in = true;
        }
        return in;
    }
};

// ... in a box
struct Struct_80124A80 {
    Struct_80124A80(const Mat& m, const Class_80039DD0& b) : unk0(m), unk40(b) {}

    Mat unk0;  // to the box's space
    Class_80039DD0 unk40;
    bool operator()(const Struct_80130518& p) const
    {
        Vec t;
        fn_80195C18(unk0, p.unk0, t);
        return unk40.fn_8017E7B0(t);
    }
};

// A matrix whose third row is a direction
static void fn_80120838(const Vec& dir, Mat& m)
{
    // NON-MATCHING: first draft
    Vec z = dir;
    float l = (z.unk0 * z.unk0) + (z.unk8 * z.unk8) + z.unk4 * z.unk4;
    if (l != 0.0f) {
        float s = fn_80194800_inline(l) * 1.0f;
        z.unk8 *= s;
        z.unk0 *= s;
        z.unk4 *= s;
    }
    Vec x = fn_80194800(z);
    l = (x.unk0 * x.unk0) + (x.unk8 * x.unk8) + x.unk4 * x.unk4;
    Vec xn;
    if (l != 0.0f) {
        float s = fn_80194800_inline(l);
        xn.fn_80194800_inline4(x.unk0 * s, x.unk4 * s, x.unk8 * s);
    } else {
        xn = x;
    }
    m.unk0[3][2] = 0.0f;
    m.unk0[3][3] = 1.0f;
    m.unk0[0][0] = xn.unk0;
    m.unk0[0][1] = xn.unk4;
    m.unk0[0][3] = 0.0f;
    m.unk0[1][0] = z.unk4 * xn.unk8 - z.unk8 * xn.unk4;
    m.unk0[0][2] = xn.unk8;
    m.unk0[1][1] = z.unk8 * xn.unk0 - z.unk0 * xn.unk8;
    m.unk0[1][2] = z.unk0 * xn.unk4 - z.unk4 * xn.unk0;
    m.unk0[1][3] = 0.0f;
    m.unk0[2][0] = z.unk0;
    m.unk0[2][1] = z.unk4;
    m.unk0[2][2] = z.unk8;
    m.unk0[2][3] = 0.0f;
    m.unk0[3][0] = 0.0f;
    m.unk0[3][1] = 0.0f;
}

void Class_80124E80::fn_v03(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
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
    unkDC = unkD8 * dt + unkDC;
    int n = (int)floor(unkDC);
    unkDC -= n;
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
    psys->unkF4 = unk104.unk0 < unk104.unk4 ? unk104.unk4 : unk104.unk0;
    for (int i = 0; i < count; i++) {
        Vec p(0.0f, 0.0f, 0.0f);
        Vec v(0.0f, 0.0f, 0.0f);
        Struct_80130518& q = b[i];
        float f = (float)(i + 1) / (float)count;
        float age = f * (t - t0) + t0;
        for (int k = 0; k < 3; k++) {
            (&v.unk0)[k] = (&unkEC.unk0)[k] + fn_8019412C(-(&unkF8.unk0)[k], (&unkF8.unk0)[k]);
            (&p.unk0)[k] = fn_8019412C(-(&unkE0.unk0)[k], (&unkE0.unk0)[k]) + (&pos.unk0)[k] - (&v.unk0)[k] * age;
        }
        q.unk0 = p;
        q.unk10 = v;
        q.unk20 = -age;
        q.unk24 = fn_8019412C(unk104.unk0, unk104.unk4);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        fn_801202C0(q, it);
    }
    if (unk110 != 0.0f) {
        Vec p1;
        fn_80195C18(m, pos, p1);
        Vec p0;
        fn_80195C18(prev, pos, p0);
        float k = unk110 / dt;
        for (unsigned int i = 0; i < count; i++) {
            b[i].unk10.unk0 += (p1.unk0 - p0.unk0) * k;
            b[i].unk10.unk4 += (p1.unk4 - p0.unk4) * k;
            b[i].unk10.unk8 += (p1.unk8 - p0.unk8) * k;
        }
    }
}

void Class_8012518C::fn_v03(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    if (unkF4 <= 0) {
        return;
    }
    float dt = psys->fn_80132440();
    unk9C = unk98 * dt + unk9C;
    int n = (int)floor(unk9C);
    unk9C -= n;
    if (!n) {
        return;
    }
    int budget = unkA4;
    const Vec& pos = fn_80120394();
    Class_8011FDF4** t = unkF0;
    int nt = unkF4;
    fn_80121594(0.0f, r, &budget, pos, t, nt, (int)((int)floor(fn_8019412C(unkC0.unk0, unkC0.unk4) + 0.5)));
    Struct_80130518* end = r->unkC;
    int made = unkA4 - budget;
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    fn_80120270(end - made, end, m);
}

// Emits a line from `from` to the middle of the targets; branches to groups of them from there
bool Class_8012518C::fn_80121594(float carry, Class_80131D94* r, int* budget, const Vec& from,
                                 Class_8011FDF4** targets, int n, int segments)
{
    // NON-MATCHING: first draft
    float c = carry;
    Vec sum(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < n; i++) {
        Vec p = targets[i]->fn_80120394();
        Vec q;
        fn_80195C18(targets[i]->fn_801204C4(), p, q);
        sum.unk0 += q.unk0;
        sum.unk4 += q.unk4;
        sum.unk8 += q.unk8;
    }
    float inv = 1.0f / n;
    bool split = n > 1;
    sum.unk8 *= inv;
    sum.unk0 *= inv;
    sum.unk4 *= inv;
    Vec to;
    fn_80195C18(fn_801204C8(), sum, to);
    sum = to;
    int s = segments;
    if (split) {
        float f = fn_8019412C(unkE0.unk0, unkE0.unk4);
        s = (int)floor(f * segments + 0.5);
        sum = Vec(from.unk0 + (sum.unk0 - from.unk0) * f, from.unk4 + (sum.unk4 - from.unk4) * f,
                  from.unk8 + f * (sum.unk8 - from.unk8));
    }
    if (s >= 1) {
        Vec p0 = from;
        Vec p1 = fn_80121F50(0, s, from, sum);
        Vec tin(p1.unk0 - p0.unk0, p1.unk4 - p0.unk4, p1.unk8 - p0.unk8);
        Vec tout = tin;
        for (int i = 1; i < s; i++) {
            Vec p2 = fn_80121F50(i, s, from, sum);
            Vec d(p2.unk0 - p1.unk0, p2.unk4 - p1.unk4, p2.unk8 - p1.unk8);
            float k = fn_8019412C(unkD8.unk0, unkD8.unk4);
            Vec avg((tout.unk0 + d.unk0) * 0.5f, (tout.unk4 + d.unk4) * 0.5f,
                    (tout.unk8 + d.unk8) * 0.5f);
            tout = Vec(tout.unk0 + (avg.unk0 - tout.unk0) * k, tout.unk4 + (avg.unk4 - tout.unk4) * k,
                       tout.unk8 + (avg.unk8 - tout.unk8) * k);
            Vec tn(d.unk0 + (avg.unk0 - d.unk0) * k, d.unk4 + (avg.unk4 - d.unk4) * k,
                   d.unk8 + (avg.unk8 - d.unk8) * k);
            if (!fn_80122240(r, budget, p0, tin, p1, tout, &c)) {
                return false;
            }
            p0 = p1;
            p1 = p2;
            tin = tn;
            tout = d;
        }
        Vec d(sum.unk0 - p1.unk0, sum.unk4 - p1.unk4, sum.unk8 - p1.unk8);
        float k = fn_8019412C(unkD8.unk0, unkD8.unk4);
        Vec avg((tout.unk0 + d.unk0) * 0.5f, (tout.unk4 + d.unk4) * 0.5f,
                (tout.unk8 + d.unk8) * 0.5f);
        tout = Vec(tout.unk0 + (avg.unk0 - tout.unk0) * k, tout.unk4 + (avg.unk4 - tout.unk4) * k,
                   tout.unk8 + (avg.unk8 - tout.unk8) * k);
        Vec tn(d.unk0 + (avg.unk0 - d.unk0) * k, d.unk4 + k * (avg.unk4 - d.unk4),
               d.unk8 + (avg.unk8 - d.unk8) * k);
        if (!fn_80122240(r, budget, p0, tin, p1, tout, &c)) {
            return false;
        }
        fn_80122240(r, budget, p1, tn, sum, d, &c);
    } else {
        Vec d(sum.unk0 - from.unk0, sum.unk4 - from.unk4, sum.unk8 - from.unk8);
        fn_80122240(r, budget, from, d, sum, d, &c);
    }
    if (split && *budget > 0) {
        Struct_80125F18 rng;
        std::random_shuffle(targets, targets + n, rng);
        int k = (int)floor(fn_8019412C(unkE8.unk0, unkE8.unk4) + 0.5f);
        if (k > n) {
            k = n;
        }
        int j = 0;
        int rest = segments - s;
        for (int b = 1; b < k; b++) {
            int e = fn_801941FC(j + 1, n - k + b + 1);
            if (!fn_80121594(c, r, budget, sum, targets + j, e - j, rest)) {
                return false;
            }
            j = e;
        }
        fn_80121594(c, r, budget, sum, targets + j, n - j, rest);
    }
    return *budget > 0;
}

Vec Class_8012518C::fn_80121F50(int i, int n, const Vec& a, const Vec& b)
{
    // NON-MATCHING: first draft
    float j = fn_8019412C(unkD0.unk0, unkD0.unk4) * 0.5f / (float)(n + 1);
    j = fn_8019412C(-j, j);
    float f = (float)(i + 1) / (float)(n + 1) + j;
    Vec d(b.unk0 - a.unk0, b.unk4 - a.unk4, b.unk8 - a.unk8);
    Vec p(d.unk0 * f, d.unk4 * f, d.unk8 * f);
    float ang = fn_8019412C(0.0f, 6.2831855f);
    float l = d.unk8 * d.unk8 + d.unk0 * d.unk0 + d.unk4 * d.unk4;
    Quat q;
    if (fabs(l * ang) < 1.17549435e-38f) {
        q.unk0 = 0.0f;
        q.unk4 = 0.0f;
        q.unk8 = 0.0f;
        q.unkC = 1.0f;
    } else {
        float s = sinf(ang * 0.5f) * fn_80194800_inline(l);
        q = Quat(s * d.unk0, d.unk4 * s, d.unk8 * s, cosf(ang * 0.5f));
    }
    Vec o = fn_80194800(d);
    q.fn_8018E92C(o, o);
    float rr = fn_8019412C(unkC8.unk0, unkC8.unk4);
    l = (o.unk0 * o.unk0) + (o.unk8 * o.unk8) + o.unk4 * o.unk4;
    if (l != 0.0f) {
        float s = fn_80194800_inline(l) * rr;
        o.unk8 *= s;
        o.unk0 *= s;
        o.unk4 *= s;
    }
    return Vec(p.unk0 + a.unk0 + o.unk0, p.unk4 + a.unk4 + o.unk4, p.unk8 + a.unk8 + o.unk8);
}

// Emits particles along the Hermite curve from p0 to p1, from where the last curve left off
bool Class_8012518C::fn_80122240(Class_80131D94* r, int* budget, const Vec& p0, const Vec& t0,
                                 const Vec& p1, const Vec& t1, float* carry)
{
    // NON-MATCHING: first draft
    float dz = p1.unk8 - p0.unk8;
    float dx = p1.unk0 - p0.unk0;
    float dy = p1.unk4 - p0.unk4;
    float len = fn_80194800_inline6((dx * dx) + (dz * dz) + dy * dy);
    if (len == 0.0f) {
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
    if (u <= 1.0f) {
        do {
            float u2 = u * u;
            float u3 = u2 * u;
            Vec v(unkA8.unk0 + fn_8019412C(-unkB4.unk0, unkB4.unk0),
                  unkA8.unk4 + fn_8019412C(-unkB4.unk4, unkB4.unk4),
                  unkA8.unk8 + fn_8019412C(-unkB4.unk8, unkB4.unk8));
            p->unk0.unk0 = ((dx * 3.0f - (t0.unk0 + t0.unk0) - t1.unk0) * u2) + ((t1.unk0 + (-dx + -dx + t0.unk0)) * u3) + t0.unk0 * u + p0.unk0;
            p->unk0.unk4 = (-dy + -dy + t0.unk4 + t1.unk4) * u3 +
                           (dy * 3.0f - (t0.unk4 + t0.unk4) - t1.unk4) * u2 + t0.unk4 * u + p0.unk4;
            p->unk0.unk8 = (-dz + -dz + t0.unk8 + t1.unk8) * u3 +
                           (dz * 3.0f - (t0.unk8 + t0.unk8) - t1.unk8) * u2 + t0.unk8 * u + p0.unk8;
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
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    Vec dir(m.unk0[2][0], m.unk0[2][1], m.unk0[2][2]);
    if (unkA0 <= 0.0f) {
        float s = dt * unk98;
        do {
            p->unk10.unk0 += dir.unk0 * s;
            p->unk10.unk4 += dir.unk4 * s;
            p->unk10.unk8 += dir.unk8 * s;
            p++;
        } while (p != e);
    } else {
        float r2 = unkA0 * unkA0;
        Vec c;
        fn_80195C18(m, fn_80120394(), c);
        do {
            float d2 = ((p->unk0.unk0 - c.unk0) * (p->unk0.unk0 - c.unk0)) + ((p->unk0.unk8 - c.unk8) * (p->unk0.unk8 - c.unk8)) +
                       (p->unk0.unk4 - c.unk4) * (p->unk0.unk4 - c.unk4);
            if (d2 <= r2) {
                float s = fn_80194800_inline6(d2) / unkA0 * (unk9C - unk98) + unk98;
                p->unk10.unk0 += dir.unk0 * dt * s;
                p->unk10.unk4 += dir.unk4 * dt * s;
                p->unk10.unk8 += dir.unk8 * dt * s;
            }
            p++;
        } while (p != e);
    }
}

void Class_8012549C::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    Vec c;
    fn_80195C18(m, fn_80120394(), c);
    float rad = unk9C;
    float k = dt * unk98;
    if (rad <= 0.0f) {
        do {
            float dy = c.unk4 - p->unk0.unk4;
            float dx = c.unk0 - p->unk0.unk0;
            float dz = c.unk8 - p->unk0.unk8;
            float f = k / ((dx * dx) + (dz * dz) + dy * dy + 0.001f);
            p->unk10.unk0 += dx * f;
            p->unk10.unk4 += dy * f;
            p->unk10.unk8 += dz * f;
            p++;
        } while (p != e);
    } else {
        do {
            float dy = c.unk4 - p->unk0.unk4;
            float dx = c.unk0 - p->unk0.unk0;
            float dz = c.unk8 - p->unk0.unk8;
            float d2 = dz * dz + dx * dx + dy * dy;
            if (d2 <= rad * rad) {
                float f = k / (d2 + 0.001f);
                p->unk10.unk0 += dx * f;
                p->unk10.unk4 += dy * f;
                p->unk10.unk8 += dz * f;
            }
            p++;
        } while (p != e);
    }
}

Class_80125544::Class_80125544(float bounce, float friction, const Struct_80122B64_Plane& pl)
    : unk98(bounce), unk9C(friction)
{
    // NON-MATCHING: first draft
    Mat m;
    fn_80120838(Vec(pl.unk0), m);
    Vec t(pl.unk0.unk0 * -pl.unk10, pl.unk0.unk4 * -pl.unk10, pl.unk0.unk8 * -pl.unk10);
    m.unk0[3][0] = t.unk0;
    m.unk0[3][1] = t.unk4;
    m.unk0[3][2] = t.unk8;
    m.unk0[3][3] = 1.0f;
    fn_8012039C(m);
}

void Class_80125544::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    Vec n(m.unk0[2][0], m.unk0[2][1], m.unk0[2][2]);
    Vec c;
    fn_80195C18(m, fn_80120394(), c);
    do {
        float vd = n.unk8 * p->unk10.unk8 + (n.unk0 * p->unk10.unk0 + n.unk4 * p->unk10.unk4);
        if (vd < 0.0f) {
            if ((n.unk0 * (p->unk0.unk0 + p->unk10.unk0 * dt)) + (n.unk8 * (p->unk0.unk8 + p->unk10.unk8 * dt)) +
                    n.unk4 * (p->unk0.unk4 + p->unk10.unk4 * dt) +
                    -(n.unk8 * c.unk8 + n.unk0 * c.unk0 + n.unk4 * c.unk4) <=
                0.0f) {
                float vx = n.unk0 * vd;
                float vz = n.unk8 * vd;
                float vy = vd * n.unk4;
                p->unk10.unk0 = (p->unk10.unk0 - vx) * unk9C + -vx * unk98;
                p->unk10.unk4 = unk9C * (p->unk10.unk4 - vy) + -vy * unk98;
                p->unk10.unk8 = (p->unk10.unk8 - vz) * unk9C + -vz * unk98;
            }
        }
        p++;
    } while (p != e);
}

void Class_80125650::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (p >= e) {
        return;
    }
    float dt = psys->fn_80132484();
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    Vec c;
    fn_80195C18(m, fn_80120394(), c);
    float rad = unk98;
    do {
        float dx = (p->unk0.unk0 + p->unk10.unk0 * dt) - c.unk0;
        float dy = (p->unk0.unk4 + p->unk10.unk4 * dt) - c.unk4;
        float dz = (p->unk0.unk8 + p->unk10.unk8 * dt) - c.unk8;
        float vd = (dx * p->unk10.unk0) + (dz * p->unk10.unk8) + dy * p->unk10.unk4;
        float d2;
        if (vd < 0.0f && (d2 = dz * dz + dx * dx + dy * dy) <= rad * rad) {
            float f = vd / d2;
            float a = unkA0;
            float bo = unk9C;
            p->unk10.unk0 = (-(dx * f) * bo) + ((p->unk10.unk0 - dx * f) * a);
            p->unk10.unk4 = a * (p->unk10.unk4 - dy * f) + -(dy * f) * bo;
            p->unk10.unk8 = (p->unk10.unk8 - dz * f) * a + -(dz * f) * bo;
        }
        p++;
    } while (p != e);
}

void Class_80125790::fn_v02(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* e = r->unkC;
    Struct_80130518* p = r->unk8;
    if (e <= p) {
        return;
    }
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
    Vec axis;
    fn_80195E54(m, Vec(0.0f, 0.0f, 1.0f), axis);
    Vec c;
    fn_80195C18(m, fn_80120394(), c);
    float dt = psys->fn_80132484();
    float r2 = 3.4028235e38f;
    if (unk98 > 0.0f) {
        r2 = unk98 * unk98;
    }
    if (p == e) {
        return;
    }
    do {
        Vec d(p->unk0.unk0 - c.unk0, p->unk0.unk4 - c.unk4, p->unk0.unk8 - c.unk8);
        float a = (d.unk0 * axis.unk0) + (axis.unk8 * d.unk8) + axis.unk4 * d.unk4;
        Vec rad(d.unk0 - axis.unk0 * a, d.unk4 - axis.unk4 * a, d.unk8 - axis.unk8 * a);
        float l2 = rad.unk8 * rad.unk8 + rad.unk0 * rad.unk0 + rad.unk4 * rad.unk4;
        if (1e-06f < l2 && l2 <= r2) {
            Vec t(axis.unk4 * rad.unk8 - axis.unk8 * rad.unk4, axis.unk8 * rad.unk0 - axis.unk0 * rad.unk8,
                  axis.unk0 * rad.unk4 - axis.unk4 * rad.unk0);
            float w = (p->unk10.unk8 * t.unk8 + (p->unk10.unk0 * t.unk0 + t.unk4 * p->unk10.unk4)) / l2;
            Vec vr(p->unk10.unk0 - t.unk0 * w, p->unk10.unk4 - t.unk4 * w, p->unk10.unk8 - t.unk8 * w);
            d.unk0 += vr.unk0 * dt;
            d.unk8 += vr.unk8 * dt;
            d.unk4 += vr.unk4 * dt;
            Mat rot;
            fn_801948A8(rot, axis, w * dt);
            Vec o;
            fn_80195E54(rot, d, o);
            d.unk0 = o.unk0;
            d.unk4 = o.unk4;
            d.unk8 = o.unk8;
            fn_80195E54(rot, p->unk10, o);
            p->unk10 = o;
            p->unk0.unk0 = (c.unk0 + d.unk0) - p->unk10.unk0 * dt;
            p->unk0.unk4 = (c.unk4 + d.unk4) - p->unk10.unk4 * dt;
            p->unk0.unk8 = (c.unk8 + d.unk8) - p->unk10.unk8 * dt;
        }
        p++;
    } while (p != e);
}

void Class_80125824::fn_v04(void* h, void* ps)
{
    // NON-MATCHING: first draft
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
        PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
        Vec c;
        fn_80195C18(m, fn_80120394(), c);
        Struct_8012471C pr;
        pr.unk0 = unk98;
        pr.unk4 = unk9C * unk9C;
        pr.unk8 = c;
        ne = std::remove_if(b, e, pr);
    }
    int k = e - ne;
    unkA0 = k;
    unkA4 += k;
    r->unkC = ne;
}

void Class_801258E8::fn_v04(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Struct_80130518* b = r->unk8;
    Struct_80130518* e = r->unkC;
    Mat m;
    PSMTX44Concat(psys->fn_801204C4().unk0, fn_801204C8().unk0, m.unk0);
    Struct_80124A80 pr(m, Class_80039DD0(unk98 * -0.5f, unk98 * 0.5f));
    Struct_80130518* ne = std::remove_if(b, e, pr);
    int k = e - ne;
    unkA4 = k;
    unkA8 += k;
    r->unkC = ne;
}

void Class_80125000::fn_v03(void* h, void* ps)
{
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    Class_801320B0* psys = (Class_801320B0*)ps;
    Mat m;
    PSMTX44Concat(fn_801204C4().unk0, psys->fn_801204C8().unk0, m.unk0);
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
    unkE0 = unkDC * dt + unkE0;
    int n = (int)floor(unkE0);
    unkE0 -= n;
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
    psys->unkF4 = unk108.unk0 < unk108.unk4 ? unk108.unk4 : unk108.unk0;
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
        Vec bp;
        fn_80195C18(bm, p, bp);
        p = bp;
        for (int k = 0; k < 3; k++) {
            (&v.unk0)[k] = (&unkF0.unk0)[k] + fn_8019412C(-(&unkFC.unk0)[k], (&unkFC.unk0)[k]);
            (&p.unk0)[k] = (&p.unk0)[k] + fn_8019412C(-(&unkE4.unk0)[k], (&unkE4.unk0)[k]) - (&v.unk0)[k] * age;
        }
        q.unk0 = p;
        q.unk10 = v;
        q.unk20 = -age;
        q.unk24 = fn_8019412C(unk108.unk0, unk108.unk4);
        Mat d = fn_80120A78_sub(m, prev);
        Mat it = fn_80120A78_add(prev, fn_80120A78_mul(d, f));
        fn_801202C0(q, it);
        idx++;
    }
    unkD8 = idx;
    if (unk114 != 0.0f) {
        Vec p1;
        fn_80195C18(m, pos, p1);
        Vec p0;
        fn_80195C18(prev, pos, p0);
        float k = unk114 / dt;
        for (int i = 0; i < count; i++) {
            b[i].unk10.unk0 += (p1.unk0 - p0.unk0) * k;
            b[i].unk10.unk4 += (p1.unk4 - p0.unk4) * k;
            b[i].unk10.unk8 += (p1.unk8 - p0.unk8) * k;
        }
    }
}

void Class_80124E80::fn_v01(const void* color)
{
    // NON-MATCHING: first draft
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015AFBC(Class_80039DD0(-unkE0, unkE0), &c, lbl_8038AE7C);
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
    // NON-MATCHING: first draft
    Class_80131D94* r = (Class_80131D94*)h;
    float dt = ((Class_801320B0*)ps)->fn_80132484();
    Struct_80130518* e = r->unkC;
    for (Struct_80130518* p = r->unk8; p != e; p++) {
        p->unk0.unk0 += p->unk10.unk0 * dt;
        p->unk0.unk4 += p->unk10.unk4 * dt;
        p->unk20 += dt;
        p->unk0.unk8 += p->unk10.unk8 * dt;
    }
}

Class_801253DC::Class_801253DC(float s) : unk98(s), unk9C(s), unkA0(0.0f)
{
}

Class_801253DC::Class_801253DC(const Vec& a) : unkA0(0.0f)
{
    // NON-MATCHING: first draft
    Mat m;
    fn_80120838(a, m);
    fn_8012039C(m);
    float l = fn_80194800_inline6((a.unk0 * a.unk0) + (a.unk8 * a.unk8) + a.unk4 * a.unk4);
    unk98 = l;
    unk9C = l;
}

Class_8012549C::Class_8012549C(float s, const Vec& p) : unk98(s), unk9C(0.0f)
{
    fn_8012057C(p);
}

void Class_801258E8::fn_v01(const void* color)
{
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    fn_8015AFBC(Class_80039DD0(unk98 * -0.5f, unk98 * 0.5f), color, lbl_8038AE7C);
}

void Class_80125000::fn_v01(const void* color)
{
    // NON-MATCHING: first draft
    Class_801201F0::fn_v01(color);
    fn_8016A9DC(fn_801204C4(), 0);
    Vec4 c(1.0f, 1.0f, 1.0f, 1.0f);
    fn_8015AFBC(Class_80039DD0(-unkE4, unkE4), &c, lbl_8038AE7C);
}
