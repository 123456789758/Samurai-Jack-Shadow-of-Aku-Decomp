#line 2 "c:/ad/jack/src/elem/mud/effectnode.cpp"
// A node that runs an effect (an effect graph and its sound) while its scale is set, and the
// effect control node an effect graph uses to stop itself. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <stdarg.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
#include "elem/mud/unk_80116DBC.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80119DF0.h"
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

class Class_8013EA5C;
void* fn_8000E418(const char* name, Class_8013EA5C* a);
void* fn_8006CAE0(const char* name, Class_8013EA5C* a);
void fn_8004E8B8(char* buf, const char* fmt, ...);
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);
void fn_80195D10(const Mat& m, const Vec& in, Vec4& out);
Class_80107BB0_Vec4 fn_80107BB0(Class_80110DEC* n);

// Class_80181E2C (elem/bent): a profiling scope
class Class_80181E2C {
public:
    Class_80181E2C(const char* file, int line, const char* func);
    ~Class_80181E2C();

    char unk0[0x18];
};

class Class_80158928 : public Class_800FD498, public Class_800FDA70 {
public:
    Class_80158928();
    virtual ~Class_80158928();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_8010E930(std::vector<char>& out);
    virtual int fn_8010EB24(Struct_8010EB24& in);
    virtual void fn_v06(unsigned long flags);
    virtual int fn_80110A04();

    virtual void fn_800FDAEC(Mat& m);
    virtual void fn_v02(Class_80107BB0_Vec4& out);
    virtual void fn_800FDAF0(float* v);
    virtual void fn_800FDAF4(const float* v);
    virtual int fn_800FDAD4(const char* name);
    virtual void fn_800FDADC(int bone, Struct_800FDADC* out);

    const char* unk2C;          // the effect's name
    Class_800FE1A0 unk30;
    void* unk3C;                // the effect graph resource
    void* unk40;                // the sound
    Class_801960B8_Ref<Class_800FDA70> unk44;  // the parent (in its list)
    int unk4C;
    int unk50;                  // running
    int unk54;                  // saved: running
};

int Class_80158928::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    const int* p = (const int*)((char*)unk14 + 0x28);
    unk2C = (const char*)p + *p;
    if (!unk2C) {
        return 0;
    }
    unk3C = fn_8000E418(unk2C, 0);
    Struct_80119DF0_Name buf;
    fn_8004E8B8(buf.unk0, "%s_sfx", unk2C);
    unk40 = fn_8006CAE0(buf.unk0, 0);
    unk44.fn_801960B8_inline3(*(Class_801960B8**)ctx);
    return 1;
}

void Class_80158928::fn_v06(unsigned long flags)
{
    // NON-MATCHING: 15 of 236 instructions differ, starting before the call to
    // Class_800FE1A0::fn_800FDB24.
    Class_80181E2C scope("c:/ad/jack/src/elem/mud/effectnode.cpp", 65, "updateNode");
    if (!unk54) {
        return;
    }
    if (flags & 0x11) {
        int on = 0;
        if (unk8[4] != 0.0f) {
            on = fn_800FD568() != 0.0f;
        }
        int changed = unk50 != on;
        unk50 = on;
        if (!changed) {
            return;
        }
        if (on) {
            unsigned long f = unk8[9] != 0.0f;
            if (unk8[10] != 0.0f) {
                f |= 2;
            }
            if (*(void**)((char*)Class_80110DEC::unk0 + 0x44) == lbl_803C020C->unkB8) {
                f |= 8;
            }
            if (!unk3C) {
                unk3C = fn_8000E418(unk2C, 0);
            }
            if (!unk40) {
                char buf[0x104];
                buf[0] = 0;
                fn_8004E8B8(buf, "%s_sfx", unk2C);
                unk40 = fn_8006CAE0(buf, 0);
            }
            if (unk3C || unk40) {
                Class_80107BB0_Vec4 cells = fn_80107BB0(this);
                unk30.fn_800FDB24(unk3C, unk40, &cells, f, this, 0, lbl_803C020C->scheduler,
                                 Class_80110DEC::unk0->unk10_b);
            }
            fn_80110D58(0x60);
            if (!unk30.fn_800FE5E0()) {
                unk8[7] += 1.0f;
                if (unk4C) {
                    unk8[8] = 1.0f;
                }
            }
        } else {
            if (!unk30.fn_800FE5E0()) {
                unk30.fn_800FDDC8();
            }
        }
    }
    if (!unk30.fn_800FE5E0()) {
        if ((flags & 0x20) && unk8[5] != 0.0f) {
            unk30.fn_800FE3B8(0);
        }
        if ((flags & 0x40) && unk8[6] != 0.0f) {
            unk30.fn_800FE404();
        }
    }
    if (unk4C && unk8[8] != 0.0f) {
        if (unk30.fn_800FE5E0()) {
            unk8[8] = 0.0f;
        } else {
            fn_80110D58(0x80000000);
        }
    }
}

