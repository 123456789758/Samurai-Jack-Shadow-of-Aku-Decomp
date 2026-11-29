#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/unk_80132524.cpp"
// The renderables' base: the cells they are in and the lights that reach them. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/unk_80132524.h"
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);


struct Struct_803C0034 {
    int unk0;
    int unk4;  // stop
};
extern Struct_803C0034* lbl_803C0034;

// Takes the renderable out of all the shadows on it
static inline void fn_80132524_inline(Class_80133938* r)
{
    Class_80107BB0_Vec<Class_80139D7C*, 10> cells(r->unk8);
    r->unk8.fn_80107BB0_inline3(r->unk8.unk0, r->unk8.unk8);
    for (Class_80139D7C** p = cells.unk0; p != cells.unk8; p++) {
        Class_80139D7C* c = *p;
        std::vector<Class_80133938*>::iterator it = std::find(c->unk1A8.begin(), c->unk1A8.end(), r);
        if (it != c->unk1A8.end()) {
            r->fn_80132D34(c);
            c->unk1A8.erase(it);
        }
    }
}

Class_80133938::~Class_80133938()
{
    // NON-MATCHING: 19 of 144 instructions differ, starting before the call to memmove.
    fn_80132524_inline(this);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, b.unk8 + a.unk8);
}

static inline Vec operator*(float s, const Vec& v)
{
    return Vec(v.unk0 * s, v.unk4 * s, v.unk8 * s);
}

void Class_80133938::fn_80132764(Class_8015EC1C* l)
{
    // NON-MATCHING: 36 of 108 instructions differ (ours has 1 fewer), starting before the call to
    // find.
    if (!l || 0 == (l->unk2C & 1)) {
        return;
    }
    if (fn_80133928() ? l->unk2C & 8 : l->unk2C & 4) {
        return;
    }
    __typeof__(unk50)& v = unk50;
    Class_8015EC1C** p = std::find(v.unk0, v.unk8, l);
    if (p == v.unk8) {
        return;
    }
    unsigned long max = 5;
    if (v.fn_80107BB0_inline4() < max) {
        v.fn_80107BB0_inline6(l);
    } else {
        Vec c = 0.5f * (unk7C_r.unk0 + unk7C_r.unkC);
        float d = fn_8015F838(l, c);
        float m = 3.4028235e38f;
        for (p = v.unk0; p != v.unk8; p++) {
            if (fn_8015F838(*p, c) < m) {
                m = fn_8015F838(*p, c);
            }
        }
        if (m < d) {
            *p = l;
        }
    }
}

void Class_80133938::fn_80132914(Struct_80132914_Zone** zones)
{
    // NON-MATCHING: an if/else is laid out the other way round; 119 of 264 instructions differ
    // (ours has 5 fewer), starting before the call to memmove.
    if (fn_80133928()) {
        return;
    }
    int n = fn_80133858(zones);
    if (n < 2) {
        n = 1;
    }
    if (unk8.fn_80107BB0_inline4() != 0) {
        fn_80132524_inline(this);
    }
    if (!fn_80133930()) {
        return;
    }
    for (unsigned int i = 0; i < n; i++) {
        Struct_80132914_Zone* z = zones[i];
        for (Class_80139D7C** p = z->unk44.begin(); p != z->unk44.end(); p++) {
            Class_80139D7C* c = *p;
            if (c->unkAC.fn_8017E8C0(*fn_v19())) {
                if (lbl_803C0034->unk4) {
                    break;
                }
                if (c->unkA8 == 0) {
                    Class_80133938* o = c->unk1A4;
                    Class_80133938* self = this;
                    if (!o || (this != o && !o->fn_80133868(this))) {
                        self->fn_80133A0C(c);
                        c->unk1A8.push_back(self);
                    }
                }
            }
        }
    }
}

