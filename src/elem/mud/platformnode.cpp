#line 2 "c:/ad/jack/src/elem/mud/platformnode.cpp"
// The platform node: makes a platform (elem/mud/platform.cpp) from its surfaces, keeps it at the
// node's transform and turns what touches the platform into attributes (touched/left pulses,
// contact values). All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/platform.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

class Class_8013EA5C;
typedef std::map<const void*, void*> Map_80129BB0;

unsigned long fn_800FF15C(const char* s);  // a mask from names
const void* fn_80140264(const Map_80129BB0& remap, const void* p);
void* fn_800625BC(const char* name, Class_8013EA5C* a);
int fn_8015A568(const Struct_8012988C* e);
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* set);

// A self-relative pointer (the node data's)
static inline const char* fn_80129BB0_rel(const void* p)
{
    return (const char*)p + *(const int*)p;
}

// A self-relative pointer where 1 is null
static inline const char* fn_80129BB0_rel1(const void* p)
{
    if (1 == *(const int*)p) {
        return 0;
    }
    return (const char*)p + *(const int*)p;
}

// A reference to something that keeps a list of what refers to it
template <class T>
class Class_80129BB0_Ref : public Class_801960B8_Child {
public:
    Class_80129BB0_Ref()
    {
        unk0 = 0;
        unk4 = 0;
    }
    ~Class_80129BB0_Ref()
    {
        if (unk0 != 0) {
            Class_801960B8_Child** link = (Class_801960B8_Child**)unk0;
            while (*link != this) {
                link = &(*link)->unk4;
            }
            *link = unk4;
        }
    }
    void fn_80129BB0_inline(Class_801960B8* list)  // refers to list's owner
    {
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
    }
    T* fn_80129BB0_inline2() const { return static_cast<T*>(unk0); }
};

void fn_80129C98(Class_80194548* a, Class_80126214* p);

class Class_80129BB0 : public Class_800FD498, public Class_80129B78, public Class_80191558 {
public:
    Class_80129BB0();
    virtual ~Class_80129BB0();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_801109C0(const void* arg);
    virtual int fn_801109EC();
    virtual const char* fn_80129C84();  // the surface's name

    virtual void fn_v01(const Struct_8012988C* e);
    virtual void fn_801916B8();

    void fn_801294D8();  // sends the collision settings
    void fn_80129668(int i, const void* v);
    const void* fn_80129798(int i);

    Class_80129BB0_Ref<Class_80126214> unk40;  // the platform
    Class_80129BB0_Ref<Class_801960B8> unk48;
    unsigned long unk50;  // flags: 1, 2, 4
    unsigned long unk54;  // the mask of what it reacts to
    unsigned long unk58;  // the frame "left" ends
    unsigned long unk5C;  // the frame "touched" ends
};

// The platform
static inline Class_80126214* fn_80129BB0_inline(const Class_80129BB0* const& n)
{
    return n->unk40.fn_80129BB0_inline2();
}

// The timer manager
static inline Class_80192DE8* fn_80129BB0_inline3(const Class_80129BB0* n)
{
    return n->fn_80191558_inline5();
}

// The current frame
static inline unsigned long fn_80129BB0_inline5(const Class_80129BB0* n)
{
    return fn_80129BB0_inline3(n)->unk0;
}

// Runs the task next frame
static inline void fn_80129BB0_inline4(Class_80191558* task)
{
    task->unkC = task->fn_80191558_inline5()->unk0 + 1;
    task->fn_80191558_inline4(&task->fn_80191558_inline5()->unk31C[task->unkC & 63]);
}

// A count in the node's data
static inline int fn_80129BB0_inline10(const char* p, int off)
{
    return *(const int*)(p + off);
}

// A surface's i-th texture slot
static inline int* fn_80129BB0_inline11(char* s, int i)
{
    return (int*)(s + i * 0x78 + 0x58);
}

