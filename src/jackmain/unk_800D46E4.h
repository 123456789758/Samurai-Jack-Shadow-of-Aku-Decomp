#ifndef JACKMAIN_UNK_800D46E4_H
#define JACKMAIN_UNK_800D46E4_H
// The sim's overlays (lbl_803C020C->unkE4, jackmain/unk_800D46E4.cpp): objects of
// jackmain/unk_800D63C0.cpp started by name, updated by a task until they are done, then deleted
// (with a callback). All names are placeholders (see CLAUDE.md).
#include <map>
#include <string>
#include "elem/bent/unk_80190F58.h"
#include "elem/mud/sim.h"
#include "jackmain/unk_800D63C0.h"

typedef void (*Func_800D4790)(int aEnded);  // gets whether A (not B) ended it

class Class_800D46E4 : public Class_80142760_E4, public Class_80191558 {
public:
    Class_800D46E4();
    virtual ~Class_800D46E4() {}
    virtual void fn_800D60F0(const char* name);  // starts one
    virtual void fn_800D60F4(const char* name);  // stops one
    virtual void fn_800D6288();  // draws them
    virtual void fn_801916B8();  // updates them

    void fn_800D4790(const char* name, Func_800D4790 done);  // starts one, with a callback
    void fn_800D4CC8();  // stops all
    int fn_800D61EC();  // one is running

    std::map<std::string, Class_800D63C0*> unk1C;
    Func_800D4790 unk2C;  // called when one is done
    int unk30;  // one is running
};

void fn_800D61F4();  // makes it
Class_800D46E4* fn_800D622C();  // the sim's

#endif