void Class_80133938::fn_80132D34(Class_80139D7C* c)
{
    Class_80107BB0_Vec<Class_80139D7C*, 10>& v = unk8;
    Class_80139D7C** p = std::find(v.unk0, v.unk8, c);
    if (p != v.unk8) {
        v.fn_80107BB0_inline3(p, p + 1);
        unk78_r |= 2;
    }
}

Class_80133938::Class_80133938() : unk0(-1), unk38(0), unk70(0), unk78_r(0x10001)
{
    unk38 = 0;
}

void Class_80133938::fn_801339AC(Class_8015EC1C* l)
{
    Class_80107BB0_Vec<Class_8015EC1C*, 6>& v = unk50;
    Class_8015EC1C** p = std::find(v.unk0, v.unk8, l);
    if (p != v.unk8) {
        v.fn_80107BB0_inline3(p + 1, p + 1);  // erases nothing (a bug in the original: the light stays)
    }
}

void Class_80133938::fn_80133A0C(Class_80139D7C* c)
{
    if (fn_80133930()) {
        __typeof__(unk8)& v = unk8;
        Class_80139D7C** p = std::find(v.unk0, v.unk8, c);
        // the bound is a variable: a literal `< 10` folds to `<= 9`, the original keeps
        // `cmplwi 10` + `bge`
        unsigned long max = 10;
        if (p == v.unk8 && v.fn_80107BB0_inline4() < max) {
            v.fn_80107BB0_inline6(c);
            unk78_r |= 2;
        }
    }
}

void Class_80133938::fn_80133AB8(Class_8015EC1C* l, const Vec& p, int first, int max, float* w)
{
    for (int i = first; i < unk38; i++) {
        if (unk3C[i] == l) {
            return;
        }
    }
    float d = fn_8015F838(l, p);
    if (unk38 >= max) {
        int m = first;
        for (int i = first + 1; i < max; i++) {
            if (w[i] < w[m]) {
                m = i;
            }
        }
        if (d > w[m]) {
            w[m] = d;
            unk3C[m] = l;
        }
    } else {
        unk3C[unk38] = l;
        w[unk38] = d;
        unk38++;
    }
}

void Class_80133938::fn_80132DD8(Struct_80132914_Zone** zones)
{
    // NON-MATCHING: 63 of 271 instructions differ (ours has 1 fewer), starting before the call to
    // fn_80180914.
    int n = fn_80133858(zones);
    if (n < 2) {
        n = 1;
    }
    int old = unk38;
    Class_8015EC1C* prev[6];
    std::copy(unk3C, unk3C + old, prev);
    unk38 = 0;
    Class_80039DD0 box(unk7C_r);
    Vec c = (box.unk0 + box.unkC) * 0.5f;
    int reflection = fn_80133928();
    float w[6];
    for (int i = 0; i < n; i++) {
        Struct_80132914_Zone* z = zones[i];
        int nl = z->unkB8.size();
        for (int j = 0; j < nl; j++) {
            Class_8015EC1C* l = z->unkB8[j];
            if (l && (l->unk2C & 1) != 0 && !(reflection ? l->unk2C & 8 : l->unk2C & 4)) {
                Vec4 s(l->unk38);
                if (box.fn_80180914(*(const Vec*)&s, s.unkC)) {
                    fn_80133AB8(l, c, 0, 4, w);
                }
            }
        }
    }
    for (int i = 0; i < fn_8015FA64(); i++) {
        Class_8015EC1C* l = fn_8015F9F8(i);
        if (l && (l->unk2C & 1) && !(reflection ? l->unk2C & 8 : l->unk2C & 4)) {
            Vec4 s(l->unk38);
            if (box.fn_80180914(*(const Vec*)&s, s.unkC)) {
                Vec q = box.fn_8017EE70(l->unk14);
                fn_80133AB8(l, q, 4, 5, w);
            }
        }
    }
    if (unk38 == old && std::equal(unk3C, unk3C + unk38, prev)) {
        return;
    }
    unk78_r |= 2;
}

Quat Class_80133938::fn_8014A354() const
{
    // The original returns without writing the result
}
