#pragma implementation "gameshader.h"
#line 2 "c:/ad/jack/src/elem/mud/gameshader.cpp"
// The game's materials: each material type (Struct_801049C8_Def::unk4) has its own TEV setup for
// its layers; the shadows that fall on what it draws are added as extra stages, or queued to be
// drawn in a pass of their own at the end of the frame. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include <algorithm>
#include "elem/mud/gameshader.h"
#include "elem/bent/debug.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

// Some header has an unused inline that calls std::find on a list of shadows: the file has a copy
// of it nothing calls
static inline Class_80139D7C** fn_801047C8_inline(Class_80139D7C** b, Class_80139D7C** e,
                                                   Class_80139D7C* s)
{
    return std::find(b, e, s);
}

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

extern int lbl_803C0038;              // the frame (elem/mud/Renderer.cpp)
extern const Vec4 lbl_80389164;       // black (elem/bent/unk_8018246C.cpp)

float lbl_803BEFB0 = 0.0f;
float lbl_803BEFB4 = 0.0f;
int lbl_803BEFB8 = 0;
int lbl_803BEFC4 = 0x800;
Class_80139D7C* lbl_803BEFC8 = 0;
Struct_80104F50 lbl_803B4DD0[0x800];

// Colors for type 11, picked by a hash of the description's unk50 (the rest of the .data object,
// 0x6CC bytes of byte tables, is unreferenced)
static float lbl_802B0120[6][3] = {
    {1.0f, 0.6f, 0.6f}, {1.0f, 1.0f, 0.6f}, {0.6f, 1.0f, 0.6f},
    {0.6f, 1.0f, 1.0f}, {0.6f, 0.6f, 1.0f}, {1.0f, 0.6f, 1.0f},
};

Class_80183234 lbl_803C006C("render/shadows/render shadows", 1, 0, 2, 0);
static Class_801641F0 lbl_8035A438;  // the shadow pass's
Class_80183234 lbl_803C0070("render/shadows/force fallback mode", 0, 0, 2, 0);

unsigned long fn_801943AC(unsigned long key);  // a hash (elem/bent/unk_80194040.cpp)

inline int Struct_801049C8_Def::fn_801049C8_inline() const
{
    if (unk3C & 0x10) {
        return 1;
    }
    return 0;
}

void Class_801049C8::fn_801049AC(float dt)
{
    lbl_803BEFB4 = dt;
    lbl_803BEFB0 += dt;
}

float Class_801049C8::fn_801049C0()
{
    return lbl_803BEFB0;
}

Class_801049C8::Class_801049C8()
{
    unk10C = 0;
    unk148 = 0;
    unk108 = 1.0f;
    unk100 = 0;
    unk104 = 1.0f;
    unk464 = Vec(0.0f, 0.0f, 0.0f);
}

void Class_801049C8::fn_80104A64(float a)
{
    if (unk104 == a) {
        return;
    }
    unk104 = a;
    unk10C = 0;
}

void Class_801049C8::fn_80104A80(float a)
{
    if (unk108 == a) {
        return;
    }
    unk108 = a;
    unk10C = 0;
}

// Whether it is translucent, given its first n layers
void Class_801049C8::fn_80104A9C(int n)
{
    Struct_801049C8_Def* d = unk100;
    unk458 = 0;
    unk45C = 0;
    if (unk104 * d->unk40 < 1.0f) {
        unk458 = 1;
    }
    for (int i = 0; i < n; i++) {
        if (d->unk58[i].unk14 & 0x20000000) {
            unk458 = 1;
        }
    }
    if (unk108 < 1.0f) {
        unk45C = 1;
    }
    if (unk100->unk4C != 0) {
        if (unk100->unk4C == 1) {
            Class_801641F0& s = unk158;
            s.unkC_f.b0 = 1;
        } else {
            Class_801641F0& s = unk158;
            s.unkC_f.b0 = 0;
        }
    } else {
        if (unk458 != 0) {
            Class_801641F0& s = unk158;
            s.unkC_f.b0 = 0;
        } else {
            Class_801641F0& s = unk158;
            s.unkC_f.b0 = 1;
        }
    }
}

int Class_801049C8::fn_80104B60()
{
    return 0;
}

// The TEV blend mode for a description's
int Class_801049C8::fn_80104B68(int mode)
{
    if (mode == 500) {
        if (unk458 || unk45C) {
            return 4;
        }
        return 0;
    }
    if (mode != 0) {
        unk458 = 1;
    }
    if (mode == 3) {
        mode = 5;
    }
    return mode;
}

void Class_801049C8::fn_80104BBC(int stage, int layer)
{
    fn_80100640(stage, &unk100->unk58[layer]);
}

void Class_801049C8::fn_80104BEC(int stage)
{
    unk158.fn_80164744(stage, 0, 0, 0);
}

void Class_801049C8::fn_80104C1C()
{
}

void Class_801049C8::fn_80104C20()
{
    void* t = fn_801696B4();
    if (t) {
        Struct_801049C8_Layer* l = &unk100->unk58[0];
        l->unk0 = 0;
        int* o = &l->unk4;
        *o = (char*)t - (char*)o;
    }
    if (unk100->unk54 < 2) {
        fn_80101124(0);
    } else {
        fn_80102C7C();
    }
    PSMTX44Identity(unk0[0].unk0);
    Vec v0(0.0f, -0.1f, 0.0f);
    Vec v1(1.0f, -0.9f, 1.0f);
    fn_801952B0(unk0[0], v0);
    fn_80195368(unk0[0], v1);
    unk158.unk64[0].unk10 = &unk0[0];
}

Vec4 Class_801049C8::fn_80104CF8(const Vec& c)
{
    Vec4 old(unk100->unk14, 1.0f);
    unk100->unk14 = Vec(c);
    fn_80100558();
    return old;
}

Vec4 Class_801049C8::fn_80104DB0(const Vec& c)
{
    Vec4 old(unk100->unk2C, 1.0f);
    unk100->unk2C = Vec(c);
    fn_80100558();
    return old;
}

