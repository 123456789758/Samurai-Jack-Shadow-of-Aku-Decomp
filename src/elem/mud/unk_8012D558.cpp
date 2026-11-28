#line 2 "c:/ad/jack/src/elem/mud/unk_8012D558.cpp"
// A particle renderer: its settings (size range, blend mode, ...) and sorting the particles back to
// front along the camera's view direction. All names are placeholders (see CLAUDE.md).
#include <new>
#include <algorithm>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"
#include "elem/unk_8015FB00.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern Mat lbl_8037F0F0;  // view
extern Mat lbl_8037F130;  // projection
void fn_80194C2C(Mat& m);
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector

struct Struct_8012D5A8_Greater {
    bool operator()(const Struct_8012D5A8& a, const Struct_8012D5A8& b) const { return a.unk28 > b.unk28; }
};

static inline float fn_8012D5A8_inline3(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + a.unk8 * b.unk8;
}

static inline void fn_8012D5A8_inline2(Mat& m)  // the inverse of the view projection
{
    PSMTX44Concat(lbl_8037F130.unk0, lbl_8037F0F0.unk0, m.unk0);
    fn_80194C2C(m);
}

static inline Vec fn_8012D5A8_inline(const Mat& m, const Vec& v)  // rotates a vector
{
    Vec f;
    fn_80195E54(m, v, f);
    return f;
}

bool fn_8012D558()
{
    // NON-MATCHING: the original doesn't fold any of the address arithmetic, and has no constructor
    // loop (whether the fields are as far apart in consecutive particles: a layout check)
    Struct_8012D5A8 p[2];
    return ((char*)&p[0] - (char*)&p[-1].unk10) == ((char*)&p[1] - (char*)&p[0].unk10) &&
           ((char*)&p[0] - (char*)&p[-1].unkC) == ((char*)&p[1] - (char*)&p[0].unkC);
}

// Sorts particles back to front
static void fn_8012D5A8(Struct_8012D5A8* begin, Struct_8012D5A8* end)
{
    if (begin == end) {
        return;
    }
    Mat m;
    fn_8012D5A8_inline2(m);
    Vec d = fn_8012D5A8_inline(m, Vec(0.0f, 0.0f, -1.0f));
    for (Struct_8012D5A8* p = begin; p != end; p++) {
        p->unk28 = fn_8012D5A8_inline3(d, p->unk0);
    }
    std::sort(begin, end, Struct_8012D5A8_Greater());
}

class Class_8012E8F8 {
public:
    Class_8012E8F8() : unk0(1) {}
    virtual void fn_v01(float t, float a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg) = 0;  // draws
    virtual void fn_v02(Struct_8012D5A8* begin, Struct_8012D5A8* end) = 0;
    virtual ~Class_8012E8F8() {}
    virtual int fn_v04() = 0;
    virtual float fn_v05() = 0;

    int unk0;  // references (vptr follows)
};

class Class_8012E604 : public Class_8012E8F8 {
public:
    Class_8012E604();
    virtual void fn_v01(float t, float a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg);
    virtual void fn_v02(Struct_8012D5A8* begin, Struct_8012D5A8* end);
    virtual ~Class_8012E604();
    virtual int fn_v04();
    virtual float fn_v05();

    void fn_8012E5CC(unsigned long flags);
    void fn_8012E66C(void* shader);
    void fn_8012E674(const Vec4& a, const Vec4& b);
    void fn_8012E6C0(float lo, float hi);
    void fn_8012E6E8(float a, float b);
    void fn_8012E6F8(float a, float b);
    void fn_8012E708(float a, float b);
    void fn_8012E718(int mode);
    void fn_8012E780(int a);

    Struct_8015FB00 unk8;  // how its particles look
    unsigned long unk54;   // flags: 4 sorted
    int unk58;
};

Class_8012E604::~Class_8012E604()
{
}

void Class_8012E604::fn_8012E5CC(unsigned long flags)
{
    unk54 = flags;
}

int Class_8012E604::fn_v04()
{
    if (unk54 & 4) {
        return 1;
    }
    return 0;
}

Struct_8015FB00::Struct_8015FB00()
{
}

void fn_8012E600()
{
}

Class_8012E604::Class_8012E604()
{
    fn_8012E718(3);
    fn_8012E780(0);
}

void Class_8012E604::fn_8012E66C(void* shader)
{
    unk8.unk0 = shader;
}

void Class_8012E604::fn_8012E674(const Vec4& a, const Vec4& b)
{
    unk8.unk4.unk0[0] = *(const Vec*)&a;
    unk8.unk4.unk0[1] = *(const Vec*)&b;
    float x = a.unkC;
    float y = b.unkC;
    unk8.unk24.unk0 = x;
    unk8.unk24.unk4 = y;
}

void Class_8012E604::fn_8012E6C0(float lo, float hi)
{
    unk8.unk34.unk0 = lo;
    unk8.unk34.unk4 = hi;
}

float Class_8012E604::fn_v05()
{
    // NON-MATCHING: the original loads unk4 as the result and returns it on unk4 >= unk0
    // (cror gt, bsolr); this tests r <= unk4 with unk0 loaded as the result (98%). The ternary,
    // if/else, goto and inline-return forms give fsel or the extra fmr
    float r = unk8.unk34.unk0;
    if (r <= unk8.unk34.unk4) {
        r = unk8.unk34.unk4;
    }
    return r;
}

void Class_8012E604::fn_8012E6E8(float a, float b)
{
    unk8.unk4.fn_8015FB00_inline(a, b);
}

void Class_8012E604::fn_8012E6F8(float a, float b)
{
    unk8.unk24.fn_8015FB00_inline(a, b);
}

void Class_8012E604::fn_8012E708(float a, float b)
{
    unk8.unk34.fn_8015FB00_inline(a, b);
}

void Class_8012E604::fn_8012E718(int mode)
{
    switch (mode) {
    case 0:
        unk8.unk44 = mode;
        break;
    case 1:
        unk8.unk44 = mode;
        break;
    case 2:
        unk8.unk44 = 2;
        break;
    case 3:
        unk8.unk44 = 4;
        break;
    case 4:
        unk8.unk44 = 3;
        break;
    case 5:
        unk8.unk44 = mode;
        break;
    case 6:
        unk8.unk44 = mode;
        break;
    }
}

void Class_8012E604::fn_8012E780(int a)
{
    unk58 = a;
}

void Class_8012E604::fn_v02(Struct_8012D5A8* begin, Struct_8012D5A8* end)
{
    if (unk54 & 4) {
        fn_8012D5A8(begin, end);
    }
}

void Class_8012E604::fn_v01(float t, float a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg)
{
    unk8.unk48 = t;
    fn_8015FB00(a, &unk8, end - begin, begin, unk58, arg);
}
