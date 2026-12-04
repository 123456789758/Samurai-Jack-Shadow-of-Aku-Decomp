#line 2 "c:/ad/jack/src/jackmain/unk_800D46E4.cpp"
// The sim's overlays (jackmain/unk_800D46E4.h). All names are placeholders (see CLAUDE.md).
// NON-MATCHING: 1 of 30 functions still differ (each has a note). Also, the original has a small
// function at 800D6238 that frees a string's buffer and returns 1, not reproduced.
#include "elem/macros.h"
#include <new>
#include <map>
#include <string>
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "jackmain/unk_800D46E4.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

TaskManager* fn_80084FC4();  // the second scheduler (jackmain/game.cpp)

typedef std::map<std::string, Class_800D63C0*> Map_800D46E4;

Class_800D46E4::Class_800D46E4() : Task(fn_80084FC4(), 3)
{
    unk30 = 0;
}

void Class_800D46E4::fn_800D4790(const char* name, Func_800D4790 done)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; an if/else is laid out the
    // other way round; 48 of 196 instructions differ (ours has 1 more), starting before the call to
    // __builtin_new.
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
            scheduleNextFrameIfIdle(this);
        }
        unk30 = 1;
    } else {
        unk30 = 0;
        delete o;
    }
}

void Class_800D46E4::stopOverlay(const char* name)
{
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

void Class_800D46E4::update()
{
    Map_800D46E4::iterator it;
    for (it = unk1C.begin(); it != unk1C.end(); ++it) {
        Class_800D63C0* o = (*it).second;
        if (o) {
            if (!o->unk28) {
                o->fn_800D7FE8();
            } else {
                int a = o->unk2C;
                if (unk2C) {
                    unk2C(a);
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
        scheduleNextFrame(this);
    }
}

void Class_800D46E4::startOverlay(const char* name)
{
    fn_800D4790(name, 0);
}

int Class_800D46E4::fn_800D61EC()
{
    return unk30;
}

void fn_800D61F4()
{
    g_sim->overlays = new Class_800D46E4;
}

Class_800D46E4* fn_800D622C()
{
    return static_cast<Class_800D46E4*>(g_sim->overlays);
}

// Unreferenced: destroys a string
int fn_800D6238(std::string* s)
{
    s->~basic_string();
    return 1;
}

void Class_800D46E4::fn_800D6288()
{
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

#include "elem/unk_static88.h"