Vec4 Class_801049C8::fn_80104E68(const Vec& c)
{
    Vec4 old(unk100->unk8, 1.0f);
    unk100->unk8 = Vec(c);
    fn_80100558();
    return old;
}

int Class_801049C8::fn_80104F20()
{
    fn_80103724();
    return unk458;
}

void Class_801049C8::fn_80104F50(Class_80139D7C* s, Struct_80166508* m)
{
    if (lbl_803BEFC4 == 0) {
        return;
    }
    if (!s->unk1BC) {
        s->unk1B8 = lbl_803BEFC8;
        lbl_803BEFC8 = s;
    }
    lbl_803BEFC4--;
    Struct_80104F50* e = &lbl_803B4DD0[lbl_803BEFC4];
    e->unk4 = m;
    e->unk0 = s->unk1BC;
    s->unk1BC = e;
}

void Class_801049C8::fn_80104FA4()
{
}

void Class_801049C8::fn_80104FA8(Struct_80166508* m)
{
    // NON-MATCHING: ours has an extra `mr r12, r7`; the original has an extra `mr r12, r7`.
    if (!lbl_803C006C.fn_80183234_inline() || unk458 || (unk158.unkC & 1) == 0 || !unk148) {
        return;
    }
    Class_80107BB0_Vec<Class_80139D7C*, 10>& v = unk118;
    for (Class_80139D7C** p = v.unk0; p != v.unk8; p++) {
        if ((int)unk148 >> (p - v.unk0) & 1) {
            fn_80104F50(*p, m);
        }
    }
}

void Class_801049C8::fn_80105074()
{
    unk10C = 0;
}

bool Class_801049C8::fn_80105080(const Struct_801049C8_Def* d)
{
    return memcmp(unk100, d, sizeof(Struct_801049C8_Def) -
                                 (4 - d->unk54) * sizeof(Struct_801049C8_Layer)) == 0;
}

void Class_801049C8::fn_80100558()
{
    Struct_801049C8_Def* d = unk100;
    Vec4 a(d->unk14, 1.0f);
    Vec4 b(d->unk8, 1.0f);
    Vec4 c(d->unk2C, 1.0f);
    unk158.unk10 = a;
    unk158.unk20 = b;
    unk158.unk30 = c;
}

void Class_801049C8::fn_80100640(int stage, const Struct_801049C8_Layer* l)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 81 of 201 instructions differ
    // (ours has 11 fewer), starting before the call to fn_800625BC.
    void* tex;
    if (l->unk0 != 0) {
        tex = fn_800625BC((const char*)&l->unk4 + l->unk4, 0);
    } else {
        tex = 0;
        if (l->unk4 != 1) {
            tex = (char*)&l->unk4 + l->unk4;
        }
    }
    unk158.fn_80164744(stage, tex, l->unk10, l->unk14);
    Struct_801641F0_Stage& s = unk158.unk64[stage];
    float t = lbl_803BEFB0;
    s.unk10 = 0;
    if (l->unk8 != 0.0f) {
        s.unkC = l->unk8 * t;
    } else {
        s.unkC = l->unkC;
    }
    if (l->unk34 == 2) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                (*(unk0[stage].unk0 + i))[j] = l->unk38[i][j];
            }
        }
        s.unk10 = &unk0[stage];
        return;
    }
    float u;
    if (l->unk28.unk0 != 0.0f) {
        float x = l->unk28.unk0 * t;
        u = x - (int)floor(x);
    } else {
        u = l->unk20;
    }
    float v;
    if (l->unk28.unk4 != 0.0f) {
        float x = l->unk28.unk4 * t;
        v = x - (int)floor(x);
    } else {
        v = l->unk24;
    }
    bool moved = false;
    bool any = false;
    if (u != 0.0f || v != 0.0f) {
        moved = true;
    }
    if (moved || l->unk1C != 0.0f || l->unk18 != 1.0f) {
        any = true;
    }
    if (any) {
        Mat& m = unk0[stage];
        PSMTX44Identity(m.unk0);
        fn_801952B0(m, Vec(u, v, 0.0f));
        fn_801952E8(m, Vec(0.0f, 0.0f, 1.0f), l->unk1C * 0.017453292f);
        fn_80195368(m, Vec(l->unk18, l->unk18, 1.0f));
        if (fn_80196058(m, lbl_8038AE7C) != 1) {
            s.unk10 = &m;
        }
    }
}

void Class_801049C8::fn_80100964()
{
    // NON-MATCHING: 64 of 179 instructions differ (ours has 9 fewer), starting before the call to
    // Class_801641F0::fn_801643E0.
    fn_80104A9C(0);
    Class_801641F0& s = unk158;
    s.unk104 = 1;
    unk158.fn_80164454(1);
    unk158.unk0 = 1;
    float a = unk108 * unk104 * unk100->unk40 + 0.1f;
    unk158.fn_801643E0(Vec4(a, a, a, a));
    if (unk100->unk4 == 0xB) {
        const float* c = (*(lbl_802B0120 + fn_801943AC(unk100->unk50) % 6));
        unk158.fn_801643E0(Vec4(c[0], c[1], c[2], 1.0f));
    }
    int i = 0;
    fn_80104BBC(i, 0);
    if (unk100->unk4 == 0xB) {
        (*(unk158.unk10C + i)).unk8 = 4;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x17;
    } else {
        i = 0;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 3;
        unk158.unk10C[i].unk8 = 4;
    }
    i = 0;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 0x17;
    unk158.unk18C[i].unk8 = 4;
    if (unk100->unk54 > 1) {
        unk158.unk104 = 2;
        unk158.fn_80164454(2);
        i++;
        fn_80104BBC(i, 1);
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 4;
        unk158.unk10C[i].unk8 = 3;
        unk158.unk18C[i].unk0 = 2;
        unk158.unk18C[i].unk4 = 1;
        unk158.unk18C[i].unk8 = 3;
    }
    unk158.unkC_f.b0 = 0;
    unk158.unkC_f.b12 = 0;
    unk158.unkC_f.b31 = 0;
    unk158.unkC_f.b30 = 0;
    unk158.unkC_f.b29 = 0;
    unk158.unkC_f.b28 = 0;
    unk158.unkC_f.b27 = 0;
    unk158.unkC_f.b26 = 0;
    unk158.unkC_f.b25 = 0;
    unk158.unkC_f.b24 = 0;
    unk158.unkC_f.b28 = 1;
    unk158.unkC_f.b7 = 0;
    unk158.unkC_f.b6 = 0;
    unk158.unkC_f.b5 = 0;
    unk158.unkC_f.b4 = 0;
    unk158.unkC_f.b5 = 1;
}

