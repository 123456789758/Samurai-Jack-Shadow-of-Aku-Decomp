#line 2 "c:/ad/jack/src/elem/bent/unk_8018F7D0.cpp"
// Point sources with four intensities, an inner and an outer radius: the ones with a positive
// intensity are kept in a set, and the strongest contribution of each intensity at a point is
// gathered from them. All names are placeholders (see CLAUDE.md).
#include <new>
#include <set>

#include "elem/bent/unk_80194800.h"

static inline float fn_8018FD38_inline(float x)  // square root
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

static inline float fn_80190CE0_inline(float a, float b)  // max
{
    return a < b ? b : a;
}

class Class_80190C40 {
public:
    Class_80190C40();
    ~Class_80190C40();
    void fn_8018FAE4();  // adds it to the set or removes it
    void fn_80190C88(float a, float b);
    void fn_80190CB4(float c, float d);
    void fn_80190CE0(const Vec& pos, float inner, float outer);
    void fn_80190D34();

    float unk0;
    float unk4;
    float unk8;
    float unkC;
    Vec unk10;    // position
    float unk1C;  // inner radius (full intensity), negative: everywhere
    float unk20;  // outer radius
    int unk24;    // in the set
};

class Class_8018F84C {
public:
    Class_8018F84C() : unk10(0.0f), unk14(0.0f), unk18(0.0f), unk1C(0.0f), unk20(1), unk24(1) {}

    std::set<Class_80190C40*> unk0;
    float unk10;  // gathered intensities
    float unk14;
    float unk18;
    float unk1C;
    int unk20;
    int unk24;
};

static Class_8018F84C* fn_8018F84C()
{
    static Class_8018F84C lbl_803895B8;
    return &lbl_803895B8;
}

Class_80190C40::~Class_80190C40()
{
    if (unk24) {
        fn_8018F84C()->unk0.erase(this);
    }
}

void Class_80190C40::fn_8018FAE4()
{
    int on = 0;
    if (unk0 > 0.0f || unk4 > 0.0f || unk8 > 0.0f || unkC > 0.0f) {
        on = 1;
    }
    if (unk24 != on) {
        if (on) {
            fn_8018F84C()->unk0.insert(this);
        } else {
            fn_8018F84C()->unk0.erase(this);
        }
        unk24 = on;
    }
}

void fn_8018FD38(const Vec& pos)
{
    // NON-MATCHING: the original's maximum is a compare (cror/bso) that keeps the current value in
    // its register and moves the new one over it; every form of fn_80190CE0_inline tried gives a
    // plain bge, an fsel or the two-move form (`if (a >= b) return a; a = b; return a;` gives the
    // right branch in a test file but not here). The square root's registers differ too.
    Class_8018F84C* m = fn_8018F84C();
    m->unk1C = m->unk10 = m->unk14 = m->unk18 = 0.0f;
    if (m->unk20 == 0 && m->unk24 == 0) {
        return;
    }
    for (std::set<Class_80190C40*>::iterator it = m->unk0.begin(); it != m->unk0.end(); ++it) {
        if (0.0f <= (*it)->unk1C) {
            Vec& p = (*it)->unk10;
            float dx = pos.unk0 - p.unk0;
            float dy = pos.unk4 - p.unk4;
            const float dz = pos.unk8 - p.unk8;
            float d = fn_8018FD38_inline(dx * dx + dy * dy + dz * dz);
            if (d <= (*it)->unk1C) {
                m->unk10 = fn_80190CE0_inline(m->unk10, (*it)->unk0);
                m->unk14 = fn_80190CE0_inline(m->unk14, (*it)->unk4);
                m->unk18 = fn_80190CE0_inline(m->unk18, (*it)->unk8);
                m->unk1C = fn_80190CE0_inline(m->unk1C, (*it)->unkC);
            } else if (d < (*it)->unk20) {
                float t = (d - (*it)->unk20) / ((*it)->unk1C - (*it)->unk20);
                m->unk10 = fn_80190CE0_inline(m->unk10, t * (*it)->unk0);
                m->unk14 = fn_80190CE0_inline(m->unk14, (*it)->unk4 * t);
                m->unk18 = fn_80190CE0_inline(m->unk18, (*it)->unk8 * t);
                m->unk1C = fn_80190CE0_inline(m->unk1C, (*it)->unkC * t);
            }
        } else {
            m->unk10 = fn_80190CE0_inline(m->unk10, (*it)->unk0);
            m->unk14 = fn_80190CE0_inline(m->unk14, (*it)->unk4);
            m->unk18 = fn_80190CE0_inline(m->unk18, (*it)->unk8);
            m->unk1C = fn_80190CE0_inline(m->unk1C, (*it)->unkC);
        }
    }
}

Class_80190C40::Class_80190C40()
    : unk0(0.0f), unk4(0.0f), unk8(0.0f), unkC(0.0f), unk10(0.0f, 0.0f, 0.0f), unk1C(-1.0f), unk20(-1.0f), unk24(0)
{
}

void Class_80190C40::fn_80190C88(float a, float b)
{
    unk0 = a;
    unk4 = b;
    fn_8018FAE4();
}

void Class_80190C40::fn_80190CB4(float c, float d)
{
    unk8 = c;
    unkC = d;
    fn_8018FAE4();
}

void Class_80190C40::fn_80190CE0(const Vec& pos, float inner, float outer)
{
    // NON-MATCHING: the maximums (see fn_8018FD38)
    unk10 = pos;
    inner = fn_80190CE0_inline(inner, 0.0f);
    unk1C = inner;
    unk20 = fn_80190CE0_inline(inner, outer);
}

void Class_80190C40::fn_80190D34()
{
    unk1C = -1.0f;
}

void fn_80190D44(int a, int b)
{
    Class_8018F84C* m = fn_8018F84C();
    m->unk20 = a;
    m->unk24 = b;
}

void fn_80190D7C(float* a, float* b)
{
    Class_8018F84C* m = fn_8018F84C();
    if (a) {
        *a = m->unk20 ? m->unk10 : 0.0f;
    }
    if (b) {
        *b = m->unk20 ? m->unk14 : 0.0f;
    }
}

void fn_80190DFC(float* c, float* d)
{
    Class_8018F84C* m = fn_8018F84C();
    if (c) {
        *c = m->unk24 ? m->unk18 : 0.0f;
    }
    if (d) {
        *d = m->unk24 ? m->unk1C : 0.0f;
    }
}

#include "elem/unk_static88.h"
