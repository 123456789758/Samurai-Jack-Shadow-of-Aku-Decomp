#pragma implementation "unk_8017CF2C.h"
#pragma implementation "unk_8017CF2C_inl.h"
#line 2 "c:/ad/jack/src/elem/bent/unk_8017E22C.cpp"
// The bounding box tree's helpers (the inline functions of unk_8017CF2C.h), axis-aligned and
// oriented boxes. Built at -O2: the calls between its functions aren't inlined. All names are
// placeholders (see CLAUDE.md).
#include <new>

#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_8017CF2C_inl.h"

float fn_8019412C(float lo, float hi);  // random in [lo, hi) (elem/bent/unk_80194040.cpp)
void fn_801952B0(Mat& m, const Vec& t);  // translation (elem/bent/unk_80194800.cpp)

static inline float fn_8017E22C_inline(float x)  // square root
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float t = e * e;
    float h = e * lbl_803BF2F4;
    e = -(t * x - lbl_803BF300) * h;
    float r = x * e;
    asm("fsel %0,%0,%0,%1" : "+f"(r) : "f"(x));
    return r;
}

static inline float fn_8017E22C_inline2(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

static inline void fn_8017E22C_inline5(float& out, float x, float lo, float hi)  // clamp
{
    out = x > lo ? (x < hi ? x : hi) : lo;
}

// The min and max keep their branches (fcmpu, cror, then a branch): the jump skips "b = a" when the
// test fails, and a float test can't be reversed, so jump.c doesn't make an fsel of it.
static inline float fn_8017E22C_inline3(float a, float b)  // min
{
    if (b >= a) {
        b = a;
    }
    return b;
}

static inline float fn_8017E22C_inline4(float a, float b)  // max
{
    if (b <= a) {
        b = a;
    }
    return b;
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec fn_8017E22C_inline6(const Vec& a, const Vec& b)  // cross product
{
    return Vec(a.unk4 * b.unk8 - b.unk4 * a.unk8, b.unk0 * a.unk8 - b.unk8 * a.unk0, a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline Vec& fn_8017E22C_inline7(Mat& m, int i)  // row
{
    return *(Vec*)m.unk0[i];
}

static inline const Vec& fn_8017E22C_inline8(const Mat& m, int i)  // row
{
    return *(const Vec*)m.unk0[i];
}

static inline const Vec& fn_8017E22C_inline10(const Vec4& v)  // its xyz
{
    return *(const Vec*)&v;
}

static inline float fn_8017E22C_inline9(const Vec& a, const Vec& b)  // dot product
{
    return (a.unk0 * b.unk0) + (a.unk4 * b.unk4) + b.unk8 * a.unk8;
}

int Class_8017D3F8::fn_8017E4E8(const Class_8017D084* n) const
{
    int d = 0;
    for (Class_8017D084_Node* p = n->unk20; p != 0; p = p->unk20) {
        d++;
    }
    return d;
}

void Class_8017D3F8::fn_8017E50C(const Class_8017D084* n) const
{
    for (Class_8017D084_Node* p = n->unk20; p != 0; p = p->unk20) {
    }
}

void Class_8017D3F8::fn_8017E528(Class_8017D3F8_Vec& out, Class_8017D084* n)
{
    if (!n->fn_8017D084_inline()) {
        Class_8017D084_Node* in = (Class_8017D084_Node*)n;
        fn_8017E528(out, in->unk28[0]);
        fn_8017E528(out, in->unk28[1]);
        fn_8017DB80(out, in->unk28[0], in->unk28[1]);
    }
}

Class_8017E590 Class_8017D3F8::fn_8017E590()
{
    Class_8017E590 it;
    it.unk0 = &unk8;
    return it;
}

Class_8017E590 Class_8017D3F8::fn_8017E59C()
{
    Class_8017E590 it;
    it.unk0 = &unk8;
    it.fn_8017E5E0();
    return it;
}

void Class_8017E590::fn_8017E5E0()
{
    Class_8017D084* n = unk0;
    for (;;) {
        Class_8017D084_Node* p = n->unk20;
        if (p == 0) {
            break;
        }
        if (n != p->unk28[1]) {
            n = p->unk28[1];
            break;
        }
        n = n->unk20;
    }
    while (!n->fn_8017D084_inline()) {
        n = ((Class_8017D084_Node*)n)->unk28[0];
    }
    unk0 = n;
}

void Class_8017E590::fn_8017E624()
{
    Class_8017D084* n = unk0;
    for (;;) {
        Class_8017D084_Node* p = n->unk20;
        if (p == 0) {
            break;
        }
        if (n != p->unk28[0]) {
            n = p->unk28[0];
            break;
        }
        n = n->unk20;
    }
    while (!n->fn_8017D084_inline()) {
        n = ((Class_8017D084_Node*)n)->unk28[1];
    }
    unk0 = n;
}

int Class_8017E668::fn_8017E668(const short* p) const
{
    int r = (unsigned int)(p[0] - unk0[0]) >> 31;
    r |= ((unsigned int)(p[1] - unk0[1]) >> 30) & 2;
    r |= ((p[2] - unk0[2]) >> 31) & 5;
    r |= ((unsigned int)(p[3] - unk0[3]) >> 28) & 8;
    r |= ((unsigned int)(unk8[0] - p[0]) >> 27) & 16;
    r |= ((unsigned int)(unk8[1] - p[1]) >> 26) & 32;
    r |= ((unsigned int)(unk8[2] - p[2]) >> 25) & 64;
    r |= ((unsigned int)(unk8[3] - p[3]) >> 24) & 128;
    return r;
}

int Class_8017E668::fn_8017E70C(const Class_8017E668& b) const
{
    int r = (unsigned int)(b.unk8[0] - unk0[0]) >> 31;
    r |= ((unsigned int)(b.unk8[1] - unk0[1]) >> 30) & 2;
    r |= ((b.unk8[2] - unk0[2]) >> 31) & 5;
    r |= ((unsigned int)(b.unk8[3] - unk0[3]) >> 28) & 8;
    r |= ((unsigned int)(unk8[0] - b.unk0[0]) >> 27) & 16;
    r |= ((unsigned int)(unk8[1] - b.unk0[1]) >> 26) & 32;
    r |= ((unsigned int)(unk8[2] - b.unk0[2]) >> 25) & 64;
    r |= ((unsigned int)(unk8[3] - b.unk0[3]) >> 24) & 128;
    return r;
}

int Class_80039DD0::fn_8017E7B0(const Vec& p) const
{
    return p.unk0 >= fn_80039DD0_inline2().unk0 && p.unk0 <= fn_80039DD0_inline3().unk0 &&
           p.unk4 >= fn_80039DD0_inline2().unk4 && p.unk4 <= fn_80039DD0_inline3().unk4 &&
           p.unk8 >= fn_80039DD0_inline2().unk8 && p.unk8 <= fn_80039DD0_inline3().unk8;
}

int Class_80039DD0::fn_8017E830(const Class_80039DD0& b) const
{
    return b.fn_80039DD0_inline2().unk0 >= fn_80039DD0_inline2().unk0 && b.fn_80039DD0_inline3().unk0 <= fn_80039DD0_inline3().unk0 &&
           b.fn_80039DD0_inline2().unk4 >= fn_80039DD0_inline2().unk4 && b.fn_80039DD0_inline3().unk4 <= fn_80039DD0_inline3().unk4 &&
           b.fn_80039DD0_inline2().unk8 >= fn_80039DD0_inline2().unk8 && b.fn_80039DD0_inline3().unk8 <= fn_80039DD0_inline3().unk8;
}

int Class_80039DD0::fn_8017E8C0(const Class_80039DD0& b) const
{
    return fn_80039DD0_inline2().unk0 <= b.fn_80039DD0_inline3().unk0 && b.fn_80039DD0_inline2().unk0 <= fn_80039DD0_inline3().unk0 &&
           fn_80039DD0_inline2().unk4 <= b.fn_80039DD0_inline3().unk4 && b.fn_80039DD0_inline2().unk4 <= fn_80039DD0_inline3().unk4 &&
           fn_80039DD0_inline2().unk8 <= b.fn_80039DD0_inline3().unk8 && b.fn_80039DD0_inline2().unk8 <= fn_80039DD0_inline3().unk8;
}

static inline void fn_8017E950_inline(const Class_80039DD0& b, Vec& out, const Vec& p)  // closest point
{
    out.unk0 = fn_8017E22C_inline2(p.unk0, b.unk0.unk0, b.fn_80039DD0_inline3().unk0);
    out.unk4 = fn_8017E22C_inline2(p.unk4, b.unk0.unk4, b.fn_80039DD0_inline3().unk4);
    out.unk8 = fn_8017E22C_inline2(p.unk8, b.unk0.unk8, b.fn_80039DD0_inline3().unk8);
}

static inline float fn_8017E950_inline2(const Vec& a, const Vec& b)  // distance squared
{
    float dx = a.unk0 - b.unk0;
    float dy = a.unk4 - b.unk4;
    float dz = a.unk8 - b.unk8;
    return dx * dx + dy * dy + dz * dz;
}

// NON-MATCHING: 16 of 68 instructions differ.
int Class_80039DD0::fn_8017E950(const Vec& c, float r, Vec* out) const
{
    Vec q;
    fn_8017E950_inline(*this, q, c);
    if (fn_8017E950_inline2(c, q) <= r * r) {
        if (out != 0) {
            *out = q;
        }
        return 1;
    }
    return 0;
}

// NON-MATCHING: an if/else is laid out the other way round; 24 of 43 instructions differ.
void Class_80039DD0::fn_8017EA60(const Vec& p)
{
    unk0.unk0 = fn_8017E22C_inline3(p.unk0, unk0.unk0);
    unk0.unk4 = fn_8017E22C_inline3(p.unk4, unk0.unk4);
    unk0.unk8 = fn_8017E22C_inline3(p.unk8, unk0.unk8);
    unkC.unk0 = fn_8017E22C_inline4(p.unk0, unkC.unk0);
    unkC.unk4 = fn_8017E22C_inline4(p.unk4, unkC.unk4);
    unkC.unk8 = fn_8017E22C_inline4(p.unk8, unkC.unk8);
}

// NON-MATCHING: an if/else is laid out the other way round; 22 of 45 instructions differ.
void Class_80039DD0::fn_8017EB0C(const Class_80039DD0& a, const Class_80039DD0& b)
{
    unk0.unk0 = fn_8017E22C_inline3(a.unk0.unk0, b.unk0.unk0);
    unk0.unk4 = fn_8017E22C_inline3(a.unk0.unk4, b.unk0.unk4);
    unk0.unk8 = fn_8017E22C_inline3(a.unk0.unk8, b.unk0.unk8);
    unkC.unk0 = fn_8017E22C_inline4(a.fn_80039DD0_inline3().unk0, b.fn_80039DD0_inline3().unk0);
    unkC.unk4 = fn_8017E22C_inline4(a.fn_80039DD0_inline3().unk4, b.fn_80039DD0_inline3().unk4);
    unkC.unk8 = fn_8017E22C_inline4(a.fn_80039DD0_inline3().unk8, b.fn_80039DD0_inline3().unk8);
}

static inline Vec fn_8017EBC0_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    fn_80195C18(m, v, r);
    return r;
}

void Class_80039DD0::fn_8017EBC0(const Mat& m, Class_80039DD0& out) const
{
    if (fn_80039DD0_inline()) {
        out.fn_80039DD0();
        return;
    }
    Vec c = fn_8017EBC0_inline(m, unk0);
    Vec ex = fn_8017E22C_inline8(m, 0) * (unkC.unk0 - unk0.unk0);
    Vec ey = fn_8017E22C_inline8(m, 1) * (unkC.unk4 - unk0.unk4);
    Vec ez = fn_8017E22C_inline8(m, 2) * (unkC.unk8 - unk0.unk8);
    out.unkC = out.unk0 = c;
    out.fn_8017EA60(c + ex);
    out.fn_8017EB0C(out, Class_80039DD0(out.unk0 + ey, out.unkC + ey));
    out.fn_8017EB0C(out, Class_80039DD0(out.unk0 + ez, out.unkC + ez));
}

Vec Class_80039DD0::fn_8017EE70(const Vec& p) const
{
    return Vec(fn_8017E22C_inline2(p.unk0, unk0.unk0, fn_80039DD0_inline3().unk0), fn_8017E22C_inline2(p.unk4, unk0.unk4, fn_80039DD0_inline3().unk4),
               fn_8017E22C_inline2(p.unk8, unk0.unk8, fn_80039DD0_inline3().unk8));
}

// NON-MATCHING: 48 of 84 instructions differ (ours has 1 fewer).
Vec Class_80039DD0::fn_8017EF0C(int i) const
{
    switch (i) {
    case 0:
        return unk0;
    case 2:
        return Vec(unkC.unk0, unkC.unk4, unk0.unk8);
    case 1:
        return Vec(unkC.unk0, unk0.unk4, unk0.unk8);
    case 3:
        return Vec(unk0.unk0, unkC.unk4, unk0.unk8);
    case 5:
        return Vec(unkC.unk0, unk0.unk4, unkC.unk8);
    case 4:
        return Vec(unk0.unk0, unk0.unk4, unkC.unk8);
    case 7:
        return Vec(unk0.unk0, unkC.unk4, unkC.unk8);
    case 6:
        return unkC;
    }
    return (unk0 + unkC) * 0.5f;
}

Class_8017FBE4& Class_8017FBE4::fn_8017F05C(const Vec& min, const Vec& max)
{
    unk40 = (max - min) * 0.5f;
    fn_801952B0(unk0, (max + min) * 0.5f);
    return *this;
}

Class_8017FBE4& Class_8017FBE4::fn_8017F14C(const Vec& a, const Vec& b, float r, float r2)
{
    // NON-MATCHING: the original keeps a branch for the default radius (ours is a pair of
    // fsel). It also reuses d for cross(up, d) (normalized in place, then row 0), with up built
    // in each arm of a conditional argument; that form is closer but objdiff aligns it worse.
    if (r2 == -1.0f) {
        r2 = r;
    }
    Vec d;
    d = (b - a) * 0.5f + a;
    fn_8017E22C_inline7(unk0, 3) = d;
    d = b - a;
    float h = fn_8017E22C_inline(d.fn_80194800_inline2()) * 0.5f;
    float l = d.fn_80194800_inline2();
    if (l != 0.0f) {
        d *= fn_80194800_inline(l);
    }
    fn_8017E22C_inline7(unk0, 1) = d;
    Vec up;
    if (fn_80194800_inline5(d.unk8) > 0.9f) {
        up.fn_80194800_inline4(0.0f, 1.0f, 0.0f);
    } else {
        up = Vec(0.0f, 0.0f, 1.0f);
    }
    fn_8017E22C_inline7(unk0, 0) = fn_8017E22C_inline6(up, d).fn_80194800_inline3();
    fn_8017E22C_inline7(unk0, 2) = fn_8017E22C_inline6(fn_8017E22C_inline8(unk0, 0), fn_8017E22C_inline8(unk0, 1));
    unk0.unk0[0][3] = 0.0f;
    unk0.unk0[3][3] = 1.0f;
    unk0.unk0[2][3] = 0.0f;
    unk0.unk0[1][3] = 0.0f;
    unk40.unk0 = h + r;
    unk40.unk4 = r + h;
    unk40.unk8 = h + r2;
    return *this;
}

int Class_8017FBE4::fn_8017F4C8(const Vec& p) const
{
    // NON-MATCHING: the original has d at the frame base (0x8) and the row at 0x18, and reads d
    // through a pointer register in the dot product; declaring d first adds a temporary
    Vec4 r = unk0.fn_80194CF0_inline2(3);
    const Vec& v = *(const Vec*)&r;
    Vec d = p - v;
    for (int i = 0; i < 3; i++) {
        r = *(const Vec4*)unk0.unk0[i];
        if (fn_80194800_inline5(fn_8017E22C_inline9(d, v)) > (&unk40.unk0)[i]) {
            return 0;
        }
    }
    return 1;
}

// Separating axes. NON-MATCHING: the original's stack frame is 0x10 bytes larger; 376 of 399
// instructions differ (ours has 11 fewer).
int Class_8017FBE4::fn_8017F5A8(const Class_8017FBE4& b) const
{
    Vec t;
    t = fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(3)) - fn_8017E22C_inline10(b.unk0.fn_80194CF0_inline2(3));
    float R[3][3];
    float AR[3][3];
    float T[3];
    bool parallel = false;
    const float* ea = &unk40.unk0;
    const float* eb = &b.unk40.unk0;

    for (int j = 0; j < 3; j++) {
        R[0][j] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 0), fn_8017E22C_inline8(b.unk0, j));
        AR[0][j] = fn_80194800_inline5(R[0][j]);
        if (AR[0][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[0] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 0), t);
    if (fn_80194800_inline5(T[0]) > ea[0] + AR[0][0] * eb[0] + eb[1] * AR[0][1] + AR[0][2] * eb[2]) {
        return 0;
    }
    for (int j = 0; j < 3; j++) {
        R[1][j] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 1), fn_8017E22C_inline8(b.unk0, j));
        AR[1][j] = fn_80194800_inline5(R[1][j]);
        if (AR[1][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[1] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 1), t);
    if (fn_80194800_inline5(T[1]) > ea[1] + eb[0] * AR[1][0] + eb[1] * AR[1][1] + eb[2] * AR[1][2]) {
        return 0;
    }
    for (int j = 0; j < 3; j++) {
        R[2][j] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 2), fn_8017E22C_inline8(b.unk0, j));
        AR[2][j] = fn_80194800_inline5(R[2][j]);
        if (AR[2][j] > 0.999999f) {
            parallel = true;
        }
    }
    T[2] = fn_8017E22C_inline9(fn_8017E22C_inline8(unk0, 2), t);
    if (fn_80194800_inline5(T[2]) > ea[2] + eb[0] * AR[2][0] + eb[1] * AR[2][1] + AR[2][2] * eb[2]) {
        return 0;
    }
    if (ea[0] * AR[0][0] + AR[1][0] * ea[1] + ea[2] * AR[2][0] + eb[0] < fn_80194800_inline5(fn_8017E22C_inline9(fn_8017E22C_inline8(b.unk0, 0), t))) {
        return 0;
    }
    if (fn_80194800_inline5(fn_8017E22C_inline9(fn_8017E22C_inline8(b.unk0, 1), t)) > ea[0] * AR[0][1] + AR[1][1] * ea[1] + ea[2] * AR[2][1] + eb[1]) {
        return 0;
    }
    if (fn_80194800_inline5(fn_8017E22C_inline9(fn_8017E22C_inline8(b.unk0, 2), t)) > ea[0] * AR[0][2] + AR[1][2] * ea[1] + ea[2] * AR[2][2] + eb[2]) {
        return 0;
    }
    if (parallel) {
        return 1;
    }
    if (ea[1] * AR[2][0] + ea[2] * AR[1][0] + eb[1] * AR[0][2] + eb[2] * AR[0][1] < fn_80194800_inline5(T[2] * R[1][0] - R[2][0] * T[1])) {
        return 0;
    }
    if (fn_80194800_inline5(T[2] * R[1][1] - T[1] * R[2][1]) > ea[1] * AR[2][1] + ea[2] * AR[1][1] + eb[0] * AR[0][2] + eb[2] * AR[0][0]) {
        return 0;
    }
    if (fn_80194800_inline5(T[2] * R[1][2] - T[1] * R[2][2]) > ea[1] * AR[2][2] + ea[2] * AR[1][2] + eb[0] * AR[0][1] + eb[1] * AR[0][0]) {
        return 0;
    }
    if (fn_80194800_inline5(T[0] * R[2][0] - T[2] * R[0][0]) > ea[0] * AR[2][0] + ea[2] * AR[0][0] + eb[1] * AR[1][2] + eb[2] * AR[1][1]) {
        return 0;
    }
    if (fn_80194800_inline5(T[0] * R[2][1] - T[2] * R[0][1]) > ea[0] * AR[2][1] + ea[2] * AR[0][1] + eb[0] * AR[1][2] + eb[2] * AR[1][0]) {
        return 0;
    }
    if (fn_80194800_inline5(T[0] * R[2][2] - T[2] * R[0][2]) > ea[0] * AR[2][2] + ea[2] * AR[0][2] + eb[0] * AR[1][1] + eb[1] * AR[1][0]) {
        return 0;
    }
    if (fn_80194800_inline5(T[1] * R[0][0] - T[0] * R[1][0]) > ea[0] * AR[1][0] + ea[1] * AR[0][0] + eb[1] * AR[2][2] + eb[2] * AR[2][1]) {
        return 0;
    }
    if (fn_80194800_inline5(T[1] * R[0][1] - T[0] * R[1][1]) > ea[0] * AR[1][1] + ea[1] * AR[0][1] + eb[0] * AR[2][2] + eb[2] * AR[2][0]) {
        return 0;
    }
    if (fn_80194800_inline5(T[1] * R[0][2] - T[0] * R[1][2]) > ea[0] * AR[1][2] + ea[1] * AR[0][2] + eb[0] * AR[2][1] + eb[1] * AR[2][0]) {
        return 0;
    }
    return 1;
}

