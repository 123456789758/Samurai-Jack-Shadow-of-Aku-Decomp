#line 2 "c:/ad/jack/src/elem/unk_80147104.cpp"
// The "Super-Deluxe Character Preview Tool" debug menu: a page for an animated model with a
// "Targets..." submenu (the attachment target and the animation channels that are targets) and a
// "Transform..." submenu of float sliders for its position and rotation. All names are
// placeholders (see CLAUDE.md).
#include <new>
#include <map>
#include <set>
#include <math.h>
#include "elem/unk_80149CAC.h"
#include "elem/unk_8008D2AC.h"
#include "elem/mud/unk_8010A5D0.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

Vec4 fn_80185EF4(const Vec& e, int order);           // a rotation from angles
Vec& fn_80186538(Vec& e, const Vec4& q, int order);  // angles from a rotation

// An animation channel (elem/mud/unk_8012E958.cpp)
struct Struct_8012EB44 {
    int unk0;  // id
    char unk4[0x10];
    Struct_8012EB44* unk14;
};

// An animated model (elem/mud/unk_8012E958.cpp)
class Class_8012FCD0 : public Class_80149CAC {
public:
    void fn_8012FE5C(const Vec& pos, const Quat& q);  // places it

    char unk90[0xA8];
    Struct_8012EB44* unk138;  // channels
};

typedef void (*Func_80147104)(void* data);

struct Struct_80147104_Name {
    char unk0[0x40];
};

struct Struct_80147104_Name2 {
    char unk0[0x40];
};

// What the tool works on
struct Struct_80147104 {
    Struct_80147104(Class_8012FCD0* model);

    Class_8012FCD0* unk0;
    Func_80147104 unk4;  // called when something changed
    void* unk8;
    std::map<int, Struct_80147104_Name> unkC;    // models by id
    std::map<int, Struct_80147104_Name2> unk1C;  // attachment points
    int unk2C;          // the attachment model, or -1
    char unk30[0x40];   // the attachment point
    std::set<int> unk70;  // the channels that are targets
};

Struct_80147104::Struct_80147104(Class_8012FCD0* model)
{
    // NON-MATCHING: first draft
    unk4 = 0;
    unk8 = 0;
    unk0 = model;
    unk30[0] = 0;
    unk2C = -1;
}

// A submenu that rebuilds its items when it's opened
class Class_801485BC : public Class_8010DED8 {
public:
    Class_801485BC()
    {
        unk8C = fn_8010E3FC;
        unk90 = 0;
    }
    Class_801485BC(const char* name) : Class_8010DED8(name)
    {
        unk8C = fn_8010E3FC;
        unk90 = 0;
    }
    virtual ~Class_801485BC() {}
    virtual void fn_8010DAC8() { fn_80148420(unk94); }
    virtual int fn_v07(int open)
    {
        fn_80148420(open);
        return open;
    }
    virtual void fn_80148420(int open) {}
};

// A float slider
class Class_801487F0 : public Class_8010DED8 {
public:
    typedef void (*Func)(Class_801487F0* item, int data);

    Class_801487F0()
    {
        unkA4 = 0.0f;
        unkA8 = -3.4028235e38f;
        unkAC = 3.4028235e38f;
        unkB0 = 5.0f;
        unk8C = (Func_8010DED8)fn_801487A4;
        unk90 = 0;
        unk98 = 0;
        unk9C = 0;
        unkB4 = 0;
    }
    Class_801487F0(const char* name, float v, float min, float max, float step, int wrap) : Class_8010DED8(name)
    {
        unkA8 = min;
        unkAC = max;
        unkB0 = step;
        unkB4 = wrap;
        unk98 = 0;
        unk9C = 0;
        fn_80148924(v);
        unk90 = 0;
        unk8C = (Func_8010DED8)fn_801487A4;
    }
    virtual ~Class_801487F0()
    {
        // NON-MATCHING: first draft
    }

