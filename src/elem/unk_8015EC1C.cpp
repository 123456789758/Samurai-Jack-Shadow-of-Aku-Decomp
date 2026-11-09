#line 2 "c:/ad/jack/src/elem/unk_8015EC1C.cpp"
// Lights: ambient, point and directional ones with a color, an attenuation (constant, linear,
// quadratic or a mix, from a radius) and the radius they reach. Lights that use a hardware light
// get an id; ids are renumbered when one goes away. All names are placeholders (see CLAUDE.md).
#include <new>
#include <vector>
#include <algorithm>
#include <math.h>
#include "elem/bent/unk_80194800.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

Vec fn_8018EF6C();  // the view direction

class Class_8015EC1C {
public:
    Class_8015EC1C()
    {
        unk0 = 0;
        unk4 = 1.0f;
        unk10 = 1.0f;
        unk8 = 1.0f;
        unkC = 1.0f;
        unk14 = 0.0f;
        unk1C = 0.0f;
        unk18 = 0.0f;
        unk20 = 1.0f;
        unk28 = 0.0f;
        unk24 = 0.0f;
        unk34 = 0;
        unk2C = 0;
        unk30 = 0;
        unk38 = Vec(0.0f, 0.0f, 0.0f);
        unk44 = fn_80194800_inline6(3.4028235e38f);
    }

    int unk0;  // 0 ambient, 1 point, 2 directional
    float unk4;  // color
    float unk8;
    float unkC;
    float unk10;
    float unk14;  // position or direction
    float unk18;
    float unk1C;
    float unk20;  // attenuation: constant
    float unk24;  // linear
    float unk28;  // quadratic
    unsigned long unk2C;  // 1 on, 2 a hardware light, 0x10 negative, 0x20 changed
    int unk30;  // the attenuation's kind
    int unk34;  // id
    Vec unk38;  // position
    float unk44;  // the radius it reaches
};

std::vector<Class_8015EC1C*> lbl_8037EAC8;
std::vector<int> lbl_8037EAD8;  // the hardware lights' ids
int lbl_803C0310;  // number of lights

void fn_8015F8DC(Class_8015EC1C* l, int on);

void fn_8015ECBC(float r, Class_8015EC1C* l)
{
    // NON-MATCHING: first draft
    if (r >= 0.0f) {
        l->unk2C &= ~0x10;
    } else {
        r = -r;
        l->unk2C |= 0x10;
    }
    float d = 0.0f;
    l->unk20 = 0.0f;
    l->unk28 = 0.0f;
    l->unk24 = 0.0f;
    if (r >= 0.001f) {
        switch (l->unk30) {
        case 0:
            l->unk20 = 1.0f;
            d = fn_80194800_inline6(3.4028235e38f);
            break;
        case 1:
            l->unk24 = 1.0f / (r * 0.01f);
            d = r * 0.01f * 3.0f;
            break;
        case 2:
            r = powf(r, 0.6666667f);
        case 3: {
            float x = r * 0.0001f;
            l->unk28 = 1.0f / x;
            d = fn_80194800_inline6(x) * 3.0f;
            break;
        }
        }
    }
    l->unk44 = d;
    fn_8015F8DC(l, 0.0f < l->unk20 + l->unk24 + l->unk28);
    l->unk2C |= 0x20;
}

void fn_8015EE88(Class_8015EC1C* l, const Vec4& c)
{
    // NON-MATCHING: first draft
    bool off = false;
    if (c.unk0 == 0.0f && c.unk4 == 0.0f && c.unk8 == 0.0f) {
        off = c.unkC == 0.0f;
    }
    if (off) {
        l->unk2C &= ~1;
    }
    if (!(l->unk2C & 0x10)) {
        l->unk4 = c.unk0;
        l->unk8 = c.unk4;
        l->unkC = c.unk8;
        l->unk10 = c.unkC;
    } else {
        l->unk4 = -c.unk0;
        l->unk8 = -c.unk4;
        l->unkC = -c.unk8;
        l->unk10 = -c.unkC;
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
        if (!hw) {
            l->unk2C &= ~2;
        } else {
            l->unk2C |= 2;
        }
        lbl_803C0310++;
        lbl_8037EAC8.push_back(l);
    }
    return l;
}

Class_8015EC1C* fn_8015F9A0(int id);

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
                if (id <= o->unk34) {
                    o->unk34--;
                    (*p)--;
                }
            }
        }
    }
    delete l;
}

void fn_8015F7D0(Class_8015EC1C* l)
{
    // NON-MATCHING: first draft
    if (l->unk0 == 2) {
        Vec d = fn_8018EF6C();
        l->unk14 = d.unk0;
        l->unk1C = d.unk8;
        l->unk18 = d.unk4;
        l->unk2C |= 0x20;
    }
}

float fn_8015F8B4(float d, Class_8015EC1C* l);

float fn_8015F838(Class_8015EC1C* l, const Vec& p)
{
    // NON-MATCHING: first draft
    float dy = l->unk38.unk4 - p.unk4;
    float dx = l->unk38.unk0 - p.unk0;
    float dz = l->unk38.unk8 - p.unk8;
    return fn_8015F8B4(fn_80194800_inline6(dz * dz + dx * dx + dy * dy), l);
}

float fn_8015F8B4(float d, Class_8015EC1C* l)
{
    // NON-MATCHING: first draft
    return 1.0f / (l->unk28 * d * d + (l->unk24 * d + l->unk20));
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
    l->unk38 = p;
    l->unk14 = p.unk0;
    l->unk1C = p.unk8;
    l->unk18 = p.unk4;
    l->unk2C |= 0x20;
}

void fn_8015F960(Class_8015EC1C* l, const Vec& d)
{
    // NON-MATCHING: first draft
    if (l->unk0 != 2) {
        return;
    }
    l->unk14 = d.unk0;
    l->unk1C = d.unk8;
    l->unk18 = d.unk4;
    l->unk2C |= 0x20;
}

void fn_8015F998(Class_8015EC1C* l, int kind)
{
    l->unk30 = kind;
}

Class_8015EC1C* fn_8015F9A0(int id)
{
    // NON-MATCHING: first draft
    unsigned long n = lbl_8037EAC8.size();
    for (unsigned long i = 0; i < n; i++) {
        if (lbl_8037EAC8[i]->unk34 == id) {
            return lbl_8037EAC8[i];
        }
    }
    return 0;
}

Class_8015EC1C* fn_8015F9F8(int i)
{
    // NON-MATCHING: first draft
    unsigned long n = lbl_8037EAC8.size();
    for (unsigned long j = 0; j < n; j++) {
        if (lbl_8037EAC8[j]->unk34 == lbl_8037EAD8[i]) {
            return lbl_8037EAC8[j];
        }
    }
    return 0;
}

int fn_8015FA5C()
{
    return lbl_803C0310;
}

int fn_8015FA64()
{
    return lbl_8037EAD8.size();
}
