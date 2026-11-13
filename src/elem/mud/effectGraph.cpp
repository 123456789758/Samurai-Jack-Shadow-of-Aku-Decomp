#line 2 "c:/ad/jack/src/elem/mud/effectGraph.cpp"
// An effect graph: a node graph instance that follows its parent object (or one of the parent's
// bones), with nodes that follow other bones, and an optional effect control node that stops it.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/mud/effectGraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/debug.h"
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// A profiling scope (elem/bent)
class Class_80181E2C {
public:
    Class_80181E2C(const char* file, int line, const char* func);
    ~Class_80181E2C();

    char unk0[0x18];
};

int fn_8011BB8C(Class_801109DC* x);
void fn_8011BBA8(Class_801109DC* x, const Mat& m);
void fn_80117044(Class_801109DC* x, Struct_800FDADC* bone);

static inline void fn_80156C58_inline(Class_801960B8_Child* c, Class_801960B8* list)  // attaches it
{
    if (c->unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)c->unk0;
        while (*link != c) {
            link = &(*link)->unk4;
        }
        *link = c->unk4;
    }
    if (list) {
        c->unk0 = list;
        c->unk4 = list->unk0;
        list->unk0 = c;
    } else {
        c->unk4 = 0;
        c->unk0 = 0;
    }
}

Class_80156C58::Class_80156C58(Class_80192DE8* mgr, int priority) : Class_8011127C(mgr, priority), unk70(0), unkC0(0)
{
    // NON-MATCHING: first draft
    unk68.unk0 = 0;
    unk68.unk4 = 0;
    lbl_803C020C->fxGraphs.push_back(this);
}

Class_80156C58::~Class_80156C58()
{
    // NON-MATCHING: first draft
    if (unk68.unk0) {
        Class_801960B8_Child** link = (Class_801960B8_Child**)unk68.unk0;
        while (*link != &unk68) {
            link = &(*link)->unk4;
        }
        *link = unk68.unk4;
    }
    unk58.unk8 = unk58.unk0;
}

int Class_80156C58::fn_80156F3C(void* res, const Class_80107BB0_Vec4* cells, Class_800FDA70* parent,
                                void* scene, const Mat* m)
{
    // NON-MATCHING: first draft
    Class_80181E2C scope("c:/ad/jack/src/elem/mud/effectGraph.cpp", 63, "initEffect");
    if (res) {
        fn_80156C58_inline(&unk68, &parent->unk0);
        unk58 = *cells;
        unk74.fn_800FD270();
        if (init((const Struct_8011127C_Def*)res, 0, *cells, (int)parent, (Class_80111804*)scene)) {
            fn_801571D4();
            fn_80157CE4();
            if (m) {
                fn_80157C70(*m);
            }
            if (Class_80191558::unk0) {
                fn_801913F8();
            }
            fn_801916B8();
            return 1;
        }
    }
    fn_80157B88(0);
    return 0;
}

void Class_80156C58::fn_8015710C(const Class_80107BB0_Vec4& cells)
{
    // NON-MATCHING: first draft (small enough to be inlined into fn_801574F0 here; the original
    // calls it)
    bool same = false;
    if (cells.unk8 - cells.unk0 == unk58.unk8 - unk58.unk0) {
        const unsigned short* a = cells.unk0;
        const unsigned short* b = unk58.unk0;
        for (; a != cells.unk8; a++, b++) {
            if (*a != *b) {
                break;
            }
        }
        same = a == cells.unk8;
    }
    if (!same) {
        unk58 = cells;
        fn_80111394(&unk58);
    }
}