    static void fn_801486D8(float* pad, int data);
    static void fn_801487A4(Class_801487F0* item);
    float fn_801487F0_inline(float v)  // clamps or wraps a value
    {
        if (!unkB4) {
            float r = unkA8;
            if (v > unkA8) {
                r = unkAC;
                if (v < unkAC) {
                    r = v;
                }
            }
            return r;
        }
        float range = unkAC - unkA8;
        float r = fmodf(v - unkA8, range);
        if (r < 0.0f) {
            r += range;
        }
        return r + unkA8;
    }
    void fn_80148924(float v)
    {
        // NON-MATCHING: first draft
        float old = unkA4;
        unkA4 = fn_801487F0_inline(v);
        if (unk98 && unkA4 != old) {
            unk98(this, unk9C);
        }
    }
    void fn_801489F4(float min)
    {
        float old = unkA4;
        unkA8 = min;
        unkA4 = fn_801487F0_inline(old);
        if (unk98 && unkA4 != old) {
            unk98(this, unk9C);
        }
    }
    void fn_80148AD0(float max)
    {
        float old = unkA4;
        unkAC = max;
        unkA4 = fn_801487F0_inline(old);
        if (unk98 && unkA4 != old) {
            unk98(this, unk9C);
        }
    }
    void fn_80148B9C(int wrap) { unkB4 = wrap; }
    void fn_80148BA4(float step) { unkB0 = step; }
    void fn_80148BAC(Func f, int data)
    {
        unk9C = data;
        unk98 = f;
    }

    Func unk98;  // called when the value changes
    int unk9C;
    float unkA0;  // the value when it was chosen
    float unkA4;  // value
    float unkA8;  // min
    float unkAC;  // max
    float unkB0;  // step
    int unkB4;    // wraps around
};

static void fn_80148BB8(Class_8010DED8* item, Struct_80147104* s);
static void fn_80148BFC(Class_8010DED8* item, Struct_80147104* s);
static void fn_80148CB8(Class_8010DED8* item, Struct_80147104* s);

// "Targets..."
class Class_80148D38 : public Class_801485BC {
public:
    Class_80148D38(Struct_80147104* s) : Class_801485BC("Targets...") { unk98 = s; }
    virtual ~Class_80148D38()
    {
        // NON-MATCHING: first draft
    }
    virtual void fn_80148420(int open);

    Struct_80147104* unk98;
};

// "Transform...": position and rotation (in degrees)
class Class_80148E4C : public Class_801485BC {
public:
    Class_80148E4C(Struct_80147104* s) : Class_801485BC("Transform...") { unk98 = s; }
    virtual ~Class_80148E4C()
    {
        // NON-MATCHING: first draft
    }
    virtual void fn_80148420(int open);
    void fn_80147390();  // reads them from the model
    void fn_80148EAC()   // places the model
    {
        // NON-MATCHING: first draft
        Vec p(unk9C[0], unk9C[1], unk9C[2]);
        Vec e(unk9C[3] * 0.017453292f, unk9C[4] * 0.017453292f, unk9C[5] * 0.017453292f);
        Vec4 q = fn_80185EF4(e, 0);
        unk98->unk0->fn_8012FE5C(p, (const Quat&)q);
    }

    Struct_80147104* unk98;
    float unk9C[6];
};

// The tool's page
class Class_801484B8 : public Class_8010AC9C {
public:
    Class_801484B8(Struct_80147104* s);
    virtual void fn_8010E378();

    Struct_80147104* unk178;
};

void Class_80148D38::fn_80148420(int open)
{
    // NON-MATCHING: first draft
    fn_8010A5D0();
    if (open) {
        Struct_80147104* s = unk98;
        Class_8008D2AC<100> name;
        const char* model = "<none>";
        std::map<int, Struct_80147104_Name>::iterator it = s->unkC.find(s->unk2C);
        if (it != s->unkC.end()) {
            model = (*it).second.unk0;
        }
        name.fn_8008D2AC("Attachment model: %s", model);
        fn_8010A660(new Class_8010DED8(name.unk0));
        const char* point = unk98->unk30;
        if (!*point) {
            point = "<none>";
        }
        name.fn_8008D2AC("Attachment point: %s", point);
        fn_8010A660(new Class_8010DED8(name.unk0));
        Class_8010DED8* item = new Class_8010DED8("Clear attachment target");
        item->unk8C = (Func_8010DED8)fn_80148BB8;
        item->unk90 = (int)unk98;
        fn_8010A660(item);
        item = new Class_8010DED8("Set all anim targets");
        item->unk8C = (Func_8010DED8)fn_80148BFC;
        item->unk90 = (int)unk98;
        fn_8010A660(item);
        item = new Class_8010DED8("Clear all anim targets");
        item->unk8C = (Func_8010DED8)fn_80148CB8;
        item->unk90 = (int)unk98;
        fn_8010A660(item);
    }
}

void Class_80148E4C::fn_80147390()
{
    // NON-MATCHING: first draft
    const Vec& p = unk98->unk0->unk7C;
    float x = p.unk0;
    float y = p.unk4;
    float z = p.unk8;
    Quat q = unk98->unk0->fn_8014A354();
    Vec e;
    fn_80186538(e, (const Vec4&)q, 0);
    e.unk0 *= 57.295776f;
    e.unk4 *= 57.295776f;
    e.unk8 *= 57.295776f;
    unk9C[0] = x;
    unk9C[5] = e.unk8;
    unk9C[1] = y;
    unk9C[2] = z;
    unk9C[3] = e.unk0;
    unk9C[4] = e.unk4;
}

