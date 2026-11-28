#line 2 "c:/ad/jack/src/jackmain/unk_800CC354.cpp"
// The sleeping characters: characters far from the camera are kept as records in a box tree (the
// sim's character spawner, lbl_803C020C->unkFC), with their parent if they stand on something
// that moves; every five frames the ones the camera has come close to are woken. All names are
// placeholders (see CLAUDE.md).
// NON-MATCHING: first draft (also, the unit's .rodata has an unreferenced "basic_string" after the
// 48 zero bytes)
#include <new>
#include "elem/bent/circular.h"
#include "elem/bent/unk_8017CF2C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/unk_800F9224.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/unk_80065CA8.h"
#include "jackmain/vecops.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);

// A sleeping character
class Class_800CD280 : public Class_8017DEF8 {
public:
    Class_800CD280();
    void fn_800CC354();  // follows its parent
    int fn_800CC6E0();   // whether the camera sees it
    void fn_800CD2F4();  // puts its box in the tree

    Class_80182020 unk58;  // in the spawner's list
    Struct_800683D4_Params* unk60;  // its species
    Class_801960B8_Ref<Class_801960B8> unk64;  // what makes it
    int unk6C;  // its number there
    Class_801960B8_Ref<Class_80149CAC> unk70;  // what it stands on
    Vec unk78;  // position
    Vec unk84;  // position on what it stands on
    Quat unk90;  // rotation
    Struct_80132914_Zone* unkA0;  // its cell
    int unkA4;
};

// The spawner
class Class_800CC4F4 : public Class_80191558, public Class_80066F58_Spawner {
public:
    Class_800CC4F4();
    virtual ~Class_800CC4F4();
    virtual void fn_801916B8();
    virtual void fn_v00(const Struct_8006C170* d);  // puts a character to sleep
    virtual int fn_v01(Class_800683D4* c);  // whether a character can sleep
    virtual int fn_v02(const Struct_8006C170* d);  // whether a new character sleeps

    Class_80182020 unk1C;  // the sleeping characters
    int unk24;
    Class_8017D3F8 unk28;  // and their boxes
};

static inline Class_800CD280* fn_800CC354_inline(Class_80182020* n)  // the record of a list node
{
    return (Class_800CD280*)((char*)n - 0x58);
}

void Class_800CD280::fn_800CD2F4()
{
    // NON-MATCHING: the original keeps the addresses of box.unkC and v in registers for the +=
    // (and stores v's x, z, y); same shape as the camera bounds in game/unk_800F54D0.cpp
    Class_80039DD0 box(unk78, unk78);
    float r = unk60->unk108;
    Vec v(r, r, r);
    box.unk0 -= v;
    box.unkC += v;
    fn_8017DEF8(box);
}

void Class_800CD280::fn_800CC354()
{
    // NON-MATCHING: first draft
    if (!unk70.operator->()) {
        return;
    }
    Vec p = unk70->fn_8014A8DC(unk84);
    bool moved = false;
    if (p.unk0 != unk78.unk0 || p.unk4 != unk78.unk4 || p.unk8 != unk78.unk8) {
        moved = true;
    }
    if (moved) {
        Struct_80132914_Zone* cell = unkA0 ? unkA0->fn_800FBC50(unk78, p) : 0;
        unk78 = p;
        unkA0 = cell;
        fn_800CD2F4();
    }
}

