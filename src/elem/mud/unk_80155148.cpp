#line 2 "c:/ad/jack/src/elem/mud/unk_80155148.cpp"
// A talking model: a simulated, renderable object that loads "<name>/body" and plays its
// animations ('body', 'banm'). All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <string.h>
#include "elem/unk_80149CAC.h"
#include "elem/mud/unk_80132524.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_8017E22C.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('minf', 1, 8);

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);

// A model (game/)
class Class_800F0A04 {
public:
    Class_800F0A04(void* res, Class_80192DE8* mgr);
    void fn_800F13A0(void* anim, int flags);
    void fn_800F1F80(float t, const Mat& m);
    void fn_800F2A58();
    void fn_800F2F94(float a, float b, Class_80133938* r, int pass, int c);
    void fn_800F3FA4(int a);
    void fn_800F5384();

    char unk0[0x1B4];
};

class Class_8013EA5C;
void* fn_800BF22C(const char* name, Class_8013EA5C* a);  // a 'body' resource (jackmain/unk_800A4E94.cpp)
void* fn_8005AB8C(const char* name, int a);
void fn_8016A9DC(const Mat& m, int a);
Struct_80132914_Zone* fn_80143410(Class_80142760* sim, const Struct_800FB90C* cell);
void fn_8014A62C(Class_80149CAC* obj, const Vec& pos, Struct_80132914_Zone* cell);

class Class_80155148 : public Class_8014A6C8 {
public:
    Class_80155148();
    virtual ~Class_80155148();
    virtual void fn_801916B8();
    virtual void fn_801338EC(int what, const void* arg);
    virtual const Class_80039DD0* fn_v19();
    virtual int fn_80133928();
    virtual void fn_v22(Mat& m);

    void fn_80155254();  // updates the bounds
    int fn_80155330(const char* name);
    void fn_80155F4C(const Mat& m, const Class_80107BB0_Vec4& cells);
    int fn_80156040(const char* name, int flags);
    void fn_801560A4();
    void fn_801560EC();
    Class_800F0A04* fn_80155EE0();

    Mat unk128;
    Class_800F0A04* unk168;
    Class_80039DD0 unk16C;
};

Class_80155148::Class_80155148() : unk128(lbl_8038AE7C), unk168(0)
{
    fn_80191558_inline6();
    Class_80133938::unk78_r = 5;
}

void Class_80155148::fn_80155254()
{
    // NON-MATCHING: first draft
    unk16C.unk0.unk0 = 3.4028235e38f;
    unk16C.unk0.unk8 = 3.4028235e38f;
    unk16C.unk0.unk4 = 3.4028235e38f;
    unk16C.unkC.unk0 = -3.4028235e38f;
    unk16C.unkC.unk8 = -3.4028235e38f;
    unk16C.unkC.unk4 = -3.4028235e38f;
    unk16C.fn_8017EA60(*(const Vec*)((char*)this + 0x7C));
    unk16C.unk0.unk0 -= 2.0f;
    unk16C.unk0.unk4 -= 2.0f;
    unk16C.unk0.unk8 -= 2.0f;
    unk16C.unkC.unk0 += 2.0f;
    unk16C.unkC.unk4 += 2.0f;
    unk16C.unkC.unk8 += 2.0f;
}

int Class_80155148::fn_80155330(const char* name)
{
    // NON-MATCHING: first draft
    fn_801560A4();
    std::string s(name);
    s = s.substr(0, s.rfind("/body"));
    void* res = fn_800BF22C(s.c_str(), 0);
    if (!res) {
        return 0;
    }
    unk168 = new Class_800F0A04(res, lbl_803C020C->scheduler);
    unk168->fn_800F1F80(0.0f, lbl_8038AE7C);
    fn_80155254();
    return 1;
}

void Class_80155148::fn_801916B8()
{
    // NON-MATCHING: first draft
    unk168->fn_800F5384();
    unk168->fn_800F1F80(0.0f, lbl_8038AE7C);
    unk168->fn_800F2A58();
    fn_80155254();
    unkC = Class_80191558::unk8->unk0 + 1;
    fn_80191558_inline4(&Class_80191558::unk8->unk31C[unkC & 63]);
}

Class_800F0A04* Class_80155148::fn_80155EE0()
{
    return unk168;
}

const Class_80039DD0* Class_80155148::fn_v19()
{
    return &unk16C;
}

int Class_80155148::fn_80133928()
{
    return 1;
}

Class_80155148::~Class_80155148()
{
    // NON-MATCHING: first draft
    fn_801560A4();
}

void Class_80155148::fn_80155F4C(const Mat& m, const Class_80107BB0_Vec4& cells)
{
    // NON-MATCHING: first draft
    unk128 = m;
    Vec pos(unk128.unk0[3][0], unk128.unk0[3][1], unk128.unk0[3][2]);
    Struct_800FB90C c = cells.unk0 == cells.unk8 ? lbl_803C0364 : cells.unk0[0];
    fn_8014A62C(this, pos, fn_80143410(lbl_803C020C, &c));
    fn_80155254();
}

int Class_80155148::fn_80156040(const char* name, int flags)
{
    void* anim = fn_8005AB8C(name, 0);
    if (!anim) {
        return 0;
    }
    if (!unk168) {
        return 0;
    }
    unk168->fn_800F13A0(anim, flags);
    return 1;
}

void Class_80155148::fn_801560A4()
{
    // NON-MATCHING: first draft
    fn_801560EC();
    if (unk168) {
        unk168->fn_800F3FA4(3);
    }
    unk168 = 0;
}

void Class_80155148::fn_801560EC()
{
    if (unk168) {
        unk168->fn_800F13A0(0, 0);
    }
}

void Class_80155148::fn_801338EC(int what, const void* arg)
{
    // NON-MATCHING: first draft
    if (!unk168) {
        return;
    }
    Mat m;
    fn_v22(m);
    if (what & 1) {
        fn_8016A9DC(m, 0);
        unk168->fn_800F2F94(1.0f, 0.0f, this, 0, 0);
    }
    if (what & 4) {
        fn_8016A9DC(m, 0);
        unk168->fn_800F2F94(1.0f, 0.0f, this, 1, 0);
    }
}

void Class_80155148::fn_v22(Mat& m)
{
    m = unk128;
}

void* fn_80156314(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'body', a);
}

void* fn_80156340(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'banm', a);
}
