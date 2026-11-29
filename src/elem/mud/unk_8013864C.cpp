#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/unk_8013864C.cpp"
// Shadows. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/unk_801362A4.h"
#include "elem/unk_80183234.h"
#include "elem/unk_801641F0.h"
#include "jackmain/vecops.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void fn_801949D4(Mat& m, const Vec& eye, const Vec& at, const Vec& up);  // look at
void fn_8019573C(Mat& m, float w, float h, float n, float f);  // orthographic projection
void fn_8018F144(const Mat& in, Mat& out);  // inverse
void fn_8016A9DC(const Mat& m, int a);
void fn_8016AA54(const Mat& m);  // sets the view
void fn_8016AAC4(const Mat& m, int a);  // sets the projection
struct Struct_80166F34;  // a render texture (elem/rancid/gamecube/rancid.cpp)
int fn_80167004(Struct_80166F34* tex);  // starts rendering into it
void fn_80167464();  // done rendering
void* fn_80166F34(int w, int h, int a);  // a render texture (really (unsigned short, unsigned short, int): the conversions cost 3 functions)
void fn_80169628(Struct_80166F34* tex);
extern Mat lbl_8037F0F0;  // view
extern Mat lbl_8037F0B0;  // projection
extern Class_80183234 lbl_803C006C;
extern const int lbl_803C25D0;

void fn_80166508(const Struct_80137210* p);

// A vertex of the quad
struct Struct_8035B5FC {
    Struct_8035B5FC() {}

    Vec unk0;
    char unkC[0xC];
    int unk18;  // color
    char unk1C[0x10];
};

struct Struct_8035AF28 {
    Struct_8035AF28() : unk0(1.0f, 1.0f, 5.0f) {}

    Vec unk0;  // the fixed shadows' direction
    Struct_8035B5FC unkC[4];
};

Class_80183234 lbl_803C01A8("render/shadows/render character shadows", 1, 0, 2, 0);
// A matrix given by its elements
struct Struct_8035AEA8 : public Mat {
    Struct_8035AEA8(float a00, float a01, float a02, float a03, float a10, float a11, float a12, float a13,
                    float a20, float a21, float a22, float a23, float a30, float a31, float a32, float a33)
    {
        unk0[0][0] = a00;
        unk0[0][1] = a01;
        unk0[0][2] = a02;
        unk0[0][3] = a03;
        unk0[1][0] = a10;
        unk0[1][1] = a11;
        unk0[1][2] = a12;
        unk0[1][3] = a13;
        unk0[2][0] = a20;
        unk0[2][1] = a21;
        unk0[2][2] = a22;
        (*(unk0[2] + 3)) = a23;
        unk0[3][0] = a30;
        unk0[3][1] = a31;
        unk0[3][2] = a32;
        unk0[3][3] = a33;
    }
};

// to texture space: x and y scaled by a half (y flipped) and moved by a half
Struct_8035AEA8 lbl_8035AEA8(0.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 1.0f);
Struct_8035AEA8 lbl_8035AEE8(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.0f, 1.0f);
Class_80183234 lbl_803C01AC("render/shadows/direction X", 31, -100, 100, 0);
Class_80183234 lbl_803C01B0("render/shadows/direction Y", 11, -100, 100, 0);
Class_80183234 lbl_803C01B4("render/shadows/direction Z", 50, 0, 100, 0);
Class_80183234 lbl_803C01B8("render/shadows/single max distance", 10, 5, 30, 0);
Struct_8035AF28 lbl_8035AF28;
Vec lbl_8035AFE4(-0.5f, -0.5f, -0.5f);  // a unit box around the origin
Vec lbl_8035AFF0(0.5f, 0.5f, 0.5f);
Class_801641F0 lbl_8035AFFC;
Class_801641F0 lbl_8035B2FC;
Struct_8035B5FC lbl_8035B5FC[4];
Class_80183234 lbl_803C01BC("render/shadows/render quad shadows", 1, 0, 2, 0);
// the quad's indices: in .data (not const) and addressed with lis/addi, so bigger than 8 bytes
// (-G8 puts smaller objects in .sdata); six, like gameshader.cpp's triangle pair before it?
unsigned short lbl_802B0834[6] = {0, 1, 2, 3};

static const int lbl_8023B800[4] = {10, 0, 4, 5};
static const int lbl_8023B810[4] = {2, 23, 10, 3};

