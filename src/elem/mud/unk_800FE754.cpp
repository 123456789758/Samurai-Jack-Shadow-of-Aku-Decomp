#line 2 "c:/ad/jack/src/elem/mud/unk_800FE754.cpp"
// A screen fader: a timer task that moves a color's alpha towards 0 (fade in) or 1 (fade out)
// over a number of seconds. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80182A08.h"

class Class_800FE7E4 {
public:
    virtual void fn_800FE884(float seconds, const Class_80182A08_Color& c) = 0;  // fade in
    virtual void fn_800FE978(float seconds, const Class_80182A08_Color& c) = 0;  // fade out
    virtual const Class_80182A08_Color& fn_800FEA84() = 0;
    virtual float fn_800FEA8C() = 0;
    virtual bool fn_800FEA6C() = 0;  // done
    virtual ~Class_800FE7E4() {}
};

class Class_800FE754 : public Class_800FE7E4, public Class_80191558 {
public:
    // NON-MATCHING: the original has no out-of-line copy of the constructor
    Class_800FE754(Class_80192DE8* mgr) : Class_80191558(mgr, 9), unk1C(0.0f), unk20(0.0f), unk24(0.0f, 0.0f, 0.0f, 0.0f) {}
    virtual ~Class_800FE754();
    virtual void fn_800FE884(float seconds, const Class_80182A08_Color& c);
    virtual void fn_800FE978(float seconds, const Class_80182A08_Color& c);
    virtual bool fn_800FEA6C();
    virtual const Class_80182A08_Color& fn_800FEA84();
    virtual float fn_800FEA8C();
    virtual void fn_801916B8();

    float unk1C;  // target alpha
    float unk20;  // per frame
    Class_80182A08_Color unk24;
    char unk34[0x10];
};

// Class_80191558::fn_80191498(0), inlined
static inline void fn_800FE754_inline(Class_80191558* t)
{
    Class_80192DE8* const mgr = t->unk8;
    t->unkC = mgr->unk0;
    if (mgr->unk8 < 0) {
        t->fn_80191558_inline4(mgr->unk31C + (t->unkC & 63));
    } else {
        t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
    }
}

// Class_80191558::fn_8019150C, inlined
static inline void fn_800FE754_inline2(Class_80191558* t)
{
    if (t->fn_80191558_inline()) {
        t->fn_801913F8();
    }
}

Class_800FE7E4* fn_800FE754(Class_80192DE8* mgr)
{
    return new Class_800FE754(mgr);
}

Class_800FE754::~Class_800FE754()
{
}


void Class_800FE754::fn_800FE884(float seconds, const Class_80182A08_Color& c)
{
    // NON-MATCHING: 34 of 61 instructions differ.
    unk1C = 0.0f;
    unk24 = c;
    fn_800FE754_inline2(this);
    if (seconds > 0.0f) {
        unk24.unkC = 1.0f;
        unk20 = (-1.0f / 60.0f) / seconds;
        fn_800FE754_inline(this);
    } else {
        unk24.unkC = 0.0f;
    }
}

void Class_800FE754::fn_800FE978(float seconds, const Class_80182A08_Color& c)
{
    // NON-MATCHING: 33 of 61 instructions differ.
    unk1C = 1.0f;
    unk24 = c;
    fn_800FE754_inline2(this);
    if (seconds > 0.0f) {
        unk24.unkC = 0.0f;
        unk20 = (1.0f / 60.0f) / seconds;
        fn_800FE754_inline(this);
    } else {
        unk24.unkC = 1.0f;
    }
}

bool Class_800FE754::fn_800FEA6C()
{
    return unk24.unkC == unk1C;
}

const Class_80182A08_Color& Class_800FE754::fn_800FEA84()
{
    return unk24;
}

static inline float fn_800FE754_inline3(float a, float b, float t)  // a + t * b
{
    return a + t * b;
}

float Class_800FE754::fn_800FEA8C()
{
    return fn_800FE754_inline3(0.0f, -100.0f, unk24.unkC);
}

void Class_800FE754::fn_801916B8()
{
    // NON-MATCHING: ours turns a branch into fsel; 14 of 54 instructions differ (ours has 3 fewer).
    float a = unk24.unkC + unk20;
    if (a > 0.0f) {
        unk24.unkC = (a < 1.0f ? a : 1.0f);
    } else {
        unk24.unkC = 0.0f;
    }
    if (unk24.unkC == unk1C) {
        fn_800FE754_inline2(this);
    } else {
        fn_80191558_inline7(this);
    }
}

#include "elem/unk_static88.h"