// A part of the node's data
static inline const char* fn_80129BB0_inline6(const char* t, int k)
{
    return fn_80129BB0_rel(t + 0x24) + k * 0x44;
}

// A surface of a part
static inline const char* fn_80129BB0_inline7(const char* part, int j)
{
    return fn_80129BB0_rel(fn_80129BB0_rel(part + 0x40) + (j << 3));
}

// What a surface was loaded as
static inline char* fn_80129BB0_inline8(const Class_80129BB0* n, const char* surf)
{
    const Map_80129BB0& remap = *(const Map_80129BB0*)((char*)n->Class_80110DEC::unk0 + 0x48);
    return (char*)fn_80140264(remap, fn_80129BB0_rel1(surf + 4));
}

// Sets a self-relative pointer (1 for null)
static inline void fn_80129BB0_inline9(int* p, const void* v)
{
    if (v) {
        *p = (const char*)v - (const char*)p;
    } else {
        *p = 1;
    }
}

Class_80129BB0::~Class_80129BB0()
{
    if (fn_80129BB0_inline(this)) {
        fn_80129C98(fn_80129BB0_inline(this)->unk1B8, fn_80129BB0_inline(this));
    }
}

int Class_80129BB0::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: an if/else is laid out the other way round; 75 of 236 instructions differ (ours
    // has 21 fewer), starting before the call to __14Class_80181E2CPCciT1.
    Class_80181E2C scope("c:/ad/jack/src/elem/mud/platformnode.cpp", 44, "init");
    if (Class_800FD498::fn_80110F74(ctx) == 0) {
        return 0;
    }
    Class_8011127C* g = Class_80110DEC::unk0;
    fn_80191644(g->Class_80191558::unk8);
    fn_801913F0(g->fn_80191314());
    const char* t = (const char*)unk14;
    unk54 = fn_800FF15C(fn_80129BB0_rel(t + 0x30));
    unk48.fn_80129BB0_inline(*(Class_801960B8**)ctx);
    if (*(const int*)(t + 0x20) || fn_80129BB0_rel1(t + 0x28)) {
        Struct_8012742C p;
        p.unk0 = fn_80129BB0_rel(t + 0x34);
        p.unk4 = this;
        p.unk8 = *(const int*)(t + 0x20);
        p.unkC = fn_80129BB0_rel(t + 0x24);
        p.unk10 = fn_800FF15C(fn_80129BB0_rel(t + 0x2C));
        p.unk14 = (const Struct_8016CF20*)fn_80129BB0_rel1(t + 0x28);
        p.unk18 = g->fn_80110CDC() != 0;
        p.unk1C = *(Class_80194548**)(g->unk40 + 4);
        Class_80126214* plat = Class_80126214::fn_8012742C(&p);
        unk40.fn_80129BB0_inline(plat ? plat : 0);
        if (!fn_80129BB0_inline(this)) {
            return 0;
        }
        fn_80129BB0_inline(this)->fn_8012653C(unk48.unk0);
        fn_80129BB0_inline(this)->fn_801284C0(fn_800FD568());
        fn_80129BB0_inline(this)->fn_80128440(Class_80110DEC::unk8[9]);
        fn_80129BB0_inline(this)->fn_80128408(Class_80110DEC::unk8[25]);
        if (p.unk18) {
            fn_80129BB0_inline(this)->fn_80128690((const char*)ctx + 8);
        }
        fn_801294D8();
    }
    float* a = Class_80110DEC::unk8;
    a[1] = a[2] = a[3] = a[4] = a[6] = a[7] = a[8] = 0.0f;
    return 1;
}

