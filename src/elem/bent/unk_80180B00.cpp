#line 2 "c:/ad/jack/src/elem/bent/unk_80180B00.cpp"
// Per-thread stacks of function scope records, and copies of them for stack reports. All names
// are placeholders (see CLAUDE.md).
#include <new>
#include <string>

#include "elem/bent/unk_80180B00.h"
#include "elem/bent/unk_8018BA3C.h"

struct OSThread;
extern "C" OSThread* OSGetCurrentThread();
extern "C" int OSDisableInterrupts();
extern "C" int OSRestoreInterrupts(int level);

class Class_80180B00_Lock {
public:
    Class_80180B00_Lock() { unk0 = OSDisableInterrupts() != 0; }
    ~Class_80180B00_Lock() { OSRestoreInterrupts(unk0); }

    int unk0;
};

struct Class_80180B00_Slot {
    OSThread* unk0;
    Class_80181E2C* unk4;  // innermost scope
};

Class_80180B00_Slot lbl_802B1550[10] = {{0, 0}};
int lbl_802B15A0[32] = {0};

int lbl_803BF2D0 = 0;  // slots in use
int lbl_803BF2D4 = 0;
int lbl_803BF2D8 = 0;
int lbl_803BF2DC = 0;
int lbl_803BF2E0 = 0;
int lbl_803BF2E4 = 0;
int lbl_803BF2E8 = 0;
float lbl_803BF2EC = -1.0f;
float lbl_803BF2F0 = 0.0f;

// The current thread's innermost scope, or 0 if all slots are taken
Class_80181E2C** fn_80180B00()
{
    OSThread* thread = OSGetCurrentThread();
    Class_80180B00_Lock lock;
    int free = -1;
    for (int i = 0; i < lbl_803BF2D0; i++) {
        if (lbl_802B1550[i].unk0 == thread) {
            return &lbl_802B1550[i].unk4;
        }
        if (free < 0 && lbl_802B1550[i].unk4 == 0) {
            free = i;
        }
    }
    if (free < 0) {
        if (lbl_803BF2D0 >= 10) {
            return 0;
        }
        free = lbl_803BF2D0++;
    }
    lbl_802B1550[free].unk0 = thread;
    return &lbl_802B1550[free].unk4;
}

bool fn_80180C0C(const Class_80181EF8* s, int i, std::string& module, std::string& func,
                 std::string& file, int& line)
{
    if (s != 0 && i < s->unk0) {
        module = "???";
        if (s->unk4[i].unk8 != 0) {
            func = s->unk4[i].unk8;
        } else {
            func = "???";
        }
        if (s->unk4[i].unk0 != 0) {
            file = s->unk4[i].unk0;
        } else {
            file = "???";
        }
        line = s->unk4[i].unk4;
        return true;
    }
    module = func = file = "";
    line = 0;
    return false;
}

Class_80181E2C::Class_80181E2C(const char* file, int line, const char* func)
{
    unk0 = file;
    unk4 = line;
    unk8 = func;
    Class_80181E2C** top = fn_80180B00();
    if (top != 0) {
        unkC = *top;
        unk10 = unkC != 0 ? unkC->unk10 + 1 : 0;
        *top = this;
    }
}

Class_80181E2C::~Class_80181E2C()
{
    Class_80181E2C** top = fn_80180B00();
    if (top != 0) {
        *top = (*top)->unkC;
    }
}

int fn_80181EEC()
{
    return 1;
}

void fn_80181EF4()
{
}

Class_80181EF8* fn_80181EF8()
{
    Class_80181E2C** top = fn_80180B00();
    int n = 0;
    if (top == 0) {
        return 0;
    }
    for (Class_80181E2C* p = *top; p != 0; p = p->unkC) {
        n++;
    }
    Class_80181EF8* s = (Class_80181EF8*)fn_80198EF4(n * sizeof(Class_80181EF8_Entry) + 4);
    if (s != 0) {
        s->unk0 = n;
        int i = 0;
        for (Class_80181E2C* p = *top; p != 0; p = p->unkC) {
            const char* file = p->unk0;
            int line = p->unk4;
            const char* func = p->unk8;
            Class_80181EF8_Entry& e = s->unk4[i];
            e.unk0 = file;
            e.unk4 = line;
            e.unk8 = func;
            i++;
        }
    }
    return s;
}

int fn_80181FA4(const Class_80181EF8* s)
{
    return s != 0 ? s->unk0 : 0;
}

void fn_80181FBC(Class_80181EF8* s)
{
    fn_80198F14(s);
}