// Separating axes against an axis-aligned box. NON-MATCHING: the original's stack frame is 0x8
// bytes larger and it copies a struct field by field where ours copies words; 340 of 396
// instructions differ (ours has 2 fewer).
int Class_8017FBE4::fn_8017FBE4(const Class_80039DD0& b) const
{
    Vec e = (b.unkC - b.unk0) * 0.5f;
    Vec d = fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(3)) - (e + b.unk0);
    const float* x = &unk40.unk0;
    int i;
    for (i = 0; i < 3; i++) {
        Vec4 a0 = unk0.fn_80194CF0_inline2(0);
        Vec4 a1 = unk0.fn_80194CF0_inline2(1);
        Vec4 a2 = unk0.fn_80194CF0_inline2(2);
        // the original scales all three by the same extent
        if (fn_80194800_inline5((&d.unk0)[i]) > (&e.unk0)[i] + fn_80194800_inline5(a0[i]) * x[i] + fn_80194800_inline5(a1[i]) * x[i] + fn_80194800_inline5(a2[i]) * x[i]) {
            return 0;
        }
    }
    for (i = 0; i < 3; i++) {
        if (fn_80194800_inline5(fn_8017E22C_inline9(d, fn_8017E22C_inline8(unk0, i))) > x[i] + e.unk0 * fn_80194800_inline5(unk0.fn_80194CF0_inline2(i)[0]) + e.unk4 * fn_80194800_inline5(unk0.fn_80194CF0_inline2(i)[1]) + e.unk8 * fn_80194800_inline5(unk0.fn_80194CF0_inline2(i)[2])) {
            return 0;
        }
    }
    Mat a;
    float t;
    a.unk0[0][0] = fn_80194800_inline5(unk0.unk0[0][0]);
    a.unk0[0][1] = fn_80194800_inline5(unk0.unk0[0][1]);
    a.unk0[0][2] = fn_80194800_inline5(unk0.unk0[0][2]);
    a.unk0[1][0] = fn_80194800_inline5(unk0.unk0[1][0]);
    a.unk0[1][1] = fn_80194800_inline5(unk0.unk0[1][1]);
    a.unk0[1][2] = fn_80194800_inline5(unk0.unk0[1][2]);
    a.unk0[2][0] = fn_80194800_inline5(unk0.unk0[2][0]);
    a.unk0[2][1] = fn_80194800_inline5(unk0.unk0[2][1]);
    a.unk0[2][2] = fn_80194800_inline5(unk0.unk0[2][2]);
    t = fn_80194800_inline5(d.unk8 * unk0.fn_80194CF0_inline2(0)[1] - d.unk4 * unk0.fn_80194CF0_inline2(0)[2]);
    if (t > (x[1] * a.unk0[2][0] + x[2] * a.unk0[1][0]) + (e.unk4 * a.unk0[0][2] + e.unk8 * a.unk0[0][1])) {
        return 0;
    }
    t = fn_80194800_inline5(d.unk8 * unk0.fn_80194CF0_inline2(1)[1] - d.unk4 * unk0.fn_80194CF0_inline2(1)[2]);
    if (t > (x[0] * a.unk0[2][0] + x[2] * a.unk0[0][0]) + (e.unk4 * a.unk0[1][2] + e.unk8 * a.unk0[1][1])) {
        return 0;
    }
    t = fn_80194800_inline5(d.unk8 * unk0.fn_80194CF0_inline2(2)[1] - d.unk4 * unk0.fn_80194CF0_inline2(2)[2]);
    if (t > (x[0] * a.unk0[1][0] + x[1] * a.unk0[0][0]) + (e.unk4 * a.unk0[2][2] + e.unk8 * a.unk0[2][1])) {
        return 0;
    }
    t = fn_80194800_inline5(d.unk0 * unk0.fn_80194CF0_inline2(0)[2] - d.unk8 * unk0.fn_80194CF0_inline2(0)[0]);
    if (t <= (x[1] * a.unk0[2][1] + x[2] * a.unk0[1][1]) + ((e.unk8 * a.unk0[0][0]) + (e.unk0 * a.unk0[0][2]))) {
        t = fn_80194800_inline5(d.unk0 * unk0.fn_80194CF0_inline2(1)[2] + d.unk8 * unk0.fn_80194CF0_inline2(1)[0]);
        if (t > (x[0] * a.unk0[2][1] + x[2] * a.unk0[0][1]) + (e.unk0 * a.unk0[1][2] + e.unk8 * a.unk0[1][0])) {
            return 0;
        }
        t = fn_80194800_inline5(d.unk0 * unk0.fn_80194CF0_inline2(2)[2] - d.unk8 * unk0.fn_80194CF0_inline2(2)[0]);
        if (t > (e.unk0 * a.unk0[2][2] + e.unk8 * a.unk0[2][0]) + (x[0] * a.unk0[1][1] + x[1] * a.unk0[0][1])) {
            return 0;
        }
        t = fn_80194800_inline5(d.unk4 * unk0.fn_80194CF0_inline2(0)[0] - d.unk0 * unk0.fn_80194CF0_inline2(0)[1]);
        if (t > (e.unk0 * a.unk0[0][1] + e.unk4 * a.unk0[0][0]) + (x[1] * a.unk0[2][2] + x[2] * a.unk0[1][2])) {
            return 0;
        }
        t = fn_80194800_inline5(d.unk4 * unk0.fn_80194CF0_inline2(1)[0] - d.unk0 * unk0.fn_80194CF0_inline2(1)[1]);
        if (t > (e.unk0 * a.unk0[1][1] + e.unk4 * a.unk0[1][0]) + (x[0] * a.unk0[2][2] + x[2] * a.unk0[0][2])) {
            return 0;
        }
        t = fn_80194800_inline5(d.unk4 * unk0.fn_80194CF0_inline2(2)[0] - d.unk0 * unk0.fn_80194CF0_inline2(2)[1]);
        if (t > (e.unk0 * a.unk0[2][1] + e.unk4 * a.unk0[2][0]) + (x[0] * a.unk0[1][2] + x[1] * a.unk0[0][2])) {
            return 0;
        }
        return 1;
    }
    return 0;
}

