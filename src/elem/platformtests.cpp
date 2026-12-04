#line 2 "c:/ad/jack/src/elem/platformtests.cpp"
// The file name is made up (the original's isn't known).
// Tests on what a platform tells its listener (elem/mud/platform.h). What they test (the event's
// unk8 and unkC) is unknown.
#include <new>
#include "elem/mud/platform.h"

// 0x8015A568
int fn_8015A568(const PlatformEvent* event)
{
    return event->unk8 > 0.0f;
}

// 0x8015A584
int fn_8015A584(const PlatformEvent* event)
{
    int result = 0;
    if (fn_8015A568(event) && event->unkC.i != 0) {
        result = 1;
    }
    return result;
}

// 0x8015A5C0
int fn_8015A5C0(const PlatformEvent* event)
{
    int result = 0;
    if (!(event->unk8 > 0.0f) && event->unkC.i != 0) {
        result = 1;
    }
    return result;
}