void Class_80158928::fn_v02(Class_80107BB0_Vec4& out)
{
    Class_80107BB0_Vec4 v = fn_80107BB0(this);
    out = v;
}

void Class_80158928::fn_8010E930(std::vector<char>& out)
{
    if (unk30.fn_800FE5E0()) {
        unk54 = 0;
    }
    Class_800FD498::fn_8010E930(out);
    out.insert(out.end(), (char*)&unk54, (char*)(&unk54 + 1));
}

// The effect control node
class Class_80158E94 : public Class_80110DEC {
public:
    Class_80158E94();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual int fn_801109FC();
};

void Class_80158E94::fn_v06(unsigned long flags)
{
    float* a = unk8;
    if (a[2] != 0.0f || (a[0] != 0.0f && a[1] != 0.0f)) {
        unk0->fn_801115E0(1);
    }
    if ((flags & 8) && unk8[3] != 0.0f) {
        Class_80156C58* g = (Class_80156C58*)unk0->fn_80110CDC();
        if (g) {
            g->fn_80157BDC(0);
        }
    }
    if (flags & 0xFFC000) {
        Class_80156C58* g = (Class_80156C58*)unk0->fn_80110CDC();
        if (g) {
            Class_800FDA70* p = (Class_800FDA70*)g->unk68.unk0;
            if (p) {
                float v[10];
                const float* s = unk8 + 14;
                for (int i = 0; i < 10; i++) {
                    v[i] = s[i];
                }
                p->fn_800FDAF4(v);
            }
        }
    }
}

void fn_801588FC()
{
}

int Class_80158928::fn_80110A04()
{
}

int Class_80158E94::fn_801109FC()
{
    return (int)this;
}

Class_80158928::Class_80158928() : unk2C(0), unk4C(0), unk50(0), unk54(1)
{
}

Class_80158928::~Class_80158928()
{
}

// Formats into a 0x104-byte path
static void fn_80158A4C(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    buf[0x103] = 0;
}

int Class_80158928::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F7C(ctx)) {
        return 0;
    }
    unk4C = fn_801110B4(8);
    return 1;
}

// A bone of the effect graph (1..), or of the parent (0x10000..)
int Class_80158928::fn_800FDAD4(const char* name)
{
    Class_80110DEC* n = (Class_80110DEC*)Class_80110DEC::unk0->fn_801116B4(name);
    if (n) {
        return (unsigned short)n->unk4 + 1;
    }
    Class_800FDA70* p = (Class_800FDA70*)unk44.unk0;
    if (p) {
        int b = p->fn_800FDAD4(name);
        return b > 0 ? b + 0x10000 : 0;
    }
    return 0;
}

void Class_80158928::fn_800FDADC(int bone, Struct_800FDADC* out)
{
    if (bone <= 0) {
        return;
    }
    if (bone < 0x10000) {
        Class_8011BA24* x = Class_80110DEC::unk0->fn_80111374(bone - 1)->fn_801109DC();
        if (x) {
            x->fn_80116EF4(out);
        }
    } else {
        Class_800FDA70* p = (Class_800FDA70*)unk44.unk0;
        if (p) {
            p->fn_800FDADC(bone - 0x10000, out);
        }
    }
}

void Class_80158928::fn_800FDAEC(Mat& m)
{
    // NON-MATCHING: the original fills the vector at 0x8(r1) frame-relative and passes its address
    // straight in r4; ours fills it through the copy constructor's this (r8)
    m = fn_800FD588();
    Vec v(*(const Vec*)(unk8 + 1));
    fn_80195D10(m, v, *(Vec4*)m.unk0[3]);
}

void Class_80158928::fn_800FDAF0(float* v)
{
    for (int i = 11; i < 21; i++) {
        *v++ = unk8[i];
    }
}

void Class_80158928::fn_800FDAF4(const float* v)
{
    for (int i = 0; i < 10; i++) {
        fn_80111008(i + 0x15, *v++);
    }
    fn_80110D58(0x80000000);
}

// Reads up to size bytes and returns how many it read (the node graph's copy,
// elem/mud/nodegraph.cpp)
static inline unsigned long fn_80158928_read(Struct_8010EB24& in, void* dst, unsigned long size)
{
    unsigned long n = size;
    if (n > (unsigned long)(in.unk4 - in.unk0)) {
        n = in.unk4 - in.unk0;
    }
    char* d = (char*)dst;
    const char* e = in.unk0 + n;
    while (in.unk0 < e) {
        *d++ = *in.unk0++;
    }
    return n;
}

int Class_80158928::fn_8010EB24(Struct_8010EB24& in)
{
    int ok = Class_800FD498::fn_8010EB24(in);
    return fn_80158928_read(in, &unk54, 4) == 4 && ok;
}

Class_80158E94::Class_80158E94()
{
}

int Class_80158E94::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    return 1;
}

void* fn_80158F28(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'node', a);
}

void* fn_80158F54(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

#include "elem/unk_static88.h"