void Class_801049C8::fn_80100C30()
{
    fn_80104A9C(0);
    Class_801641F0& s = unk158;
    s.unk104 = 1;
    unk158.fn_80164454(1);
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    int i = 0;
    fn_80104BBC(i, 0);
    unsigned int m = unk100->unk50;
    if (m == 10) {
        unk158.unk0 = 2;
        unk158.unk10C[i].unk0 = 4;
        unk158.unk10C[i].unk4 = 0x19;
        unk158.unk10C[i].unk8 = 4;
        unk158.unk18C[i].unk0 = 3;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 4;
    } else {
        unk158.unk0 = m;
        i = 0;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = 4;
        unk158.unk18C[i].unk0 = 3;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 4;
    }
    s.unkC_f.b0 = 0;
    s.unkC_f.b12 = 0;
    s.unkC_f.b31 = 0;
    s.unkC_f.b30 = 0;
    s.unkC_f.b29 = 0;
    s.unkC_f.b28 = 0;
    s.unkC_f.b27 = 0;
    s.unkC_f.b26 = 0;
    s.unkC_f.b25 = 0;
    s.unkC_f.b24 = 0;
    s.unkC_f.b28 = 1;
    s.unkC_f.b7 = 0;
    s.unkC_f.b6 = 0;
    s.unkC_f.b5 = 0;
    s.unkC_f.b4 = 0;
    s.unkC_f.b7 = 1;
}

void Class_801049C8::fn_80100DDC()
{
    unk100->unk3C |= 0x20;
    fn_80104A9C(0);
    Class_801641F0& s = unk158;
    s.unk104 = 1;
    unk158.fn_80164454(1);
    unk158.unk0 = 4;
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(a, a, a, a));
    int i = 0;
    fn_80104BBC(i, 0);
    (*(unk158.unk10C + 0)).unk0 = 3;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 1;
    unk158.unk18C[i].unk8 = 4;
}

void Class_801049C8::fn_80100F44()
{
    // NON-MATCHING: 63 of 120 instructions differ (ours has 6 fewer), starting before the call to
    // Class_801049C8::fn_80101124.
    Class_801641F0& s = unk158;
    if (lbl_803BEFB8 || unk100->unk54 < 2) {
        fn_80101124(0);
        return;
    }
    fn_80104A9C(0);
    float a = unk108 * unk104 * unk100->unk40;
    s.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    s.fn_80164454(2);
    s.unk104 = 2;
    int i = 0;
    fn_80104BBC(i, 0);
    (*(s.unk10C + 0)).unk0 = 3;
    (s.unk10C[i]).unk4 = 0x16;
    s.unk10C[i].unk8 = 1;
    (s.unk18C[i]).unk0 = 4;
    s.unk18C[i].unk4 = 0x16;
    s.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    s.unk64[1].unk4 = 0xC0000;
    s.unk64[1].unk0 = 0xB;
    s.unk10C[i].unk0 = 3;
    s.unk10C[i].unk4 = 1;
    s.unk10C[i].unk8 = 2;
    s.unk18C[i].unk0 = 4;
    s.unk18C[i].unk4 = 0x16;
    s.unk18C[i].unk8 = 2;
}

void Class_801049C8::fn_80101124(int a)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 77 of 166 instructions differ
    // (ours has 6 fewer), starting before the call to Class_801641F0::fn_801643E0.
    Class_801641F0& tev = unk158;
    Struct_801049C8_Def* d = unk100;
    int n = d->unk54;
    if (n > 1) {
        n = 1;
    }
    fn_80104A9C(n);
    Struct_801641F0_Op* c = tev.unk10C;
    float f = unk108 * unk104 * unk100->unk40;
    tev.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, f));
    tev.fn_80164454(1);
    tev.unk0 = fn_80104B68(d->unk50);
    if (d->unk54 >= 1) {
        tev.unk104 = 1;
        fn_80104BBC(0, 0);
        if (!unk100->fn_801049C8_inline()) {
            c[0].unk0 = 3;
            c[0].unk4 = 0x16;
            c[0].unk8 = 1;
        } else {
            c[0].unk4 = 2;
            c[0].unk8 = 1;
            c[0].unk0 = 3;
        }
        tev.unk18C[0].unk4 = 1;
        tev.unk18C[0].unk8 = 4;
        tev.unk18C[0].unk0 = 3;
    } else {
        tev.unk104 = 0;
        fn_80104BEC(0);
        c[0].unk0 = 1;
        c[0].unk4 = 0x16;
        c[0].unk8 = 1;
        tev.unk18C[0].unk0 = 4;
        tev.unk18C[0].unk4 = 0x16;
        tev.unk18C[0].unk8 = 4;
    }
}