int Class_80129BB0::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F7C(ctx)) {
        return 0;
    }
    if (fn_80129BB0_inline(this)) {
        fn_80129BB0_inline(this)->fn_801283A0(*(const Map_80129BB0*)((char*)Class_80110DEC::unk0 + 0x48), 0);
        if (fn_801110B4(3) || fn_801110B4(4)) {
            unk50 |= 1;
        }
        if (fn_801110B4(6) || fn_801110B4(7) || fn_801110B4(8)) {
            unk50 |= 2;
        }
        if (fn_801110B4(1)) {
            unk50 |= 4;
        }
        fn_80149CAC_inline(fn_80129BB0_inline(this), unk50);
        if (fn_801110B4(2)) {
            Class_80126214* p = fn_80129BB0_inline(this);
            p->fn_8014A8FC(p->unk88 | 0x10000000);
        }
    }
    return 1;
}

void Class_80129BB0::fn_801916B8()
{
    if (unk5C && unk5C <= fn_80129BB0_inline5(this)) {
        fn_80111008(1, 0.0f);
        unk5C = 0;
    }
    if (unk58 && unk58 <= fn_80129BB0_inline5(this)) {
        fn_80111008(2, 0.0f);
        unk58 = 0;
    }
    if (unk5C || unk58) {
        fn_80129BB0_inline4(this);
    }
}

void Class_80129BB0::fn_v06(unsigned long flags)
{
    // NON-MATCHING: 13 of 126 instructions differ (ours has 1 more), starting before the call to
    // Class_800FD498::fn_800FD568.
    if (!fn_80129BB0_inline(this)) {
        return;
    }
    if (flags & 0x40000000) {
        fn_80129BB0_inline(this)->fn_80126F84(fn_800FD588());
    }
    if (!(flags & ~0x40000000)) {
        return;
    }
    if (flags & 0x7800) {
        float* a = Class_80110DEC::unk8;
        fn_80129BB0_inline(this)->fn_80128220(a[12], a[13], a[14], a[11]);
    }
    if (flags & 1) {
        fn_80129BB0_inline(this)->fn_801284C0(fn_800FD568());
    }
    if (flags & 0x200) {
        fn_80129BB0_inline(this)->fn_80128440(Class_80110DEC::unk8[9]);
    }
    if (flags & 0x2000000) {
        fn_80129BB0_inline(this)->fn_80128408(Class_80110DEC::unk8[25]);
    }
    if (unk50 && (flags & 0x20)) {
        if (Class_80110DEC::unk8[5] != 0.0f) {
            fn_80129BB0_inline(this)->unk8C |= unk50 & 2;
        } else {
            fn_80129BB0_inline(this)->unk8C &= ~2;
            Class_80110DEC::unk8[7] = 0.0f;
            Class_80110DEC::unk8[8] = 0.0f;
            Class_80110DEC::unk8[6] = 0.0f;
        }
    }
    if (flags & 0x1F80400) {
        fn_801294D8();
    }
}

void Class_80129BB0::fn_801294D8()
{
    // NON-MATCHING: 26 of 100 instructions differ (ours has 6 fewer).
    Struct_8012883C p;
    p.unk0 = 0xC000;
    p.unk10 = fn_80129BB0_rel((const char*)unk14 + 0x34);
    if (Class_80110DEC::unk8[10] != 0.0f) {
        p.unk0 = 0xC010;
    }
    if (Class_80110DEC::unk8[19] != 0.0f) {
        p.unk0 |= 1;
    }
    if (Class_80110DEC::unk8[20] != 0.0f) {
        p.unk0 |= 8;
    }
    p.unk4.unk0 = Class_80110DEC::unk8[21];
    p.unk4.unk4 = Class_80110DEC::unk8[22];
    p.unk4.unk8 = Class_80110DEC::unk8[23];
    if (!(p.unk0 & 0x10)) {
        if ((p.unk0 & 8) || (unk50 & 4) || *p.unk10) {
            p.unk0 |= 0x20;
        }
    }
    if (p.unk0 & 0x10) {
        p.unk0 |= 0x40;
    }
    if (fn_80129BB0_inline(this)) {
        fn_80129BB0_inline(this)->fn_8012883C(&p);
        fn_80129BB0_inline(this)->unk1B0 = Class_80110DEC::unk8[24];
    }
}

