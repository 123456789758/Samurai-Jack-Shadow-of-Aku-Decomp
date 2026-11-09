#line 2 "c:/ad/jack/src/elem/mud/unk_8012E958.cpp"
// An animated model in the world: a simulated, renderable set of models ('body') with animation
// channels, each with a queue of animations ('banm') and effects attached to it. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <stdarg.h>
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

extern "C" int fn_801B8818(char* buf, unsigned long size, const char* fmt, va_list args);  // vsnprintf
void* fn_8013C9B0(const char* name, unsigned long tag, int a);
void* fn_80170788(void* list, const char* name);
void fn_8013D1DC(const char* name);
void fn_8014A62C(Class_80149CAC* obj, const Vec& pos, void* cell);
void fn_8014A850(Class_80107BB0_Vec4& out, Class_80149CAC* obj);  // its cells

// A set of models (elem/unk_801592AC.cpp)
class Class_80159690 {
public:
    Class_80159690(Class_80192DE8* mgr);
    void fn_80159560(float t);
    int fn_801596AC(int id, void* res, void* a, void* b);
    void fn_80159770(int id);
    void fn_8015992C(int id, void* anim, int flags);
    void fn_80159EF4();
    void fn_8015A074(int a);
    void* fn_8015A12C(int id);  // a model

    char unk0[0x10];
};

void* fn_800F0768(void* model, const char* name);
void fn_800F40F0(void* model, int bone, Struct_800FDADC* out);
unsigned long fn_800F4F2C(void* model);
void fn_800F13A0(void* model, void* anim, int flags);

// A queued animation
struct Struct_8012FEBC {
    void* unk0;  // resource
    float unk4;  // blend time
    Struct_8012FEBC* unk8;
    int unkC;    // looping
};

class Class_8012FCD0;

// An effect attached to a channel's model
class Class_8012EC6C : public Class_800FDA70 {
public:
    virtual void fn_800FDAEC(Mat& m);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual int fn_800FDAD4(const char* name);
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);
    virtual ~Class_8012EC6C();

    Class_800FE1A0 unk8;
    Class_8012FCD0* unk14;
    void* unk18;  // model
    Class_8012EC6C* unk1C;
};

// An animation channel
struct Struct_8012EB44 {
    int unk0;  // id
    unsigned long unk4;
    char unk8[0xC];
    Struct_8012EB44* unk14;
    Struct_8012FEBC* unk18;  // queue
    Struct_8012FEBC* unk1C;  // playing
    Class_8012EC6C* unk20;   // effects
    int unk24;               // 0 idle, 1 playing, 2 done
};

class Class_8012FCD0 : public Class_80149CAC, public Class_80133938 {
public:
    Class_8012FCD0();
    virtual ~Class_8012FCD0();
    virtual void fn_801916B8();
    virtual Quat fn_8014A354() const;
    virtual void fn_801338EC(int what, const void* arg);
    virtual const Class_80039DD0* fn_v19();
    virtual int fn_80133928();
    virtual void fn_v22(Mat& m);

    void fn_8012EA68();  // updates the bounds
    int fn_8012EB44(const char* name, void* a, void* b);
    int fn_8012EC6C(const char* name, int channel);
    void fn_8012FDFC(const Vec& pos, const Quat& q, void* cell);
    void fn_8012FE5C(const Vec& pos, const Quat& q);
    int fn_8012FEBC(const char* name, int channel, int loop);
    int fn_8012FFA4(int channel);
    void fn_80130078(int channel);
    void fn_80130120(int channel);
    void fn_801301D0(int channel);
    Struct_8012EB44* fn_8012FC30();
    Class_80159690* fn_8012FC38();

    Class_80159690 unk128;
    Struct_8012EB44* unk138;
    int unk13C;
    Class_80039DD0 unk140;
    Quat unk158;
    int unk168;  // the last channel id
};

void Class_8012EC6C::fn_v02(Class_80107BB0_Vec4& out)
{
    // NON-MATCHING: first draft
    Class_80107BB0_Vec4 cells;
    fn_8014A850(cells, unk14);
    Class_80107BB0_Vec4 v;
    if (cells.unk0[0] != 0xFFFF) {
        new (v.unk8++) unsigned short(cells.unk0[0]);
    }
    out = v;
}

void Class_8012FCD0::fn_8012EA68()
{
    // NON-MATCHING: first draft
    unk140.unk0.unk0 = 3.4028235e38f;
    unk140.unk0.unk8 = 3.4028235e38f;
    unk140.unk0.unk4 = 3.4028235e38f;
    unk140.unkC.unk0 = -3.4028235e38f;
    unk140.unkC.unk8 = -3.4028235e38f;
    unk140.unkC.unk4 = -3.4028235e38f;
    unk140.fn_8017EA60(*(const Vec*)((char*)this + 0x7C));
    unk140.unk0.unk0 -= 2.0f;
    unk140.unk0.unk4 -= 2.0f;
    unk140.unk0.unk8 -= 2.0f;
    unk140.unkC.unk0 += 2.0f;
    unk140.unkC.unk4 += 2.0f;
    unk140.unkC.unk8 += 2.0f;
}