void Class_801049C8::fn_801013BC()
{
    // NON-MATCHING: 75 of 178 instructions differ (ours has 1 fewer), starting before the call to
    // Class_801641F0::fn_801643E0.
    if (unk100->unk54 < 3) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk0 = fn_80104B68(500);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    (*(unk158.unk18C + i)).unk8 = 4;
    unk158.unk10C[i].unk0 = 3;
    (*(unk158.unk10C + i)).unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    i++;
    fn_80104BBC(i, 2);
    unk158.unk18C[i].unk0 = 3;
    (*(unk158.unk18C + i)).unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
    unk158.unk10C[i].unk0 = 2;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 0xD;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
    unsigned int n = 3;
    if (unk100->unk54 == 4) {
        n = 4;
        i++;
        fn_80104BBC(i, 3);
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 2;
        unk158.unk18C[i].unk0 = 4;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
    }
    int ops = n;
    if (unk100->fn_801049C8_inline()) {
        ops = n + 1;
        fn_80104BEC(n);
        (unk158.unk10C[n]).unk0 = 2;
        (*(unk158.unk10C + n)).unk4 = 2;
        unk158.unk10C[n].unk8 = 1;
        unk158.unk18C[n].unk0 = 2;
        unk158.unk18C[n].unk4 = 0x16;
        unk158.unk18C[n].unk8 = 2;
    }
    unk158.unk104 = n;
    unk158.fn_80164454(ops);
}

void Class_801049C8::fn_80101684()
{
    // NON-MATCHING: an if/else is laid out the other way round; 51 of 164 instructions differ (ours
    // has 8 fewer), starting before the call to Class_801641F0::fn_80164454.
    Struct_801049C8_Def* d = unk100;
    if (2 > d->unk54) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk104 = 2;
    unk158.fn_80164454(2);
    unk158.unk0 = fn_80104B68(d->unk50);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    if (unk100->fn_801049C8_inline()) {
        (*(unk158.unk10C + i)).unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 2;
    } else {
        i = 0;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = 4;
        unk158.unk10C[i].unk0 = 3;
    }
    i = 0;
    unk158.unk18C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 0x16;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk0 = 2;
    unk158.unk10C[i].unk4 = 0xF;
    unk158.unk10C[i].unk8 = 3;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
}

void Class_801049C8::fn_80101914()
{
    // NON-MATCHING: 48 of 140 instructions differ (ours has 1 more), starting before the call to
    // Class_801641F0::fn_80164454.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(4);
    unk158.unk104 = 2;
    unk158.fn_80164454(2);
    unk158.unk0 = 5;
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    unk158.unk10C[i].unk0 = 4;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 1;
    unk158.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    if (!unk100->fn_801049C8_inline()) {
        i = 1;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = 2;
    } else {
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
    }
    i = 1;
    unk158.unk18C[i].unk4 = 0x17;
    unk158.unk18C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 3;
}

void Class_801049C8::fn_80101B40()
{
    // NON-MATCHING: 41 of 150 instructions differ (ours has 1 more), starting before the call to
    // Class_801641F0::fn_80164454.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(4);
    unk158.unk104 = 2;
    unk158.fn_80164454(2);
    unk158.unk0 = fn_80104B68(500);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    unk158.unk10C[i].unk0 = 4;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 1;
    unk158.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    if (!unk100->fn_801049C8_inline()) {
        i = 1;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = 2;
    } else {
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
    }
    i = 1;
    unk158.unk18C[i].unk4 = 0x17;
    unk158.unk18C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 3;
}

void Class_801049C8::fn_80101D94()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 114 of 183 instructions differ
    // (ours has 13 fewer), starting before the call to Class_801641F0::fn_801643E0.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    Class_801641F0& s = unk158;
    fn_80104A9C(0);
    s.unk104 = unk100->unk54;
    s.unk0 = fn_80104B68(500);
    Struct_801641F0_Op* c = s.unk10C;
    Struct_801641F0_Op* al = s.unk18C;
    float a = unk104 * unk108 * unk100->unk40;
    s.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    fn_80104BBC(0, 0);
    c[0].unk4 = 0x16;
    al[0].unk0 = 4;
    c[0].unk8 = 4;
    al[0].unk4 = 0x16;
    al[0].unk8 = 4;
    c[0].unk0 = 3;
    fn_80104BBC(1, 1);
    c[1].unk0 = 3;
    c[1].unk4 = 10;
    c[1].unk8 = 2;
    al[1].unk0 = 4;
    al[1].unk4 = 0x16;
    al[1].unk8 = 2;
    int i;
    for (i = 2; unk100->unk54 > i; i++) {
        fn_80104BBC(i, i);
        al[i].unk8 = 2;
        c[i].unk0 = 3;
        c[i].unk4 = 10;
        c[i].unk8 = 2;
        al[i].unk0 = 4;
        al[i].unk4 = 0x16;
    }
    if (!unk100->fn_801049C8_inline()) {
        s.fn_80164454(unk100->unk54);
    } else {
        s.fn_80164454(unk100->unk54 + 1);
        c[i].unk8 = 1;
        al[i].unk0 = 2;
        al[i].unk4 = 0x16;
        al[i].unk8 = 2;
        c[i].unk0 = 2;
        c[i].unk4 = 2;
    }
}

