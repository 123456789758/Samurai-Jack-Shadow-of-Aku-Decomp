#line 2 "c:/ad/jack/src/elem/mud/particlething.cpp"
// A particle system in the world: a simulated object (it updates the system at its two intervals)
// and a renderable (in the cells its bounds touch). All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"  // its unused inline puts "NULL" right after "bad_alloc"
#include "elem/unk_80149CAC.h"
#include "elem/unk_80183234.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/unk_8011FDF4.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/bent/debug.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

Class_80183234 lbl_803C0108("no particles [on load]", 0, 0, 2, 0);  // main() sets it (-noparticles)

// A particle system
class Class_80130DB4 : public Class_8011FDF4 {
public:
    void fn_80130DB4();  // emits (the second interval)
    void fn_80130F34(Class_80039DD0& bounds);
    void fn_801322CC();  // updates (the first interval)
    void fn_80132380();

    Class_80192DE8* unk94;
};

struct Struct_803C020C_D8 {
    char unk0[0x60];
    void* unk60;  // the cell graph
};

struct Struct_803C020C {
    char unk0[0xD8];
    Struct_803C020C_D8* unkD8;
};

void fn_800FB7C0(void* cells, Class_80133938* r, const unsigned short* cell);  // adds it to a cell
void fn_800FB868(void* cells, Class_80133938* r, const unsigned short* cell);  // removes it

class Class_8011F1C0 : public Class_8014A6C8 {
public:
    Class_8011F1C0(Class_80130DB4* psys);
    virtual ~Class_8011F1C0();
    virtual void fn_801916B8();
    virtual Quat fn_8014A354() const;
    virtual int fn_801338CC();
    virtual float fn_801338D4();
    virtual void fn_801338EC(int what, const void* arg);
    virtual const Class_80039DD0* fn_v19();

    void fn_8011F664(float t);
    void fn_8011F76C(float t);
    void fn_8011F874(const Class_80107BB0_Vec4& cells);
    void fn_8011FCB8(float v);
    void fn_8011FCC0(float v);
    Class_80130DB4* fn_8011FCC8();
    const Class_80130DB4* fn_8011FCD0() const;
    void fn_8011FD20();
    void fn_8011FD4C(const Mat& m);  // moves it

    Class_80130DB4* unk128;  // the particle system
    float unk12C;            // time to the next update
    float unk130;            // time to the next emission
    float unk134;            // update interval
    float unk138;            // emission interval
    float unk13C;
    float unk140;            // the distance it's drawn up to
    int unk144;              // the frame it was last run
    Class_80107BB0_Vec4 unk148;  // its cells
    char unk154[0x4];
    Class_80039DD0 unk158;   // bounds
};

// Class_80191558::fn_80191498, inlined
static inline void fn_8011F1C0_inline(Class_80191558* t, int delay)
{
    Class_80192DE8* mgr = t->unk8;
    int frame = mgr->unk0 + delay;
    t->unkC = frame;
    if (delay == 0) {
        if (0 > mgr->unk8) {
            t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
        } else {
            t->fn_80191558_inline4(mgr->unk1C + t->unk10_b);
        }
    } else if ((unsigned long)delay < 64) {
        t->fn_80191558_inline4(mgr->unk31C + (frame & 63));
    } else {
        t->fn_80191558_inline4(&mgr->unk91C);
    }
}

extern Struct_803C020C* lbl_803C020C;

Class_8011F1C0::Class_8011F1C0(Class_80130DB4* psystem)
    : unk128(psystem), unk134(1.0f / 60.0f), unk138(1.0f / 15.0f), unk13C(0.0f), unk140(3.4028235e38f)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes larger; 23 of 119 instructions differ
    // (ours has 3 fewer), starting before the call to __14Class_80149CAC.
    fn_80191644(psystem->unk94);
    unk10_b = 10;
    Class_80133938::unk78_r = 4;
#line 59
    ELEM_ASSERT(psystem);
    unk12C = unk134;
    unk130 = unk138;
    unk144 = Class_80191558::unk8->unk0;
    float t = unk12C;
    if (unk130 < t) {
        t = unk130;
    }
    int delay = (int)(t * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    fn_8011F1C0_inline(this, delay);
}

Class_8011F1C0::~Class_8011F1C0()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 27 of 72 instructions differ
    // (ours has 1 more), starting before the call to Class_800FB764::fn_800FB868.
    void* cells = lbl_803C020C->unkD8->unk60;
    for (Struct_800FB90C* p = unk148.unk0; p != unk148.unk8; p++) {
        Struct_800FB90C c = *p;
        ((Class_800FB764*)cells)->fn_800FB868(this, &c);
    }
    if (unk128) {
        delete unk128;
    }
    unk148.unk8 = unk148.unk0;
}