// NON-MATCHING: an if/else is laid out the other way round; 17 of 149 instructions differ, starting
// before the call to Class_8017FBE4::fn_8017F05C.
int Class_8017FBE4::fn_80180214(const Class_8018079C& b) const
{
    Vec lo((float)b.unk0[0], (float)b.unk0[1], (float)b.unk0[2]);
    Vec hi((float)b.unkC[0], (float)b.unkC[1], (float)b.unkC[2]);
    Class_8017FBE4 o0;
    o0.fn_8017F05C(lo, hi);
    int r0 = fn_8017F5A8(o0);
    lo.fn_80194800_inline4((float)b.unk6[0], (float)b.unk6[1], (float)b.unk6[2]);
    hi.fn_80194800_inline4((float)b.unk12[0], (float)b.unk12[1], (float)b.unk12[2]);
    Class_8017FBE4 o1;
    o1.fn_8017F05C(lo, hi);
    int r1 = fn_8017F5A8(o1);
    int r = r0 != 0;
    if (r1 != 0) {
        r |= 2;
    }
    return r;
}

// Corners of the unit cube, in the order of fn_8017EF0C
static Vec lbl_803890F4[8] = {
    Vec(-1.0f, -1.0f, -1.0f), Vec(1.0f, -1.0f, -1.0f), Vec(1.0f, 1.0f, -1.0f), Vec(-1.0f, 1.0f, -1.0f),
    Vec(-1.0f, -1.0f, 1.0f),  Vec(1.0f, -1.0f, 1.0f),  Vec(1.0f, 1.0f, 1.0f),  Vec(-1.0f, 1.0f, 1.0f),
};