static inline Vec fn_8013864C_inline()  // the direction setting
{
    return Vec((float)lbl_803C01AC.fn_80183234_inline(), (float)lbl_803C01B0.fn_80183234_inline(),
               (float)lbl_803C01B4.fn_80183234_inline());
}

static inline void fn_8013864C_inline2(Class_80039DD0& b, float r, float h)  // grows the bounds
{
    if (b.fn_80039DD0_inline() == 0) {
        Vec v(r, r, h);
        b.unk0 -= v;
        b.unkC += v;
    }
}

static inline Vec fn_8013864C_inline3(const Class_80039DD0& b)  // the center
{
    return Vec((b.unk0.unk0 + b.unkC.unk0) * 0.5f, (b.unkC.unk4 + b.unk0.unk4) * 0.5f,
               (b.unk0.unk8 + b.unkC.unk8) * 0.5f);
}

void Class_80139D7C::fn_8013864C()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 153 of 264 instructions differ (ours has 12 fewer), starting before the call
    // to fn_8018EF1C.
    Vec up(0.0f, 0.0f, 1.0f);
    if (unkA0 == 0) {
        unkAC = unk1A4->unk7C_r;
        fn_8013864C_inline2(unkAC, 0.0f, 2.0f);
        unkA4 = 1;
        Vec d = fn_8013864C_inline();
        if (unkE0) {
            d = lbl_8035AF28.unk0;
        }
        float l = d.fn_80194800_inline2();
        if (l != 0.0f) {
            d *= fn_80194800_inline(l);
        }
        d = d * (3.0f * unkC8);
        Vec c = fn_8013864C_inline3(unkAC);
        if (unkE0) {
            Vec a = unk1A4->fn_8014A354().fn_8018EF1C();
            up.unk0 = -a.unk0;
            up.unk4 = -a.unk4;
            up.unk8 = a.unk8;
        }
        Vec eye(c.unk0 + d.unk0, c.unk4 + d.unk4, c.unk8 + d.unk8);
        fn_801949D4(unk124, eye, c, up);
        float depth = unkCC;
        if (depth == 0.0f) {
            depth = unkC8 / 3.0f;
        }
        float l2 = d.fn_80194800_inline2();
        fn_8019573C(unkE4, unkC8, unkC8, fn_80194800_inline6(l2) + depth - 5.0f, fn_80194800_inline6(l2) + depth);
    }
}

Vec4 Class_80139D7C::fn_80138A6C() const
{
    // NON-MATCHING: 53 of 152 instructions differ (ours has 6 fewer).
    Vec4 r;
    Vec d = fn_8013864C_inline();
    float l = d.fn_80194800_inline2();
    if (l != 0.0f) {
        d *= fn_80194800_inline(l);
    }
    float depth;
    if (unkCC != 0.0f) {
        depth = unkCC;
    } else {
        depth = -unkC8 * 0.25f;
    }
    Vec off(0.0f, 0.0f, depth);
    Vec c = (unkAC.unk0 + unkAC.unkC) * 0.5f + off;
    Vec n = -d;
    Vec m = n.fn_80194800_inline3();
    r.fn_80194800_inline8(m.unk0, m.unk4, m.unk8, -(m.unk4 * c.unk4 + m.unk0 * c.unk0 + c.unk8 * m.unk8));
    return r;
}

static inline Mat operator*(const Mat& a, const Mat& b)
{
    Mat r;
    PSMTX44Concat(a.unk0, b.unk0, r.unk0);
    return r;
}

void Class_80139D7C::fn_80138CCC(Mat& out)
{
    if (unkA0) {
        out = unkE4;
    } else {
        out = unk124 * unkE4 * lbl_8035AEA8;
    }
}

int Class_80139D7C::fn_80138ED8()
{
    // NON-MATCHING: only offsets or constants differ near the call to fn_80167464; the original has
    // `li r5, 0x0` where ours has `li r4, 0x800`; the original has `li r4, 0x800` where ours has
    // `li r5, 0x0` near the call to fn_80167464.
    if (!unkE0) {
        if (!unkDC) {
            return 0;
        }
        if (!fn_80167004((Struct_80166F34*)unkDC)) {
            return 0;
        }
        Mat v = lbl_8037F0F0;
        Mat p = lbl_8037F0B0;
        fn_8016AA54(unk124);
        fn_8016AAC4(unkE4, 1);
        unk1A4->fn_80133924(0x800, 0);
        fn_80167464();
        fn_8016AA54(v);
        fn_8016AAC4(p, 0);
    }
    return 1;
}