Class_800CC4F4::Class_800CC4F4() : Class_80191558(lbl_803C020C->scheduler, 0)
{
    // NON-MATCHING: first draft
    unkC = unk8->unk0 + 5;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

Class_800CC4F4::~Class_800CC4F4()
{
    // NON-MATCHING: first draft
    Class_80182020* n = unk1C.next;
    while (n != &unk1C) {
        Class_80182020* next = n->next;
        fn_80182258(n);
        delete fn_800CC354_inline(n);
        n = next;
    }
}

int Class_800CD280::fn_800CC6E0()
{
    // NON-MATCHING: first draft
    if (unkA0 && *(int*)((char*)lbl_803C020C->renderer->unk60 + 0x18) != *(int*)((char*)unkA0 + 0xD4)) {
        return 0;
    }
    float r = unk60->unk104;
    Vec v(r, r, r);
    Class_80039DD0 box(unk78 - v, unk78 + v);
    return fn_8018227C((const Struct_8018227C_Planes*)lbl_803C020C->unk114, (const Struct_8018227C_Box*)&box);
}

void Class_800CC4F4::fn_801916B8()
{
    // NON-MATCHING: the original sets up the found vector with explicit resize and copy loops
    // around the query (about 70 instructions this draft lacks)
    for (Class_80182020_It it(unk1C.next); it != Class_80182020_It(&unk1C); ++it) {
        fn_800CC354_inline(it.unk0)->fn_800CC354();
    }
    if (lbl_803C020C->playerThing) {
        Vec eye = ((Class_800F5AE0*)lbl_803C020C->cameraStack->fn_800F681C())->fn_800F59E4();
        Class_8017D3F8_Vec found(0);
        unsigned long n = unk28.fn_8017D8E0(Class_80039DD0(eye, eye), found);
        Class_8017DEF8** p = found.fn_80191A44_inline2();
        for (unsigned long i = 0; n > i; i++) {
            Class_800CD280* r = (Class_800CD280*)p[i];
            Vec d = eye - r->unk78;
            float d2 = fn_vecops_inline(d, d);
            float far = r->unk60->unk108;
            if (d2 > far * far) {
                continue;
            }
            float near = r->unk60->unk10C;
            if (d2 > near * near && !r->fn_800CC6E0()) {
                continue;
            }
            Struct_8006C170 desc;
            desc.unk8 = r->unk60;
            desc.unk14 = r->unk78;
            desc.unk20 = r->unk90;
            desc.unk10 = r->unkA0;
            desc.unk0 = (Class_801960B8*)r->unk64.unk0;
            desc.unk4 = r->unk6C;
            unk28.fn_8017E354(r);
            fn_80182258(&r->unk58);
            delete r;
        }
    }
    unkC = unk8->unk0 + 5;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

void Class_800CC4F4::fn_v00(const Struct_8006C170* d)
{
    // NON-MATCHING: first draft
    Class_800CD280* r = new Class_800CD280;
    r->unk60 = d->unk8;
    r->unk64.fn_801960B8_inline3(d->unk0);
    r->unk6C = d->unk4;
    r->unk78 = d->unk14;
    if (d->unk34 && d->unk34->fn_8014A3C8()) {
        r->unk70 = d->unk34;
        r->unk84 = r->unk70->fn_8014A8BC(r->unk78);
    } else {
        r->unk70 = 0;
        r->unk84 = r->unk78;
    }
    r->unk90 = d->unk20;
    r->unkA0 = (Struct_80132914_Zone*)d->unk10;
    r->fn_800CD2F4();
    fn_801821CC(&unk1C, &r->unk58);
    unk28.fn_8017D268(r);
}

Class_800CD280::Class_800CD280()
{
}

Class_80066F58_Spawner* fn_800CD3C0()  // makes the spawner
{
    // NON-MATCHING: first draft
    return new Class_800CC4F4;
}

void fn_800CD3FC(Class_80066F58_Spawner* s)  // deletes it
{
    delete static_cast<Class_800CC4F4*>(s);
}

int Class_800CC4F4::fn_v01(Class_800683D4* c)
{
    return c->unk134->unk10C != 0.0f;
}

int Class_800CC4F4::fn_v02(const Struct_8006C170* d)
{
    if (!d->unk38) {
        return 0;
    }
    return d->unk8->unk10C != 0.0f;
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEDB4 = 0;
int lbl_803BEDB8 = 0;
int lbl_803BEDBC = 0;

#include "elem/unk_static48.h"