void Class_8011F1C0::fn_801916B8()
{
    // NON-MATCHING: the original calls Class_801320B0::fn_80130DB4, Class_801320B0::fn_801322CC
    // where ours inlines it; ours calls Class_80130DB4::fn_80130DB4, Class_80130DB4::fn_801322CC
    // where the original inlines it; a float test the original has in the bso form (cror + bso;
    // unsolved, see CLAUDE.md); the original's stack frame is 0x8 bytes smaller; 47 of 107
    // instructions differ (ours has 2 fewer), starting before the call to
    // Class_801320B0::fn_801322CC.
    if (lbl_803C0108.fn_80183234_inline() != 0) {
        return;
    }
    int last = unk144;
    unk144 = Class_80191558::unk8->unk0;
    float dt = (float)(unk144 - last) * Class_80191558::unk8->unk18;
    unk12C -= dt;
    unk130 -= dt;
    if (unk12C <= 0.00001f) {
        unk12C = unk134;
        unk128->fn_801322CC();
    }
    if (unk130 <= 0.00001f) {
        unk130 = unk138;
        unk128->fn_80130DB4();
    }
    fn_8011FD20();
    float t = unk12C;
    if (t > unk130) {
        t = unk130;
    }
    int delay = (int)(t * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    fn_8011F1C0_inline(this, delay);
}

void Class_8011F1C0::fn_8011F664(float t)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    unk134 = t;
    if (unk12C > t) {
        unk12C = t;
    }
    unsigned int delay = (int)(unk134 * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Class_80191558::unk0 || (unsigned long)unkC > Class_80191558::unk8->unk0 + delay) {
        fn_8011F1C0_inline(this, delay);
    }
}

void Class_8011F1C0::fn_8011F76C(float t)
{
    // NON-MATCHING: 18 of 66 instructions differ (ours has 5 fewer).
    unk138 = t;
    if (unk130 > t) {
        unk130 = t;
    }
    unsigned int delay = (int)(unk138 * 60.0f);
    if (delay < 1) {
        delay = 1;
    }
    if (!Class_80191558::unk0 || (unsigned long)unkC > Class_80191558::unk8->unk0 + delay) {
        fn_8011F1C0_inline(this, delay);
    }
}

void Class_8011F1C0::fn_8011F874(const Class_80107BB0_Vec4& cells)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 58 instructions differ
    // (ours has 3 fewer), starting before the call to Class_800FB764::fn_800FB868.
    Struct_803C020C_D8* r = lbl_803C020C->unkD8;
    Struct_800FB90C* p;
    for (p = unk148.unk0; p != unk148.unk8; p++) {
        Struct_800FB90C c = *p;
        ((Class_800FB764*)r->unk60)->fn_800FB868(this, &c);
    }
    unk148 = cells;
    for (p = unk148.unk0; p != unk148.unk8; p++) {
        Struct_800FB90C c = *p;
        ((Class_800FB764*)r->unk60)->fn_800FB7C0(this, &c);
    }
}

int Class_8011F1C0::fn_801338CC()
{
    return 2;
}

float Class_8011F1C0::fn_801338D4()
{
    return unk13C;
}

void Class_8011F1C0::fn_8011FCB8(float v)
{
    unk13C = v;
}

void Class_8011F1C0::fn_8011FCC0(float v)
{
    unk140 = v;
}

Class_80130DB4* Class_8011F1C0::fn_8011FCC8()
{
    return unk128;
}

const Class_80130DB4* Class_8011F1C0::fn_8011FCD0() const
{
    return unk128;
}

const Class_80039DD0* Class_8011F1C0::fn_v19()
{
    return &unk158;
}

void Class_8011F1C0::fn_801338EC(int what, const void* arg)
{
    if (what == 4 && *(const float*)((const char*)arg + 8) <= unk140) {
        unk128->fn_80132380();
    }
}

void Class_8011F1C0::fn_8011FD20()
{
    unk128->fn_80130F34(unk158);
}

void Class_8011F1C0::fn_8011FD4C(const Mat& m)
{
    unk128->fn_8012039C(m);
    unk128->fn_80130F34(unk158);
}

Quat Class_8011F1C0::fn_8014A354() const
{
    return Quat(unk128->fn_801204C4());
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
