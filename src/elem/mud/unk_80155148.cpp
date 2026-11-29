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
#include "jackmain/vecops.h"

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

// A model (game/unk_800F0768.h)
class Class_800F0F28 {
public:
    Class_800F0F28(void* res, Class_80192DE8* mgr);
    ~Class_800F0F28();
    void fn_800F13A0(int anim, int flags);
    void fn_800F1F80(float t, const Mat& m);
    void fn_800F2A58();
    void fn_800F2F94(Class_80133938* r, int pass, int c, float a, float b);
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
    Class_800F0F28* fn_80155EE0();

    Mat unk128;
    Class_800F0F28* unk168;
    Class_80039DD0 unk16C;
};

Class_80155148::Class_80155148() : unk128(lbl_8038AE7C), unk168(0)
{
    fn_80191558_inline6();
    Class_80133938::unk78_r = 5;
}

static inline void fn_80155254_inline(Class_80039DD0& b, Vec d)  // grows it by d on each side
{
    b.unk0 -= d;
    b.unkC += d;
}

void Class_80155148::fn_80155254()
{
    // NON-MATCHING: the original's `+=` reads d's y and z through the address register of its
    // constructor, its `-=` at frame offsets; here both read the frame
    unk16C.fn_80039DD0();
    unk16C.fn_8017EA60(*(const Vec*)((char*)this + 0x7C));
    fn_80155254_inline(unk16C, Vec(2.0f, 2.0f, 2.0f));
}

int Class_80155148::fn_80155330(const char* name)
{
    fn_801560A4();
    std::string s(name);
    s = s.substr(0, s.rfind("/body"));
    void* res = fn_800BF22C(s.c_str(), 0);
    if (!res) {
        return 0;
    }
    unk168 = new Class_800F0F28(res, lbl_803C020C->scheduler);
    unk168->fn_800F1F80(0.0f, lbl_8038AE7C);
    fn_80155254();
    return 1;
}

void Class_80155148::fn_801916B8()
{
    unk168->fn_800F5384();
    unk168->fn_800F1F80(0.0f, lbl_8038AE7C);
    unk168->fn_800F2A58();
    fn_80155254();
    fn_80191558_inline7(this);
}

Class_800F0F28* Class_80155148::fn_80155EE0()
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
    fn_801560A4();
}

// Its position (as in platform.cpp): a `Vec` built at the frame base by an inline returning it is
// filled frame-relative, where a local constructed in place goes through `this`
static inline Vec fn_8014A37C_inline(const Mat& m)
{
    return Vec(m.unk0[3][0], m.unk0[3][1], m.unk0[3][2]);
}

void Class_80155148::fn_80155F4C(const Mat& m, const Class_80107BB0_Vec4& cells)
{
    unk128 = m;
    Vec pos = fn_8014A37C_inline(unk128);
    Struct_800FB90C c;
    if (cells.unk0 == cells.unk8) {
        c = lbl_803C0364;
    } else {
        c = cells.unk0[0];
    }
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
    unk168->fn_800F13A0((int)anim, flags);
    return 1;
}

void Class_80155148::fn_801560A4()
{
    fn_801560EC();
    delete unk168;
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
    // NON-MATCHING: the original keeps 1.0 in f31 and 0.0 in f30 and copies them into the argument
    // registers after the integer arguments
    if (!unk168) {
        return;
    }
    Mat m;
    fn_v22(m);
    float s = 1.0f;
    float t = 0.0f;
    if (what & 1) {
        fn_8016A9DC(m, 0);
        unk168->fn_800F2F94(this, 0, 0, s, t);
    }
    if (what & 4) {
        fn_8016A9DC(m, 0);
        unk168->fn_800F2F94(this, 1, 0, s, t);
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

#include "elem/unk_static88.h"
