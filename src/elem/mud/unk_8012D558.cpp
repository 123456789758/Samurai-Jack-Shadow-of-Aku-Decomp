#line 2 "c:/ad/jack/src/elem/mud/unk_8012D558.cpp"
// A particle renderer: its settings (size range, blend mode, ...) and sorting the particles back to
// front along the camera's view direction. All names are placeholders (see CLAUDE.md).
#include <new>
#include <algorithm>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern Mat lbl_8037F0F0;  // view
extern Mat lbl_8037F130;  // projection
void fn_80194C2C(Mat& m);
void fn_80195E54(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
void fn_8015FB00(float t, void* shader, int n, void* particles, int mode, void* arg);

// A particle as the renderer sees it
struct Struct_8012D5A8 {
    Vec unk0;  // position
    char unkC[0x1C];
    float unk28;  // depth
    int unk2C;
};

struct Struct_8012D5A8_Greater {
    bool operator()(const Struct_8012D5A8& a, const Struct_8012D5A8& b) const { return a.unk28 > b.unk28; }
};

bool fn_8012D558()
{
    // NON-MATCHING: first draft (it compares the sizes of local arrays)
    char a[0x10];
    char b[0x20];
    return (a + sizeof(a)) - a == (b + sizeof(b)) - b;
}

// Sorts particles back to front
void fn_8012D5A8(Struct_8012D5A8* begin, Struct_8012D5A8* end)
{
    // NON-MATCHING: first draft
    if (begin == end) {
        return;
    }
    Mat m;
    PSMTX44Concat(lbl_8037F130.unk0, lbl_8037F0F0.unk0, m.unk0);
    fn_80194C2C(m);
    Vec f;
    fn_80195E54(m, Vec(0.0f, 0.0f, -1.0f), f);
    Vec d(f);
    for (Struct_8012D5A8* p = begin; p != end; p++) {
        p->unk28 = d.unk8 * p->unk0.unk8 + d.unk0 * p->unk0.unk0 + d.unk4 * p->unk0.unk4;
    }
    std::sort(begin, end, Struct_8012D5A8_Greater());
}

class Class_8012E8F8 {
public:
    virtual void fn_v01(float t, void* a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg) = 0;  // draws
    virtual void fn_v02(Struct_8012D5A8* begin, Struct_8012D5A8* end) = 0;
    virtual ~Class_8012E8F8() {}
    virtual int fn_v04() = 0;
    virtual float fn_v05() = 0;
};

class Class_8012E604 : public Class_8012E8F8 {
public:
    Class_8012E604();
    virtual void fn_v01(float t, void* a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg);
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

    int unk0;  // references (vptr follows)
};

struct Struct_8012E604 {  // the renderer's data after its vtable pointer
    void* unk8;
    Vec unkC;
    Vec unk18;
    float unk24;
    float unk28;
    float unk2C;
    float unk30;
    float unk34;
    float unk38;
    float unk3C;  // size
    float unk40;
    float unk44;
    float unk48;
    int unk4C;    // blend mode
    float unk50;
    unsigned long unk54;  // flags: 4 sorted
    int unk58;
};

static inline Struct_8012E604* fn_8012E604_inline(Class_8012E604* r)
{
    return (Struct_8012E604*)((char*)r + 8);
}

Class_8012E604::~Class_8012E604()
{
}

void Class_8012E604::fn_8012E5CC(unsigned long flags)
{
    fn_8012E604_inline(this)->unk54 = flags;
}

int Class_8012E604::fn_v04()
{
    if (fn_8012E604_inline(this)->unk54 & 4) {
        return 1;
    }
    return 0;
}

void fn_8012E5EC()
{
}

void fn_8012E600()
{
}

Class_8012E604::Class_8012E604() : unk0(1)
{
    // NON-MATCHING: first draft
    fn_8012E718(3);
    fn_8012E780(0);
}

void Class_8012E604::fn_8012E66C(void* shader)
{
    fn_8012E604_inline(this)->unk8 = shader;
}

void Class_8012E604::fn_8012E674(const Vec4& a, const Vec4& b)
{
    // NON-MATCHING: first draft
    Struct_8012E604* d = fn_8012E604_inline(this);
    d->unkC.unk0 = a.unk0;
    d->unkC.unk8 = a.unk8;
    d->unkC.unk4 = a.unk4;
    d->unk18.unk0 = b.unk0;
    d->unk18.unk8 = b.unk8;
    d->unk18.unk4 = b.unk4;
    d->unk2C = a.unkC;
    d->unk30 = b.unkC;
}

void Class_8012E604::fn_8012E6C0(float lo, float hi)
{
    fn_8012E604_inline(this)->unk40 = hi;
    fn_8012E604_inline(this)->unk3C = lo;
}

float Class_8012E604::fn_v05()
{
    Struct_8012E604* d = fn_8012E604_inline(this);
    if (d->unk3C <= d->unk40) {
        return d->unk40;
    }
    return d->unk3C;
}

void Class_8012E604::fn_8012E6E8(float a, float b)
{
    fn_8012E604_inline(this)->unk28 = b;
    fn_8012E604_inline(this)->unk24 = a;
}

void Class_8012E604::fn_8012E6F8(float a, float b)
{
    fn_8012E604_inline(this)->unk38 = b;
    fn_8012E604_inline(this)->unk34 = a;
}

void Class_8012E604::fn_8012E708(float a, float b)
{
    fn_8012E604_inline(this)->unk48 = b;
    fn_8012E604_inline(this)->unk44 = a;
}

void Class_8012E604::fn_8012E718(int mode)
{
    // NON-MATCHING: first draft
    Struct_8012E604* d = fn_8012E604_inline(this);
    switch (mode) {
    case 3:
        d->unk4C = 4;
        break;
    case 2:
        d->unk4C = 2;
        break;
    case 4:
        d->unk4C = 3;
        break;
    case 0:
    case 1:
    case 5:
    case 6:
        d->unk4C = mode;
        break;
    }
}

void Class_8012E604::fn_8012E780(int a)
{
    fn_8012E604_inline(this)->unk58 = a;
}

void Class_8012E604::fn_v02(Struct_8012D5A8* begin, Struct_8012D5A8* end)
{
    if (fn_8012E604_inline(this)->unk54 & 4) {
        fn_8012D5A8(begin, end);
    }
}

void Class_8012E604::fn_v01(float t, void* a, Struct_8012D5A8* begin, Struct_8012D5A8* end, void* arg)
{
    Struct_8012E604* d = fn_8012E604_inline(this);
    d->unk50 = t;
    fn_8015FB00(t, &d->unk8, end - begin, begin, d->unk58, arg);
}
