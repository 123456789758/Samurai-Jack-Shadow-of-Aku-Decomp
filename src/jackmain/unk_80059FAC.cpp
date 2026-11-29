#line 2 "c:/ad/jack/src/jackmain/unk_80059FAC.cpp"
// Two behaviours of the AI controller: "follow_locator" (walks to, faces or turns like a locator
// node of the level's graph) and "play_anim" (plays one of the character's animations, then
// follows what it rides until that stops). All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FCEF8.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_8000E4D0.h"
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
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
Quat fn_80107F2C(Class_800FD498* n);  // a transform node's rotation (elem/mud/unk_80107BB0.cpp)
void* fn_8005AB8C(const char* name, Class_8013EA5C* a);
inline void fn_8004E8B8(char* buf, const char* fmt, ...);

// What a character's unk17C points to: a base, at 0x3C, of a transform node it rides
class Class_8005A59C_Ride {
public:
    virtual void fn_v00();
    virtual Vec fn_v01(int a);  // a point
    virtual void fn_v02();
    virtual void fn_v03();
    virtual void fn_v04();
    virtual int fn_v05(int a);  // whether it is still moving

    int unk0;
};

// Follows a locator node: 0 walks to it, 1 faces it, 2 turns like it
class Class_8005A148 : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    Class_801960B8_Ref<Class_8011127C> unk14;  // its graph
    int unk1C;  // its index
    int unk20;  // mode
};

// Copies the first word of a factory argument (up to and including the space, at most 0x104)
static inline void fn_80059FAC_word(char* dst, const char* src, unsigned long len)
{
    unsigned long n = 0x104;
    if (n > len) {
        n = len;
    }
    fn_80191BC0(dst, src, n);
}

void fn_80059FAC(Class_80044144* ai, const char* arg)
{
    int mode = 0;
    const char* sp;
    while ((sp = strchr(arg, ' ')) != 0) {
        char word[264];
        fn_80059FAC_word(word, arg, sp - arg + 1);
        arg = sp + 1;
        if (!strcmp(word, "face")) {
            mode = 1;
        } else if (!strcmp(word, "orient")) {
            mode = 2;
        } else {
            return;
        }
    }
    Class_80110DEC* node = (Class_80110DEC*)lbl_803C020C->levelGraph->fn_801114BC(arg);
    if (!node) {
        return;
    }
    Class_80110DEC* loc = (Class_80110DEC*)node->fn_801109D4();
    if (!loc) {
        return;
    }
    Class_8005A148* t = new Class_8005A148;
    t->unk14.fn_801960B8_inline3(loc->unk0);
    t->unk1C = loc->fn_80110CC4();
    t->unk20 = mode;
    ai->fn_8004E558(t);
}

static inline float fn_8005A148_inline2(float x, float hi)  // at most hi
{
    if (x <= hi) {
        return x;
    }
    x = hi;
    return x;
}

static inline Vec fn_8005A148_inline(Class_800FD498* loc)  // where the locator is
{
    const Mat& m = loc->fn_800FD588();
    Vec local(*(const Vec*)(loc->unk8 + 1));
    Vec out;
    fn_80195C18(m, local, out);
    return out;
}

int Class_8005A148::fn_801849B8()
{
    // NON-MATCHING: 46 of 221 instructions differ (ours has 1 more), starting before the call to
    // fn_80107F2C.
    Class_80044144* ai = unkC;
    Class_800683D4* c = ai->unk28;
    Struct_800683D4_Params* p = c->unk134;
    Class_800FD498* loc = (Class_800FD498*)unk14->fn_80111374(unk1C)->fn_801109D4();
    Vec at = fn_8005A148_inline(loc);
    Vec d = at - c->unk7C;
    d[2] = 0.0f;
    float dist = fn_vecops_inline(d, d);
    float speed;
    Vec dir;
    switch (unk20) {
    case 0:
        dir = at - c->unk7C;
        speed = p->unk118 * fn_8005A148_inline2(dist, 1.0f);
        break;
    case 1:
        dir = at - c->unk7C;
        speed = 0.0f;
        break;
    case 2:
        dir = fn_80107F2C(loc).fn_8018EF1C();
        speed = 0.0f;
        break;
    }
    int done;
    Quat q = fn_8003F3B0(p->unk120, c->fn_8014A354(), dir, &done);
    float s = speed * c->unk144;
    Vec fwd = q.fn_8018EF1C();
    Vec v(fwd.unk0 * s, fwd.unk4 * s, fwd.unk8 * s);
    ai->fn_80006310(q, v, 1, 0);
    if (speed <= 0.0f) {
        ai->fn_80006428(1, 2);
        ai->fn_8000644C(1.0f);
    } else if (speed <= p->unk110) {
        ai->fn_80006428(0x28, 2);
        ai->fn_8000644C(speed / p->unk114);
    } else {
        ai->fn_80006428(0x2A, 2);
        ai->fn_8000644C(speed / p->unk11C);
    }
    return 3;
}

inline void fn_8004E8B8(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// Waits while the character rides something that moves, keeping it on it
class Class_8005A59C : public Class_8000E4D0 {
public:
    virtual int fn_801849B8();

    int unk14;
};

void fn_8005A4B8(Class_80044144* ai, const char* arg)
{
    // NON-MATCHING: 27 of 57 instructions differ, starting before the call to fn_80191BC0.
    Class_800683D4* c = ai->unk28;
    int mode = 4;
    Struct_800683D4_Params* p = c->unk134;
    char name[264];
    const char* sp;
    while ((sp = strchr(arg, ' ')) != 0) {
        fn_80059FAC_word(name, arg, sp - arg + 1);
        arg = sp + 1;
        if (strcmp(name, "loop")) {
            return;
        }
        mode = 2;
    }
    name[0] = 0;
    fn_8004E8B8(name, "characters/%s/%s", p->unk50, arg);
    void* anim = fn_8005AB8C(name, 0);
    if (anim) {
        c->fn_8006AFF4((int)anim, 0, mode);
        ai->fn_8005AB2C();
    }
}

int Class_8005A59C::fn_801849B8()
{
    Class_800683D4* c = unkC->unk28;
    if (((Class_8005A59C_Ride*)c->unk17C.unk0)->fn_v05(0)) {
        Class_800FD498* n = ((Class_8005A59C_Ride*)c->unk17C.unk0) ? (Class_800FD498*)((char*)((Class_8005A59C_Ride*)c->unk17C.unk0) - 0x3C) : 0;
        Quat q;
        q.fn_8018D9FC(n->fn_800FD588());
        Vec a = ((Class_8005A59C_Ride*)c->unk17C.unk0)->fn_v01(0);
        Vec b = ((Class_8005A59C_Ride*)c->unk17C.unk0)->fn_v01(0);
        c->fn_8006B21C(0.0f, a, 0, b, q);
        return 3;
    }
    return 1;
}

JACK_BEHAVIOUR("follow_locator", fn_80059FAC);
JACK_BEHAVIOUR("play_anim", fn_8005A4B8);

void Class_80044144::fn_8005AB2C()
{
    Class_8005A59C* t = new Class_8005A59C;
    t->unk14 = 0;
    fn_8004E558(t);
}

void* fn_8005AB8C(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'banm', a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE4D8 = 0;
int lbl_803BE4DC = 0;
int lbl_803BE4E0 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
