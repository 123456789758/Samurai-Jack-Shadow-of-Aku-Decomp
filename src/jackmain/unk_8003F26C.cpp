#line 2 "c:/ad/jack/src/jackmain/unk_8003F26C.cpp"
// The enemies' AI controller (Class_80044144) and its basic behaviour tasks: waiting, turning,
// walking, running and flying to a point, following paths, shooting, guarding, patrolling,
// snipers, the zombies' paths and the rescue and menu behaviours, with the factories and the
// default message handler registered by name. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/unk_8008D2AC.h"
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/unk_80149624.h"
#include "elem/unk_nodealloc.h"
#include "elem/unk_atof.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/mud/unk_801053E8.h"
#include "elem/mud/configtable.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/twig/restype.h"
#include "jackmain/vecops.h"
#include "jackmain/unk_8006EC50.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "jackmain/unk_8000E4D0.h"
#include "jackmain/unk_80078F5C.h"
#include "jackmain/unk_800DFF98.h"
#include "jackmain/unk_8008F984.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
int fn_801941FC(int lo, int hi);             // random in [lo, hi)
unsigned long fn_801941C0(unsigned long n);  // random in [0, n)
Struct_800FB90C fn_8014A850(Class_80149CAC* o);  // its cell
inline void* fn_8000E418(const char* name, Class_8013EA5C* a);  // a 'node' resource
int fn_8001DB2C(float r, Class_800683D4* c, const char* bone, int a);  // jackmain/aicombat.cpp
void fn_801953FC(Mat& m, float s);  // scale (elem/bent/unk_80194800.cpp)
int fn_800D435C(Struct_800683D4_Params* p);  // its damage (jackmain/species.cpp)
extern Mat lbl_8038AE7C;  // the identity
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
extern "C" void PSMTX44Identity(float m[4][4]);

// Where a character was placed
class Class_8003FBAC_Home {
public:
    int unk0;
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // its position
};

// An attachment point (elem/mud/unk_80107F98.cpp)
class Class_801089B0 {
public:
    Vec fn_801084EC(const char* bone);  // a bone's position
};

// A character's gun (jackmain/unk_800E8328.cpp)
struct Struct_800E8328_Params {
    char unk0[0x30];
    float unk30;  // the projectiles' speed
    char unk34[0x14];
    int unk48;    // frames between shots
};

class Class_800E8328 : public Class_80191558 {
public:
    virtual void fn_v03();
    virtual void fn_v04();
    virtual void fn_v05();  // fires

    void fn_800E88F0();  // winds up

    Struct_800E8328_Params* unk18;
    char unk1C[0x8];
    Class_801089B0* unk24;
    char unk28[0x8];
    Vec unk30;  // the projectile's velocity
    int unk3C;  // lobbed
    int unk40;
};

// A pickup's description (jackmain/pignodes.cpp)
struct Struct_8009DE14 {
    Struct_8009DE14();
    ~Struct_8009DE14();

    int unk0;
    int unk4;
    int unk8;
    const char* unkC;  // its kind
    char unk10[0x4];
    void* unk14;  // its cell
    char unk18[0x4];
    Vec unk1C;
    Quat unk28;
};

const char* fn_8009B7AC(const char* name);  // a pickup kind's name, if there is one (jackmain/pickup.cpp)
class Class_8009B8BC {
public:
    Class_8009B8BC(const Struct_8009DE14& d, int* made);

    char unk0[0xC8];
};

extern Class_80090868 lbl_802CAC84;

int fn_80046F14(Class_800683D4* c, const Vec& p);

// The default message handler: blocking, hits and shoves
void fn_8003F26C(Class_80044144* ai, const int* msg)
{
    Class_800683D4* c = ai->unk28;
    switch (msg[0]) {
    case 0x1D:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(1);
        }
        break;
    case 0x1E:
        if (c->unk134->unk1B8) {
            c->fn_8006B858(0);
        }
        break;
    case 3: {
        const Struct_80006514_Msg* hit = (const Struct_80006514_Msg*)msg;
        if (c->unk1B8 == 0) {
            c->fn_8006B58C((int)c->fn_800685B8((float)hit->unk18, hit->unk1C));
            c->fn_8006B444(hit->unk14);
        } else {
            c->fn_8006B444(hit->unk14 * 0.25f);
        }
        fn_8004A328(ai, 0);
        break;
    }
    case 0x28:
        c->fn_8006B444(*(const float*)&msg[2]);
        fn_8004A290(ai, (Class_800683D4*)msg[3]);
        break;
    }
}

// Turns from a rotation towards a direction, at most rate degrees per second; says whether it
// got there
static inline float fn_8003F3B0_inline(float x, float lo, float hi)  // clamp
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

Quat fn_8003F3B0(float rate, const Quat& from, const Vec& dir, int* done)
{
    // NON-MATCHING: the original isn't inlinable (it sits among the large functions and its callers
    // call it); this one is deferred and inlined into every later caller.
    Quat q = from;
    float want = fn_800FCC50(dir);
    float step = rate * (lbl_803C020C->scheduler->unk18 * 0.017453292f);
    float cur = fn_800FCC7C(q);
    float d = fn_80194800_inline7(want - cur, -3.1415927f, 3.1415927f);
    *done = fabsf(d) <= step;
    return fn_800FC630(cur + fn_8003F3B0_inline(d, -step, step), 0.0f, 0.0f);
}

// The same, turning and pitching
Quat fn_8003F4E4(float rate, const Quat& from, const Vec& dir, int* done)
{
    // NON-MATCHING: register allocation: the original copies the pitch difference into a
    // register of its own (`fmr f11, f1`) before the clamps and swaps the saved registers of
    // the result slot and `done`
    float step = rate * (lbl_803C020C->scheduler->unk18 * 0.017453292f);
    float h = fn_800FCC50(dir);
    float ch = fn_800FCC7C(from);
    float dh = fn_80194800_inline7(h - ch, -3.1415927f, 3.1415927f);
    float p = fn_800FCCB4(dir);
    float cp = fn_800FCD0C(from);
    float dp = fn_80194800_inline7(p - cp, -3.1415927f, 3.1415927f);
    *done = fabsf(dh) <= step && fabsf(dp) <= step;
    float th = fn_8003F3B0_inline(dh, -step, step);
    float tp = fn_8003F3B0_inline(dp, -step, step);
    return fn_800FC630(ch + th, cp + tp, 0.0f);
}

// Turns from a rotation towards a heading
Quat fn_800475E0(float heading, float rate, const Quat& from, int* done)
{
    float step = rate * (lbl_803C020C->scheduler->unk18 * 0.017453292f);
    float cur = fn_800FCC7C(from);
    float d = fn_80194800_inline7(heading - cur, -3.1415927f, 3.1415927f);
    *done = fabsf(d) <= step;
    float t = -step;
    if (d > -step) {
        if (d < step) {
            t = d;
        } else {
            t = step;
        }
    }
    return fn_800FC630(cur + t, 0.0f, 0.0f);
}

// Sweeps a character from one point to another
int fn_800476E4(Class_800683D4* c, float r, const Vec& from, const Vec& to, Struct_80149624_Hit* hit,
                unsigned long mask)
{
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, from, to, 0.0f, r, r, mask, hit);
}

// Sweeps a sphere from one point to another
int fn_80047740(const Vec& from, float r, const Vec& to, Struct_80149624_Hit* hit)
{
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, 0, from, to, 0.0f, r, r, 0x2010, hit);
}

int fn_80047790()
{
    return 1;
}

// Waits until the character stands on something
class Class_80047824 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void Class_80044144::fn_800477C8()
{
    Class_80047824* t = new Class_80047824;
    fn_8004E558(t);
}

int Class_80047824::fn_801849B8()
{
    Class_80044144* ai = unkC;
    ai->fn_80005318(ai->unk28->fn_8014A354());
    if (!(ai->fn_80006208() || ai->unk7C)) {
        return 3;
    }
    return 1;
}

// Plays an animation (once the character stands on something, unless told not to wait)
class Class_8003F694 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;
};

int Class_8003F694::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk18 == 0) {
        ai->fn_800477C8();
    }
    Class_800683D4* c = unkC->unk28;
    if (c->unk134->unk254[unk14] != 0) {
        c->fn_8006AEFC(unk14, 2);
    } else {
        c->fn_8006AEFC(ai->fn_80005A98(1, 0), 2);
    }
    return 1;
}

void Class_80044144::fn_800478DC(int anim)
{
    Class_8003F694* t = new Class_8003F694;
    t->unk14 = anim;
    t->unk18 = 0;
    fn_8004E558(t);
}

void Class_80044144::fn_80047944()
{
    Class_8003F694* t = new Class_8003F694;
    t->unk14 = fn_80005A98(1, 0);
    t->unk18 = 0;
    fn_8004E558(t);
}

void Class_80044144::fn_800479B8()
{
    Class_8003F694* t = new Class_8003F694;
    t->unk14 = fn_80005A98(1, 0);
    t->unk18 = 0;
    fn_8004E558(t);
}

void Class_80044144::fn_80047A2C(int now)
{
    Class_8003F694* t = new Class_8003F694;
    t->unk14 = fn_80005A98(1, 0);
    t->unk18 = now;
    fn_8004E558(t);
}

// Waits to be rescued: idles until the level variable "rescuenode" says so
class Class_8003F754 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;    // the idle animation
    float unk1C;  // the value that means it
    Class_801053E8 unk20;
};

int Class_8003F754::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk14 == 0) {
        ai->unk28->fn_8006AEFC(unk18, 2);
        ai->fn_800477C8();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->fn_80047CFC(fn_801941FC(0, 10), 0);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->fn_80047CFC(fn_801941FC(0, 60), 0);
        unk14++;
        return 0;
    }
    if (unk14 == 3 && unk20.fn_80105530() == unk1C) {
        unkC->unk28->fn_8006AEFC(ai->fn_80005A98(0xA5, 0), 2);
        return 1;
    }
    return 3;
}

void fn_80047AD4(Class_80044144* ai, const char* arg)
{
    Class_8003F754* t = new Class_8003F754;
    t->unk14 = 0;
    t->unk18 = ai->fn_80005A98(1, 0);
    t->unk1C = atof(arg);
    t->unk20.fn_80105488("rescuenode", 0.0f);
    ai->fn_8004E558(t);
}

// Waits some seconds (and tells the node "WaitSecondMission" when started, if asked)
class Class_80047C58 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();

    float unk14;
    int unk18;
};

void Class_80047C58::fn_80184D14()
{
    if (unk18) {
        fn_80184F74(unk4, (int)"WaitSecondMission");
    }
}

void Class_80044144::fn_80047BE4(float secs, int tell)
{
    Class_80047C58* t = new Class_80047C58;
    t->unk14 = secs;
    t->unk18 = tell;
    fn_8004E558(t);
}

int Class_80047C58::fn_801849B8()
{
    if (unk14 > 0.0f) {
        unk14 -= unkC->Class_80191558::unk8->unk18;
        return 3;
    }
    return 1;
}

// Waits some frames (and tells the node "WaitMission" when started, if asked)
class Class_80047D68 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();

    int unk14;
    int unk18;
};

void Class_80047D68::fn_80184D14()
{
    if (unk18) {
        fn_80184F74(unk4, (int)"WaitMission");
    }
}

void Class_80044144::fn_80047CFC(int frames, int tell)
{
    Class_80047D68* t = new Class_80047D68;
    t->unk14 = frames;
    t->unk18 = tell;
    fn_8004E558(t);
}

int Class_80047D68::fn_801849B8()
{
    if (unk14 >= 1) {
        unk14--;
        return 3;
    }
    return 1;
}

// Waits a random number of frames
class Class_80047E34 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

void Class_80044144::fn_80047DC0(int lo, int hi)
{
    Class_80047E34* t = new Class_80047E34;
    t->unk14 = fn_801941FC(lo, hi);
    fn_8004E558(t);
}