// a transform slider changed
static void fn_80147458(Class_801487F0* item, int data)
{
    // NON-MATCHING: first draft
    float* f = (float*)data;
    Class_80148E4C* t = (Class_80148E4C*)item->unkC;
    int i = f - t->unk9C;
    const char* axes[3] = {"X", "Y", "Z"};
    const char* kinds[2] = {"Translate", "Rotate"};
    Class_8008D2AC<100> name;
    *f = item->unkA4;
    name.fn_8008D2AC("%s %s: %.2f", kinds[i / 3], axes[i % 3], *f);
    *(Struct_8010DA44*)item->unk20 = *(Struct_8010DA44*)name.unk0;
    if (t->unk94) {
        t->fn_80148EAC();
    }
}

void Class_80148E4C::fn_80148420(int open)
{
    // NON-MATCHING: first draft
    fn_8010A5D0();
    if (open) {
        fn_80147390();
        for (int i = 0; i < 6; i++) {
            Class_801487F0* item;
            if ((unsigned)(i - 3) < 3) {
                item = new Class_801487F0("", unk9C[i], -180.0f, 180.0f, 120.0f, 1);
            } else {
                item = new Class_801487F0("", unk9C[i], -3.4028235e38f, 3.4028235e38f, 2.0f, 0);
            }
            fn_8010A660(item);
            item->fn_80148BAC(fn_80147458, (int)&unk9C[i]);
            fn_80147458(item, (int)&unk9C[i]);
        }
    }
}

// tells the tool that something changed
static void fn_80148484(Struct_80147104* s)
{
    if (s->unk4) {
        s->unk4(s->unk8);
    }
}

static void fn_80148F94(void* data)
{
    static_cast<Class_801484B8*>(data)->fn_8010E378();
}

static void fn_80148FC8(Class_8010DED8* item)
{
    // NON-MATCHING: first draft
    Class_80107B24_Ref<Class_8010AC9C> page(item->fn_8010E4E0());
    page->unk170->fn_8010C294(page);
}

Class_801484B8::Class_801484B8(Struct_80147104* s)
{
    // NON-MATCHING: first draft
    unk178 = s;
    s->unk4 = fn_80148F94;
    unk178->unk8 = this;
    fn_8010AA38("Super-Deluxe Character Preview Tool");
    unk164 = 0;
    unk160 = fn_80148FC8;
    fn_8010A660(new Class_80148D38(unk178));
    fn_8010A660(new Class_80148E4C(unk178));
}

void Class_801484B8::fn_8010E378()
{
    int line = unk144;
    Class_8010DED8::fn_8010E378();
    fn_8010B9C8(0);
    fn_8010B9C8(line - unk144);
}

void Class_801487F0::fn_801486D8(float* pad, int data)
{
    // NON-MATCHING: first draft
    Class_801487F0* item = (Class_801487F0*)data;
    if (pad[4] != 0.0f) {
        item->fn_80148924(item->unkA0);
    }
    if (pad[4] == 0.0f && pad[3] == 0.0f) {
        item->fn_80148924(pad[1] * pad[0] * item->unkB0 + item->unkA4);
    } else {
        Class_8010AC9C* page = item->fn_8010E4E0();
        page->fn_8010E578();
        item->fn_8010E328(item == page->unk13C.fn_801960B8_inline2());
    }
}

void Class_801487F0::fn_801487A4(Class_801487F0* item)
{
    item->unkA0 = item->unkA4;
    item->fn_8010E4E0()->fn_8010E56C(fn_801486D8, (int)item);
    item->unk84 = 6;
}

static void fn_80148BB8(Class_8010DED8* item, Struct_80147104* s)
{
    s->unk2C = -1;
    s->unk30[0] = 0;
    fn_80148484(s);
}

static void fn_80148BFC(Class_8010DED8* item, Struct_80147104* s)
{
    s->unk70.clear();
    for (Struct_8012EB44* c = s->unk0->unk138; c; c = c->unk14) {
        s->unk70.insert(c->unk0);
    }
    fn_80148484(s);
}

static void fn_80148CB8(Class_8010DED8* item, Struct_80147104* s)
{
    s->unk70.clear();
    fn_80148484(s);
}

#include "elem/unk_static48.h"
