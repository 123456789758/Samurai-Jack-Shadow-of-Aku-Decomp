#line 2 "c:/ad/jack/src/elem/mud/unk_800FDB24.cpp"
// A handle to a running effect graph and its sound ("<name>_sfx"). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <stdarg.h>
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
extern "C" int fn_801B8818(char* buf, unsigned long size, const char* fmt, va_list args);  // vsnprintf

void fn_801451FC(void* sound, int a, int b, const Vec& pos);
void* fn_8006CAE0(const char* name, int a);
void* fn_8000E418(const char* name, int a);
void fn_8004E8B8(char* buf, const char* fmt, ...);
int fn_80111634(Class_8011127C* g);
void* fn_8013C9B0(const char* name, unsigned long tag, int a);

// The parent's matrix (its first virtual function)
void Class_800FE1A0::fn_800FDB24(void* res, void* sound, const Class_80107BB0_Vec4* cells,
                                 unsigned long flags, Class_800FDA70* parent, const Mat* m,
                                 Class_80192DE8* mgr, int priority)
{
    // NON-MATCHING: first draft
    fn_800FDDC8();
    if (!res && !sound) {
        return;
    }
    if (sound) {
        if (!parent && !m) {
            fn_801451FC(sound, 0, 0, Vec(0.0f, 0.0f, 0.0f));
        } else {
            Mat mm;
            if (!m) {
                mm = lbl_8038AE7C;
                parent->fn_800FDAEC(mm);
            } else {
                mm = *m;
            }
            fn_801451FC(sound, 0x20, 0, *(const Vec*)mm.unk0[3]);
        }
    }
    if (res) {
        void* scene = flags & 8 ? lbl_803C020C->unkB8 : lbl_803C020C->unkBC;
        Class_80156C58* g = new Class_80156C58(mgr, priority);
        if (g && g->fn_80156F3C(res, cells, parent, scene, m)) {
            unk8 = flags;
            Class_801960B8* list = g;
            if (unk0) {
                Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
                while (*link != this) {
                    link = &(*link)->unk4;
                }
                *link = unk4;
            }
            if (list) {
                unk0 = list;
                unk4 = list->unk0;
                list->unk0 = this;
            } else {
                unk0 = 0;
                unk4 = 0;
            }
            if (flags & 4) {
                g->fn_801115E0(4);
            }
        }
    }
}

void Class_800FE1A0::fn_800FDDC8()
{
    // NON-MATCHING: first draft
    if (!fn_800FE1A0_inline()) {
        return;
    }
    if (unk8 & 1) {
        fn_800FE1A0_inline()->fn_80157B88(0);
    }
    if (unk8 & 2) {
        fn_800FE1A0_inline()->fn_80157BDC(0);
    }
    if (unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
        while (*link != this) {
            link = &(*link)->unk4;
        }
        *link = unk4;
    }
    unk4 = 0;
    unk0 = 0;
    unk8 = 0;
}

Class_800FE1A0::Class_800FE1A0()
{
    unk8 = 0;
    unk0 = 0;
    unk4 = 0;
}

Class_800FE1A0::~Class_800FE1A0()
{
    // NON-MATCHING: first draft
    fn_800FDDC8();
    if (unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
        while (*link != this) {
            link = &(*link)->unk4;
        }
        *link = unk4;
    }
}

void Class_800FE1A0::fn_800FE22C(const char* name, const Class_80107BB0_Vec4* cells,
                                 unsigned long flags, Class_800FDA70* parent, const Mat* m,
                                 Class_80192DE8* mgr, int priority)
{
    if (name && *name) {
        char buf[0x104];
        buf[0] = 0;
        fn_8004E8B8(buf, "%s_sfx", name);
        void* sound = fn_8006CAE0(buf, 0);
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
        char buf[0x104];
        buf[0] = 0;
        fn_8004E8B8(buf, "%s_sfx", name);
        void* sound = fn_8006CAE0(buf, 0);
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
    if (!fn_800FE1A0_inline()) {
        return 0;
    }
    return fn_80111634(fn_800FE1A0_inline());
}

Class_80110DEC* Class_800FE1A0::fn_800FE58C(const char* name)
{
    if (!fn_800FE1A0_inline()) {
        return 0;
    }
    return (Class_80110DEC*)fn_800FE1A0_inline()->fn_801116B4(name);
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
    fn_801B8818(buf, 0x104, fmt, args);
    buf[0x103] = 0;
}

void* fn_800FE6D0(const char* name, int a)
{
    return fn_8013C9B0(name, 'wave', a);
}

void* fn_800FE6FC(const char* name, int a)
{
    return fn_8013C9B0(name, 'node', a);
}