// Heat haze: the screen texture through two scrolling distortion matrices
void Class_801049C8::fn_80102070()
{
    // NON-MATCHING: the original's stack frame is 0x38 bytes larger; 223 of 285 instructions differ
    // (ours has 7 fewer), starting before the call to fn_801696C4.
    void* t = fn_801696C4();
    if (!t) {
        unk10C = 0;
        return;
    }
    Class_801641F0& s = unk158;
    Struct_801049C8_Def* d = unk100;
    int n = d->unk54;
    if (n > 1) {
        n = 1;
    }
    fn_80104A9C(n);
    unk458 = 1;
    unk45C = 0;
    s.unkC_f.b12 = 0;
    s.fn_80164410(0, Vec4(unk100->unk8, 0.0f));
    s.fn_80164410(1, Vec4(unk100->unk20.unk0, unk100->unk20.unk4, unk100->unk20.unk8,
                               unk108 * unk104 * unk100->unk40));
    s.unk104 = 2;
    s.fn_80164744(0, t, 10, 0xC0000);
    s.unk64[0].unkC = 1.0f;
    s.fn_80164744(1, t, 9, 0xC0000);
    s.unk64[1].unkC = 1.0f;
    const Struct_801049C8_Layer& l = unk100->unk58[0];
    float h = l.unk24;
    float k = 6.2831855f / l.unk18;
    float cs = cosf(l.unk1C * 0.017453292f);
    float hh = h * 0.5f;
    float sn = sinf(unk100->unk58[0].unk1C * 0.017453292f);
    float e = unk100->unk58[0].unk20;
    float base = unk100->unk14.unk0;
    float* sz = fn_801692BC();
    float sx = sz[0];
    float sy = sz[1] * 0.001953125f;
    float (*m)[4] = unk0[0].unk0;
    float (*m1)[4] = unk0[1].unk0;
    m1[0][0] = sx * 0.001953125f * 0.75f;
    m[0][0] = 0.625f;
    m[0][1] = -0.46875f;
    m[2][0] = 0.8f;
    m[2][1] = -1.0f;
    m[0][2] = -0.6f;
    m[0][3] = 1.0f;
    m[1][0] = hh;
    m[1][1] = h;
    m[1][2] = k;
    m[1][3] = 1.0f;
    m[2][2] = 0.003921569f;
    m[2][3] = 1.0f;
    m[3][0] = cs;
    m[3][1] = sn;
    m[3][2] = e;
    m[3][3] = 0.0f;
    m1[0][1] = sy * -0.35f;
    m1[0][2] = base;
    m1[1][0] = hh;
    m1[0][3] = 1.0f;
    m1[1][1] = h;
    m1[1][2] = k;
    m1[2][0] = 0.5f;
    m1[2][1] = sy * 0.35f;
    m1[2][2] = 0.003921569f;
    m1[3][0] = cs;
    m1[3][1] = sn;
    m1[3][2] = e;
    m1[3][3] = 0.0f;
    m1[1][3] = 1.0f;
    m1[2][3] = 1.0f;
    s.unk64[0].unk10 = &unk0[0];
    s.unk64[1].unk10 = &unk0[1];
    s.fn_80164454(3);
    s.unk8 = 1.0f;
    int i = 0;
    s.unk10C[i].unkC = 1;
    s.unk10C[i].unk0 = 3;
    s.unk10C[i].unk4 = 1;
    s.unk10C[i].unk8 = 1;
    s.unk18C[i].unk0 = 4;
    (s.unk18C[i]).unk4 = 0x16;
    (*(s.unk18C + i)).unk8 = 4;
    s.unk4 = 0;
    i++;
    s.unk10C[i].unk0 = 3;
    (*(s.unk10C + i)).unk4 = 1;
    s.unk10C[i].unk8 = 4;
    s.unk18C[i].unk0 = 1;
    s.unk18C[i].unk4 = 1;
    s.unk18C[i].unk8 = 4;
    i++;
    s.unk10C[i].unk0 = 2;
    s.unk10C[i].unk4 = 0xD;
    s.unk10C[i].unk8 = 1;
    s.unk18C[i].unk0 = 4;
    s.unk18C[i].unk4 = 0x16;
    (*(s.unk18C + i)).unk8 = 4;
    s.unk0 = 0;
    s.unkC_f.b0 = 0;
}

void Class_801049C8::fn_801024E4()
{
    // NON-MATCHING: 53 of 186 instructions differ (ours has 9 fewer), starting before the call to
    // Class_801641F0::fn_801643E0.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk0 = fn_80104B68(500);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    if (!unk100->fn_801049C8_inline()) {
        i = 0;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = 1;
    } else {
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
    }
    i = 0;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 4;
    float r = unk100->unk58[1].unk1C;
    if (unk100->unk4 == 0x19 && r > -0.01 && 0.01f > r) {
        unk158.unk104 = 1;
        unk158.fn_80164454(1);
    } else {
        unk158.unk104 = 2;
        unk158.fn_80164454(2);
        if (unk100->unk4 == 0x19) {
            unk100->unk58[1].unk1C = 0.0f;
        }
        i = 1;
        fn_80104BBC(i, 1);
        unk100->unk58[1].unk1C = r;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 3;
        unk158.unk10C[i].unk8 = 2;
        unk158.unk18C[i].unk0 = 4;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
    }
}

void Class_801049C8::fn_801027CC()
{
    // NON-MATCHING: 114 of 300 instructions differ (ours has 5 fewer), starting before the call to
    // Class_801641F0::fn_80164454.
    Struct_801049C8_Def* d = unk100;
    if (d->unk54 < 2) {
        unk10C = 0;
        return;
    }
    if (d->unk54 > 2) {
        fn_80104A9C(0);
        unk158.unk104 = 3;
        unk158.fn_80164454(4);
        unk158.unk0 = fn_80104B68(500);
        float a = unk108 * unk104 * unk100->unk40;
        unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
        int i = 0;
        fn_80104BBC(i, 0);
        (*(unk158.unk10C + i)).unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk8 = unk158.unk18C[i].unk0 = 4;
        unk158.unk18C[i].unk4 = 0x17;
        unk158.unk18C[i].unk8 = 3;
        i++;
        fn_80104BBC(i, 1);
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 10;
        unk158.unk10C[i].unk8 = 2;
        unk158.unk18C[i].unk0 = 4;
        unk158.unk18C[i].unk4 = 1;
        unk158.unk18C[i].unk8 = 2;
        i++;
        fn_80104BBC(i, 2);
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 2;
        unk158.unk18C[i].unk0 = 4;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
        if (!unk100->fn_801049C8_inline()) {
            unk158.fn_80164454(3);
            return;
        }
        i++;
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk18C[i].unk0 = 2;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
        return;
    }
    fn_80104A9C(0);
    unk158.unk104 = 2;
    unk158.fn_80164454(2);
    unk158.unk0 = fn_80104B68(500);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    if (!unk100->fn_801049C8_inline()) {
        unk158.unkC_f.b12 = 0;
        (*(unk158.unk10C + i)).unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
        unk158.unk10C[i].unk4 = 0x16;
    } else {
        unk158.unkC_f.b12 = 1;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk10C[i].unk0 = 3;
    }
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 2;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
}