// NON-MATCHING: the original's stack frame is 0x8 bytes larger; 71 of 124 instructions differ (ours
// has 1 fewer).
Vec Class_8017FBE4::fn_80180468(int i) const
{
    return fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(3)) + fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(0)) * lbl_803890F4[i][0] * unk40[0] + fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(1)) * lbl_803890F4[i][1] * unk40[1] + fn_8017E22C_inline10(unk0.fn_80194CF0_inline2(2)) * lbl_803890F4[i][2] * unk40[2];
}

Vec Class_8017FBE4::fn_80180658() const
{
    const Vec& e = unk40;
    Vec r(fn_8019412C(-e.unk0, e.unk0), fn_8019412C(-e.unk4, e.unk4), fn_8019412C(-e.unk8, e.unk8));
    Vec out;
    fn_80195C18(unk0, r, out);
    return out;
}

int Class_80039DD0::fn_80180914(const Vec& c, float r) const
{
    float d = 0.0f;
    for (int i = 0; i < 3; i++) {
        float v = (&c.unk0)[i];
        if (v < (&unk0.unk0)[i]) {
            float t = v - (&unk0.unk0)[i];
            d += t * t;
        } else if (v > (&unkC.unk0)[i]) {
            float t = v - (&unkC.unk0)[i];
            d += t * t;
        }
    }
    return d <= r * r;
}