void* fn_8013037C(const char* name, const char* list);
void* fn_8013044C(const char* name, const char* list);

// Adds a channel with a model
int Class_8012FCD0::fn_8012EB44(const char* name, void* a, void* b)
{
    // NON-MATCHING: first draft
    void* res = fn_8013037C(name, "animlist");
    if (!res) {
        return -1;
    }
    Struct_8012EB44* c = (Struct_8012EB44*)operator new(sizeof(Struct_8012EB44));
    memset(&c->unk4, 0, 0x10);
    if (unk168 == -1) {
        c->unk0 = 0;
    } else if (unk168 == 0) {
        c->unk0 = 1;
    } else {
        c->unk0 = unk168 + 1;
    }
    c->unk14 = unk138;
    c->unk24 = 0;
    c->unk4 |= 1;
    c->unk18 = 0;
    c->unk1C = 0;
    c->unk20 = 0;
    if (!unk128.fn_801596AC(c->unk0, res, a, b)) {
        operator delete(c);
        return -1;
    }
    unk138 = c;
    unk168 = c->unk0;
    unk128.fn_80159560(0.0f);
    fn_8012EA68();
    return c->unk0;
}

// Attaches an effect to a channel's model
int Class_8012FCD0::fn_8012EC6C(const char* name, int channel)
{
    // NON-MATCHING: first draft
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        if (c->unk0 == channel) {
            void* model = unk128.fn_8015A12C(c->unk0);
            if (!model) {
                return 0;
            }
            Class_8012EC6C* e = new Class_8012EC6C;
            e->unk18 = model;
            e->unk14 = this;
            e->unk1C = c->unk20;
            c->unk20 = e;
            Mat m;
            fn_v22(m);
            Class_80107BB0_Vec4 cells;
            fn_8014A850(cells, this);
            Class_80107BB0_Vec4 v;
            if (cells.unk0[0] != 0xFFFF) {
                new (v.unk8++) unsigned short(cells.unk0[0]);
            }
            e->unk8.fn_800FE2E8(name, &v, 1, e, &m, -1);
            return 1;
        }
    }
    return 0;
}

void Class_8012FCD0::fn_801916B8()
{
    // NON-MATCHING: first draft
    unk128.fn_80159EF4();
    int state;
    do {
        state = 0;
        for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
            if (!c->unk18) {
                continue;
            }
            if (c->unk24 == 2) {
                if (!state) {
                    state = 1;
                }
                continue;
            }
            void* model = unk128.fn_8015A12C(c->unk0);
            unsigned long f = fn_800F4F2C(model);
            if (!f || (f & 0x10)) {
                Struct_8012FEBC* q;
                if (!c->unk1C || !(q = c->unk1C->unk8)) {
                    q = c->unk18;
                }
                if (!q->unk0) {
                    c->unk24 = 2;
                    if (!state) {
                        state = 1;
                    }
                } else {
                    fn_800F13A0(model, q->unk0, q->unkC ? 4 : 5);
                }
                c->unk1C = q;
            }
            if (c->unk24 == 1) {
                state = 2;
            }
        }
        if (state != 1) {
            break;
        }
        for (Struct_8012EB44* d = unk138; d; d = d->unk14) {
            if (d->unk24 == 2) {
                d->unk24 = 1;
            }
        }
    } while (state == 1);
    unk128.fn_80159560(0.0f);
    fn_8012EA68();
    unkC = Class_80191558::unk8->unk0 + 1;
    fn_80191558_inline4(&Class_80191558::unk8->unk31C[unkC & 63]);
}

void Class_8012FCD0::fn_801338EC(int what, const void* arg)
{
    // NON-MATCHING: first draft (draws the models)
}

Class_8012EC6C::~Class_8012EC6C()
{
}

Quat Class_8012FCD0::fn_8014A354() const
{
    return unk158;
}

Struct_8012EB44* Class_8012FCD0::fn_8012FC30()
{
    return unk138;
}

Class_80159690* Class_8012FCD0::fn_8012FC38()
{
    return &unk128;
}

const Class_80039DD0* Class_8012FCD0::fn_v19()
{
    return &unk140;
}

int Class_8012FCD0::fn_80133928()
{
    return 1;
}

int Class_8012EC6C::fn_800FDAD4(const char* name)
{
    return (int)fn_800F0768(unk18, name);
}

void Class_8012EC6C::fn_800FDADC(int bone, Struct_800FDADC* out)
{
    fn_800F40F0(unk18, bone, out);
}

void Class_8012EC6C::fn_800FDAEC(Mat& m)
{
    unk14->fn_v22(m);
}

Class_8012FCD0::Class_8012FCD0() : unk128(lbl_803C020C->scheduler), unk138(0), unk13C(0), unk168(-1)
{
    // NON-MATCHING: first draft
    fn_80191558_inline6();
    Class_80133938::unk78 = 5;
}