void Class_80156C58::fn_801571D4()
{
    // NON-MATCHING: first draft
    unkC4.erase(unkC4.begin(), unkC4.end());
    int n = fn_80111360();
    for (int i = 0; i < n; i++) {
        Class_80110DEC* node = fn_80111374(i);
        Class_801109DC* x = node->fn_801109DC();
        if (!x) {
            Class_80110DEC* c = (Class_80110DEC*)node->fn_801109FC();
            if (c) {
#line 180
                if (unk70 && fn_801967E8("!controlNode", "Multiple effectControls found", __FILE__, __LINE__) == 1) {
                    OSPanic(__FILE__, __LINE__, "");
                }
                unk70 = c;
            }
        } else {
            if (fn_8011BB8C(x)) {
                Struct_80156C58 e;
                e.unk0 = x;
                e.unk4 = 0;
                unkC4.push_back(e);
                fn_8011BBA8(x, lbl_8038AE7C);
            }
            if (!x->unk1C) {
                x->fn_800FD5A0(&unk74);
            }
        }
    }
}

void Class_80156C58::fn_801574F0()
{
    // NON-MATCHING: first draft
    Class_800FDA70* p = (Class_800FDA70*)unk68.unk0;
    if (!p) {
        return;
    }
    Class_80107BB0_Vec4 cells(unk58);
    p->fn_v02(cells);
    fn_8015710C(cells);
    Mat m = unk74.unk0;
    p->fn_800FDAEC(m);
    if (unkC0) {
        Struct_800FDADC b;
        p->fn_800FDADC(unkC0, &b);
        if (b.unk70) {
            PSMTX44Concat(b.unk0.unk0, m.unk0, m.unk0);
        }
    }
    unk74.fn_800FD30C(m);
    for (Struct_80156C58* e = unkC4.begin(); e != unkC4.end(); e++) {
        Struct_800FDADC b;
        b.unk6C = 0;
        b.unk70 = 0;
        p->fn_800FDADC(e->unk4, &b);
        fn_80117044(e->unk0, &b);
    }
    if (unk70) {
        float v[10];
        float* a = unk70->unk8 + 4;
        for (int i = 0; i < 10; i++) {
            v[i] = a[i];
        }
        p->fn_800FDAF0(v);
        for (int j = 0; j < 10; j++) {
            unk70->fn_80111008(j + 4, v[j]);
        }
    }
}

Class_801960B8* Class_80156C58::fn_80157AA8()
{
    return unk68.unk0;
}

Class_80107BB0_Vec4 Class_80156C58::fn_80157AB0()
{
    return unk58;
}

float Class_80156C58::fn_80157AEC()
{
    return unk74.unk44;
}

void Class_80156C58::fn_80157AF4(float s)
{
    unk74.fn_800FD408(s);
}

void* Class_80156C58::fn_80110CDC()
{
    return this;
}

void Class_80156C58::fn_801916B8()
{
    // NON-MATCHING: first draft
    if (!(unk24 & 1)) {
        if ((unk24 & 4) && !unk68.unk0) {
            fn_8010FBC0(4);
            fn_80157B88(0);
        }
        fn_801574F0();
        Class_8011127C::fn_801916B8();
    }
}

void Class_80156C58::fn_80157B88(int now)
{
    if (!unk70 || now) {
        fn_801115E0(1);
    } else {
        unk70->fn_80111008(1, 1.0f);
    }
}

void Class_80156C58::fn_80157BDC(Class_800FDA70* parent)
{
    // NON-MATCHING: first draft
    fn_80156C58_inline(&unk68, &parent->unk0);
    fn_80157CE4();
    unkC0 = 0;
}

void Class_80156C58::fn_80157C70(const Mat& m)
{
    unk74.fn_800FD30C(m);
}

Class_800FD1E0* Class_80156C58::fn_80157C94()
{
    return &unk74;
}

void Class_80156C58::fn_80157C9C(const char* bone)
{
    unkC0 = ((Class_800FDA70*)unk68.unk0)->fn_800FDAD4(bone);
}

void Class_80156C58::fn_80157CE4()
{
    // NON-MATCHING: first draft
    if (unk68.unk0) {
        for (Struct_80156C58* e = unkC4.begin(); e != unkC4.end(); e++) {
            e->unk4 = ((Class_800FDA70*)unk68.unk0)->fn_800FDAD4(e->unk0->fn_80110E50());
        }
    }
}