// Class_80139D7C::fn_80139E5C (it has a fixed texture), inlined
static inline int fn_8013864C_inline(const Class_80139D7C* s)
{
    return s->unkE0 != 0;
}

Class_80139D7C::~Class_80139D7C()
{
    if (unk9C && !fn_8013864C_inline(this) && unkDC) {
        fn_80169628((Struct_80166F34*)unkDC);
    }
}

void Class_80139D7C::fn_8013911C(const Mat& m, void* tex, float alpha, int type, int unused)
{
    Class_80039DD0 b(-0.5f, 0.5f);
    b.fn_8017EBC0(m, unkAC);
    unk124 = m;
    fn_8018F144(unk124, unk124);
    unkE4 = unk124 * lbl_8035AEE8;
    unkE0 = tex;
    unkD0 = alpha;
    unkD8 = type;
    unkD4 = 100000.0f;
    unkA0 = 1;
    unk9C = 1;
    if (!fn_8013864C_inline(this)) {
        unkDC = fn_80166F34(unk1C0, unk1C0, 0);
    }
    unkA4 = 1;
}

int Class_80139D7C::fn_8013935C(const Vec& eye, float& dist)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 97 of 131 instructions differ.
    if (!lbl_803C01A8.fn_80183234_inline() && !fn_8013864C_inline(this)) {
        return 0;
    }
    if (!unkA0 && unk1A4) {
        unkAC = *unk1A4->fn_v19();
        fn_8013864C_inline2(unkAC, 0.0f, 2.0f);
    }
    const Vec& c = fn_8013864C_inline3(unkAC);
    Vec d(eye.unk0 - c.unk0, eye.unk4 - c.unk4, eye.unk8 - c.unk8);
    float l = fn_80194800_inline6(d.fn_80194800_inline2());
    dist = l;
    if (!(unkD4 >= l)) {
        return 0;
    }
    return 1;
}

void Class_80139D7C::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: 88 of 185 instructions differ (ours has 4 fewer), starting before the call to
    // Class_801641F0::fn_801643E0.
    if (lbl_803C01BC.fn_80183234_inline()) {
        lbl_8035B5FC[0].unk0 = Vec(unkAC.unk0.unk0, unkAC.unk0.unk4, unkC4);
        lbl_8035B5FC[1].unk0 = Vec(unkAC.unkC.unk0, unkAC.unk0.unk4, unkC4);
        lbl_8035B5FC[2].unk0 = Vec(unkAC.unk0.unk0, unkAC.unkC.unk4, unkC4);
        lbl_8035B5FC[3].unk0 = Vec(unkAC.unkC.unk0, unkAC.unkC.unk4, unkC4);
        lbl_8035B5FC[3].unk18 = -1;
        lbl_8035B5FC[0].unk18 = -1;
        lbl_8035B5FC[1].unk18 = -1;
        lbl_8035B5FC[2].unk18 = -1;
        float a = unkD0;
        float k = 1.0f;
        Class_801641F0& s = lbl_8035B2FC;
        if (!fn_8013864C_inline(this)) {
            s.unk0 = 1;
        } else {
            s.unk0 = lbl_8023B800[unkD8];
        }
        if (s.unk0 == 1) {
            s.unk10C[0].unk4 = 3;
            a = 1.0f;
            k = (1.0f - unkD0) * 0.5f;
        } else {
            s.unk10C[0].unk4 = 0x16;
        }
        s.unk18C[0].unk4 = 1;
        s.unk18C[0].unk0 = 3;
        s.unk18C[0].unk8 = 4;
        s.unk10C[0].unk0 = 3;
        s.unk10C[0].unk8 = 4;
        s.fn_801643E0(Vec4(k, k, k, a));
        s.fn_80164454(1);
        s.unk104 = 1;
        s.unk64[0].unkC = 0.0f;
        s.unkC_f.b7 = 0;
        s.unkC_f.b6 = 0;
        s.unkC_f.b5 = 0;
        s.unkC_f.b4 = 0;
        s.unkC_f.b5 = 1;
        s.unkC_f.b0 = 0;
        s.unkC_f.b12 = 0;
        s.unkC_f.b8 = 1;
        fn_80138CCC(unk164);
        void* tex;
        if (unk9C && !unkE0) {
            tex = unkDC;
        } else {
            tex = unkE0;
        }
        s.unk64[0].unk10 = &unk164;
        s.fn_80164744(0, tex, 7, 0x10C0000);
        fn_8016A9DC(lbl_8038AE7C, 0);
        Struct_80137210 p;
        p.unk0 = 4;
        p.unk8 = 4;
        p.unkC = 0;
        p.unk2 = 5;
        p.unk10 = lbl_802B0834;
        p.unk14 = lbl_8035B5FC;
        p.unk4 = 4;
        s.fn_801614FC(0);
        fn_80166508(&p);
    }
}

