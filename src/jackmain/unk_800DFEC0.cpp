#line 2 "c:/ad/jack/src/jackmain/unk_800DFEC0.cpp"
// The timer (jackmain/unk_800DFF98.h). All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80190F58.h"
#include "jackmain/unk_800DFF98.h"

void Class_800DFF98::update()
{
    if (unk20 == 1) {
        unk1C += mManager->mScaledFrameTime;
        if (unk1C >= unk18) {
            unk20 = 3;
        } else {
            mFrame = mManager->mFrame + 1;
            linkBefore(&mManager->mFrameLists[mFrame & 63]);
        }
    }
}

int Class_800DFF98::fn_800DFF34()
{
    return unk20 == 0;
}

int Class_800DFF98::fn_800DFF44()
{
    return unk20 == 1;
}

int Class_800DFF98::fn_800DFF58()
{
    return unk20 == 2;
}

int Class_800DFF98::fn_800DFF6C()
{
    return unk20 == 3;
}

float Class_800DFF98::fn_800DFF80()
{
    return unk1C;
}

float Class_800DFF98::fn_800DFF88()
{
    return unk1C / unk18;
}

Class_800DFF98::Class_800DFF98(TaskManager* s, int prio)
    : Task(s, prio), unk18(0.0f), unk1C(0.0f), unk20(0)
{
}

Class_800DFF98::~Class_800DFF98()
{
    if (isScheduled()) {
        if (isScheduled()) {
            unlink();
        }
    }
}

void Class_800DFF98::fn_800E0068(float t)
{
    if (unk20 == 0) {
        unk18 = t;
        unk1C = 0.0f;
        if (!isScheduled()) {
            start();
        }
        unk20 = 1;
    }
}

void Class_800DFF98::fn_800E0104()
{
    if (unk20 == 2) {
        if (!isScheduled()) {
            start();
        }
        unk20 = 1;
    }
}

void Class_800DFF98::fn_800E0190()
{
    if (unk20 == 1) {
        unk20 = 2;
        if (isScheduled()) {
            if (isScheduled()) {
                unlink();
            }
        }
    }
}

void Class_800DFF98::fn_800E01F8()
{
    unk20 = 0;
}

#include "elem/unk_static48.h"
