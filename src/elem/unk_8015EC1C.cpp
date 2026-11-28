#line 2 "c:/ad/jack/src/elem/unk_8015EC1C.cpp"
// Lights: ambient, point and directional ones with a color, an attenuation (constant, linear,
// quadratic or a mix, from a radius) and the radius they reach. Lights that use a hardware light
// get an id; ids are renumbered when one goes away. All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <algorithm>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"
#include "elem/unk_8015EC1C.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);


Class_8015EC1C::Class_8015EC1C()
    : unk0(0), unk4(1.0f, 1.0f, 1.0f, 1.0f), unk14(0.0f, 0.0f, 0.0f), unk20(1.0f, 0.0f, 0.0f), unk2C(0), unk30(0),
      unk34(0), unk38(0.0f, 0.0f, 0.0f, fn_80194800_inline6(3.4028235e38f))
{
}

std::vector<Class_8015EC1C*> lbl_8037EAC8;
std::vector<int> lbl_8037EAD8;  // the hardware lights' ids
int lbl_803C0310;  // number of lights

void fn_8015ECBC(float r, Class_8015EC1C* l)
{
    // NON-MATCHING: first draft
    if (r < 0.0f) {
        r = -r;
        l->unk2C |= 0x10;
    } else {
        l->unk2C &= ~0x10;
    }
    l->unk20 = Vec(0.0f, 0.0f, 0.0f);
    float d = 0.0f;
    if (!(r < 0.001f)) {
        switch (l->unk30) {
        case 0:
            l->unk20.unk0 = 1.0f;
            d = fn_80194800_inline6(3.4028235e38f);
            break;
        case 1:
            l->unk20.unk4 = 1.0f / (r * 0.01f);
            d = r * 0.01f * 3.0f;
            break;
        case 2:
            r = powf(r, 0.6666667f);
        case 3: {
            float x = r * 0.0001f;
            l->unk20.unk8 = 1.0f / x;
            d = fn_80194800_inline6(x) * 3.0f;
            break;
        }
        }
    }
    l->unk38.unkC = d;
    fn_8015F8DC(l, 0.0f < l->unk20.unk0 + l->unk20.unk4 + l->unk20.unk8);
    l->unk2C |= 0x20;
}

static inline int fn_8015EC1C_inline3(const Vec4& a, const Vec4& b)  // equal
{
    return a.unk0 == b.unk0 && a.unk4 == b.unk4 && a.unk8 == b.unk8 && a.unkC == b.unkC;
}

void fn_8015EE88(Class_8015EC1C* l, const Vec4& c)
{
    // NON-MATCHING: first draft
    if (fn_8015EC1C_inline3(c, Vec4(0.0f, 0.0f, 0.0f, 0.0f))) {
        l->unk2C &= ~1;
    }
    if (l->unk2C & 0x10) {
        l->unk4 = Vec4(-c.unk0, -c.unk4, -c.unk8, -c.unkC);
    } else {
        l->unk4 = c;
    }
}

Class_8015EC1C* fn_8015EF9C(int id, int hw)
{
    // NON-MATCHING: first draft
    if (hw) {
        id = lbl_8037EAC8.size() + 1;
        lbl_8037EAD8.push_back(id);
    }
    Class_8015EC1C* l = new Class_8015EC1C;
    if (l) {
        l->unk34 = id;
        if (hw) {
            l->unk2C |= 2;
        } else {
            l->unk2C &= ~2;
        }
        lbl_803C0310++;
        lbl_8037EAC8.push_back(l);
    }
    return l;
}

void fn_8015F2A8(Class_8015EC1C* l)
{
    // NON-MATCHING: first draft
    Class_8015EC1C** it = std::find(lbl_8037EAC8.begin(), lbl_8037EAC8.end(), l);
    if (it != lbl_8037EAC8.end()) {
        lbl_8037EAC8.erase(it);
        lbl_803C0310--;
        if (l->unk2C & 2) {
            int id = l->unk34;
            for (int* p = lbl_8037EAD8.begin(); p != lbl_8037EAD8.end(); p++) {
                if (*p == l->unk34) {
                    lbl_8037EAD8.erase(p);
                    break;
                }
            }
            for (int* p = lbl_8037EAD8.begin(); p != lbl_8037EAD8.end(); p++) {
                Class_8015EC1C* o = fn_8015F9A0(*p);
                if (o->unk34 >= id) {
                    o->unk34--;
                    (*p)--;
                }
            }
        }
    }
    delete l;
}

void fn_8015F7D0(Class_8015EC1C* l, const Quat& q)
{
    // NON-MATCHING: first draft
    if (l->unk0 == 2) {
        l->unk14 = q.fn_8018EF6C();
        l->unk2C |= 0x20;
    }
}

float fn_8015F838(Class_8015EC1C* l, const Vec& p)
{
    // NON-MATCHING: first draft
    const Vec4& c = l->unk38;
    float dx = c.unk0 - p.unk0;
    float dy = c.unk4 - p.unk4;
    float dz = c.unk8 - p.unk8;
    return fn_8015F8B4(fn_80194800_inline6(dx * dx + dy * dy + dz * dz), l);
}

float fn_8015F8B4(float d, Class_8015EC1C* l)
{
    return 1.0f / ((l->unk20.unk4 * d + l->unk20.unk0) + ((l->unk20.unk8 * d) * d));
}

void fn_8015F8DC(Class_8015EC1C* l, int on)
{
    if (on) {
        l->unk2C |= 1;
        return;
    }
    l->unk2C &= ~1;
}

void fn_8015F904(Class_8015EC1C* l, const Vec& p)
{
    // NON-MATCHING: first draft
    if (l->unk0 != 1) {
        return;
    }
    l->unk38.fn_80194800_inline9(p, l->unk38.unkC);
    l->unk14 = p;
    l->unk2C |= 0x20;
}

void fn_8015F960(Class_8015EC1C* l, const Vec& d)
{
    // NON-MATCHING: first draft
    if (l->unk0 != 2) {
        return;
    }
    l->unk14 = d;
    l->unk2C |= 0x20;
}

void fn_8015F998(Class_8015EC1C* l, int kind)
{
    l->unk30 = kind;
}

Class_8015EC1C* fn_8015F9A0(int id)
{
    for (unsigned long i = 0; i < (unsigned long)(lbl_8037EAC8.size()); i++) {
        if (lbl_8037EAC8[i]->unk34 == id) {
            return lbl_8037EAC8[i];
        }
    }
    return 0;
}

Class_8015EC1C* fn_8015F9F8(int i)  // the i-th hardware light
{
    return fn_8015F9A0(lbl_8037EAD8[i]);
}

int fn_8015FA5C()
{
    return lbl_803C0310;
}

int fn_8015FA64()
{
    return lbl_8037EAD8.size();
}
