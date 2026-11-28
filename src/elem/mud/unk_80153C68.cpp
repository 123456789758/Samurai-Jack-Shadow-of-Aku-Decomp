#line 2 "c:/ad/jack/src/elem/mud/unk_80153C68.cpp"
// A node that plays voice lines: one of eight names replaces "body" in its resource's name, and a
// voice player (elem/mud/unk_80155148.cpp) plays it. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
void* fn_8006CAE0(const char* name, Class_8013EA5C* a);
void fn_8004E8B8(char* buf, const char* fmt, ...);
Class_80107BB0_Vec4 fn_80107BB0(Class_80110DEC* n);

// The voice player (elem/mud/unk_80155148.cpp)
class Class_80155148 {
public:
    Class_80155148();
    void fn_80155330(const char* name);   // starts
    void fn_80155F4C(const Mat& m, const Class_80107BB0_Vec4& cells);
    void fn_80156040(const char* name, int flags);  // plays a line
    void fn_801560A4();                   // stops
    void fn_801560EC();
};

class Class_80154CFC : public Class_800FD498 {
public:
    Class_80154CFC();
    virtual ~Class_80154CFC();
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual int fn_80110F7C(Struct_80110F74* ctx);
    virtual void fn_8010E930(std::vector<char>& out);
    virtual int fn_8010EB24(Struct_8010EB24& in);
    virtual void fn_v06(unsigned long flags);
    virtual void fn_v23();

    void fn_80153D40();  // plays the current line
    void fn_80154EA4();

    const char* unk24;     // resource name
    const char* unk28[8];  // line names
    Class_80155148* unk48;
    int unk4C;
    void* unk50;           // sound
    int unk54;             // on
    int unk58;             // saved
};

int Class_80154CFC::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: first draft
    if (!Class_800FD498::fn_80110F74(ctx)) {
        return 0;
    }
    char* t = (char*)unk14;
    unk24 = t + 0x28 + *(int*)(t + 0x28);
    if (!unk24) {
        return 0;
    }
    for (int i = 0; i < 8; i++) {
        int* tbl = (int*)(t + 0x30 + *(int*)(t + 0x30));
        unk28[i] = (const char*)&tbl[i] + tbl[i];
    }
    unk48 = new Class_80155148;
    char buf[0x104];
    buf[0] = 0;
    fn_8004E8B8(buf, "%s_sfx", unk24);
    unk50 = fn_8006CAE0(buf, 0);
    return 1;
}

void Class_80154CFC::fn_80153D40()
{
    // NON-MATCHING: objdiff still flags the two moves of the "body" literal's address
    // (std::max/std::min: their reference temporaries keep i in memory)
    int i = (int)(unk8[6] - 1.0f);
    i = std::max(0, i);
    i = std::min(7, i);
    unk48->fn_801560EC();
    std::string s(unk24);
    s = s.substr(0, s.rfind("body"));
    s += unk28[i];
    unk48->fn_80156040(s.c_str(), unk8[8] != 0.0f ? 2 : 4);
}

void Class_80154CFC::fn_v06(unsigned long flags)
{
    // NON-MATCHING: first draft
    if (!unk58) {
        return;
    }
    if (flags & 0x40000000) {
        unk48->fn_80155F4C(fn_800FD588(), fn_80107BB0(this));
    }
    if (flags & 0x11) {
        int on = 0;
        if (unk8[4] != 0.0f) {
            on = fn_800FD568() != 0.0f;
        }
        int was = unk54;
        unk54 = on;
        if (was != on) {
            if (on) {
                unk48->fn_80155330(unk24);
                if (!unk50) {
                    char buf[0x104];
                    buf[0] = 0;
                    fn_8004E8B8(buf, "%s_sfx", unk24);
                    unk50 = fn_8006CAE0(buf, 0);
                }
            } else {
                unk48->fn_801560A4();
            }
        }
    }
    if (flags & 0x40) {
        fn_80153D40();
    }
}

void Class_80154CFC::fn_8010E930(std::vector<char>& out)
{
    Class_800FD498::fn_8010E930(out);
    out.insert(out.end(), (char*)&unk58, (char*)(&unk58 + 1));
}

void fn_80154CF4()
{
}

void Class_80154CFC::fn_v23()
{
}

Class_80154CFC::Class_80154CFC() : unk24(0), unk48(0), unk54(0), unk58(1)
{
}

class Class_80155148_Holder {  // what the voice player's vtable sees at 0x58
public:
    virtual ~Class_80155148_Holder();
};

Class_80154CFC::~Class_80154CFC()
{
    // NON-MATCHING: first draft
    if (unk48) {
        delete (Class_80155148_Holder*)((char*)unk48 + 0x58);
    }
}

// Formats into a 0x104-byte path
static void fn_80154DC0(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    buf[0x103] = 0;
}

int Class_80154CFC::fn_80110F7C(Struct_80110F74* ctx)
{
    if (!Class_800FD498::fn_80110F7C(ctx)) {
        return 0;
    }
    return 1;
}

void Class_80154CFC::fn_80154EA4()
{
    // NON-MATCHING: first draft
    int on = 0;
    if (unk8[4] != 0.0f) {
        on = fn_800FD568() != 0.0f;
    }
    int was = unk54;
    unk54 = on;
    if (was != on) {
        if (on) {
            unk48->fn_80155330(unk24);
            if (!unk50) {
                char buf[0x104];
                buf[0] = 0;
                fn_8004E8B8(buf, "%s_sfx", unk24);
                unk50 = fn_8006CAE0(buf, 0);
            }
        } else {
            unk48->fn_801560A4();
        }
    }
}

int Class_80154CFC::fn_8010EB24(Struct_8010EB24& in)
{
    // NON-MATCHING: first draft
    int ok = Class_800FD498::fn_8010EB24(in);
    unsigned long n = in.unk4 - in.unk0;
    if (n > 4) {
        n = 4;
    }
    char* d = (char*)&unk58;
    const char* e = in.unk0 + n;
    while (in.unk0 < e) {
        *d++ = *in.unk0++;
    }
    return n == 4 && ok;
}