float Class_80039DD0::fn_80180974(const Vec& p) const
{
    const Vec& q = fn_8017EE70(p);
    float dx = p.unk0 - q.unk0;
    float dy = p.unk4 - q.unk4;
    float dz = p.unk8 - q.unk8;
    return fn_8017E22C_inline(dx * dx + dy * dy + dz * dz);
}

Vec Class_80039DD0::fn_80180A04() const
{
    const Vec& hi = unkC;
    return Vec(fn_8019412C(unk0.unk0, hi.unk0), fn_8019412C(unk0.unk4, hi.unk4), fn_8019412C(unk0.unk8, hi.unk8));
}

Class_80039DD0& Class_80039DD0::fn_80180A80(float s)
{
    unk0 *= s;
    unkC *= s;
    return *this;
}

int Class_8018079C::fn_8018079C(const short* p) const
{
    int x = p[0];
    int y = p[1];
    int z = p[2];
    return ((((unsigned int)((x - unk0[0]) | (y - unk0[1]) | (z - unk0[2]) | (unkC[0] - x) | (unkC[1] - y) | (unkC[2] - z)) >> 31) |
             (((unsigned int)((x - unk6[0]) | (y - unk6[1]) | (z - unk6[2]) | (unk12[0] - x) | (unk12[1] - y) | (unk12[2] - z)) >> 30) & 2)) ^
            3);
}

int Class_8018079C::fn_80180854(const Class_8017E668& b) const
{
    return ((unsigned int)((unk0[0] - b.unk8[0]) & (unk0[1] - b.unk8[1]) & (unk0[2] - b.unk8[2]) & (b.unk0[0] - unkC[0]) &
                           (b.unk0[1] - unkC[1]) & (b.unk0[2] - unkC[2])) >>
            31) |
           (((unsigned int)((unk6[0] - b.unk8[0]) & (unk6[1] - b.unk8[1]) & (unk6[2] - b.unk8[2]) & (b.unk0[0] - unk12[0]) &
                            (b.unk0[1] - unk12[1]) & (b.unk0[2] - unk12[2])) >>
             30) &
            2);
}
