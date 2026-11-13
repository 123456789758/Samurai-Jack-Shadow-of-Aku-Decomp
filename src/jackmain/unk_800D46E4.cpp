#line 2 "c:/ad/jack/src/jackmain/unk_800D46E4.cpp"
// The sim's overlays (jackmain/unk_800D46E4.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: first draft (also, the original has a small function at 800D6238 that frees a
// string's buffer and returns 1, not reproduced)
#include <new>
#include <map>
#include <string>
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_800D46E4.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('font', 1, 0x20);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('levl', 0x23, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

Class_80192DE8* fn_80084FC4();  // the second scheduler (jackmain/game.cpp)

typedef std::map<std::string, Class_800D63C0*> Map_800D46E4;

Class_800D46E4::Class_800D46E4() : Class_80191558(fn_80084FC4(), 3)
{
    // NON-MATCHING: first draft
    unk30 = 0;
}

void Class_800D46E4::fn_800D4790(const char* name, Func_800D4790 done)
{
    // NON-MATCHING: first draft
    Class_800D63C0* o = new Class_800D63C0;
    if (unk30) {
        return;
    }
    unk2C = done;
    if (done) {
        o->unkBC = 1;
    }
    if (o->fn_800D7608(name)) {
        if (unk1C.find(name) == unk1C.end()) {
            unk1C.insert(std::make_pair(std::string(name), o));
            fn_80191558_inline2(this);
        }
        unk30 = 1;
    } else {
        unk30 = 0;
        delete o;
    }
}

void Class_800D46E4::fn_800D60F4(const char* name)
{
    // NON-MATCHING: first draft
    Map_800D46E4::iterator it = unk1C.find(name);
    if (it != unk1C.end()) {
        if ((*it).second) {
            delete (*it).second;
            (*it).second = 0;
        }
        unk1C.erase(it);
        unk30 = 0;
    }
}

void Class_800D46E4::fn_800D4CC8()
{
    // NON-MATCHING: first draft
    Map_800D46E4::iterator it;
    for (it = unk1C.begin(); it != unk1C.end(); ++it) {
        if ((*it).second) {
            delete (*it).second;
            (*it).second = 0;
        }
    }
    unk1C.clear();
    unk30 = 0;
}

void Class_800D46E4::fn_801916B8()
{
    // NON-MATCHING: first draft
    Map_800D46E4::iterator it;
    for (it = unk1C.begin(); it != unk1C.end(); ++it) {
        Class_800D63C0* o = (*it).second;
        if (o) {
            if (!o->unk28) {
                o->fn_800D7FE8();
            } else {
                if (unk2C) {
                    unk2C(o->unk2C);
                }
                delete o;
                (*it).second = 0;
                unk30 = 0;
            }
        }
    }
    int done;
    do {
        done = 1;
        for (it = unk1C.begin(); it != unk1C.end(); ++it) {
            if (!(*it).second) {
                unk1C.erase(it);
                done = 0;
                break;
            }
        }
    } while (!done);
    if (unk1C.size()) {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
}

void Class_800D46E4::fn_800D60F0(const char* name)
{
    fn_800D4790(name, 0);
}

int Class_800D46E4::fn_800D61EC()
{
    return unk30;
}

void fn_800D61F4()
{
    lbl_803C020C->unkE4 = new Class_800D46E4;
}

Class_800D46E4* fn_800D622C()
{
    return static_cast<Class_800D46E4*>(lbl_803C020C->unkE4);
}

void Class_800D46E4::fn_800D6288()
{
    // NON-MATCHING: first draft
    Map_800D46E4::iterator it;
    for (it = unk1C.begin(); it != unk1C.end(); ++it) {
        if ((*it).second) {
            (*it).second->fn_800D838C();
        }
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE20 = 0;
int lbl_803BEE24 = 0;
int lbl_803BEE28 = 0;

#include "elem/unk_static48.h"