const Class_80039DD0* Class_80139D7C::fn_v19()
{
    return &unkAC;
}

void Class_80139D7C::fn_80139D70()
{
    unk78_r = 4;
}

int Class_80139D7C::fn_80139E34()
{
    return unk98;
}

void Class_80139D7C::fn_80139E3C()
{
    unkA4 = 1;
}

int Class_80139D7C::fn_80139E48()
{
    int r = unkA4;
    unkA4 = 0;
    return r;
}

int Class_80139D7C::fn_80139E5C()
{
    return unkE0 != 0;
}

bool Class_80139D7C::fn_80139E74()
{
    return !fn_80139E5C();
}

void Class_80139D7C::fn_80139E90(int size)
{
    unk1C0 = size;
}

void Class_80139D7C::fn_80139E98(Class_80133938* caster)
{
    unk1A4 = caster;
}

Class_80133938* Class_80139D7C::fn_80139EA0()
{
    return unk1A4;
}

void Class_80139D7C::fn_80139EA8(float a)
{
    unkD0 = a;
}

void Class_80139D7C::fn_80139EB0(float h, int a)
{
    unkA8 = a;
    unkC4 = h;
}

float Class_80139D7C::fn_80139EBC()
{
    return unkD0;
}

void Class_80139D7C::fn_80139EC4(Class_80133938* r)
{
    Class_80133938* o = unk1A4;
    if (!o || (r != o && !o->fn_80133868(r))) {
        r->fn_80133A0C(this);
        unk1A8.push_back(r);
    }
}

void Class_80139D7C::fn_8013A064()
{
    for (Class_80133938** p = unk1A8.begin(); p != unk1A8.end(); p++) {
        (*p)->fn_80132D34(this);
    }
    unk1A8.clear();
}

void Class_80139D7C::fn_8013A0C8(Class_80133938* r)
{
    std::vector<Class_80133938*>::iterator it = std::find(unk1A8.begin(), unk1A8.end(), r);
    if (it != unk1A8.end()) {
        r->fn_80132D34(this);
        unk1A8.erase(it);
    }
}

const Mat* Class_80139D7C::fn_8013A154()
{
    fn_80138CCC(unk164);
    return &unk164;
}

const Class_80039DD0* Class_80139D7C::fn_8013A188()
{
    return &unkAC;
}

int Class_80139D7C::fn_8013A190()
{
    return unk9C;
}

int Class_80139D7C::fn_8013A198()
{
    return unkA0;
}

int Class_80139D7C::fn_8013A1A0()
{
    return unkA8;
}

void* Class_80139D7C::fn_8013A1A8()
{
    if (unk9C && !unkE0) {
        return unkDC;
    }
    return unkE0;
}

void Class_80139D7C::fn_8013A1D0(Class_80133938* caster, void* tex, float dist, float radius, float depth)
{
    unk9C = 1;
    unkE0 = tex;
    unkC8 = radius;
    unkCC = depth;
    unkD4 = dist;
    unk1A4 = caster;
}

void Class_80139D7C::fn_8013A1F0()
{
    if (unk9C && !fn_80139E5C()) {
        unkDC = fn_80166F34(unk1C0, unk1C0, 0);
    }
}

int Class_80139D7C::fn_8013A254(int frame)
{
    if (!lbl_803C006C.fn_80183234_inline()) {
        return 0;
    }
    if (unk98 != frame) {
        if (unk98 == -1 && unk9C && !fn_80139E5C()) {
            unkDC = fn_80166F34(unk1C0, unk1C0, 0);
        }
        unk98 = frame;
    } else {
        return 1;
    }
    int r = 1;
    if (unk9C) {
        fn_8013864C();
        r = fn_80138ED8();
    }
    return r;
}

int Class_80139D7C::fn_8013A318()
{
    return fn_80139E5C() ? lbl_8023B800[unkD8] : 1;
}

int Class_80139D7C::fn_8013A354()
{
    return fn_80139E5C() ? lbl_8023B810[unkD8] : 1;
}

#include "elem/unk_bittables.h"
