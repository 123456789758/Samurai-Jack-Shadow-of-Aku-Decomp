#line 2 "c:/ad/jack/src/elem/mud/unk_800FDB24.cpp"
// A handle to a running effect graph and its sound ("<name>_sfx"). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <stdarg.h>
#include "elem/mud/unk_80119DF0.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/unk_800FDB24.h"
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

struct Struct_803C020C {
    char unk0[0xB0];
    Class_80192DE8* unkB0;
    char unkB4[0x4];
    void* unkB8;
    void* unkBC;
};

extern Struct_803C020C* lbl_803C020C;

void fn_801451FC(void* sound, int a, int b, const Vec& pos);
class Class_8013EA5C;
void* fn_8006CAE0(const char* name, Class_8013EA5C* a);
void* fn_8000E418(const char* name, Class_8013EA5C* a);
void fn_8004E8B8(char* buf, const char* fmt, ...);
int fn_80111634(Class_8011127C* g);
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);

// The parent's matrix (its first virtual function)
void Class_800FE1A0::fn_800FDB24(void* res, void* sound, const Class_80107BB0_Vec4* cells,
                                 unsigned long flags, Class_800FDA70* parent, const Mat* m,
                                 Class_80192DE8* mgr, int priority)
{
    fn_800FDDC8();
    if (!res && !sound) {
        return;
    }
    if (sound) {
        if (parent || m) {
            Mat mm;
            if (m) {
                mm = *m;
            } else {
                mm = lbl_8038AE7C;
                parent->fn_800FDAEC(mm);
            }
            fn_801451FC(sound, 0x20, 0, *(const Vec*)mm.unk0[3]);
        } else {
            fn_801451FC(sound, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        }
    }
    if (res) {
        void* scene = flags & 8 ? lbl_803C020C->unkB8 : lbl_803C020C->unkBC;
        Class_80156C58* g = new Class_80156C58(mgr, priority);
        if (g && g->fn_80156F3C(res, cells, parent, scene, m)) {
            unk8 = flags;
            Ref::operator=(g);
            if (flags & 4) {
                g->fn_801115E0(4);
            }
        }
    }
}

inline Class_80156C58* Class_800FE1A0::fn_800FE1A0_inline()
{
    return static_cast<Class_80156C58*>(fn_801960B8_inline2());
}

void Class_800FE1A0::fn_800FDDC8()
{
    if (!fn_800FE1A0_inline()) {
        return;
    }
    if (unk8 & 1) {
        fn_800FE1A0_inline()->fn_80157B88(0);
    }
    if (unk8 & 2) {
        fn_800FE1A0_inline()->fn_80157BDC(0);
    }
    Ref::operator=(0);
    unk8 = 0;
}

Class_800FE1A0::Class_800FE1A0()
{
    unk8 = 0;
}

Class_800FE1A0::~Class_800FE1A0()
{
    fn_800FDDC8();
}

void Class_800FE1A0::fn_800FE22C(const char* name, const Class_80107BB0_Vec4* cells,
                                 unsigned long flags, Class_800FDA70* parent, const Mat* m,
                                 Class_80192DE8* mgr, int priority)
{
    if (name && *name) {
        Struct_80119DF0_Name buf;
        fn_8004E8B8(buf.unk0, "%s_sfx", name);
        void* sound = fn_8006CAE0(buf.unk0, 0);
        fn_800FDB24(fn_8000E418(name, 0), sound, cells, flags, parent, m, mgr, priority);
    }
}

void Class_800FE1A0::fn_800FE2E8(const char* name, const Class_80107BB0_Vec4* cells,
                                 unsigned long flags, Class_800FDA70* parent, const Mat* m,
                                 int priority)
{
    if (priority == -1) {
        priority = 9;
    }
    Class_80192DE8* mgr = lbl_803C020C->unkB0;
    if (name && *name) {
        Struct_80119DF0_Name buf;
        fn_8004E8B8(buf.unk0, "%s_sfx", name);
        void* sound = fn_8006CAE0(buf.unk0, 0);
        fn_800FDB24(fn_8000E418(name, 0), sound, cells, flags, parent, m, mgr, priority);
    }
}

void Class_800FE1A0::fn_800FE3B8(int a)
{
    if (fn_800FE1A0_inline()) {
        fn_800FE1A0_inline()->fn_80157B88(a);
    }
}

void Class_800FE1A0::fn_800FE404()
{
    if (fn_800FE1A0_inline()) {
        fn_800FE1A0_inline()->fn_80157BDC(0);
    }
}

void Class_800FE1A0::fn_800FE454(const Mat& m)
{
    if (fn_800FE1A0_inline()) {
        fn_800FE1A0_inline()->fn_80157C70(m);
    }
}

void Class_800FE1A0::fn_800FE4A0(const Class_80107BB0_Vec4& cells)
{
    if (fn_800FE1A0_inline()) {
        fn_800FE1A0_inline()->fn_8015710C(cells);
    }
}

void Class_800FE1A0::fn_800FE4EC(const char* bone)
{
    if (fn_800FE1A0_inline()) {
        fn_800FE1A0_inline()->fn_80157C9C(bone);
    }
}

int Class_800FE1A0::fn_800FE538()
{
    if (fn_800FE1A0_inline()) {
        return fn_80111634(fn_800FE1A0_inline());
    }
    return 0;
}

Class_80110DEC* Class_800FE1A0::fn_800FE58C(const char* name)
{
    if (fn_800FE1A0_inline()) {
        return (Class_80110DEC*)fn_800FE1A0_inline()->fn_801116B4(name);
    }
    return 0;
}

bool Class_800FE1A0::fn_800FE5E0()
{
    return fn_800FE1A0_inline() == 0;
}

Class_80156C58* Class_800FE1A0::fn_800FE600()
{
    return fn_800FE1A0_inline();
}

// Formats into a 0x104-byte path
void fn_800FE61C(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    buf[0x103] = 0;
}

void* fn_800FE6D0(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'wave', a);
}

void* fn_800FE6FC(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'node', a);
}

#include "elem/unk_static48.h"
#include "elem/unk_static88.h"
