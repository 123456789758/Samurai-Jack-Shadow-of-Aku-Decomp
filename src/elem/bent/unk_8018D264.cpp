#line 2 "c:/ad/jack/src/elem/bent/unk_8018D264.cpp"
// Plane geometry. All names are placeholders (see CLAUDE.md).
//
// The vector helpers take some arguments as `const` values: an inlined read-only parameter keeps
// the stack temporary's address as a constant, so its fields are read back from registers, while
// references and `this` go through a pointer register.
#include <new>

extern float lbl_803BF2F4;  // 0.5f (elem/bent/unk_8018D6C8.cpp)
extern float lbl_803BF300;  // 3.0f

// One Newton step on the hardware reciprocal square root estimate
static inline float fn_8018D3E4_inline(float x)
{
    float e;
    asm("frsqrte %0,%1" : "=f"(e) : "f"(x));
    float h = e * lbl_803BF2F4;
    return -(e * e * x - lbl_803BF300) * h;
}

class Class_8018D264_Vec {
public:
    Class_8018D264_Vec() {}
    Class_8018D264_Vec(float x, float y, float z)
    {
        unk0 = x;
        unk4 = y;
        unk8 = z;
    }
    Class_8018D264_Vec(const Class_8018D264_Vec& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
        unk8 = o.unk8;
    }
    Class_8018D264_Vec& operator*=(float s)
    {
        unk0 *= s;
        unk4 *= s;
        unk8 *= s;
        return *this;
    }
    Class_8018D264_Vec& operator+=(const Class_8018D264_Vec& v)
    {
        unk0 += v.unk0;
        unk4 += v.unk4;
        unk8 += v.unk8;
        return *this;
    }
    float fn_8018D4F8_inline() const { return unk0 * unk0 + unk4 * unk4 + unk8 * unk8; }  // length squared
    float fn_8018D4F8_inline2(const Class_8018D264_Vec v) const { return unk0 * v.unk0 + unk4 * v.unk4 + unk8 * v.unk8; }  // dot
    void fn_8018D3E4_inline2()  // normalize
    {
        float l = fn_8018D4F8_inline();
        if (l != 0.0f) {
            *this *= fn_8018D3E4_inline(l);
        }
    }

    float unk0;
    float unk4;
    float unk8;
};

typedef Class_8018D264_Vec Vec;

static inline float fn_8018D264_inline(const Vec a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline float fn_8018D3E4_inline3(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline Vec fn_8018D4F8_inline3(const Vec a, const Vec b)  // cross
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8,
               a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline Vec fn_8018D3E4_inline4(const Vec& a, const Vec& b)  // cross
{
    return Vec(a.unk4 * b.unk8 - a.unk8 * b.unk4, a.unk8 * b.unk0 - a.unk0 * b.unk8,
               a.unk0 * b.unk4 - a.unk4 * b.unk0);
}

static inline Vec operator*(const Vec& v, float s)
{
    return Vec(v.unk0 * s, v.unk4 * s, v.unk8 * s);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

// Plane: normal and distance (points p with dot(normal, p) + unkC == 0 lie on it)
struct Struct_8018D264 {
    Vec fn_8018D264_inline2() const { return Vec(unk0.unk0, unk0.unk4, unk0.unk8); }  // normal
    float fn_8018D318_inline(const Vec& p) const { return fn_8018D3E4_inline3(unk0, p); }

    Vec unk0;
    float unkC;
};

// Moves p onto the plane if it is behind it
Vec fn_8018D264(const Struct_8018D264& plane, const Vec& p)
{
    float d = fn_8018D264_inline(plane.fn_8018D264_inline2(), p) + plane.unkC;
    if (d < 0.0f) {
        return p - plane.fn_8018D264_inline2() * d;
    }
    return p;
}

// Where the line through a and b crosses the plane
Vec fn_8018D318(const Struct_8018D264& plane, const Vec& a, const Vec& b)
{
    float da = plane.fn_8018D318_inline(a);
    float t = (-plane.unkC - da) / (plane.fn_8018D318_inline(b) - da);
    Vec dir = b - a;
    dir *= t;
    dir += a;
    return dir;
}

// The plane through a, b and c
void fn_8018D3E4(Struct_8018D264& out, const Vec& a, const Vec& b, const Vec& c)
{
    Vec e1 = b - a;
    Vec e2 = c - a;
    Vec n = fn_8018D3E4_inline4(e1, e2);
    n.fn_8018D3E4_inline2();
    float d = -fn_8018D3E4_inline3(n, a);
    out.unk0.unk0 = n.unk0;
    out.unk0.unk4 = n.unk4;
    out.unk0.unk8 = n.unk8;
    out.unkC = d;
}

// The line where two planes meet; 0 if they are parallel
int fn_8018D4F8(const Struct_8018D264& p1, const Struct_8018D264& p2, Vec& point, Vec& dir)
{
    float n1n1 = p1.fn_8018D264_inline2().fn_8018D4F8_inline();
    float n2n2 = p2.fn_8018D264_inline2().fn_8018D4F8_inline();
    float n1n2 = p1.fn_8018D264_inline2().fn_8018D4F8_inline2(p2.fn_8018D264_inline2());
    float det = n1n1 * n2n2 - n1n2 * n1n2;
    if (det <= 1.1920929e-7f) {
        return 0;
    }
    float inv = 1.0f / det;
    float c1 = (n1n2 * p2.unkC - n2n2 * p1.unkC) * inv;
    float c2 = (n1n2 * p1.unkC - n1n1 * p2.unkC) * inv;
    point = p1.fn_8018D264_inline2() * c1 + p2.fn_8018D264_inline2() * c2;
    dir = fn_8018D4F8_inline3(p1.fn_8018D264_inline2(), p2.fn_8018D264_inline2());
    return 1;
}