void Class_801049C8::fn_80102C7C()
{
    // NON-MATCHING: 44 of 150 instructions differ, starting before the call to
    // Class_801641F0::fn_80164454.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk104 = 2;
    unk158.fn_80164454(3);
    unk158.unk0 = fn_80104B68(500);
    float a = (unk108 * unk104) * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk18C[i].unk0 = unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 3;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 10;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 1;
    unk158.unk18C[i].unk8 = 2;
    if (!unk100->fn_801049C8_inline()) {
        unk158.fn_80164454(2);
        unk158.unkC_f.b12 = 0;
    } else {
        unk158.unkC_f.b12 = 1;
        i = 2;
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk18C[i].unk0 = 2;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
    }
}

void Class_801049C8::fn_80102ED4()
{
    // NON-MATCHING: 40 of 129 instructions differ (ours has 1 more), starting before the call to
    // Class_801641F0::fn_80164454.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk104 = 2;
    unk158.fn_80164454(3);
    unk158.unk0 = 0;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, 1.0f));
    int i = 0;
    fn_80104BBC(i, 0);
    unk158.unk18C[i].unk8 = 3;
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk18C[i].unk8 = 2;
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 10;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    if (!unk100->fn_801049C8_inline()) {
        unk158.fn_80164454(2);
    } else {
        i++;
        unk158.unk18C[i].unk8 = 2;
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk18C[i].unk0 = 2;
        unk158.unk18C[i].unk4 = 0x16;
    }
}

void Class_801049C8::fn_801030D4()
{
    // NON-MATCHING: 49 of 156 instructions differ (ours has 4 more), starting before the call to
    // Class_801641F0::fn_80164454.
    if (unk100->unk54 < 2) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(2);
    unk158.unk104 = 2;
    unk158.fn_80164454(3);
    unk158.unk0 = fn_80104B68(500);
    float a = unk108 * unk104 * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    (*(unk158.unk10C + i)).unk0 = 3;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk4 = 10;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk4 = 3;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk8 = 2;
    unk158.unk10C[i].unk0 = 3;
    if (!unk100->fn_801049C8_inline()) {
        i = 2;
        unk158.unk10C[i].unk4 = 0x16;
        unk158.unk10C[i].unk0 = 2;
    } else {
        i++;
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 2;
    }
    i = 2;
    unk158.unk10C[i].unk8 = 1;
    unk158.unk18C[i].unk0 = 2;
    unk158.unk18C[i].unk4 = 1;
    unk158.unk18C[i].unk8 = 4;
}

void Class_801049C8::fn_80103334()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 49 of 182 instructions differ
    // (ours has 1 more), starting before the call to Class_801641F0::fn_80164454.
    Struct_801049C8_Def* d = unk100;
    if (d->unk54 < 4) {
        unk10C = 0;
        return;
    }
    fn_80104A9C(0);
    unk158.unk104 = 4;
    unk158.fn_80164454(5);
    unk158.unk0 = fn_80104B68(d->unk50);
    float a = (unk108 * unk104) * unk100->unk40;
    unk158.fn_801643E0(Vec4(1.0f, 1.0f, 1.0f, a));
    int i = 0;
    fn_80104BBC(i, 0);
    (*(unk158.unk10C + i)).unk0 = 3;
    unk158.unk10C[i].unk4 = 0x16;
    (*(unk158.unk10C + i)).unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 4;
    i++;
    fn_80104BBC(i, 1);
    unk158.unk10C[i].unk0 = 2;
    unk158.unk10C[i].unk4 = 0xF;
    unk158.unk10C[i].unk8 = 3;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
    i++;
    fn_80104BBC(i, 3);
    unk158.unk10C[i].unk0 = 2;
    unk158.unk10C[i].unk4 = 0x16;
    unk158.unk10C[i].unk8 = 4;
    unk158.unk18C[i].unk0 = 3;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
    i++;
    fn_80104BBC(i, 2);
    unk158.unk10C[i].unk0 = 3;
    unk158.unk10C[i].unk4 = 0xD;
    unk158.unk10C[i].unk8 = 2;
    unk158.unk18C[i].unk0 = 4;
    unk158.unk18C[i].unk4 = 0x16;
    unk158.unk18C[i].unk8 = 2;
    if (!unk100->fn_801049C8_inline()) {
        unk158.fn_80164454(4);
    } else {
        i = 4;
        unk158.unk10C[i].unk0 = 2;
        unk158.unk10C[i].unk4 = 2;
        unk158.unk10C[i].unk8 = 1;
        unk158.unk18C[i].unk0 = 2;
        unk158.unk18C[i].unk4 = 0x16;
        unk158.unk18C[i].unk8 = 2;
    }
}

// The fallback: a plain color, no textures
void Class_801049C8::fn_80103608(const Vec4& c)
{
    // NON-MATCHING: 42 of 71 instructions differ (ours has 3 fewer), starting before the call to
    // Class_801641F0::fn_801643E0.
    fn_80103724();
    unk158.fn_80164454(1);
    unk158.unk104 = 0;
    unk158.fn_801643E0(c);
    Class_801641F0& r = unk158;
    r.unk0 = 0;
    r.unk4 = 0;
    r.unk8 = 0.0f;
    unk158.unk10C[0].unk0 = 4;
    unk158.unk10C[0].unk4 = 0x16;
    unk158.unk10C[0].unk8 = 1;
    unk158.unk10 = lbl_80389164;
    unk158.unk20 = lbl_80389164;
    unk158.unk30 = lbl_80389164;
    unk458 = 1;
    unk158.unkC_f.b0 = 0;
    unk158.unkC_f.b7 = 0;
    unk158.unkC_f.b6 = 0;
    unk158.unkC_f.b5 = 0;
    unk158.unkC_f.b4 = 0;
    unk158.unkC_f.b4 = 1;
    unk110 = 1;
}

