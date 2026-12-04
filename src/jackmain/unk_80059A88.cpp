#line 2 "c:/ad/jack/src/jackmain/unk_80059A88.cpp"
// A stand-in AI controller (Class_80059ED8) that takes over a character from its controller and
// passes it the movement messages; an empty script gives the character back to it. All names are
// placeholders (see CLAUDE.md).
#include "elem/macros.h"
#include <new>
#include <string>
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/unk_8003F26C.h"
#include "elem/unk_basicstring.h"

int lbl_803BE4AC = 0;
int lbl_803BE4B0 = 0;
int lbl_803BE4B4 = 0;

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class Class_80059ED8 : public Class_80044144 {
public:
    Class_80059ED8(Class_80004D5C* old) { unkB0 = old; }
    virtual void fn_8006A7FC(const int* msg);

    Class_80004D5C* unkB0;  // the controller it stands in for
};

void Class_80059ED8::fn_8006A7FC(const int* msg)
{
    switch (*msg) {
    case 0xD ... 0x15:
    case 0x20 ... 0x23:
    case 0x2A:
    case 0x2C:
        unkB0->fn_8006A7FC(msg);
        break;
    case 0x27: {
        const char* script = (const char*)msg[2];
        if (!script || !*script) {
            unk28->fn_8006ACF8(unkB0, 0);
            unkB0->start();
            delete this;
        } else {
            Class_80044144::fn_8006A7FC(msg);
        }
        break;
    }
    default:
        Class_80044144::fn_8006A7FC(msg);
        break;
    }
}

Class_80044144* fn_80059F28(Class_80004D5C* old)
{
    return new Class_80059ED8(old);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