int Class_80047E34::fn_801849B8()
{
    if (unk14 >= 1) {
        unk14--;
        return 3;
    }
    return 1;
}

// Waits while the player is near, then as long as the player would need to come back
class Class_8003F868 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;
};

int Class_8003F868::fn_801849B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 7 of 76 instructions differ (ours has 1 fewer), starting before the call to
    // __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(ai->unk28->unk7C, p->unk7C);
    if (d <= unk14) {
        return 1;
    }
    float t = d / (p->unk134->unk118 + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    t *= 60.0f;
    ai->fn_80047CFC((int)t, 0);
    return 0;
}

void Class_80044144::fn_80047E8C(float r)
{
    Class_8003F868* t = new Class_8003F868;
    t->unk14 = r;
    fn_8004E558(t);
}

// The same, from a point
class Class_8003F998 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;
    float unk20;
};

int Class_8003F998::fn_801849B8()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x7e8` where
    // ours has `bge fn_801849B8__14Class_8003F998+0xb8` near the call to __builtin_new.
    Class_800683D4* p = fn_8000E4D0_inline();
    float d = fn_vecops_inline3(unk14, p->unk7C);
    if (d <= unk20) {
        return 1;
    }
    float t = d / (p->unk134->unk118 + 10.0f);
    if (t < 0.1f) {
        t = 0.1f;
    }
    Class_80044144* ai = unkC;
    t *= 60.0f;
    ai->fn_80047CFC((int)t, 0);
    return 0;
}

void Class_80044144::fn_80047F28(float r, const Vec& p)
{
    Class_8003F998* t = new Class_8003F998;
    t->unk14 = p;
    t->unk20 = r;
    fn_8004E558(t);
}

// Waits a second at a time while the player is near
class Class_8003FAC4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;
};

int Class_8003FAC4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    float d = fn_vecops_inline3(ai->unk28->unk7C, fn_8000E4D0_inline()->unk7C);
    if (d > unk14) {
        return 1;
    }
    ai->fn_80047CFC(60, 0);
    return 0;
}

void Class_80044144::fn_80047FE4(float r)
{
    Class_8003FAC4* t = new Class_8003FAC4;
    t->unk14 = r;
    fn_8004E558(t);
}

// Walks back home
class Class_8003FBAC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_8003FBAC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0: {
        c->fn_8006AEFC(0x28, 2);
        Class_8003FBAC_Home* h = (Class_8003FBAC_Home*)c->unk17C.unk0;
        if (!h) {
            return 1;
        }
        Vec p = h->fn_v01(0);
        ai->fn_800494D0(c->unk134->unk110, 0.5f, p, 0);
        unk14++;
        return 0;
    }
    case 1:
        c->fn_8006AEFC(2, 2);
        return 1;
    }
    return 3;
}

void Class_80044144::fn_80048080()
{
    Class_8003FBAC* t = new Class_8003FBAC;
    t->unk14 = 0;
    fn_8004E558(t);
}

// Shoots at the player with one of its guns, if it has a clear shot
class Class_8003FC88 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // the animation
    int unk1C;  // which gun
};

int Class_8003FC88::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 51 of 183 instructions differ
    // (ours has 2 fewer), starting before the call to Class_80044144::fn_80049644.
    int gun = 0;
    Class_800683D4* c = unkC->unk28;
    if (unk14 == 0) {
        unkC->fn_80049644(Vec(fn_8000E4D0_inline()->unk7C));
        unk14 = 1;
        return 3;
    }
    if (unk14 == 1) {
        switch (unk1C) {
        case 1:
            unk14 = 3;
            break;
        case 3:
            gun = 1;
            if (c->unk26C[1].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 4:
            gun = 2;
            if (c->unk26C[2].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 5:
            gun = 3;
            if (c->unk26C[3].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 6:
            gun = 4;
            if (c->unk26C[4].get()) {
                unk14 = 2;
            } else {
                unk14 = 3;
            }
            break;
        case 2:
        default:
            unk14 = unkC->unk28->unk26C[0].get() ? 2 : 3;
            break;
        }
    }
    if (unk14 == 2) {
        Struct_80149624_Hit hit;
        Vec from = c->unk26C[gun]->unk24->fn_801084EC("m_muzzle");
        Vec to = fn_8000E4D0_inline()->unk7C;
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, from, to, 0.0f, 0.01f, 0.01f, 0x10, &hit) &&
            hit.unk3C == fn_8000E4D0_inline()) {
            if (fn_8001DB2C(100.0f, c, "m_gun", 0)) {
                unkC->fn_80049944(fn_8000E4D0_inline(), unk18, 4, gun, 0, 0);
            }
            c->unk1B8 = 0;
            unk14 = 4;
            return 0;
        }
        return 1;
    }
    if (unk14 == 3) {
        unkC->fn_80048DE0(unk18, 4);
        c->unk1B8 = 0;
        unk14 = 4;
        return 3;
    }
    if (unk14 == 4) {
        unkC->fn_80049D84();
        unk14++;
        return 0;
    }
    return 1;
}

void Class_80044144::fn_80048110(int anim, int gun)
{
    Class_8003FC88* t = new Class_8003FC88;
    t->unk14 = 0;
    t->unk18 = anim;
    t->unk1C = gun;
    fn_8004E558(t);
}

// Shoots now and then: waits, plays an animation, shoots, waits again
class Class_8003FF64 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;
    int unk1C;
};

int Class_8003FF64::fn_801849B8()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 1:
        ai->fn_80048110(0x7B, 0);
        unk14++;
        return 0;
    case 2:
        ai->fn_800478DC(unk1C);
        unk14++;
        return 0;
    case 3:
        ai->fn_80047CFC(fn_801941FC(60, 180), 0);
        unk14 = 0;
        return 0;
    }
    return 3;
}

void Class_80044144::fn_800481B0(float r, int anim)
{
    Class_8003FF64* t = new Class_8003FF64;
    t->unk14 = 0;
    t->unk18 = r;
    t->unk1C = anim;
    fn_8004E558(t);
}

// Guards a spot: shoots at the player when near, and chases a bit
class Class_800400F4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;
    float unk1C;
};

int Class_800400F4::fn_801849B8()
{
    // NON-MATCHING: the original calls Class_801844C4::fn_801847B0 where ours inlines it; 9 of 281
    // instructions differ (ours has 1 fewer), starting before the call to
    // Class_801844C4::fn_801847B0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    float d;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 3;
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 0);
        unk14++;
        return 2;
    case 2:
        ai->fn_80047CFC(fn_801941FC(0, 12), 0);
        unk14++;
        return 0;
    case 3:
        ai->fn_801847B0();
        d = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
        if (d <= unk18) {
            unk14 = 5;
            break;
        }
        if (d > unk18) {
            unk14++;
        }
        break;
    case 4:
        ai->fn_800481B0(unk1C, 0x91);
        unk14++;
        return 2;
    case 5:
        unk14 = 6;
    case 6:
        if (c->unk18C == 0x7B) {
            return 3;
        }
        unk14++;
        break;
    case 7:
        d = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
        if (d <= unk18) {
            unk14 = 8;
            break;
        }
        if (d > unk18) {
            unk14 = 6;
        }
        break;
    case 8:
        ai->fn_801847B0();
        ai->fn_800483F8(2.0f, 0x28, 1);
        unk14++;
        return 2;
    case 9:
        d = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
        if (d < 2.0f) {
            unk14++;
            ai->fn_801847B0();
        } else if (d > unk18) {
            unk14 = 0;
            ai->fn_801847B0();
        }
        break;
    case 10:
        ai->fn_80048110(ai->fn_80005A98(0x84, 0), 1);
        unk14++;
        return 3;
    case 11:
        ai->fn_80049D84();
        unk14 = 0;
        return 0;
    }
    return 3;
}

void Class_80044144::fn_80048258(float near, float far)
{
    Class_800400F4* t = new Class_800400F4;
    t->unk14 = 0;
    t->unk18 = near;
    t->unk1C = far;
    fn_8004E558(t);
}

// A sniper: waits for the player, then takes aim (jackmain/unk_8005AC14.cpp)
class Class_80040558 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;
};

int Class_80040558::fn_801849B8()
{
    Class_80044144* ai = unkC;
    switch (unk14) {
    case 0:
        ai->fn_80047944();
        unk14++;
        return 0;
    case 1:
        ai->fn_80060B00(unk18);
        unk14++;
        return 2;
    case 2:
        ai->fn_80047FE4(unk18);
        unk14++;
        return 0;
    case 3:
        ai->fn_801847B0();
        unk14 = 0;
        return 3;
    }
    return 3;
}

void fn_80048308(Class_80044144* ai, const char* arg)
{
    Class_80040558* t = new Class_80040558;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 10.0f;
    }
    ai->fn_8004E558(t);
}

// Runs (or walks) towards the player, turning, for some frames or until near
class Class_80040688 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;
    int unk18;  // 1 towards the player, -1 away
    int unk1C;  // frames left, if any
    float unk20;
    float unk24;
    int unk28;  // the animation
};

int Class_80040688::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 133 of 353 instructions
    // differ (ours has 10 fewer), starting before the call to Class_800683D4::fn_8006AEFC.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_8003FBAC_Home* h = (Class_8003FBAC_Home*)c->unk17C.unk0;
    if (!h) {
        return 1;
    }
    const Vec& cp = c->unk7C;
    if (fn_vecops_inline3(cp, h->fn_v01(0)) > c->unk220) {
        Class_800683D4* p = fn_8000E4D0_inline();
        const Vec& pp = p->unk7C;
        if (fn_vecops_inline3(pp, ((Class_8003FBAC_Home*)c->unk17C.unk0)->fn_v01(0)) > c->unk220) {
            c->fn_8006AEFC(2, 2);
            unk14 = 0;
            return 3;
        }
    }
    if (unk14 == 0) {
        c->fn_8006AEFC(unk28, 2);
        unk14++;
    }
    if (unk14 == 1) {
        Class_800683D4* me = unkC->unk28;
        Vec d = fn_8000E4D0_inline()->unk7C - me->unk7C;
        if (fn_80194800_inline6(d.fn_80194800_inline2()) > unk20) {
            if (c->unk18C == 0x28) {
                fn_vecops_inline2(d, unkC->unk28->unk134->unk110);
                c->unk138->fn_800F4E98(c->unk134->unk114);
            } else {
                fn_vecops_inline2(d, unkC->unk28->unk134->unk118);
                c->unk138->fn_800F4E98(c->unk134->unk11C);
            }
            if (0.0f < unk24) {
                fn_vecops_inline2(d, unk24);
            }
            d *= (float)unk18;
            int done;
            const Quat& q = unkC->fn_80044144_inline(unkC->unk28->fn_8014A354(), d, &done);
            Vec v = c->fn_8014A8DC(Vec(0.0f, 1.0f, 0.0f)) - c->unk7C;
            fn_vecops_inline2(v, c->unk134->unk118);
            ai->Class_8006BB78::unk0 = v;
            ai->fn_80006310(q, v, 1, 0);
        }
        if (0 < unk1C && --unk1C < 1) {
            return 1;
        }
    }
    return 3;
}

void Class_80040688::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk28, 2);
}

void Class_80044144::fn_800483F8(float near, int anim, int dir)
{
    Class_80040688* t = new Class_80040688;
    t->unk14 = 0;
    t->unk1C = 0;
    t->unk18 = dir;
    t->unk28 = anim;
    t->unk20 = near;
    t->unk24 = 0.0f;
    fn_8004E558(t);
}

void Class_80044144::fn_80048488(int frames, int anim, float near, int dir, float speed)
{
    Class_80040688* t = new Class_80040688;
    t->unk14 = 0;
    t->unk1C = frames;
    t->unk18 = dir;
    t->unk28 = anim;
    t->unk20 = near;
    t->unk24 = speed;
    fn_8004E558(t);
}

// Fights in melee: chases the player, attacks when in reach
class Class_80040C0C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // how it moves
    int unk1C;
};

int Class_80040C0C::fn_801849B8()
{
    // NON-MATCHING: ours calls Class_80044144::fn_8004E558 where the original inlines it; the
    // original's stack frame is 0x18 bytes smaller; 81 of 211 instructions differ (ours has 2
    // more), starting before the call to __builtin_new.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    float reach = c->unk134->unk12C;
    if (unk14 == 0) {
        int anim = unk18;
        if (anim == 0x28 && fn_vecops_inline3(c->unk7C, fn_8000E4D0_inline()->unk7C) > 10.0f) {
            ai->fn_80048488(0, 0x2A, 2.0f, 1, 0.0f);
        } else {
            ai->fn_80048488(0, anim, 2.0f, 1, 0.0f);
        }
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->fn_80047E8C(reach);
    } else if (unk14 == 2) {
        ai->fn_801847B0();
        ai->fn_80048110(ai->fn_80005A98(0x84, 0), 1);
    } else if (unk14 == 3) {
        ai->fn_800478DC(0x91);
    } else if (unk14 == 4) {
        unk14 = 5;
        return 0;
    } else if (unk14 == 5) {
        if (!(fn_vecops_inline3(c->unk7C, fn_8000E4D0_inline()->unk7C) > reach)) {
            unk14 = 2;
        } else {
            unk14 = 0;
        }
        return 3;
    } else {
        return 1;
    }
    unk14++;
    return 3;
}

void Class_80044144::fn_80048550(int anim, int a)
{
    Class_80040C0C* t = new Class_80040C0C;
    t->unk14 = 0;
    t->unk18 = anim;
    t->unk1C = a;
    fn_8004E558(t);
}

// Chases the player while far, then attacks
class Class_80040F50 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_80040F50::fn_801849B8()
{
    Class_80044144* ai = unkC;
    static Class_80040688* run = new Class_80040688;
    if (unk14 == 0) {
        run->unk14 = 0;
        run->unk18 = 1;
        ai->fn_8004E558(run);
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->fn_80047E8C(20.0f);
        if (fn_vecops_inline3(unkC->unk28->unk7C, fn_8000E4D0_inline()->unk7C) > 10.0f) {
            run->unk18 = 1;
            unk14++;
        } else {
            run->unk18 = -1;
        }
        return 3;
    } else if (unk14 == 2) {
        ai->fn_80184894();
        ai->fn_80048110(0x86, 0);
        unk14 = 1;
        return 0;
    }
    return 1;
}

void Class_80044144::fn_800485F0()
{
    Class_80040F50* t = new Class_80040F50;
    t->unk14 = 0;
    fn_8004E558(t);
}

// Circles the player, flying (or bobbing) around a point next to it
class Class_80041150 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // radius
    int unk18;    // bobs up and down
    int unk1C;    // turns left
    float unk20;  // angle, in degrees
    int unk24;
    int unk28;    // follows the player as it moves
};

static inline void fn_80041150_inline(float& v, float lo, float hi)  // clamps in place
{
    v = v > lo ? (v < hi ? v : hi) : lo;
}

int Class_80041150::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Vec off(cosf(unk20 * 0.017453292f), sinf(unk20 * 0.017453292f), 0.0f);
    off = off * unk14;
    unk20 += (unk1C != 0 ? c->unk134->unk120 : -c->unk134->unk120) * lbl_803C020C->scheduler->unk18;
    if (unk18) {
        off[2] += 2.0f * sinf(unk20 * 0.017453292f);
    }
    if (unk20 >= 360.0f) {
        unk20 = 0.0f;
    } else if (unk20 < 0.0f) {
        unk20 = 360.0f;
    }
    fn_80041150_inline(off[2], 0.0f, 2.0f);
    if (unk28 == 0) {
        Vec to = fn_8000E4D0_inline()->unk7C;
        to = to + off;
        ai->fn_8004A098(c->unk134->unk110, 1.0f, to, 0);
    } else {
        ai->fn_8004878C(c->unk134->unk110, 0.5f, off);
    }
    return 3;
}

void Class_80044144::fn_80048680(float r, int bob, int fly)
{
    Class_80041150* t = new Class_80041150;
    t->unk24 = 0;
    t->unk14 = r;
    t->unk18 = bob;
    t->unk1C = fn_801941C0(2) == 1;
    t->unk20 = fn_801941FC(0, 360);
    t->unk28 = fly;
    unk28->fn_8006AEFC(0x28, 2);
    fn_8004E558(t);
}

// Flies to a point next to the player, keeping above the ground under it
class Class_8004139C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;    // where, from the player
    float unk20;  // speed
    float unk24;  // near enough, squared
    float unk28;  // the distance left, squared
};

int Class_8004139C::fn_801849B8()
{
    // NON-MATCHING: 80 of 210 instructions differ, starting before the call to fn_80149624.
    Class_800683D4* c = unkC->unk28;
    Struct_800683D4_Params* params = c->unk134;
    Vec p = fn_8000E4D0_inline()->unk7C;
    Vec t = unk14;
    t += p;
    int anim = fn_8000E4D0_inline()->unk18C;
    if ((unsigned int)(anim - 0x58) <= 8 || (unsigned int)(anim - 0x47) <= 5) {
        Struct_80149624_Hit hit;
        if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, 0, Vec(p.unk0, p.unk4, p.unk8 - 1.75), Vec(p.unk0, p.unk4, p.unk8 - 10.0), 0.0f, 2.5f, 2.5f, 0x10, &hit)) {
            t.unk8 = hit.unk0.unk8 + unk14.unk8 + 0.5f;
        }
    }
    Vec d = t - c->unk7C;
    float l = d.fn_80194800_inline2();
    if (!(l > unk28 || (unk28 = l, !(l > unk24)))) {
        float v = fn_80194800_inline6(fn_8000E4D0_inline()->fn_8014A37C().fn_80194800_inline2());
        fn_vecops_inline2(d, (unk20 + v) * lbl_803C020C->scheduler->unk18);
        int done;
        Quat cur = c->fn_8014A354();
        Quat q = fn_8003F4E4(params->unk120, cur, d, &done);
        c->fn_800683D4(lbl_803C020C->scheduler->unk18, c->unk7C + d, q);
        return 3;
    }
    return 1;
}

void Class_80044144::fn_8004878C(float speed, float near, const Vec& off)
{
    Class_8004139C* t = new Class_8004139C;
    t->unk14 = off;
    t->unk20 = speed;
    t->unk24 = near;
    t->unk28 = (off - Vec(unk28->unk7C)).fn_80194800_inline2();
    fn_8004E558(t);
}

// Fades the character in and out, between two values
class Class_80048948 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // rate, per second
    int unk18;
    float unk1C;  // the most
    float unk20;  // the least
};

void Class_80044144::fn_800488B8(float rate, float hi, float lo)
{
    Class_80048948* t = new Class_80048948;
    t->unk18 = 0;
    t->unk14 = rate;
    t->unk1C = hi;
    t->unk20 = lo;
    fn_8004E558(t);
}

int Class_80048948::fn_801849B8()
{
    float rate = unk14;
    Class_800683D4* c = unkC->unk28;
    float a = c->unk224 + rate / 60.0f;
    if (a > unk1C) {
        unk14 = -rate;
        a = unk1C;
    } else {
        if (a < unk20) {
            unk14 = -rate;
            a = unk20;
        }
    }
    c->unk224 = a;
    return 3;
}

// Fades the character in, up to a value
class Class_80048A58 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // rate, per second
    int unk18;
    float unk1C;
};

void Class_80044144::fn_800489D8(float rate, float to)
{
    Class_80048A58* t = new Class_80048A58;
    t->unk18 = 0;
    t->unk14 = rate;
    t->unk1C = to;
    fn_8004E558(t);
}

int Class_80048A58::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    float a = c->unk224 + unk14 / 60.0f;
    if (a > unk1C) {
        c->unk224 = unk1C;
        return 1;
    }
    c->unk224 = a;
    return 3;
}

// Fades the character out, down to a value
class Class_80048B4C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;  // rate, per second
    int unk18;
    float unk1C;
};

void Class_80044144::fn_80048ACC(float rate, float to)
{
    Class_80048B4C* t = new Class_80048B4C;
    t->unk18 = 0;
    t->unk14 = rate;
    t->unk1C = to;
    fn_8004E558(t);
}

int Class_80048B4C::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    float a = c->unk224 - unk14 / 60.0f;
    if (a < unk1C) {
        c->unk224 = unk1C;
        return 1;
    }
    c->unk224 = a;
    return 3;
}

// A bite message (type 0x23)
struct Struct_800418D8_Msg {
    Struct_800418D8_Msg(Class_800683D4* from, int damage)
    {
        unk0 = 0x23;
        unk4 = from;
        unk8 = damage;
    }

    int unk0;
    Class_800683D4* unk4;
    int unk8;
};

// Pounces through the player to the other side, biting it on the way
class Class_800418D8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    Vec unk18;    // where it lands
    float unk24;  // its scale
};

int Class_800418D8::fn_801849B8()
{
    // NON-MATCHING: 41 of 229 instructions differ (ours has 1 more), starting before the call to
    // Class_800683D4::fn_8006AEFC.
    Class_800683D4* c = unkC->unk28;
    Struct_800683D4_Params* params = c->unk134;
    switch (unk14) {
    case 0:
        c->fn_8006AEFC(0x2A, 2);
        unk14++;
        return 3;
    case 1: {
        Class_800683D4* p = fn_8000E4D0_inline();
        float left = fn_vecops_inline3(c->unk7C, unk18);
        float dp = fn_vecops_inline3(p->unk7C, c->unk7C);
        if (left > 1.65) {
            Vec d = unk18 - c->unk7C;
            fn_vecops_inline2(d, params->unk118 * unkC->fn_80191558_inline5()->unk18);
            int done;
            Quat q = fn_8003F4E4(params->unk120, c->fn_8014A354(), d, &done);
            c->fn_800683D4(c->fn_80191558_inline5()->unk18, c->unk7C + d, q);
        } else {
            return 1;
        }
        if (dp <= fn_8000E4D0_inline()->fn_8014A3BC() + c->fn_8014A3BC() + 0.3f) {
            c->unk224 = 0.0f;
            c->fn_8006AD64(0.0f);
            int anim = fn_8000E4D0_inline()->unk18C;
            if (anim != 0x57 && anim != 0x63 && fn_8000E4D0_inline()->unk1B8 == 0) {
                fn_8000E4D0_inline()->fn_8014A464(&Struct_800418D8_Msg(c, fn_800D435C(c->unk134)));
                c->fn_800683D4(c->fn_80191558_inline5()->unk18, unk18, c->fn_8014A354());
                c->fn_8006AD64(unk24);
                c->unk224 = 1.0f;
            }
        }
    }
    }
    return 3;
}

void Class_80044144::fn_800416E4(int jitter)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 47 of 125 instructions differ
    // (ours has 4 fewer), starting before the call to __builtin_new.
    Class_800418D8* t = new Class_800418D8;
    Vec d = unk28->unk7C - fn_8000E4D0_inline()->unk7C;
    if (jitter) {
        d.unk0 += fn_801941FC(-20, 20) / 6.0f;
        d.unk4 += fn_801941FC(-20, 20) / 6.0f;
        d.unk8 += fn_801941FC(0, 30) / 12.0f;
    }
    t->unk18 = fn_8000E4D0_inline()->unk7C - d;
    t->unk14 = 0;
    t->unk24 = unk28->unk144;
    fn_8004E558(t);
}

// "guard": idles, and fights the player when it comes near
class Class_80041C68 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    float unk18;  // how near
};

int Class_80041C68::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk14 == 0) {
        ai->fn_80047944();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->fn_80048550(0x28, 0x86);
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->fn_80047FE4(unk18 + 5.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->fn_801847B0();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

void fn_80048BF0(Class_80044144* ai, const char* arg)
{
    Class_80041C68* t = new Class_80041C68;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 20.0f;
    }
    ai->fn_8004E558(t);
}

// "sniperflee": idles, and runs from the player when it comes near
class Class_80041E28 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_80041E28::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk14 == 0) {
        ai->fn_80047944();
        unk14++;
        return 0;
    } else if (unk14 == 1) {
        ai->fn_80047E8C(20.0f);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->fn_800485F0();
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->fn_80047FE4(25.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->fn_801847B0();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

void fn_80048CB0(Class_80044144* ai, const char* arg)
{
    Class_80041E28* t = new Class_80041E28;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// "patrol": follows a path, and fights the player when it comes near
class Class_80041FD4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    Class_800ECCE8* unk18;  // the path
};

int Class_80041FD4::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk14 == 0) {
        ai->fn_800492B0(unk18);
        unk14++;
        return 2;
    } else if (unk14 == 1) {
        ai->fn_80047E8C(20.0f);
        unk14++;
        return 0;
    } else if (unk14 == 2) {
        ai->fn_80184894();
        ai->fn_80048550(0x28, 0x86);
        unk14++;
        return 2;
    } else if (unk14 == 3) {
        ai->fn_80047FE4(25.0f);
        unk14 = 4;
        return 0;
    } else if (unk14 == 4) {
        ai->fn_801847B0();
        unk14 = 0;
        return 0;
    } else {
        return 3;
    }
}

void fn_80048D40(Class_80044144* ai, const char* arg)
{
    Class_80041FD4* t = new Class_80041FD4;
    t->unk14 = 0;
    t->unk18 = fn_800ECCE8(arg);
    ai->fn_8004E558(t);
}

// Whether the character's fist went through the player this frame
int fn_80042154(Class_80044144* ai)
{
    // NON-MATCHING: an if/else is laid out the other way round; 72 of 161 instructions differ (ours
    // has 15 fewer), starting before the call to Class_800F0F28::fn_800F4F54.
    Struct_80149624_Hit hit;
    Class_800683D4* c = ai->unk28;
    Class_800F0F28* a = c->unk138;
    int anim = c->unk190;
    float t = a->fn_800F4F54() - 0.016666668f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    Vec was = a->fn_800F0F28(t, "m_fist", anim);
    Vec now = a->fn_800F0F28(a->fn_800F4F54(), "m_fist", anim);
    Mat m;
    c->fn_8006ADEC(m);
    Vec to;
    Vec from;
    fn_80195C18(m, now, to);
    fn_80195C18(m, was, from);
    if (from.unk8 != 0.0f) {
        if (!(from == to) &&
            fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, from, to, 0.0f, 0.2f, 0.2f, 0x10, &hit)) {
            Class_800683D4* p = fn_8000E4D0_inline();
            if (fn_vecops_inline3(p->unk7C, to) < p->fn_8014A3BC() ||
                hit.unk3C->fn_8014A2D8() == (int)fn_8000E4D0_inline()) {
                return 1;
            }
        }
    }
    return 0;
}

// Punches the player, if nothing is in the way
class Class_800423D8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // the animation's mode
    int unk1C;  // the animation
};

int Class_800423D8::fn_801849B8()
{
    if (fn_8000E4D0_inline()->unk1B8) {
        unk14 = 2;
    }
    Struct_80149624_Hit hit;
    Class_800683D4* c = unkC->unk28;
    if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C, fn_8000E4D0_inline()->unk7C, 0.0f, 0.15f, 0.15f, 0x10, &hit) &&
        hit.unk3C != fn_8000E4D0_inline()) {
        unk14 = 2;
    }
    if (unk14 == 0) {
        unkC->unk28->fn_8006AEFC(unk1C, unk18);
        unk14 = 1;
    }
    if (unk14 == 1) {
        if (fn_80042154(unkC)) {
            Class_800683D4* me = unkC->unk28;
            int damage = fn_800D435C(me->unk134);
            fn_8000E4D0_inline()->fn_8014A464(&Struct_80006514_Msg(me, me->fn_8014A2F0(), 0.0f, damage, -1, 0));
            unk14++;
            return 3;
        }
        if (unkC->unk28->unk138->fn_800F4FBC() < 1.0f || (unk18 & 2)) {
            return 3;
        }
    }
    return 1;
}

void Class_80044144::fn_80048DE0(int anim, int mode)
{
    Class_800423D8* t = new Class_800423D8;
    t->unk14 = 0;
    t->unk1C = anim;
    t->unk18 = mode;
    fn_8004E558(t);
}

// "spore": waits for the player, then blows gas at it until told to stop
class Class_800425EC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;
    float unk18;  // how near
};

int Class_800425EC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_800477C8();
        unk14++;
        return 0;
    case 1:
        c->fn_8006AEFC(2, 2);
        ai->fn_80047E8C(unk18);
        unk14++;
        return 0;
    case 2:
        c->fn_8006AEFC(0x7B, 4);
        unk14++;
        return 0;
    case 3: {
        int frame = c->unk134->unk1F8[0];
        if (!(frame && c->unk138->fn_800F4F54() * 60.0f < (float)frame)) {
            unk14++;
            char name[256];
            sprintf(name, "characters/%s/fx/fx_gas_new", (const char*)c->unk134);
            Vec at = c->unk26C[0]->unk24->fn_801084EC("m_muzzle");
            Class_8006F59C::fn_8006F780(name, (const Struct_8006F56C*)&at, c, 0, lbl_8038AE7C, 10.0f, 0.1f, 1.0f, 1.0f)->fn_8006EC50();
            return 3;
        }
        return 3;
    }
    case 4:
        if (ai->fn_800063C4()) {
            ai->fn_80047CFC(60, 0);
            unk14 = 1;
            return 0;
        }
        return 3;
    case 5:
        ai->fn_801847B0();
        return 1;
    default:
        return 3;
    }
    unk14++;
    return 0;
}

void Class_800425EC::fn_80184D18()
{
    if (unkC->unk28->unk23C) {
        unk14 = 5;
    }
}

void fn_80048EA0(Class_80044144* ai, const char* arg)
{
    Class_800425EC* t = new Class_800425EC;
    t->unk14 = 0;
    if (strlen(arg) != 0) {
        t->unk18 = atof(arg);
    } else {
        t->unk18 = 10.0f;
    }
    ai->unk28->unk23C = 0;
    ai->fn_8004E558(t);
}

// "slavedriver": cracks the whip, and fights the player when it comes near
class Class_8004284C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;
    int unk1C;
};

int Class_8004284C::fn_801849B8()
{
    Class_80044144* ai = unkC;
    switch (unk1C) {
    case 0:
        ai->fn_800478DC(0x86);
        unk1C = 1;
        return 0;
    case 1:
        ai->fn_80047E8C(20.0f);
        unk1C++;
        return 0;
    case 2:
        ai->fn_80048550(0x28, 0x86);
        return 0;
    }
    return 3;
}

void fn_80048F6C(Class_80044144* ai, const char* arg)
{
    Class_8004284C* t = new Class_8004284C;
    t->unk14 = 1;
    t->unk1C = 0;
    ai->fn_8004E558(t);
}

// "zombie": shambles along the path (left, center or right) nearest the player, until the level
// variable "zombienode" says to stop
class Class_8004299C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;               // the point it goes to
    Class_800ECCE8* unk1C;   // left
    Class_800ECCE8* unk20;   // right
    Class_800ECCE8* unk24;   // center
    Class_800ECCE8* unk28;   // the nearest one
    Class_800ECCE8* unk2C;   // the one it is on
    Class_801053E8 unk30;
};

int Class_8004299C::fn_801849B8()
{
    // NON-MATCHING: the original calls fn_8003F3B0 (cases 5 and 9), which our draft inlines (see
    // its note); the rest follows the original's slots: `a`, `b` and the `Quat` are function-scope
    // variables assigned in the cases, and the loop's constants are hoisted above it
    Class_80044144* ai = unkC;
    int done = 0;
    Vec d = ai->unk28->unk7C;
    Vec b;
    Vec a;
    Quat q;
    for (;;) {
        switch (unk14) {
        case 0:
            unkC->unk28->fn_8006AEFC(0x2A, 2);
            unk14 = 2;
            break;
        case 2:
            a = unk2C->fn_v01(unk18).unk0;
            b = unk28->fn_v01(unk18).unk0;
            b.unk4 = (b.unk4 + a.unk4) * 0.5f;
            b.unk0 -= 7.0f;
            unkC->fn_800494D0(10.0f, 1.0f, b, 0);
            unk14 = 7;
            unk2C = unk28;
            return 0;
        case 3:
            unkC->fn_800494D0(10.0f, 2.0f, unk28->fn_v01(unk18).unk0, 1);
            unk14++;
            return 0;
        case 4:
            unkC->unk28->fn_8006AEFC(2, 2);
            unk14++;
            break;
        case 5: {
            Class_800683D4* c = unkC->unk28;
            d = fn_8000E4D0_inline()->unk7C - c->unk7C;
            d[2] = 0.0f;
            q = fn_8003F3B0(1000.0f, unkC->unk28->fn_8014A354(), d, &done);
            ai->fn_80005318(q);
            unk14++;
            if (unk30.fn_80105530() != 0.0f) {
                unk14 = 8;
            }
            return 3;
        }
        case 6:
        case 7: {
            float l = fn_vecops_inline3(unk1C->fn_v01(9).unk0, fn_8000E4D0_inline()->unk7C);
            float m = fn_vecops_inline3(unk24->fn_v01(9).unk0, fn_8000E4D0_inline()->unk7C);
            float r = fn_vecops_inline3(unk20->fn_v01(9).unk0, fn_8000E4D0_inline()->unk7C);
            unk28 = unk24;
            if (l < m) {
                unk28 = unk1C;
            }
            if (r < l && r < m) {
                unk28 = unk20;
            }
            if (unk14 == 7) {
                unk14 = 3;
                unk2C = unk28;
                return 3;
            }
            unk14 = 5;
            if (unk2C != unk28) {
                unk14 = 0;
            }
            return 3;
        }
        case 8:
            ai->fn_80047CFC(fn_801941FC(0, 60), 0);
            unk14 = 9;
            return 0;
        case 9: {
            d.unk0 = fn_801941FC(-10, 10);
            d.unk4 = fn_801941FC(-10, 10);
            d[2] = 0.0f;
            q = fn_8003F3B0(10000.0f, unkC->unk28->fn_8014A354(), d, &done);
            ai->fn_80005318(q);
            unkC->unk28->fn_8006AEFC(ai->fn_80005A98(0xA5, 0), 2);
            return 1;
        }
        }
    }
}

void fn_80049004(Class_80044144* ai, const char* arg)
{
    Class_8004299C* t = new Class_8004299C;
    t->unk14 = 0;
    t->unk1C = fn_800ECCE8("zombiepathleft");
    t->unk24 = fn_800ECCE8("zombiepathcenter");
    t->unk20 = fn_800ECCE8("zombiepathright");
    t->unk2C = t->unk28 = t->unk24;
    t->unk18 = atoi(arg);
    t->unk30.fn_80105488("zombienode", 0.0f);
    ai->fn_8004E558(t);
}

// "snipereject": idles; when the player comes near, gives up its honor coins and goes away
class Class_80043040 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_80043040::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        ai->fn_800478DC(2);
        unk14 = 1;
        return 0;
    case 1:
        ai->fn_80047E8C(20.0f);
        unk14 = 3;
        return 0;
    case 3: {
        Struct_8009DE14 drop;
        drop.unkC = fn_8009B7AC("honor_coin");
        drop.unk0 = (int)c->unk17C.unk0;
        drop.unk4 = c->unk184;
        drop.unk1C = c->fn_8014A2F0();
        drop.unk28 = c->fn_8014A354();
        drop.unk14 = c->unk78;
        Class_800FBE84 cfg("controlSettings");
        int per = cfg.fn_800FBE84_inline("coinHonor", 2);
        int n = c->unk134->unk214;
        int need = (int)ceilf((fn_8000E4D0_inline()->fn_8006B7F0() - fn_8000E4D0_inline()->unk230) / (float)per);
        if (need < n) {
            n = need;
        }
        for (int i = 0; i < n; i++) {
            new Class_8009B8BC(drop, 0);
        }
        c->fn_v22(0);
        return 1;
    }
    }
    return 3;
}

void fn_80049104(Class_80044144* ai, const char* arg)
{
    Class_80043040* t = new Class_80043040;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// Plays effects on the character for some frames, or until it is gone
class Class_80043560 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    const char* unk18;  // the first effect's bone
    const char* unk1C;  // the second effect's bone
    Class_800FE1A0 unk20;
    Class_800FE1A0 unk2C;
    int unk38;
    int unk3C;  // frames left
    int unk40;  // the character's health when it started
};

int Class_80043560::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    Mat m;
    char unused[0x60];  // the original's frame has 0x60 bytes of locals after m that no instruction uses
    c->fn_8006ADEC(m);
    if (unk14 == 0) {
        if (unk1C) {
            unk2C.fn_800FE4EC(unk1C);
        }
        if (unk18) {
            unk20.fn_800FE4EC(unk18);
        }
    }
    if (--unk3C < 0 || (c->unk88 & 4)) {
        unk14 = 2;
    }
    if (unk14 == 2) {
        unk20.fn_800FE3B8(0);
        unk2C.fn_800FE3B8(0);
        return 1;
    }
    return 3;
}

void Class_80044144::fn_800432F8(Class_800683D4* c, const char* fx, const char* fx2, const char* bone,
                                 const char* bone2, int a, int frames)
{
    // NON-MATCHING: r29 and r30 swapped between the second effect and the cell list's end
    Class_80043560* t = new Class_80043560;
    t->unk14 = 0;
    Mat m;
    Mat* pm = &m;
    PSMTX44Identity(pm->unk0);
    t->unk18 = bone;
    t->unk1C = bone2;
    if (fx) {
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        t->unk20.fn_800FE2E8(fx, &cells, 4, static_cast<Class_800FDA70*>(c), pm, -1);
    }
    if (fx2) {
        Class_800FE1A0& e = t->unk2C;
        Class_80107BB0_Vec4 cells(fn_8014A850(c));
        e.fn_800FE2E8(fx2, &cells, 4, static_cast<Class_800FDA70*>(c), &m, -1);
    }
    t->unk38 = a;
    t->unk3C = frames;
    t->unk40 = c->unk22C;
    fn_8004E558(t);
}

// "menu_idle": idles, and now and then plays a fidget
class Class_80043624 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // frames between fidgets, at least
};

int Class_80043624::fn_801849B8()
{
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        unk14 = 1;
    case 1:
        ai->fn_80047A2C(1);
        unk14++;
        return 3;
    case 2:
        ai->fn_80047CFC(fn_801941FC(unk18, unk18 * 2), 0);
        unk14++;
        return 0;
    case 3:
        c->fn_8006AEFC(ai->fn_80005A98(0xC, 0), 4);
        unk14++;
    case 4:
        if (c->unk138->fn_800F4FBC() == 1.0f) {
            unk14 = 1;
        }
        return 3;
    }
    return 3;
}

void fn_800491F0(Class_80044144* ai, const char* arg)
{
    Class_80043624* t = new Class_80043624;
    if (strlen(arg) != 0) {
        t->unk18 = atoi(arg);
    } else {
        t->unk18 = 300;
    }
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// "follow": "<path> [glued]": walks a path round and round, shooting now and then if it has a gun
void fn_800437A0(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 37 of 80 instructions differ,
    // starting before the call to fn_80191BC0.
    Class_800ECCE8* path;
    Class_8008D2AC<0x104> name(arg);
    char* sp = strchr(name.unk0, ' ');
    Class_8008D2AC<0x104> rest(sp);
    Class_8008D2AC<0x104> opt;
    if (strlen(rest.unk0) != 0) {
        fn_80191BC0(opt.unk0, rest.unk0 + 1, 0x104);
    }
    (*(name.unk0 + strlen(name.unk0) - strlen(rest.unk0))) = 0;
    if (strlen(name.unk0) != 0) {
        path = fn_800ECCE8(name.unk0);
    }
    int glued = 0;
    if (strlen(opt.unk0) != 0) {
        glued = strcmp(opt.unk0, "glued") == 0;
    }
    if (path) {
        if (ai->unk28->unk26C[0].get() != 0) {
            ai->fn_800495A4(path, glued);
        } else {
            ai->fn_800492B0(path);
        }
    }
}

// Walks a path round and round
class Class_800438E0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the point it goes to
    Class_800ECCE8* unk18;
};

int Class_800438E0::fn_801849B8()
{
    for (;;) {
        switch (unk10) {
        case 0:
            unkC->unk28->fn_8006AEFC(0x28, 2);
            unk10 = 1;
            continue;
        case 1: {
            Class_80044144* ai = unkC;
            Struct_8009F438 p = unk18->fn_v01(unk14);
            ai->fn_800494D0(unkC->unk28->unk134->unk110, 1.0f, p.unk0, 0);
            unk10 = 2;
            return 0;
        }
        case 2: {
            int n = unk18->fn_v00();
            unk10 = 1;
            unk14 = (unk14 + 1) % n;
            continue;
        }
        default:
            continue;
        }
    }
}

void Class_80044144::fn_800492B0(Class_800ECCE8* path)
{
    if (path) {
        Class_800438E0* t = new Class_800438E0;
        t->unk14 = 0;
        t->unk18 = path;
        fn_8004E558(t);
    }
}

// "fly": flies a path round and round
class Class_800439EC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the point it goes to
    int unk18;
    Class_800ECCE8* unk1C;
};

int Class_800439EC::fn_801849B8()
{
    for (;;) {
        switch (unk18) {
        case 0:
            unkC->unk28->fn_8006AEFC(0x28, 2);
            unk18 = 1;
            continue;
        case 1: {
            Class_80044144* ai = unkC;
            Struct_8009F438 p = unk1C->fn_v01(unk14);
            ai->fn_80049FC4(unkC->unk28->unk134->unk110, 1.0f, p.unk0, 0);
            unk18 = 2;
            return 0;
        }
        case 2: {
            int n = unk1C->fn_v00();
            unk18 = 1;
            unk14 = (unk14 + 1) % n;
            continue;
        }
        default:
            continue;
        }
    }
}

void fn_8004934C(Class_80044144* ai, const char* arg)
{
    Class_800439EC* t = new Class_800439EC;
    t->unk18 = 0;
    t->unk1C = fn_800ECCE8(arg);
    if (t->unk1C) {
        ai->fn_8004E558(t);
    }
}

// Walks a path once
class Class_80043AF8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the point it goes to
    Class_800ECCE8* unk18;
};

int Class_80043AF8::fn_801849B8()
{
    for (;;) {
        switch (unk10) {
        case 0:
            unkC->unk28->fn_8006AEFC(0x28, 2);
            unk10 = 1;
            break;
        case 1: {
            Class_80044144* ai = unkC;
            Struct_8009F438 p = unk18->fn_v01(unk14);
            ai->fn_800494D0(unkC->unk28->unk134->unk110, 1.0f, p.unk0, 0);
            unk10 = 2;
            return 0;
        }
        case 2: {
            if (unk14 == unk18->fn_v00() - 1) {
                return 1;
            }
            int n = unk18->fn_v00();
            unk10 = 0;
            unk14 = (unk14 + 1) % n;
            break;
        }
        }
    }
}

void Class_80044144::fn_800493F4(Class_800ECCE8* path)
{
    Class_80043AF8* t = new Class_80043AF8;
    t->unk14 = 0;
    t->unk18 = path;
    fn_8004E558(t);
}

// Runs to a point on the ground, giving up after a few frames without getting nearer, if asked
class Class_80043C38 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    Vec unk14;
    float unk20;  // speed
    float unk24;  // near enough, squared
    int unk28;
    int unk2C;    // the animation before
};

static int lbl_803BE408 = 0;  // frames without getting nearer

int Class_80043C38::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 70 of 108 instructions differ
    // (ours has 2 fewer), starting before the call to fn_8003F3B0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* params = c->unk134;
    Vec d = unk14 - c->unk7C;
    d[2] = 0.0f;
    float l = d.unk0 * d.unk0 + d.unk4 * d.unk4 + 0.0f;
    if (l > unk24) {
        int done;
        Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
        float s = c->unk144 * unk20;
        Vec v = q.fn_8018EF1C() * s;
        ai->fn_80006310(q, v, 1, 0);
        if (unk28) {
            float dy = unk14.unk4 - c->unk7C.unk4;
            float dx = unk14.unk0 - c->unk7C.unk0;
            if (dx * dx + dy * dy + 0.0f >= l && 5 < ++lbl_803BE408) {
                return 4;
            }
        }
        return 3;
    }
    return 4;
}

void Class_80043C38::fn_80184D14()
{
    unk2C = unkC->unk28->unk18C;
}

void Class_80043C38::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk2C, 2);
}

void Class_80044144::fn_800494D0(float speed, float near, const Vec& to, int give_up)
{
    Class_80043C38* t = new Class_80043C38;
    t->unk14 = to;
    t->unk20 = speed;
    t->unk24 = near;
    t->unk28 = give_up;
    fn_8004E558(t);
}

// Flies along a path, shooting now and then
class Class_80043DE8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;
    Class_800ECCE8* unk1C;
};

int Class_80043DE8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    for (;;) {
        switch (unk10) {
        case 0:
            if (unk1C) {
                ai->fn_800492B0(unk1C);
            }
            ai->fn_80185164(this);
            ai->fn_8004A730();
            ai->fn_80185164(this);
            unk10 = 1;
            break;
        case 1:
            ai->fn_80047E8C(15.0f);
            unk10 = 2;
            return 0;
        case 2:
            if (fn_801941C0(100) >= 51) {
                ai->fn_80184894();
                ai->fn_80048110(0x86, 0);
                unk10 = 3;
                return 0;
            }
            unkC->fn_80047CFC(60, 0);
            return 0;
        case 3: {
            Class_80044144* me = unkC;
            me->fn_80047CFC(me->unk28->unk26C[0]->unk18->unk48, 0);
            unk10 = 1;
            return 0;
        }
        }
    }
}

void Class_80044144::fn_800495A4(Class_800ECCE8* path, int glued)
{
    Class_80043DE8* t = new Class_80043DE8;
    t->unk18 = glued;
    t->unk1C = path;
    t->unk14 = 0;
    fn_8004E558(t);
}

// Turns to face a point
class Class_80044000 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;
};

int Class_80044000::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 42 of 84 instructions differ
    // (ours has 3 more), starting before the call to fn_8003F4E4.
    Class_800683D4* c = unkC->unk28;
    Struct_800683D4_Params* params = c->unk134;
    Vec d = unk14 - c->unk7C;
    d[2] = 0.0f;
    int done = 1;
    Quat q;
    if ((d.unk4 * d.unk4) + (d.unk0 * d.unk0) + 0.0f > 0.01f) {
        q = fn_8003F4E4(params->unk120, c->fn_8014A354(), d, &done);
    } else {
        q = c->fn_8014A354();
    }
    unkC->fn_80005318(q);
    if (done != 0) {
        return 1;
    }
    return 3;
}

void Class_80044144::fn_80049644(const Vec& p)
{
    Class_80044000* t = new Class_80044000;
    t->unk14 = p;
    fn_8004E558(t);
}

// Turns to face where the player will be, maybe for a number of frames
class Class_80044260 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;
    int unk20;    // counts the frames
    int unk24;    // frames left
    char unk28[0x4];
    int unk2C;    // pitches too
    float unk30;  // turning speed
    float unk34;  // how far ahead it looks, in seconds
};

void Class_80044144::fn_80044144(float rate, float ahead, int count)
{
    Class_80044260* const t = new Class_80044260;
    const Vec& pos = fn_8000E4D0_inline()->unk7C;
    Vec at = pos + fn_8000E4D0_inline()->fn_8014A37C() * ahead;
    t->unk14 = at;
    t->unk20 = count;
    t->unk24 = 0;
    t->unk2C = 0;
    t->unk30 = rate;
    t->unk34 = ahead;
    fn_8004E558(t);
}

int Class_80044260::fn_801849B8()
{
    // NON-MATCHING: largely different code; the original calls fn_8003F3B0 where ours inlines it;
    // ours calls fmodf, fn_800FC630, fn_800FCC50 where the original inlines it; the original's
    // stack frame is 0x48 bytes smaller; an if/else is laid out the other way round; 136 of 215
    // instructions differ (ours has 53 more), starting before the call to fn_8003F3B0.
    int done = 1;
    Class_800683D4* c = unkC->unk28;
    Vec d = unk14 - c->unk7C;
    if (unk2C == 0) {
        d[2] = 0.0f;
    }
    Quat q;
    if (d.fn_80194800_inline2() > 0.01f) {
        if (unk30 == 0.0f) {
            unk30 = c->unk134->unk120;
        }
        q = unk2C != 0 ? fn_8003F4E4(unk30, c->fn_8014A354(), d, &done) : fn_8003F3B0(unk30, c->fn_8014A354(), d, &done);
    } else {
        q = c->fn_8014A354();
    }
    unkC->fn_80005318(q);
    if (done) {
        if (unk20) {
            if (unk24 < 1) {
                return 1;
            }
            unk24--;
        }
        float ahead = unk34;
        Class_800683D4* p = fn_8000E4D0_inline();
        unk14 = p->unk7C + p->fn_8014A37C() * ahead;
    }
    return 3;
}

void Class_80044144::fn_800496F0(float rate, int frames)
{
    Class_80044260* t = new Class_80044260;
    t->unk14 = fn_8000E4D0_inline()->unk7C;
    t->unk20 = 1;
    t->unk24 = frames;
    t->unk2C = 0;
    t->unk30 = rate;
    fn_8004E558(t);
}

void Class_80044144::fn_80049798(float rate, int frames)
{
    Class_80044260* t = new Class_80044260;
    t->unk14 = fn_8000E4D0_inline()->unk7C;
    t->unk24 = frames;
    t->unk20 = 1;
    t->unk2C = 1;
    t->unk30 = rate;
    fn_8004E558(t);
}

// Winds up a gun, and waits for the frame its shot comes out
class Class_800444E8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    int unk18;  // which gun
};

int Class_800444E8::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 50 of 73 instructions differ
    // (ours has 3 fewer), starting before the call to Class_800E8328::fn_800E88F0.
    Class_800683D4* c = unkC->unk28;
    if (unk14 == 0 && c->unk26C[unk18].get() && c->unk134->unk1F8[unk18]) {
        c->unk26C[unk18]->fn_800E88F0();
        unk14++;
    }
    if (unk14 == 1 && c->unk26C[unk18].get()) {
        int frame = c->unk134->unk1F8[unk18];
        if (frame) {
            if ((float)frame > c->unk138->fn_800F4F54() * 60.0f) {
                return 3;
            }
            unk14++;
        }
    }
    return 1;
}

void Class_80044144::fn_80049870(int gun)
{
    Class_800444E8* t = new Class_800444E8;
    t->unk14 = 0;
    t->unk18 = gun;
    fn_8004E558(t);
}

// Turns to a target and shoots at it with a gun: straight, or lobbed
class Class_8004460C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_800683D4> unk14;  // the target
    int unk1C;
    int unk20;  // lobs it
    int unk24;
    int unk28;  // which gun
    int unk2C;  // the animation
    int unk30;  // its mode
    Vec unk34;  // the shot's velocity
};

int Class_8004460C::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x40 bytes larger; an if/else is laid out the
    // other way round; 200 of 472 instructions differ (ours has 5 fewer), starting before the call
    // to Class_800683D4::fn_8006AEFC.
    Class_800683D4* c = unkC->unk28;
    if (unk1C == 0) {
        c->fn_8006AEFC(unk2C, unk30);
        if (c->unk26C[unk28].get()) {
            c->unk26C[unk28]->fn_800E88F0();
        }
        unk1C++;
    }
    if (unk1C == 1) {
        if (unk14.fn_801960B8_inline2()) {
            Class_80044144* ai = unkC;
            int done = 0;
            Vec d = unk14->unk7C - c->unk7C;
            d[2] = 0.0f;
            Quat q = ai->fn_80044144_inline2(c->fn_8014A354(), d, &done);
            c->fn_800683D4(ai->Class_80191558::unk8->unk18, c->unk7C, q);
        }
        if (c->unk26C[unk28].get()) {
            unsigned int frame = c->unk134->unk1F8[unk28];
            if (frame && c->unk138->fn_800F4F54() * 60.0f < (float)frame) {
                return 3;
            }
        }
        unk1C++;
        return 3;
    }
    if (unk1C == 2 && c->unk26C[unk28].get()) {
        Class_800E8328* gun = c->unk26C[unk28].get();
        Vec m = gun->unk24->fn_801084EC("m_muzzle");
        Class_800683D4* target = unk14.fn_801960B8_inline2();
        if (target) {
            if (unk20 != 0) {
            Vec w = c->fn_8014A8DC(Vec(0.0f, 30.0f, 60.0f));
            unk34 = w - m;
            float r = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
            float h = m.unk8 - c->unk7C.unk8;
            float v = fn_80194800_inline6(fabsf(r - (h + h)) * 50.0f / 0.809f);
            fn_vecops_inline2(unk34, v);
        } else {
            unk34 = target->unk7C - m;
            fn_vecops_inline2(unk34, c->unk26C[unk28]->unk18->unk30);
        }
        } else {
            Vec l = c->fn_8014A8BC(m);
            Vec w = c->fn_8014A8DC(Vec(l.unk0, 30.0f, l.unk8));
            unk34 = w - m;
            float r = fn_vecops_inline3(fn_8000E4D0_inline()->unk7C, c->unk7C);
            fn_vecops_inline2(unk34, r);
            unk34.unk8 = fn_8000E4D0_inline()->unk7C.unk8 - c->unk7C.unk8;
            fn_vecops_inline2(unk34, c->unk26C[unk28]->unk18->unk30);
        }
        Class_800E8328* g = c->unk26C[unk28].get();
        g->unk30 = Vec(unk34);
        if (unk20) {
            c->unk26C[unk28]->unk3C = 1;
        }
        if (unk24) {
            c->unk26C[unk28]->unk40 = 1;
        }
        g = c->unk26C[unk28].get();
        g->fn_v03();
        g->fn_v05();
    }
    unkC->fn_80049D84();
    return 1;
}

void Class_80044144::fn_80049944(Class_800683D4* target, int anim, int mode, int gun, int lob, int a)
{
    Class_8004460C* t = new Class_8004460C;
    t->unk14.fn_801960B8_inline3(target);
    t->unk20 = lob;
    t->unk1C = 0;
    t->unk24 = a;
    t->unk28 = gun;
    t->unk2C = anim;
    t->unk30 = mode;
    fn_8004E558(t);
}

// Strafes the player with a gun, sweeping its aim from side to side, for a while
class Class_80044D6C : public Class_8000E4D0 {
public:
    Class_80044D6C(Class_80044144* ai) : unk3C(ai->Class_80191558::unk8, 5) {}
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_800683D4> unk14;  // the target
    int unk1C;
    int unk20;    // which gun
    float unk24;  // how far it sweeps, and which way
    float unk28;  // how far it has swept
    float unk2C;  // shots per second
    float unk30;  // how long it strafes
    Struct_80078F5C unk34;  // its aim, on the ground (a two-float struct: the rotation assigns it whole)
    Class_800DFF98 unk3C;
};

int Class_80044D6C::fn_801849B8()
{
    // NON-MATCHING: 59 of 342 instructions differ (ours has 5 fewer), starting before the call to
    // Class_80044144::fn_80044144.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Class_800DFF98& t = unk3C;
    if (t.unk20 == 3 || c->unk18C == 0x70) {
        return 1;
    }
    switch (unk1C) {
    case 0: {
        Vec m = c->unk26C[unk20]->unk24->fn_801084EC("m_muzzle");
        Vec d = Vec(fn_8000E4D0_inline()->unk7C) - m;
        d[2] = fn_8003F3B0_inline(d[2], -2.0f, 2.0f);
        unk1C = 1;
        unk34.unk0 = d.unk0;
        unk34.unk4 = d.unk4;
        break;
    }
    case 1:
        ai->fn_80044144(0.0f, 0.0f, 1);
        unk1C = 2;
        return 0;
    case 2:
        t.fn_800E01F8();
        t.fn_800E0068(unk30);
        c->fn_8006AEFC(0x7C, 2);
        unk1C = 3;
        break;
    case 3:
        ai->fn_80049870(0);
        unk1C = 4;
        return 0;
    case 4: {
        Class_800E8328* gun = c->unk26C[unk20].get();
        if (gun) {
            Vec m = gun->unk24->fn_801084EC("m_muzzle");
            Vec d = fn_8000E4D0_inline()->unk7C - m;
            d[2] = fn_8003F3B0_inline(d[2], -2.0f, 2.0f);
            Vec v(unk34.unk0, unk34.unk4, d.unk8);
            fn_vecops_inline6(v);
            fn_vecops_inline2(v, c->unk26C[unk20]->unk18->unk30);
            Class_800E8328* g = c->unk26C[unk20].get();
            g->unk30 = Vec(v);
            g->fn_v03();
            g->fn_v05();
        }
        float r;
        if (unk24 > 0.0f) {
            r = c->unk134->unk120 * 0.01667f;
        } else {
            r = -c->unk134->unk120 * 0.01667f;
        }
        unk28 += r;
        if (unk24 > 0.0f && unk28 > unk24) {
            unk24 = -unk24;
        }
        if (unk24 < 0.0f && unk28 < unk24) {
            unk24 = -unk24;
        }
        r *= 0.017453292f;
        float s = sinf(r);
        float co = cosf(r);
        float x = unk34.unk0;
        unk34 = Struct_80078F5C(co * x - s * unk34.unk4, s * x + co * unk34.unk4);
        unk1C = 5;
        return 3;
    }
    case 5:
        ai->fn_80047BE4(1.0f / unk2C, 0);
        unk1C = 3;
        return 0;
    }
    return 0;
}

void Class_80044144::fn_80049B38(float rate, float t, float sweep, Class_800683D4* target, int gun)
{
    Class_80044D6C* s = new Class_80044D6C(this);
    s->unk14.fn_801960B8_inline3(target);
    s->unk1C = 0;
    s->unk2C = rate;
    s->unk24 = -sweep;
    s->unk28 = 0.0f;
    s->unk20 = gun;
    s->unk30 = t;
    s->unk3C.fn_800E0068(t);
    fn_8004E558(s);
}

// Shoots its gun into the air, twice
class Class_800452C4 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_800683D4> unk14;
    int unk1C;
};

int Class_800452C4::fn_801849B8()
{
    if (unk1C == 0) {
        unkC->unk28->fn_8006AEFC(0x7B, 4);
        unkC->fn_80047CFC(0x55, 0);
        unk1C++;
        return 0;
    }
    Class_800E8328* gun = unkC->unk28->unk26C[0].get();
    if (gun) {
        gun->fn_v04();
        gun->fn_v05();
    }
    unkC->fn_80047CFC(60, 0);
    return 1;
}

void Class_80044144::fn_80049CE8()
{
    Class_800452C4* t = new Class_800452C4;
    t->unk1C = 0;
    fn_8004E558(t);
}

// Waits until the character's animation is done
class Class_80049DE0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void Class_80044144::fn_80049D84()
{
    fn_8004E558(new Class_80049DE0);
}

int Class_80049DE0::fn_801849B8()
{
    if (unkC->fn_800063C4()) {
        return 1;
    }
    return 3;
}

// Waits some frames, over and over
class Class_80049EB8 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    float unk14;
    int unk18;  // frames
};

void Class_80044144::fn_80049E44(float t, int frames)
{
    Class_80049EB8* w = new Class_80049EB8;
    w->unk14 = t;
    w->unk18 = frames;
    fn_8004E558(w);
}

int Class_80049EB8::fn_801849B8()
{
    Class_80044144* ai = unkC;
    for (;;) {
        switch (unk10) {
        case 0:
            unk10 = 1;
            continue;
        case 1:
            ai->fn_80047CFC(unk18, 0);
            unk10 = 0;
            return 0;
        }
    }
}

// Walks to a point
class Class_800453EC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D14();
    virtual void fn_80184D18();

    Vec unk14;
    float unk20;  // speed
    float unk24;  // near enough, squared
    int unk28;    // the animation before
    int unk2C;    // stops when it can't move
};

int Class_800453EC::fn_801849B8()
{
    // NON-MATCHING: 48 of 97 instructions differ (ours has 1 more), starting before the call to
    // fn_8003F3B0.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* params = c->unk134;
    Vec d = unk14 - c->unk7C;
    float l = d.fn_80194800_inline2();
    if (l > unk24) {
        if (l != 0.0f) {
            d *= unk20 * fn_80194800_inline(l);
        }
        int done;
        Quat q = unkC->fn_80044144_inline(c->fn_8014A354(), d, &done);
        ai->Class_8006BB78::unk0 = d;
        if (!(ai->fn_80005404(lbl_803C020C->scheduler->unk18, q, d, 1, 0) || unk2C == 0)) {
            return 1;
        }
        return 3;
    }
    return 1;
}

void Class_800453EC::fn_80184D14()
{
    unk28 = unkC->unk28->unk18C;
}

void Class_800453EC::fn_80184D18()
{
    unkC->unk28->fn_8006AEFC(unk28, 2);
}

void Class_80044144::fn_80049FC4(float speed, float near, const Vec& to, int stop)
{
    Class_800453EC* t = new Class_800453EC;
    t->unk14 = to;
    t->unk20 = speed;
    t->unk24 = near;
    t->unk2C = stop;
    fn_8004E558(t);
}

// Flies to a point
class Class_8004556C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14;
    float unk20;  // speed
    float unk24;  // near enough, squared
    float unk28;
    Vec unk2C;    // this frame's step
    float unk38;  // the distance left, squared
    int unk3C;    // keeps level
};

int Class_8004556C::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 35 of 145 instructions differ (ours has 5 more), starting before the call to
    // fn_8003F3B0.
    Class_800683D4* c = unkC->unk28;
    Struct_800683D4_Params* params = c->unk134;
    unk2C = unk14 - c->unk7C;
    unk38 = unk2C.fn_80194800_inline2();
    if (unk38 > unk24) {
        fn_vecops_inline2(unk2C, unk20 * lbl_803C020C->scheduler->unk18);
        int done;
        Quat q;
        if (!unk3C) {
            q = fn_8003F4E4(params->unk120, c->fn_8014A354(), unk2C, &done);
        } else {
            q = unkC->fn_80044144_inline(c->fn_8014A354(), unk2C, &done);
        }
        c->fn_800683D4(lbl_803C020C->scheduler->unk18, c->unk7C + unk2C, q);
        return 3;
    }
    return 1;
}

void Class_80044144::fn_8004A098(float speed, float near, const Vec& to, int level)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 39 of 68 instructions differ
    // (ours has 3 fewer), starting before the call to __builtin_new.
    Class_8004556C* t = new Class_8004556C;
    t->unk14 = to;
    t->unk20 = speed;
    t->unk24 = near;
    t->unk38 = 0.0f;
    t->unk3C = level;
    t->unk28 = (to - unk28->unk7C).fn_80194800_inline2();
    fn_8004E558(t);
}

// Plays an animation, moving the character by the animation's own motion
class Class_8004579C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
    virtual void fn_80184D18();

    int unk14;    // the animation
    int unk18;    // its mode
    float unk1C;  // how far it moves, scaled
};

int Class_8004579C::fn_801849B8()
{
    // NON-MATCHING: as unk_8005AC14.cpp's Class_8005E25C, the velocity copy and two saved registers
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk10 == 0) {
        c->fn_8006AEFC(unk14, unk18);
        unk10 = 1;
    }
    if (!(ai->fn_800063C4() == 0 && unk10 < 2)) {
        return 1;
    }
    Vec mv;
    Vec pos = c->unk7C;
    Quat turn;
    c->unk138->fn_800F109C(lbl_803C020C->scheduler->unk18, &mv, &turn, 0);
    Vec v = mv * 60.0f * unk1C;
    turn *= c->fn_8014A354();
    Mat m;
    turn.fn_8018DC18(m);
    fn_80195C18(m, v, v);
    ai->Class_8006BB78::unk0 = v;
    ai->fn_80005404(lbl_803C020C->scheduler->unk18, turn, v, 1, 0);
    return 3;
}

void Class_8004579C::fn_80184D18()
{
    unk10 = 2;
}

void Class_80044144::fn_8004A1E4(int anim, int mode, float scale)
{
    Class_8004579C* t = new Class_8004579C;
    t->unk14 = anim;
    t->unk18 = mode;
    t->unk1C = scale;
    fn_8004E558(t);
}

// Is knocked back, away from what hit it
class Class_80045930 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
    Class_800683D4* unk18;  // who
};

int Class_80045930::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 62 of 218 instructions differ
    // (ours has 1 more), starting before the call to Class_80004D5C::fn_80005A98.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk14 == 0) {
        c->fn_8006AEFC(ai->fn_80005A98(0x70, 0), 4);
        unk14++;
        if (c->unk228 != 0.0f) {
            Vec d = unk18->unk7C - c->unk7C;
            d[2] = 0.0f;
            fn_vecops_inline2(d, c->unk134->unk194 * c->unk228);
            Struct_80149624_Hit hit;
            {
                Vec to = c->unk7C - d;
                float r = c->fn_8014A3BC();
                if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, 0, c->unk7C, to, 0.0f, r, r, 0x2010, &hit)) {
                    float l = fn_vecops_inline3(c->unk7C, hit.unk0);
                    if (l < c->unk228 * c->unk134->unk194) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec to = c->unk7C - d;
            c->fn_800683D4(0.0f, to, c->fn_8014A354());
            ai->fn_80005318(c->fn_8014A354());
        }
    } else if (unk14 == 1 && ai->fn_800063C4()) {
        return 1;
    }
    return 3;
}

void fn_8004A290(Class_80044144* ai, Class_800683D4* from)
{
    Class_80045930* t = new Class_80045930;
    t->unk14 = 0;
    t->unk18 = from;
    ai->fn_8004E558(t);
}

// "ouch": reels from a hit, knocked back from the player, or dies
class Class_80045C94 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_80045C94::fn_801849B8()
{
    // NON-MATCHING: 41 of 258 instructions differ (ours has 1 more), starting before the call to
    // Class_80044144::fn_80046098.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    switch (unk14) {
    case 0:
        if (c->unk1B8 == 0) {
            if (c->unk22C == 0 && !(c->unk88 & 0x1000000)) {
                ai->fn_80046098();
                return 1;
            }
            c->fn_8006AEFC(ai->fn_80005A98(0x70, 0), 4);
            unk14++;
        } else {
            if (c->unk18C != 0x53) {
                return 1;
            }
            c->fn_8006AEFC(0xAC, 4);
            unk14++;
        }
    case 1:
        if (c->unk228 != 0.0f) {
            Class_800683D4* p = fn_8000E4D0_inline();
            Vec d = p->unk7C - c->unk7C;
            d[2] = 0.0f;
            fn_vecops_inline2(d, c->unk134->unk194 * c->unk228);
            Struct_80149624_Hit hit;
            {
                Vec to = c->unk7C - d;
                float r = c->fn_8014A3BC();
                if (fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, c->unk7C, to, 0.0f, r, r, 0x10, &hit)) {
                    float l = fn_vecops_inline3(c->unk7C, hit.unk0);
                    if (l < c->unk228 * c->unk134->unk194) {
                        fn_vecops_inline2(d, l);
                    }
                }
            }
            Vec to = c->unk7C - d;
            c->fn_800683D4(0.0f, to, c->fn_8014A354());
            ai->fn_80005318(c->fn_8014A354());
            unk14++;
            return 3;
        }
        c->unk254 = 0x14;
        unk14 = 2;
    case 2:
        if (unkC->fn_800063C4()) {
            unk14++;
        }
        return 3;
    case 3:
        return 1;
    }
    return 1;
}

void fn_8004A328(Class_80044144* ai, const char* arg)
{
    Class_80045C94* t = new Class_80045C94;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

// Stops blocking
class Class_8004A41C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

void Class_80044144::fn_8004A3B8(int a)
{
    Class_8004A41C* t = new Class_8004A41C;
    t->unk14 = a;
    fn_8004E558(t);
}

int Class_8004A41C::fn_801849B8()
{
    unkC->unk28->unk1B8 = 0;
    return 1;
}

// Dies: breaks apart (or explodes), maybe drops its pickups, and goes away
class Class_8004613C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Vec unk14[4];
    char unk44[0x20C];
    int unk250;  // frames left
    Class_800FE1A0 unk254;
    float unk260;
    int unk264;
};

void Class_80044144::fn_80046098()
{
    Class_8004613C* t = new Class_8004613C;
    float a = unk28->unk224 / 60.0f;
    t->unk264 = 0;
    t->unk250 = 1;
    t->unk260 = a * 0.75f;
    fn_8004E558(t);
}

int Class_8004613C::fn_801849B8()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 90 of 322 instructions differ
    // (ours has 2 more), starting before the call to sprintf.
    Class_800683D4* c = unkC->unk28;
    if (unk264 == 0) {
        Vec pos = c->unk7C;
        char name[256];
        sprintf(name, "characters/%s/fx/fx_break", (const char*)c->unk134);
        Mat m;
        if (fn_8000E418(name, 0)) {
            pos.unk8 -= c->fn_8014A3BC() * c->unk134->unkF8;
            c->fn_8014A354().fn_8018EDFC(pos, m);
            fn_801953FC(m, c->unk134->unk100);
            Class_80107BB0_Vec4 cells(fn_8014A850(c));
            unk254.fn_800FE2E8(name, &cells, 0, 0, &m, -1);
        } else {
            c->fn_8014A354().fn_8018EDFC(pos, m);
            Class_80107BB0_Vec4 cells(fn_8014A850(c));
            unk254.fn_800FE2E8("fx/fx_explode1", &cells, 0, 0, &m, -1);
        }
        c->fn_8006BBD4(0, 0);
        unk264++;
    }
    if (--unk250 < 1) {
        if (fn_801941FC(1, 1)) {
            Struct_8009DE14 drop;
            drop.unkC = fn_8009B7AC(c->unk134->unk210);
            if (drop.unkC) {
                drop.unk0 = (int)c->unk17C.unk0;
                drop.unk4 = c->unk184;
                drop.unk1C = c->fn_8014A2F0();
                drop.unk28 = c->fn_8014A354();
                drop.unk8 = 0;
                drop.unk14 = c->unk78;
                if (strcmp(drop.unkC, "honor_coin") == 0) {
                    Class_800FBE84 cfg("controlSettings");
                    int per = cfg.fn_800FBE84_inline("coinHonor", 2);
                    int n = c->unk134->unk214;
                    int need = (int)ceilf((fn_8000E4D0_inline()->fn_8006B7F0() - fn_8000E4D0_inline()->unk230) / (float)per);
                    if (need < n) {
                        n = need;
                    }
                    for (int i = 0; i < n; i++) {
                        new Class_8009B8BC(drop, 0);
                    }
                } else {
                    new Class_8009B8BC(drop, 0);
                }
            }
        }
        c->fn_v22(0);
    }
    return 3;
}

// A pointer stored as an offset from itself (1 for none)
struct Struct_8004663C_Ptr {
    Struct_8004663C_Ptr(const char* p)
    {
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
    }
    const char* fn_8004663C_inline_rel() const { return (const char*)this + unk0; }
    const char* fn_8004663C_inline() const
    {
        return unk0 == 1 ? 0 : fn_8004663C_inline_rel();
    }
    Struct_8004663C_Ptr& operator=(const Struct_8004663C_Ptr& o)
    {
        const char* p = o.fn_8004663C_inline();
        if (p) {
            unk0 = p - (const char*)this;
        } else {
            unk0 = 1;
        }
        return *this;
    }

    int unk0;
};

// A pair of floats copied whole
struct Struct_8004663C_Pair {
    Struct_8004663C_Pair() {}
    Struct_8004663C_Pair(float x, float y) : unk0(x), unk4(y) {}
    Struct_8004663C_Pair(const Struct_8004663C_Pair& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// The rez/derez effect's noise
struct Struct_8004663C_Noise {
    int unk0;
    Struct_8004663C_Ptr unk4;  // its noise texture
    float unk8;
    float unkC;
    int unk10;
    int unk14;
    float unk18;
    float unk1C;
    Struct_8004663C_Pair unk20;
    Struct_8004663C_Pair unk28;
    char unk30[0x4];
    int unk34;
};

// Settings with their defaults (nothing in the game uses this)
struct Struct_8004663C {
    void fn_8004663C();

    char unk0[0x14];
    int unk14;
    int unk18;
    Vec unk1C;
    Vec unk28;
    Vec unk34;
    Vec unk40;
    float unk4C;
    int unk50;
    float unk54;
    int unk58;
    float unk5C;
    int unk60;
    int unk64;
    int unk68;
    Struct_8004663C_Noise unk6C;
};

extern Vec lbl_80389154;
extern Vec lbl_80389164;

void Struct_8004663C::fn_8004663C()
{
    unk18 = 0;
    unk14 = 1;
    unk1C = Vec(*(const Vec*)&lbl_80389154);
    unk40 = Vec(*(const Vec*)&lbl_80389164);
    unk28 = unk40;
    unk34 = unk28;
    unk4C = 0.0f;
    unk5C = 0.5f;
    unk58 = 5;
    unk64 = 500;
    unk50 = 0;
    unk54 = 1.0f;
    unk60 = 0;
    unk68 = 1;
    Struct_8004663C_Noise& n = unk6C;
    n.unk18 = 1.0f;
    n.unkC = 0.0f;
    n.unk8 = 0.0f;
    n.unk1C = 0.0f;
    n.unk20 = n.unk28 = Struct_8004663C_Pair(0.0f, 0.0f);
    n.unk34 = 0;
    n.unk14 = 0;
    n.unk10 = 0;
    n.unkC = 0.0f;
    n.unk8 = 30.0f;
    n.unk0 = 1;
    n.unk4 = Struct_8004663C_Ptr("interface/rez_derez/noise_000.tif");
}

// Waits for a rescue call with an id near the character
class Class_8004A518 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;  // the id
};

void Class_80044144::fn_8004A4B4(int id)
{
    Class_8004A518* t = new Class_8004A518;
    t->unk14 = id;
    fn_8004E558(t);
}

static inline float fn_8004A518_inline(const Vec& a, const Vec& b)  // squared distance
{
    float x = a.unk0 - b.unk0;
    float y = a.unk4 - b.unk4;
    float z = a.unk8 - b.unk8;
    return x * x + y * y + z * z;
}

int Class_8004A518::fn_801849B8()
{
    // NON-MATCHING: only the constant's place in .rodata differs (the unit's constants are out of
    // order: function order)
    Class_800683D4* c = unkC->unk28;
    float r = 1.0f;
    Class_80090868& b = lbl_802CAC84;
    if (b.unk18.begin() == b.unk18.end()) {
        return 3;
    }
    Struct_80090868_Call* call;
    while ((call = lbl_802CAC84.fn_80090930()) != 0) {
        if (call->unk0 == unk14 && fn_8004A518_inline(call->unk8, c->unk7C) < r) {
            return 1;
        }
    }
    return 3;
}

// Answers a rescue call it can see: shoots, then runs to whoever called
class Class_800467F0 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void Class_80044144::fn_8004A618()
{
    fn_8004E558(new Class_800467F0);
}

int Class_800467F0::fn_801849B8()
{
    // NON-MATCHING: 109 of 171 instructions differ (ours has 6 fewer), starting before the call to
    // Class_80090868::fn_80090A30.
    Struct_80090868_Call* call = lbl_802CAC84.fn_80090A30();
    if (!call) {
        return 1;
    }
    if (unkC == call->unk4) {
        return 1;
    }
    Class_800683D4* c = unkC->unk28;
    Class_800683D4* p = fn_8000E4D0_inline();
    int sees = 0;
    float dx = c->unk7C.unk0 - p->unk7C.unk0;
    float dz = c->unk7C.unk8 - p->unk7C.unk8;
    float dy = c->unk7C.unk4 - p->unk7C.unk4;
    Vec f = fn_8000E4D0_inline()->fn_8014A354().fn_8018EECC();
    if ((dx * f.unk0) + (dz * f.unk8) + f.unk4 * dy <= 0.0f) {
        Vec b = -fn_8000E4D0_inline()->fn_8014A354().fn_8018EECC();
        if (b.unk8 * dz + b.unk0 * dx + dy * b.unk4 <= 0.0f) {
            goto done;
        }
    }
    sees = 1;
done:
    if (sees) {
        Class_80044144* ai = unkC;
        ai->unk28->fn_8006AEFC(0x2A, 2);
        ai->fn_80184894();
        ai->fn_80048110(0x86, 0);
        Vec to = call->unk8;
        if (fn_80046F14(unkC->unk28, to) == 1) {
            ai->fn_800494D0(unkC->unk28->unk134->unk118, 4.0f, call->unk8, 1);
            lbl_802CAC84.fn_800909A0();
        }
    }
    return 1;
}

// Calls for rescue when hit, and waits for help
class Class_80046A9C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void Class_80044144::fn_8004A6A4()
{
    fn_8004E558(new Class_80046A9C);
}

int Class_80046A9C::fn_801849B8()
{
    // NON-MATCHING: the original calls Class_80044144::fn_80046098 where ours inlines it; ours
    // calls Class_80044144::fn_8004E558, __14Class_800FE1A0 where the original inlines it; the
    // original's stack frame is 0x10 bytes larger; 72 of 150 instructions differ (ours has 21
    // more), starting before the call to Class_800683D4::fn_8006B58C.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    if (unk10 == 0) {
        if (c->unk1B8 == 0) {
            c->unk1B8 = 1;
            c->fn_8006B58C(1);
            if (c->unk22C == 0 && !(c->unk88 & 0x1000000)) {
                ai->fn_80046098();
                return 0;
            }
            lbl_802CAC84.fn_8008F984(ai);
            lbl_802CAC84.fn_8008FDA0(ai);
            c->fn_8006AEFC(0x71, 4);
            ai->fn_80049D84();
            unk10++;
            return 0;
        }
    } else {
        if (unk10 != 1) {
            return 1;
        }
        ai->fn_8004A3B8(0);
        ai->fn_80047CFC(0x1E, 0);
        ai->fn_80185164(this);
        ai->fn_80046CA0();
        ai->fn_80049644(fn_8000E4D0_inline()->unk7C);
    }
    return 1;
}

// Sidesteps, left or right, if there is room
void Class_80044144::fn_80046CA0()
{
    // NON-MATCHING: 48 of 157 instructions differ (ours has 11 fewer), starting before the call to
    // fn_801941C0.
    Class_800683D4* c = unk28;
    Vec p = c->unk7C;
    Vec off;
    if (fn_801941C0(1) != 0) {
        off = -c->fn_8014A354().fn_8018EECC() * 1.5f;
    } else {
        off = c->fn_8014A354().fn_8018EECC() * 1.5f;
    }
    Vec to = off + p;
    if (fn_80046F14(c, to)) {
        c->fn_8006AEFC(0x2A, 2);
        fn_800494D0(c->unk134->unk118, 1.0f, to, 0);
    }
}

// Whether nothing is under or over a point
int fn_80046F14(Class_800683D4* c, const Vec& p)
{
    Vec from = p;
    Vec to = p;
    from[2] += 3.0f;
    to[2] -= 3.0f;
    Struct_80149624_Hit hit;
    return fn_80149624((Class_8017D3F8*)lbl_803C020C->things, c, from, to, 0.0f, 0.0f, 0.0f, 0x10, &hit) ^ 1;
}

// Answers rescue calls
class Class_8004A78C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();
};

void Class_80044144::fn_8004A730()
{
    fn_8004E558(new Class_8004A78C);
}

int Class_8004A78C::fn_801849B8()
{
    unkC->fn_8004A618();
    unkC->fn_8004A4B4(0);
    return 0;
}

static int lbl_803BE40C = 0;  // frames the rope didn't move

// "pullrope": walks on the spot, pulling a rope, until it has been stuck for a while
class Class_80046FEC : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

int Class_80046FEC::fn_801849B8()
{
    Class_80044144* ai = unkC;
    if (unk14 == 0) {
        ai->unk28->fn_8006AEFC(0x28, 2);
        unk14 = 1;
    }
    if (unk14 == 1) {
        if (!ai->fn_80006310(unkC->unk28->fn_8014A354(), Vec(0.0f, 0.0f, 0.0f), 1, 0)) {
            lbl_803BE40C++;
        }
        if (100 < lbl_803BE40C) {
            unk14 = 2;
        }
        return 3;
    }
    return 5;
}

void fn_8004A858(Class_80044144* ai, const char* arg)
{
    Class_80046FEC* t = new Class_80046FEC;
    t->unk14 = 0;
    ai->fn_8004E558(t);
}

JACK_BEHAVIOUR("sniper", fn_80048308);
JACK_BEHAVIOUR("guard", fn_80048BF0);
JACK_BEHAVIOUR("patrol", fn_80048D40);
JACK_BEHAVIOUR("sniperflee", fn_80048CB0);
JACK_BEHAVIOUR("snipereject", fn_80049104);
JACK_BEHAVIOUR("spore", fn_80048EA0);
JACK_BEHAVIOUR("rescueme", fn_80047AD4);
JACK_BEHAVIOUR("menu_idle", fn_800491F0);
JACK_BEHAVIOUR("follow", fn_800437A0);
JACK_BEHAVIOUR("fly", fn_8004934C);
JACK_BEHAVIOUR("chaseplayer", fn_80048BF0);
JACK_BEHAVIOUR("chaseplayer2", fn_80048BF0);
JACK_BEHAVIOUR("chaseplayerpath", fn_80048D40);
JACK_BEHAVIOUR("pullrope", fn_8004A858);
JACK_BEHAVIOUR("slavedriver", fn_80048F6C);
JACK_BEHAVIOUR("zombie", fn_80049004);
JACK_BEHAVIOUR("ouch", fn_8004A328);
JACK_BEHAVIOUR("message", fn_8003F26C);

Class_80090868 lbl_802CAC84;  // the rescue calls

// The resource lookups' copies (the calls go to the first ones)
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource

inline void* fn_8000E418(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'node', a);
}

#include "elem/unk_static88.h"