void Class_801049C8::fn_80103724()
{
    if (unk10C) {
        return;
    }
    if (!unk100) {
        return;
    }
    unk10C = 1;
    fn_80100558();
    int z = unk100->unk44;
    float m = unk100->unk48 * unk104;
    if (z == 500) {
        unk158.fn_801641F0_inline(5, m);
    } else {
        unk158.fn_801641F0_inline(z, m);
    }
    Class_801641F0& s = unk158;
    s.unkC_f.b12 = 1;
    if (unk100->unk3C & 0x20) {
        s.unkC_f.b19 = 0;
        s.unkC_f.b18 = 0;
        s.unkC_f.b17 = 0;
        s.unkC_f.b16 = 0;
        s.unkC_f.b16 = 1;
    } else if (unk100->unk3C & 0x80) {
        s.unkC_f.b19 = 0;
        s.unkC_f.b18 = 0;
        s.unkC_f.b17 = 0;
        s.unkC_f.b16 = 0;
        s.unkC_f.b17 = 1;
    } else {
        s.unkC_f.b19 = 0;
        s.unkC_f.b18 = 0;
        s.unkC_f.b17 = 0;
        s.unkC_f.b16 = 0;
        s.unkC_f.b17 = 1;
    }
    s.unkC_f.b7 = 0;
    s.unkC_f.b6 = 0;
    s.unkC_f.b5 = 0;
    s.unkC_f.b4 = 0;
    s.unkC_f.b5 = 1;
    switch (unk100->unk4) {
    case 1:
        fn_80101124(1);
        break;
    case 8:
        fn_80101684();
        break;
    case 9:
        fn_80103334();
        break;
    case 0:
    case 4:
        fn_80101124(0);
        break;
    case 6:
        fn_801013BC();
        break;
    case 3:
        fn_80102C7C();
        break;
    case 24:
        fn_80102ED4();
        break;
    case 10:
    case 11:
        fn_80100964();
        break;
    case 18:
        fn_80100C30();
        break;
    case 12:
        fn_80100DDC();
        break;
    case 13:
        fn_801030D4();
        break;
    case 14:
        fn_80101B40();
        break;
    case 15:
        fn_80101D94();
        break;
    case 16:
        fn_80104C20();
        break;
    case 17:
        fn_801027CC();
        break;
    case 23:
    case 25:
        fn_801024E4();
        break;
    case 19:
        fn_80102070();
        break;
    case 20:
        fn_80101914();
        break;
    case 21:
        fn_80100F44();
        break;
    case 22:
        fn_80100F44();
        break;
    }
    unk14C = s.unk104;
    unk150 = s.fn_8016444C();
    unk110 = 0;
}

void Class_801049C8::fn_80103A90()
{
    for (Class_80139D7C* s = lbl_803BEFC8; s;) {
        Class_80139D7C* n = s->unk1B8;
        s->unk1BC = 0;
        s->unk1B8 = 0;
        s = n;
    }
    lbl_803BEFC4 = 0x800;
    int i = 0;
    lbl_8035A438.unk64[i].unkC = 0.0f;
    lbl_8035A438.unkC_f.b7 = 0;
    lbl_8035A438.unkC_f.b6 = 0;
    lbl_8035A438.unkC_f.b5 = 0;
    lbl_8035A438.unkC_f.b4 = 0;
    lbl_8035A438.unkC_f.b7 = 1;
    lbl_8035A438.unkC_f.b8 = 1;
    lbl_8035A438.unkC_f.b12 = 0;
    lbl_803BEFC8 = 0;
    lbl_8035A438.fn_80164454(1);
    lbl_8035A438.unk104 = 1;
    lbl_8035A438.unk4 = 0;
    lbl_8035A438.unk8 = 0.0f;
}

void Class_801049C8::fn_80103B38()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes smaller; 62 of 113 instructions differ
    // (ours has 7 more), starting before the call to Class_80139D7C::fn_8013A318.
    for (Class_80139D7C* s = lbl_803BEFC8; s; s = s->unk1B8) {
        Vec4 c(1.0f, 1.0f, 1.0f, s->unkD0 + s->unkD0);
        lbl_8035A438.unk0 = s->fn_8013A318();
        int i = 0;
        if (lbl_8035A438.unk0 == 1) {
            lbl_8035A438.unk10C[i].unk4 = 3;
            float g = (1.0f - s->unkD0) * 0.5f;
            c = Vec4(g, g, g, 1.0f);
        } else {
            lbl_8035A438.unk10C[i].unk4 = 0x16;
        }
        lbl_8035A438.unk10C[i].unk0 = 3;
        lbl_8035A438.unk10C[i].unk8 = 4;
        lbl_8035A438.unk18C[i].unk0 = 3;
        lbl_8035A438.unk18C[i].unk4 = 1;
        lbl_8035A438.unk18C[i].unk8 = 4;
        lbl_8035A438.fn_801643E0(c);
        s->fn_80138CCC(s->unk164);
        void* tex;
        if (s->unk9C && !s->unkE0) {
            tex = s->unkDC;
        } else {
            tex = s->unkE0;
        }
        (*(lbl_8035A438.unk64 + i)).unk10 = &s->unk164;
        lbl_8035A438.fn_80164744(0, tex, 7, 0x10C0000);
        for (Struct_80104F50* e = s->unk1BC; e; e = e->unk0) {
            Struct_80166508* m = e->unk4;
            fn_8016A9DC(m->unk18, 0);
            lbl_8035A438.fn_801614FC(m->unkC == 1);
            fn_80166508(m);
        }
    }
}

