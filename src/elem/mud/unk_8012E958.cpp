#line 2 "c:/ad/jack/src/elem/mud/unk_8012E958.cpp"
// An animated model in the world: a simulated, renderable set of models ('body') with animation
// channels, each with a queue of animations ('banm') and effects attached to it. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <stdarg.h>
#include <bitset>
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/bent/unk_80182A08.h"
#include "elem/unk_8008D2AC.h"
#include "game/unk_800F0768.h"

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
ELEM_RESTYPE('minf', 1, 8);

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);
void* fn_80170788(char* list, const char* name);  // a model's entry in an "animlist"
void fn_8013D1DC(const char* name);
void fn_8014A62C(Class_80149CAC* obj, const Vec& pos, Struct_80132914_Zone* cell);
Struct_800FB90C fn_8014A850(Class_80149CAC* obj);  // its cell

// A set of models (elem/unk_801592AC.cpp)
class Class_80159690 {
public:
    Class_80159690(Class_80192DE8* mgr);
    void fn_80159560(float t);
    int fn_801596AC(int id, void* res, int parent, const char* bone);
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
    std::bitset<128> unk4;   // what to draw: 0 the model, 1 the joints' links, then the
                             // attachment points and the joints
    Struct_8012EB44* unk14;
    Struct_8012FEBC* unk18;  // queue
    Struct_8012FEBC* unk1C;  // playing
    Class_8012EC6C* unk20;   // effects
    int unk24;               // 0 idle, 1 playing, 2 done
};

class Class_8012FCD0 : public Class_8014A6C8 {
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
    Struct_800FB90C id = fn_8014A850(unk14);
    Class_80107BB0_Vec4 v;
    if (id.fn_800FB868_inline()) {
        v.fn_80107BB0_inline2(id);
    }
    out = v;
}

static inline void operator-=(Vec& a, const Vec& b)
{
    a.unk0 -= b.unk0;
    a.unk4 -= b.unk4;
    a.unk8 -= b.unk8;
}

static inline void operator+=(Vec& a, const Vec& b)
{
    a.unk0 += b.unk0;
    a.unk4 += b.unk4;
    a.unk8 += b.unk8;
}

