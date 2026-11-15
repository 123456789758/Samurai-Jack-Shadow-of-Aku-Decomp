#line 2 "c:/ad/jack/src/elem/mud/unk_8013F730.cpp"
// A node that drives a shader's parameters (its own copy of the shader when the graph is an
// instance), with texture transforms from other nodes. All names are placeholders (see
// CLAUDE.md).
#include <new>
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

// A shader's texture layer
struct Struct_8013FFBC {
    Struct_8013FFBC() {}

    int unk0;
    int unk4;  // the texture (self-relative, 1 for none)
    float unk8[12];
    Mat unk38;  // texture matrix
};

// A shader ('gshd')
struct Struct_8013F730 {
    int unk0;  // references
    int unk4;
    float unk8[13];
    unsigned long unk3C;  // flags
    float unk40;
    float unk44;
    float unk48;
    float unk4C;
    float unk50;
    int unk54;  // layers
    Struct_8013FFBC unk58[4];
};

struct Struct_80110F74 {
    char unk0[0x4];
    void* unk4;
};

void fn_8006A5E0(Struct_8013FFBC* dst, const Struct_8013FFBC* src);  // copies a layer
void fn_80140190(void* a, Struct_8013F730* shared, Struct_8013F730* own);

static inline Struct_8013F730* fn_8013F730_inline(void* p)  // a self-relative pointer
{
    int off = *(int*)p;
    if (1 == off) {
        return 0;
    }
    return (Struct_8013F730*)((char*)p + off);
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
    // NON-MATCHING: first draft
    if (!Class_80110DEC::fn_80110F74(ctx)) {
        return 0;
    }
    char* t = (char*)unk14;
    if (unk0->fn_80110CDC()) {
        unk1C = new Struct_8013F730;
        Struct_8013F730* src = fn_8013F730_inline(t + 0x1C);
        Struct_8013F730* dst = unk1C;
        dst->unk0 = src->unk0;
        dst->unk4 = src->unk4;
        for (int i = 0; i < 13; i++) {
            dst->unk8[i] = src->unk8[i];
        }
        dst->unk54 = src->unk54;
        dst->unk3C = src->unk3C;
        dst->unk40 = src->unk40;
        dst->unk44 = src->unk44;
        dst->unk48 = src->unk48;
        dst->unk4C = src->unk4C;
        dst->unk50 = src->unk50;
        for (unsigned int j = 0; j < 4; j++) {
            fn_8006A5E0(&dst->unk58[j], &src->unk58[j]);
        }
        fn_80140190(ctx->unk4, fn_8013F730_inline(t + 0x1C), unk1C);
    } else {
        unk1C = fn_8013F730_inline(t + 0x1C);
    }
    unk1C->unk0 = 1;
    return 1;
}

void Class_801400AC::fn_v06(unsigned long flags)
{
    // NON-MATCHING: first draft
    char* t = (char*)unk14;
    for (unsigned int i = 0; i < unk1C->unk54; i++) {
        Struct_8013FFBC* l = &unk1C->unk58[i];
        int a;
        switch (i) {
        case 2:
            a = 0x10;
            break;
        case 1:
            a = 8;
            break;
        case 3:
            a = 0x18;
            break;
        default:
            a = 0;
            break;
        }
        l->unk8[1] = unk8[a];
        l->unk8[0] = unk8[a + 1];
        l->unk8[4] = unk8[a + 2];
        l->unk8[5] = unk8[a + 3];
        l->unk8[6] = unk8[a + 4];
        l->unk8[7] = unk8[a + 5];
        int id = *(int*)(t + 0x20 + i * 4);
        if (id != -1) {
            Class_8011BA24* x = unk0->fn_80111374(id)->fn_801109DC();
            if (x) {
                Mat m = static_cast<Class_800FD1E0*>(x)->unk0;
                m.unk0[2][0] = m.unk0[3][0] - (float)((int)m.unk0[3][0] & ~1);
                m.unk0[2][1] = m.unk0[3][1] - (float)((int)m.unk0[3][1] & ~1);
                l->unk38 = m;
            }
        }
    }
    if (unk8[0x20] != 0.0f) {
        unk1C->unk3C |= 0x10;
    } else {
        unk1C->unk3C &= ~0x10;
    }
    for (int k = 0; k < 13; k++) {
        unk1C->unk8[k] = unk8[0x21 + k];
    }
    unk1C->unk40 = unk8[0x2E];
    unk1C->unk48 = unk8[0x2F];
}

// The file's own copy of the layer copy (calls go to fn_8006A5E0)
void fn_8013FFBC(Struct_8013FFBC* dst, const Struct_8013FFBC* src)
{
    dst->unk0 = src->unk0;
    char* p = src->unk4 == 1 ? 0 : (char*)&src->unk4 + src->unk4;
    dst->unk4 = p ? p - (char*)&dst->unk4 : 1;
    for (int i = 0; i < 12; i++) {
        dst->unk8[i] = src->unk8[i];
    }
    dst->unk38 = src->unk38;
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