// The pass that draws it with its shadows, after one without them (type 21)
void Class_801049C8::fn_80103CE0(Struct_80166508* m, int a)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    lbl_803BEFB8 = 1;
    unk10C = 0;
    fn_80103724();
    if (!unk10C) {
        return;
    }
    Class_801641F0& s = unk158;
    if (a != 0) {
        s.unkC_f.b8 = 1;
    } else {
        s.unkC_f.b8 = 0;
    }
    s.unkC_f.b9 = 1;
    s.unkC_f.b19 = 0;
    s.unkC_f.b18 = 0;
    s.unkC_f.b17 = 0;
    s.unkC_f.b16 = 0;
    s.unkC_f.b18 = 1;
    s.fn_801614FC(m->unkC == 1);
    fn_80166508(m);
    lbl_803BEFB8 = 0;
    unk10C = 0;
    fn_80103724();
    s.unkC_f.b19 = 0;
    s.unkC_f.b18 = 0;
    s.unkC_f.b17 = 0;
    s.unkC_f.b16 = 0;
    s.unkC_f.b17 = 1;
    if (a != 0) {
        s.unkC_f.b8 = 1;
    } else {
        s.unkC_f.b8 = 0;
    }
    s.unkC_f.b9 = 0;
    fn_8010432C();
    s.fn_801614FC(m->unkC == 1);
    fn_80166508(m);
    fn_80104FA8(m);
}

void Class_801049C8::fn_80103ECC(Struct_80166508* m, int a)
{
    // NON-MATCHING: the original has `lwz r0, 0xc(r31)` where ours has `lwz r0, 0x164(r30)`; ours
    // has an extra `mr r4, r7`.
    bool b = false;
    if (unk100->unk4 == 0x15) {
        b = unk110 == 0;
    }
    if (b) {
        fn_80103CE0(m, a);
        return;
    }
    fn_80103724();
    if (!unk10C) {
        return;
    }
    Class_801641F0& s = unk158;
    if (a != 0) {
        s.unkC_f.b8 = 1;
    } else {
        s.unkC_f.b8 = 0;
    }
    s.unkC_f.b9 = 0;
    fn_8010432C();
    s.fn_801614FC(m->unkC == 1);
    fn_80166508(m);
    fn_80104FA8(m);
}

void Class_801049C8::fn_8010406C(Struct_80166508* m, int a)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 17 of 83 instructions differ
    // (ours has 1 fewer), starting before the call to Class_801049C8::fn_80103CE0.
    bool b = false;
    if (unk100->unk4 == 0x15) {
        b = unk110 == 0;
    }
    if (b) {
        fn_80103CE0(m, a);
    } else if (unk10C) {
        unk158.fn_801646C8();
        fn_80166508(m);
        fn_80104FA8(m);
    }
}

void Class_801049C8::fn_801041B8(Struct_801049C8_Def* d, Class_80133938* r)
{
    if (r) {
        unk118 = r->unk8;
        int n = r->fn_801338A8();
        Class_8015EC1C** l = r->fn_801338A0();
        Class_801641F0& s = unk158;
        for (int i = 0; i < n; i++) {
            s.unk44[i] = l[i];
        }
        s.unk40 = n;
    } else {
        Class_80107BB0_Vec<Class_80139D7C*, 10>& v = unk118;
        v.fn_80107BB0_inline3(v.unk0, v.unk8);
    }
    if (d->unk0) {
        unk10C = 0;
    }
    if (!unk10C || !unk100 || unk100 != d) {
        if (unk100 != d) {
            unk100 = d;
            fn_801050BC();
        }
        unk10C = 0;
    }
}

void Class_801049C8::fn_8010432C()
{
    // NON-MATCHING: 84 of 162 instructions differ, starting before the call to
    // Class_801641F0::fn_80164454.
    unk148 = 0;
    Class_80139D7C** p = unk118.unk0;
    if (p == unk118.unk8 || !lbl_803C006C.fn_80183234_inline() || unk458) {
        return;
    }
    unsigned int ops = unk150;
    int tex = unk14C;
    unk158.fn_80164454(ops);
    unk158.unk104 = tex;
    for (int i = tex; i < ops; i++) {
        unk158.fn_80164744(i, 0, 1, 0);
        unk158.unk64[i].unkC = 0.0f;
        unk158.unk64[i].unk10 = 0;
    }
    for (; p != unk118.unk8; p++) {
        Class_80139D7C* s = *p;
#line 2323
        ELEM_ASSERT(!s->renderQuad());
        if (s->unk98 != lbl_803C0038) {
            continue;
        }
        if (lbl_803C0070.fn_80183234_inline() || tex > 6 || s->unkD0 < 1.0f) {
            unk148 |= 1 << (p - unk118.unk0);
            continue;
        }
        unk158.unk64[tex].unkC = 0.0f;
        s->fn_80138CCC(s->unk164);
        unk158.unk64[tex].unk10 = &s->unk164;
        void* t;
        if (s->unk9C && !s->unkE0) {
            t = s->unkDC;
        } else {
            t = s->unkE0;
        }
        unk158.fn_80164744(tex, t, 7, 0x10C0000);
        int c = s->fn_8013A354();
        unk158.unk10C[ops].unk0 = 3;
        unk158.unk10C[ops].unk4 = c;
        unk158.unk10C[ops].unk8 = 2;
        unk158.unk18C[ops].unk0 = 4;
        unk158.unk18C[ops].unk4 = 0x17;
        unk158.unk18C[ops].unk8 = 2;
        ops++;
        tex++;
        unk158.fn_80164454(ops);
        unk158.unk104 = tex;
    }
}

void Class_801049C8::fn_801050BC()
{
    if (unk100->unk0 == 0) {
        for (int i = 0; i < unk100->unk54; i++) {
            if (unk100->unk58[i].unk28 != Struct_801049C8_UV(0.0f, 0.0f)) {
                unk100->unk0 = 1;
                return;
            }
            if (unk100->unk58[i].unk8 != 0.0f) {
                unk100->unk0 = 1;
                return;
            }
        }
    }
}

void* Class_801049C8::fn_8010517C(void* m, const char* name)
{
    return fn_8013C9B0(m, 'surf', name);
}


#include "elem/unk_bittables.h"

// Unreferenced: a quad as two triangles' indices, at the end of the file's .data (after the
// tables, which come from the header above)
unsigned short lbl_802B0828[6] = {0, 1, 2, 2, 3, 0};
#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