void Class_8012FCD0::fn_8012EA68()
{
    unk140.fn_80039DD0();
    unk140.fn_8017EA60(Class_80149CAC::unk7C);
    Vec d(2.0f, 2.0f, 2.0f);
    unk140.unk0 -= d;
    unk140.unkC += d;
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
    switch (unk168) {
    case -1:
        c->unk0 = 0;
        break;
    case 0:
        c->unk0 = 1;
        break;
    default:
        c->unk0 = unk168 + 1;
        break;
    }
    c->unk14 = unk138;
    c->unk24 = 0;
    c->unk4.set(0);
    c->unk1C = 0;
    c->unk20 = 0;
    c->unk18 = 0;
    if (!unk128.fn_801596AC(c->unk0, res, (int)a, (const char*)b)) {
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
        if (channel == c->unk0) {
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
            Struct_800FB90C id = fn_8014A850(this);
            Class_80107BB0_Vec4 v;
            if (id.fn_800FB868_inline()) {
                v.fn_80107BB0_inline2(id);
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
                if (q->unk0) {
                    fn_800F13A0(model, q->unk0, q->unkC ? 4 : 5);
                } else {
                    c->unk24 = 2;
                    if (!state) {
                        state = 1;
                    }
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
void fn_8016A9DC(const Mat& m, int a);  // loads the model matrix (elem/rancid/gamecube/rancid.cpp)
void fn_8015AED4(const Vec& a, const Vec& b, const Vec4& color);  // a debug line (elem/unk_8015AE30.cpp)
void fn_8015B408(const Vec& c, const Vec& r, const Vec4& color);  // a debug ellipsoid
extern Mat lbl_8037F130;  // the view

static inline Mat fn_801338EC_inline(const Mat& a, const Mat& b)
{
    Mat t;
    PSMTX44Concat(a.unk0, b.unk0, t.unk0);
    return t;
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, a.unk8 + b.unk8);
}

void Class_8012FCD0::fn_801338EC(int what, const void* arg)
{
    // NON-MATCHING: first draft
    Mat m;
    fn_v22(m);
    float alpha = 1.0f;
    float lod = 0.0f;
    for (Struct_8012EB44* c = unk138; c; c = c->unk14) {
        Class_800F0F28* model = (Class_800F0F28*)unk128.fn_8015A12C(c->unk0);
        if (what & 1) {
            if (c->unk4.test(0)) {
                fn_8016A9DC(m, 0);
                model->fn_800F2F94(alpha, lod, this, 0, 0);
            }
            {
                Class_8008D2AC<64> s;
                int n = model->fn_800F536C();
                for (int i = 0; i < n; i++) {
                    if (!c->unk4.test(i + 2)) {
                        continue;
                    }
                    const Struct_800F4A60& a = model->unk4C[i];
                    Mat r;
                    Quat(*(const Quat*)&a.unk4.unk0[0]).fn_8018DC18(r);
                    r.fn_80194C2C_inline2(Vec(*(const Vec*)&a.unk4.unk0[8]));
                    fn_8016A9DC(fn_801338EC_inline(m, r), 0);
                    Vec sc(*(const Vec*)&a.unk4.unk0[4]);
                    float rad = a.unk4.unk0[11];
                    int sel = a.unk4.unk0[7] >= 0.5f;
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), Vec(sc.unk0 * 0.25f, 0.0f, 0.0f), Vec4(1.0f, 0.0f, 0.0f, 1.0f));
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, sc.unk4 * 0.25f, 0.0f), Vec4(0.0f, 1.0f, 0.0f, 1.0f));
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, 0.0f, sc.unk8 * 0.25f), Vec4(0.0f, 0.0f, 1.0f, 1.0f));
                    if (rad > 0.0f) {
                        fn_8015B408(Vec(0.0f, 0.0f, 0.0f), sc * rad, Vec4(0.0f, 1.0f, 1.0f, 1.0f));
                    }
                    s.fn_8008D2AC("%s%s", (const char*)a.unk0 + a.unk0->unk0, sel ? "*" : "");
                    fn_80182A08(fn_8018310C(), Vec(-0.25f, -0.25f, -0.25f), s.unk0,
                                Class_80182A08_Color(1.0f, 1.0f, 1.0f, 1.0f), lbl_8037F130);
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), Vec(-0.25f, -0.25f, -0.25f), Vec4(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }
            int k = model->fn_800F536C() + 2;
            int n = model->fn_800F5360();
            for (int j = 0; n > j; j++) {
                const Struct_800F5360& jt = model->unk48[j];
                int parent = jt.unkB0->unk8;
                if (parent != -1) {
                    fn_8016A9DC(fn_801338EC_inline(model->unk48[parent].unk40, m), 0);
                } else {
                    fn_8016A9DC(m, 0);
                }
                Vec p(jt.unk0.unk0[3][0], jt.unk0.unk0[3][1], jt.unk0.unk0[3][2]);
                Vec x(jt.unk0.unk0[0][0], jt.unk0.unk0[0][1], jt.unk0.unk0[0][2]);
                Vec y(jt.unk0.unk0[1][0], jt.unk0.unk0[1][1], jt.unk0.unk0[1][2]);
                Vec z(jt.unk0.unk0[2][0], jt.unk0.unk0[2][1], jt.unk0.unk0[2][2]);
                if (c->unk4.test(k + j)) {
                    fn_8015AED4(p, p + x * 0.1f, Vec4(1.0f, 0.0f, 0.0f, 1.0f));
                    fn_8015AED4(p, p + y * 0.1f, Vec4(0.0f, 1.0f, 0.0f, 1.0f));
                    fn_8015AED4(p, p + z * 0.1f, Vec4(0.0f, 0.0f, 1.0f, 1.0f));
                    fn_80182A08(fn_8018310C(), Vec(0.0f, 0.0f, -0.5f), (const char*)jt.unkB0 + jt.unkB0->unk0,
                                Class_80182A08_Color(1.0f, 1.0f, 1.0f, 1.0f), lbl_8037F130);
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, 0.0f, -0.5f), Vec4(0.5f, 0.5f, 1.0f, 1.0f));
                }
                if (jt.unkB9 && c->unk4.test(1)) {
                    fn_8015AED4(Vec(0.0f, 0.0f, 0.0f), p, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }
        }
        if ((what & 4) && c->unk4.test(0)) {
            fn_8016A9DC(m, 0);
            model->fn_800F2F94(alpha, lod, this, 1, 0);
        }
    }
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
    fn_80191558_inline6();
    Class_80133938::unk78_r = 5;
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
    fn_8014A62C(this, pos, (Struct_80132914_Zone*)cell);
    fn_8012EA68();
}

void Class_8012FCD0::fn_8012FE5C(const Vec& pos, const Quat& q)
{
    fn_8012FDFC(pos, q, unk78);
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
    vsnprintf(buf, 0x40, fmt, args);
    buf[0x3F] = 0;
}

void Class_8012FCD0::fn_v22(Mat& m)
{
    unk158.fn_8018DC18(m);
    m.fn_80194C2C_inline2(Class_80149CAC::unk7C);
}

// A resource of a type, loading the level's mission resources ('minf') if it isn't there yet
// A self-relative offset: the address it points to
static inline const char* fn_8013037C_rel(const void* p)
{
    return (const char*)p + *(const int*)p;
}

void* fn_8013037C(const char* name, const char* list)
{
    void* r = fn_8013C9B0(name, 'body', 0);
    if (!r) {
        void* l = fn_8013C9B0(list, 'minf', 0);
        if (l) {
            int* e = (int*)fn_80170788((char*)l, name);
            if (e) {
                fn_8013D1DC(fn_8013037C_rel(fn_8013037C_rel(e + 1)));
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
            int* e = (int*)fn_80170788((char*)l, name);
            if (e) {
                fn_8013D1DC(fn_8013037C_rel(fn_8013037C_rel(e + 1)));
                r = fn_8013C9B0(name, 'banm', 0);
            }
        }
    }
    return r;
}
