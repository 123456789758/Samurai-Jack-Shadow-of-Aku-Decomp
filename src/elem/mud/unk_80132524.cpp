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

float fn_8015F838(const Struct_80132764_Light* l, const Vec& p);  // its intensity at p
int fn_8015FA64();  // the number of global lights
Struct_80132764_Light* fn_8015F9F8(int i);

struct Struct_803C0034 {
    int unk0;
    int unk4;  // stop
};
extern Struct_803C0034* lbl_803C0034;

// Whether the light reaches the renderable
static inline int fn_80132764_inline(const Struct_80132764_Light* l, int reflection)
{
    if (!l || !(l->unk2C & 1)) {
        return 0;
    }
    unsigned long f;
    if (reflection) {
        f = l->unk2C & 8;
    } else {
        f = l->unk2C & 4;
    }
    return f == 0;
}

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
    // NON-MATCHING: first draft
    fn_80132524_inline(this);
}

void Class_80133938::fn_80132764(Struct_80132764_Light* l)
{
    // NON-MATCHING: first draft
    if (fn_80132764_inline(l, fn_80133928())) {
        Struct_80132764_Light** p = std::find(unk50.unk0, unk50.unk8, l);
        if (p == unk50.unk8) {
            if (unk50.fn_80107BB0_inline4() < 5) {
                unk50.fn_80107BB0_inline2(l);
            } else {
                Vec c((unk7C_r.unk0.unk0 + unk7C_r.unkC.unk0) * 0.5f, (unk7C_r.unk0.unk4 + unk7C_r.unkC.unk4) * 0.5f,
                      (unk7C_r.unk0.unk8 + unk7C_r.unkC.unk8) * 0.5f);
                float d = fn_8015F838(l, c);
                float m = 3.4028235e38f;
                for (p = unk50.unk0; p != unk50.unk8; p++) {
                    if (fn_8015F838(*p, c) < m) {
                        m = fn_8015F838(*p, c);
                    }
                }
                if (m < d) {
                    *p = l;
                }
            }
        }
    }
}

void Class_80133938::fn_80132914(Struct_80132914_Zone** zones)
{
    // NON-MATCHING: first draft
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
    for (int i = 0; i < n; i++) {
        Struct_80132914_Zone* z = zones[i];
        for (Class_80139D7C** p = z->unk44.begin(); p != z->unk44.end(); p++) {
            Class_80139D7C* c = *p;
            if (c->unkAC.fn_8017E8C0(*fn_v19())) {
                if (lbl_803C0034->unk4) {
                    break;
                }
                if (c->unkA8 == 0) {
                    Class_80133938* o = c->unk1A4;
                    if (!o || (this != o && !o->fn_80133868(this))) {
                        fn_80133A0C(c);
                        c->unk1A8.push_back(this);
                    }
                }
            }
        }
    }
}

void Class_80133938::fn_80132D34(Class_80139D7C* c)
{
    // NON-MATCHING: first draft
    Class_80139D7C** p = std::find(unk8.unk0, unk8.unk8, c);
    if (p != unk8.unk8) {
        unk8.fn_80107BB0_inline3(p, p + 1);
        unk78_r |= 2;
    }
}

Class_80133938::Class_80133938() : unk0(-1), unk38(0), unk70(0), unk78_r(0x10001)
{
    // NON-MATCHING: first draft
    unk38 = 0;
}

void Class_80133938::fn_801339AC(Struct_80132764_Light* l)
{
    // NON-MATCHING: first draft
    Struct_80132764_Light** p = std::find(unk50.unk0, unk50.unk8, l);
    if (p != unk50.unk8 && p + 1 != unk50.unk8) {
        memmove(p + 1, p + 1, (char*)unk50.unk8 - (char*)(p + 1));
    }
}

void Class_80133938::fn_80133A0C(Class_80139D7C* c)
{
    // NON-MATCHING: first draft
    if (fn_80133930()) {
        Class_80139D7C** p = std::find(unk8.unk0, unk8.unk8, c);
        if (p == unk8.unk8 && unk8.fn_80107BB0_inline4() < 10) {
            unk8.fn_80107BB0_inline2(c);
            unk78_r |= 2;
        }
    }
}

void Class_80133938::fn_80133AB8(Struct_80132764_Light* l, const Vec& p, int first, int max, float* w)
{
    // NON-MATCHING: first draft
    for (int i = first; i < unk38; i++) {
        if (unk3C[i] == l) {
            return;
        }
    }
    float d = fn_8015F838(l, p);
    if (unk38 < max) {
        unk3C[unk38] = l;
        w[unk38] = d;
        unk38++;
    } else {
        int m = first;
        for (int i = first + 1; i < max; i++) {
            if (w[i] < w[m]) {
                m = i;
            }
        }
        if (w[m] < d) {
            w[m] = d;
            unk3C[m] = l;
        }
    }
}

void Class_80133938::fn_80132DD8(Struct_80132914_Zone** zones)
{
    // NON-MATCHING: first draft
    int n = fn_80133858(zones);
    if (n < 2) {
        n = 1;
    }
    int old = unk38;
    Struct_80132764_Light* prev[6];
    memmove(prev, unk3C, (char*)(unk3C + old) - (char*)unk3C);
    unk38 = 0;
    Class_80039DD0 box(unk7C_r);
    Vec c((box.unk0.unk0 + box.unkC.unk0) * 0.5f, (box.unk0.unk4 + box.unkC.unk4) * 0.5f,
          (box.unk0.unk8 + box.unkC.unk8) * 0.5f);
    int reflection = fn_80133928();
    float w[6];
    for (int i = 0; i < n; i++) {
        Struct_80132914_Zone* z = zones[i];
        int nl = z->unkB8.size();
        for (int j = 0; j < nl; j++) {
            Struct_80132764_Light* l = z->unkB8[j];
            if (fn_80132764_inline(l, reflection)) {
                Vec s(l->unk38);
                if (box.fn_80180914(s, l->unk44)) {
                    fn_80133AB8(l, c, 0, 4, w);
                }
            }
        }
    }
    for (int i = 0; i < fn_8015FA64(); i++) {
        Struct_80132764_Light* l = fn_8015F9F8(i);
        if (fn_80132764_inline(l, reflection)) {
            Vec s(l->unk38);
            if (box.fn_80180914(s, l->unk44)) {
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
    // NON-MATCHING: first draft (the original returns without writing the result)
}