Class_8012FCD0::~Class_8012FCD0()
{
    // NON-MATCHING: first draft
    fn_80130078(-1);
    fn_801301D0(-1);
    unk128.fn_8015A074(2);
}

void Class_8012FCD0::fn_8012FDFC(const Vec& pos, const Quat& q, void* cell)
{
    unk158 = q;
    fn_8014A62C(this, pos, cell);
    fn_8012EA68();
}

void Class_8012FCD0::fn_8012FE5C(const Vec& pos, const Quat& q)
{
    unk158 = q;
    fn_8014A62C(this, pos, *(void**)((char*)this + 0x78));
    fn_8012EA68();
}

// Queues an animation on a channel (or all of them)
int Class_8012FCD0::fn_8012FEBC(const char* name, int channel, int loop)
{
    // NON-MATCHING: first draft
    void* res = fn_8013044C(name, "animlist");
    if (!res) {
        return 0;
    }
    int r = 0;
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        if (channel == -1 || c->unk0 == channel) {
            Struct_8012FEBC* q = (Struct_8012FEBC*)operator new(sizeof(Struct_8012FEBC));
            q->unk0 = res;
            q->unk4 = 0.0f;
            q->unk8 = 0;
            q->unkC = loop;
            Struct_8012FEBC** p = &c->unk18;
            while (*p) {
                p = &(*p)->unk8;
            }
            *p = q;
            r = 1;
        }
    }
    return r;
}

// Queues a stop
int Class_8012FCD0::fn_8012FFA4(int channel)
{
    // NON-MATCHING: first draft
    int r = 0;
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        if (channel == -1 || c->unk0 == channel) {
            Struct_8012FEBC* q = (Struct_8012FEBC*)operator new(sizeof(Struct_8012FEBC));
            q->unk0 = 0;
            q->unk4 = 0.0f;
            q->unk8 = 0;
            q->unkC = 0;
            Struct_8012FEBC** p = &c->unk18;
            while (*p) {
                p = &(*p)->unk8;
            }
            *p = q;
            if (c->unk24 == 0) {
                c->unk24 = 1;
            }
            r = 1;
        }
    }
    return r;
}

void Class_8012FCD0::fn_80130078(int channel)
{
    // NON-MATCHING: first draft
    fn_80130120(channel);
    fn_801301D0(channel);
    Struct_8012EB44** p = &unk138;
    while (*p) {
        if (channel == -1 || (*p)->unk0 == channel) {
            Struct_8012EB44* c = *p;
            *p = c->unk14;
            unk128.fn_80159770(c->unk0);
            operator delete(c);
        } else {
            p = &(*p)->unk14;
        }
    }
}

void Class_8012FCD0::fn_80130120(int channel)
{
    // NON-MATCHING: first draft
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        if (channel == -1 || c->unk0 == channel) {
            Struct_8012FEBC* q = c->unk18;
            while (q) {
                Struct_8012FEBC* next = q->unk8;
                operator delete(q);
                q = next;
            }
            c->unk18 = 0;
            c->unk1C = 0;
            c->unk24 = 0;
            unk128.fn_8015992C(c->unk0, 0, 0);
        }
    }
}

void Class_8012FCD0::fn_801301D0(int channel)
{
    // NON-MATCHING: first draft
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        if (channel == -1 || c->unk0 == channel) {
            Class_8012EC6C* e = c->unk20;
            while (e) {
                Class_8012EC6C* next = e->unk1C;
                delete e;
                e = next;
            }
            c->unk20 = 0;
        }
    }
}

// Formats into a 0x40-byte name
static void fn_80130278(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_801B8818(buf, 0x40, fmt, args);
    buf[0x3F] = 0;
}

void Class_8012FCD0::fn_v22(Mat& m)
{
    unk158.fn_8018DC18(m);
    m.unk0[3][0] = *(float*)((char*)this + 0x7C);
    m.unk0[3][1] = *(float*)((char*)this + 0x80);
    m.unk0[3][2] = *(float*)((char*)this + 0x84);
}

// A resource of a type, loading the level's mission resources ('minf') if it isn't there yet
void* fn_8013037C(const char* name, const char* list)
{
    void* r = fn_8013C9B0(name, 'body', 0);
    if (!r) {
        void* l = fn_8013C9B0(list, 'minf', 0);
        if (l) {
            int* e = (int*)fn_80170788(l, name);
            if (e) {
                int* p = e + 1;
                fn_8013D1DC((char*)p + *(int*)((char*)p + *p) + *p);
                r = fn_8013C9B0(name, 'body', 0);
            }
        }
    }
    return r;
}

void* fn_8013044C(const char* name, const char* list)
{
    void* r = fn_8013C9B0(name, 'banm', 0);
    if (!r) {
        void* l = fn_8013C9B0(list, 'minf', 0);
        if (l) {
            int* e = (int*)fn_80170788(l, name);
            if (e) {
                int* p = e + 1;
                fn_8013D1DC((char*)p + *(int*)((char*)p + *p) + *p);
                r = fn_8013C9B0(name, 'banm', 0);
            }
        }
    }
    return r;
}
