#line 2 "c:/ad/jack/src/elem/mud/unk_8013F730.cpp"
// A node that drives a shader's parameters (its own copy of the shader when the graph is an
// instance), with texture transforms from other nodes. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <map>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80116DBC.h"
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

// A self-relative pointer (1: none)
struct Struct_8013FFBC_Ptr {
    const char* fn_8013FFBC_rel() const { return (const char*)this + unk0; }
    const char* fn_8013FFBC_inline() const { return unk0 == 1 ? 0 : fn_8013FFBC_rel(); }
    Struct_8013FFBC_Ptr() {}
    Struct_8013FFBC_Ptr(const Struct_8013FFBC_Ptr& o)
    {
        const char* p = o.fn_8013FFBC_inline();
        unk0 = !p ? 1 : p - (const char*)this;
    }
    Struct_8013FFBC_Ptr& operator=(const Struct_8013FFBC_Ptr& o)
    {
        const char* p = o.fn_8013FFBC_inline();
        unk0 = !p ? 1 : p - (const char*)this;
        return *this;
    }

    int unk0;
};

// Two floats (a user-written copy constructor makes the layer's assignment a block move)
struct Struct_8013FFBC_Pair {
    Struct_8013FFBC_Pair() {}
    Struct_8013FFBC_Pair(const Struct_8013FFBC_Pair& o) : unk0(o.unk0), unk4(o.unk4) {}

    float unk0;
    float unk4;
};

// A shader's texture layer (its implicit assignment's first copy is in jackmain/unk_80065CA8.cpp)
struct Struct_8013FFBC {
    Struct_8013FFBC() {}

    int unk0;
    Struct_8013FFBC_Ptr unk4;  // the texture
    float unk8;
    float unkC;
    int unk10;
    int unk14;
    float unk18;
    float unk1C;
    Struct_8013FFBC_Pair unk20;
    Struct_8013FFBC_Pair unk28;
    float unk30;
    int unk34;
    float unk38[4][4];  // texture matrix (copied element by element)
};

// A shader's colours
struct Struct_8013F730_Colors {
    Vec unk0;
    Vec unkC;
    Vec unk18;
    Vec unk24;
    float unk30;
};

// A shader ('gshd')
struct Struct_8013F730 {
    int unk0;  // references
    int unk4;
    Struct_8013F730_Colors unk8;
    unsigned long unk3C;  // flags
    float unk40;
    int unk44;
    float unk48;
    int unk4C;
    int unk50;
    int unk54;  // layers
    Struct_8013FFBC unk58[4];
};

// The shared resources' copies (elem/mud/unk_80140190.cpp)
typedef std::map<const void*, void*> Map_80140190;

struct Struct_80110F74 {
    char unk0[0x4];
    Map_80140190* unk4;
};

void fn_80140190(Map_80140190& m, const void* from, void* to);

static inline Struct_8013F730* fn_8013F730_rel(void* p)  // a self-relative pointer
{
    return (Struct_8013F730*)((char*)p + *(int*)p);
}

// 1 is the null offset
static inline Struct_8013F730* fn_8013F730_inline(void* p)
{
    return *(int*)p == 1 ? 0 : fn_8013F730_rel(p);
}

class Class_801400AC : public Class_80110DEC {
public:
    Class_801400AC();
    virtual ~Class_801400AC();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    Struct_8013F730* unk1C;  // the shader
};

int Class_801400AC::fn_80110F74(Struct_80110F74* ctx)
{
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    char* t = (char*)unk14;
    if (unk0->fn_80110CDC()) {
        unk1C = new Struct_8013F730;
        *unk1C = *fn_8013F730_inline(t + 0x1C);
        fn_80140190(*ctx->unk4, fn_8013F730_inline(t + 0x1C), unk1C);
    } else {
        unk1C = fn_8013F730_inline(t + 0x1C);
    }
    unk1C->unk0 = 1;
    return 1;
}

void Class_801400AC::fn_v06(unsigned long flags)
{
    // NON-MATCHING: the original reads the bone id as base + scaled index (`lwzx`, base t + 0x20
    // in a register) and swaps the matrix copy's source and destination registers (97%)
    char* t = (char*)unk14;
    for (int i = 0; i < unk1C->unk54; i++) {
        Struct_8013FFBC* l = &unk1C->unk58[i];
        int a;
        switch (i) {
        case 1:
            a = 8;
            break;
        case 2:
            a = 0x10;
            break;
        case 3:
            a = 0x18;
            break;
        case 0:
            a = 0;
            break;
        default:
            a = 0;
            break;
        }
        l->unkC = fn_80110990(a);
        l->unk8 = fn_80110990(a + 1);
        l->unk18 = fn_80110990(a + 2);
        l->unk1C = fn_80110990(a + 3);
        l->unk20.unk0 = fn_80110990(a + 4);
        l->unk20.unk4 = fn_80110990(a + 5);
        int id = ((int*)(t + 0x20))[i];
        if (id != -1) {
            Class_8011BA24* x = unk0->fn_80111374(id)->fn_801109DC();
            if (x) {
                Mat m = static_cast<Class_800FD1E0*>(x)->unk0;
                m.unk0[2][0] = m.unk0[3][0] - (float)((int)m.unk0[3][0] & ~1);
                m.unk0[2][1] = m.unk0[3][1] - (float)((int)m.unk0[3][1] & ~1);
                *(Mat*)l->unk38 = m;
            }
        }
    }
    if (unk8[0x20] != 0.0f) {
        unk1C->unk3C |= 0x10;
    } else {
        unk1C->unk3C &= ~0x10;
    }
    unk1C->unk8.unk0.unk0 = unk8[0x21];
    unk1C->unk8.unk0.unk4 = unk8[0x22];
    unk1C->unk8.unk0.unk8 = unk8[0x23];
    unk1C->unk8.unkC.unk0 = unk8[0x24];
    unk1C->unk8.unkC.unk4 = unk8[0x25];
    unk1C->unk8.unkC.unk8 = unk8[0x26];
    unk1C->unk8.unk18.unk0 = unk8[0x27];
    unk1C->unk8.unk18.unk4 = unk8[0x28];
    unk1C->unk8.unk18.unk8 = unk8[0x29];
    unk1C->unk8.unk24.unk0 = unk8[0x2A];
    unk1C->unk8.unk24.unk4 = unk8[0x2B];
    unk1C->unk8.unk24.unk8 = unk8[0x2C];
    unk1C->unk8.unk30 = unk8[0x2D];
    unk1C->unk40 = unk8[0x2E];
    unk1C->unk48 = unk8[0x2F];
}

Class_801400AC::Class_801400AC() : unk1C(0)
{
}

Class_801400AC::~Class_801400AC()
{
    if (unk1C != fn_8013F730_inline((char*)unk14 + 0x1C)) {
        delete unk1C;
    }
}

#include "elem/unk_static48.h"
