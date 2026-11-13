#ifndef JACKMAIN_UNK_800DFF98_H
#define JACKMAIN_UNK_800DFF98_H
// A timer (jackmain/unk_800DFEC0.cpp): a task that adds the scheduler's frame time each frame
// until the duration has passed. All names are placeholders (see CLAUDE.md).
#include "elem/bent/unk_80190F58.h"

class Class_800DFF98 : public Class_80191558 {
public:
    Class_800DFF98(Class_80192DE8* s, int prio);
    virtual ~Class_800DFF98();
    virtual void fn_801916B8();  // update

    int fn_800DFF34();  // stopped
    int fn_800DFF44();  // running
    int fn_800DFF58();  // paused
    int fn_800DFF6C();  // done
    float fn_800DFF80();  // the time passed
    float fn_800DFF88();  // the fraction passed
    void fn_800E0068(float t);  // starts it
    void fn_800E0104();  // resumes it
    void fn_800E0190();  // pauses it
    void fn_800E01F8();  // stops it

    float unk18;  // duration
    float unk1C;  // time passed
    int unk20;  // state: 0 stopped, 1 running, 2 paused, 3 done
};

#endif
