#line 2 "c:/ad/jack/src/elem/bent/unk_8018BE6C.cpp"
// See unk_8018BE6C.h. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_8018BE6C.h"
#include "elem/bent/unk_80190F58.h"

Class_8018C4F8::~Class_8018C4F8() {}

// Advances the objects that are still on their way up
class Class_8018C564 : public Class_80191558 {
public:
    Class_8018C564();
    virtual void fn_801916B8();
};

static Class_8018BE6C_List lbl_803C03D0;  // global listeners
static Class_8018BE6C_List lbl_803C03D8;  // objects still advancing
static Class_8018C564 lbl_803895A0;

// Maps a requested level to a state
static inline int fn_8018BF70_inline(int level, int state)
{
    switch (level) {
    case 0:
        state = 1;
        break;
    case 1:
        state = 2;
        break;
    case 2:
        state = 3;
        break;
    }
    return state;
}

Class_8018C564::Class_8018C564() : Class_80191558(fn_80192DE8(), 12) {}

Class_8018C5B0::Class_8018C5B0(void* data, int size)
    : unk0(3), unk4(-1), unk8(data), unkC(size), unk18(this)
{
}

Class_8018C5B0::~Class_8018C5B0() {}

void Class_8018C5B0::fn_8018C64C(void* data, int size)
{
    unk8 = data;
    unkC = size;
}

void Class_8018C5B0::fn_8018BE6C()
{
    if (unk0 == 0) {
        return;
    }
    if (unk0 != 3) {
        fn_80182258(&unk18);
    }
    unk0 = 0;
    Class_8018BE6C_It it;
    for (it = unk10.begin(); it != unk10.end(); ++it) {
        ((Class_8018C4F8*)it.unk0)->fn_8018C658(this);
    }
    for (it = lbl_803C03D0.begin(); it != lbl_803C03D0.end(); ++it) {
        ((Class_8018C4F8*)it.unk0)->fn_8018C658(this);
    }
}

int Class_8018C5B0::fn_8018BF70(int level)
{
    int state = fn_8018BF70_inline(level, unk0);
    if (state > unk0) {
        unk0 = state;
        unk4 = -1;
        fn_8018C078();
        if (!fn_8018BF70_inline2()) {
            lbl_803C03D8.fn_8018BE6C_inline(&unk18);
            fn_80191558_inline2(&lbl_803895A0);
        }
    }
    return fn_8018BF70_inline2();
}

void Class_8018C5B0::fn_8018C078()
{
    int ok = 1;
    Class_8018BE6C_It it = 0;
    switch (unk0) {
    case 1:
        for (it = unk10.begin(); it != unk10.end(); ++it) {
            if (!((Class_8018C4F8*)it.unk0)->fn_8018C65C(this)) {
                ok = 0;
            }
        }
        for (it = lbl_803C03D0.begin(); it != lbl_803C03D0.end(); ++it) {
            if (!((Class_8018C4F8*)it.unk0)->fn_8018C65C(this)) {
                ok = 0;
            }
        }
        if (!ok) {
            break;
        }
        unk0 = 2;
        unk4 = -1;
    case 2:
        for (it = unk10.begin(); it != unk10.end(); ++it) {
            if (!((Class_8018C4F8*)it.unk0)->fn_8018C664(this)) {
                ok = 0;
            }
        }
        for (it = lbl_803C03D0.begin(); it != lbl_803C03D0.end(); ++it) {
            if (!((Class_8018C4F8*)it.unk0)->fn_8018C664(this)) {
                ok = 0;
            }
        }
        if (!ok) {
            unk4 = -1;
            break;
        }
        {
            int frame = fn_80192DE8()->unk0;
            if (unk4 == -1) {
                unk4 = frame;
                break;
            }
            if (unk4 == frame) {
                break;
            }
        }
        unk0 = 3;
    case 3:
        for (it = unk10.begin(); it != unk10.end(); ++it) {
            ((Class_8018C4F8*)it.unk0)->fn_8018C66C(this);
        }
        for (it = lbl_803C03D0.begin(); it != lbl_803C03D0.end(); ++it) {
            ((Class_8018C4F8*)it.unk0)->fn_8018C66C(this);
        }
        fn_80182258(&unk18);
        break;
    case 0:
        break;
    }
}

void Class_8018C4F8::fn_8018C658(Class_8018C5B0*) {}

int Class_8018C4F8::fn_8018C65C(Class_8018C5B0*)
{
    return 1;
}

int Class_8018C4F8::fn_8018C664(Class_8018C5B0*)
{
    return 1;
}

void Class_8018C4F8::fn_8018C66C(Class_8018C5B0*) {}

void Class_8018C564::fn_801916B8()
{
    Class_8018BE6C_It it = lbl_803C03D8.begin();
    while (it != lbl_803C03D8.end()) {
        Class_8018C5B0* obj = ((Class_8018C5B0_Node&)*it).fn_8018C5B0_inline();
        ++it;
        obj->fn_8018C078();
    }
    if (!lbl_803C03D8.empty()) {
        unkC = fn_80191558_inline5()->unk0 + 1;
        fn_80191558_inline4(&fn_80191558_inline5()->unk31C[unkC & 63]);
    }
}

void fn_8018C670(Class_8018C4F8* listener)
{
    fn_801821CC(&lbl_803C03D0, listener);
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