void Class_80129BB0::fn_80129668(int i, const void* v)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; an if/else is laid out the
    // other way round; 60 of 76 instructions differ (ours has 4 fewer), starting before the call to
    // fn_80140264.
    const char* t = (const char*)unk14;
    for (int k = 0; k < fn_80129BB0_inline10(t, 0x20); k++) {
        const char* part = fn_80129BB0_inline6(t, k);
        for (int j = 0; j < fn_80129BB0_inline10(part, 0x3C); j++) {
            char* s = fn_80129BB0_inline8(this, fn_80129BB0_inline7(part, j));
            if (0 <= i && i < fn_80129BB0_inline10(s, 0x54)) {
                int* f = fn_80129BB0_inline11(s, i);
                f[0] = 0;
                fn_80129BB0_inline9(&f[1], v);
            }
        }
    }
}

const void* Class_80129BB0::fn_80129798(int i)
{
    // NON-MATCHING: an if/else is laid out the other way round; 40 of 61 instructions differ (ours
    // has 4 fewer), starting before the call to fn_80140264.
    const char* t = (const char*)unk14;
    if (*(const int*)(t + 0x20)) {
        const char* part = fn_80129BB0_inline6(t, 0);
        if (!*(const int*)(part + 0x3C)) {
            return 0;
        }
        char* s = fn_80129BB0_inline8(this, fn_80129BB0_inline7(part, 0));
        if (i < 0 || i >= *(int*)(s + 0x54)) {
            return 0;
        }
        int* f = fn_80129BB0_inline11(s, i);
        if (f[0]) {
            return fn_800625BC(fn_80129BB0_rel(&f[1]), 0);
        }
        return fn_80129BB0_rel1(&f[1]);
    }
    return 0;
}

void Class_80129BB0::fn_v01(const Struct_8012988C* e)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 25 of 134 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8015A568.
    switch (e->unk0) {
    case 0:
        fn_80111008(3, (float)fn_8015A568(e));
        fn_80111008(4, e->unk8);
        return;
    case 1:
        fn_80111008(6, (float)e->unk10.i);
        fn_80111008(7, e->unk8);
        fn_80111008(8, e->unkC.f);
        return;
    case 2:
        if (!(e->unk4->unk88 & unk54)) {
            return;
        }
        fn_80111008(1, 1.0f);
        unk5C = fn_80129BB0_inline5(this) + 1;
        fn_80191558_inline2(this);
        return;
    case 3:
        fn_80111008(2, 1.0f);
        unk58 = fn_80129BB0_inline5(this) + 1;
        fn_80191558_inline2(this);
        return;
    case 12:
        fn_80111008(0x10, e->unk8);
        fn_80111008(0x11, e->unkC.f);
        fn_80111008(0x12, e->unk10.f);
        fn_80111008(0xF, e->unk14);
        return;
    }
}

int Class_80129BB0::fn_801109EC()
{
    // a bare blr: returns nothing
}

Class_80129BB0::Class_80129BB0()
{
    unk50 = 0;
    unk58 = 0;
    unk5C = 0;
}

void Class_80129BB0::fn_801109C0(const void* arg)
{
    if (fn_80129BB0_inline(this)) {
        fn_80129BB0_inline(this)->fn_80128690(arg);
    }
}

const char* Class_80129BB0::fn_80129C84()
{
    return fn_80129BB0_rel((const char*)unk14 + 0x34);
}

void fn_80129C98(Class_80194548* a, Class_80126214* p)
{
    if (p) {
        p->~Class_80126214();
        a->fn_80194624(p);
    }
}

void* fn_80129D04(const char* name, Class_8013EA5C* set)
{
    return fn_8013C9B0(name, 'surf', set);
}

#include "elem/unk_static48.h"
