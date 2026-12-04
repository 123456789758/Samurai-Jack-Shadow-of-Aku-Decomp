#line 2 "c:/ad/jack/src/elem/bent/gamecube/system.cpp"
// The file name is made up (the original's isn't known).
// GameCube platform glue: the heap (dlmalloc on the OS arena), and the controller state kept per
// pad (elem/bent/pad.cpp).
// Built without automatic inlining (cflags_game_O2): the functions are in source order.
#include <new>
#include <stddef.h>
#include "elem/bent/pad.h"

extern "C" void* OSGetArenaLo(void);
extern "C" void* OSGetArenaHi(void);
extern "C" void OSSetArenaLo(void* addr);

struct mallinfo {
    /* 0x00 */ int arena;
    /* 0x04 */ int ordblks;
    /* 0x08 */ int smblks;
    /* 0x0C */ int hblks;
    /* 0x10 */ int hblkhd;
    /* 0x14 */ int usmblks;
    /* 0x18 */ int fsmblks;
    /* 0x1C */ int uordblks;
    /* 0x20 */ int fordblks;
    /* 0x24 */ int keepcost;
};

extern "C" void* malloc(size_t size);
extern "C" void free(void* p);
extern "C" void* realloc(void* p, size_t size);
extern "C" size_t malloc_usable_size(void* p);
extern "C" struct mallinfo mallinfo(void);

static void* s_arenaEnd = 0;
static int s_resetDisconnected = 1;  // reset a pad's state when it is unplugged

// Called from C (dlmalloc and elem/bent/heap.h), so these have C linkage

// 0x80198E48
// dlmalloc's statistics output, compiled out
extern "C" void platformPrintf(const char* fmt, ...)
{
}

// 0x80198E94
// MORECORE for dlmalloc: the first call hands out the whole arena
extern "C" void* platformMoreCore(int increment)
{
    if (s_arenaEnd == 0) {
        void* lo = OSGetArenaLo();
        OSSetArenaLo(s_arenaEnd = OSGetArenaHi());
        return lo;
    }
    if (increment != 0) {
        return (void*)-1;
    }
    return s_arenaEnd;
}

// 0x80198EF4
extern "C" void* platformMalloc(size_t size)
{
    return malloc(size);
}

// 0x80198F14
extern "C" void platformFree(void* p)
{
    if (p != 0) {
        free(p);
    }
}

// 0x80198F3C
extern "C" void* platformRealloc(void* p, size_t size)
{
    return realloc(p, size);
}

// 0x80198F5C
extern "C" size_t platformBlockSize(void* p)
{
    return malloc_usable_size(p);
}

// 0x80198F7C
int platformHeapSize()
{
    return mallinfo().arena;
}

// 0x80198FA4
int platformHeapFree()
{
    return mallinfo().fordblks;
}

// 0x80198FCC
void updatePadLocks()
{
    int enabled = s_resetDisconnected;
    for (int pad = 0; pad < 4; pad++) {
        PadState* state = getPad(pad);
        if (state->mConnected == 0) {
            if (state->mWasConnected != 0 && enabled) {
                state->reset();
                state->mWasConnected = 1;
            }
        } else {
            for (int i = 0; i < ARRAY_SIZE(state->mLocked); i++) {
                if (state->mLocked[i] != 0 && state->mButtons[i] == 0.0f) {
                    state->mLocked[i] = 0;
                }
            }
        }
    }
}

// 0x80199120
void setResetDisconnected(int enabled)
{
    s_resetDisconnected = enabled;
}

// 0x80199128
void getResetDisconnected(int* enabled)
{
    *enabled = s_resetDisconnected;
}

// 0x80199134
void resetPad(PadState* state)
{
    state->reset();
}

// 0x801991C4
void lockHeldButtons(PadState* state)
{
    for (int i = 0; i < ARRAY_SIZE(state->mLocked); i++) {
        state->mLocked[i] = state->mButtons[i] > 0.0f;
    }
}

static inline float maxValue(float left, float right)
{
    return left >= right ? left : right;
}

// 0x801991F8
// Rescales a stick position so that its (square-ish) magnitude maps to [lo, hi]
void rescaleStick(PadAxis* out, const PadAxis* in, float low, float high)
{
    // NON-MATCHING: both max() compares have their operands (and the branch) the other way round
    float stickX = in->mX;
    float stickY = in->mY;
    float absY = __builtin_fabsf(stickY);
    float absX = __builtin_fabsf(stickX);
    if (maxValue(absY, absX) < 0.001f) {
        out->mY = out->mX = 0.0f;
        return;
    }
    float scale = ((absX + absY) / maxValue(absY, absX) - 1.0f) * (high - low) + low;
    out->mX = stickX * scale;
    out->mY = stickY * scale;
}

// 0x80199280
void savePrevButtons()
{
    for (int pad = 0; pad < 4; pad++) {
        PadState* state = getPad(pad);
        if ((state->mWasConnected = state->mConnected) != 0) {
            for (int i = 0; i < ARRAY_SIZE(state->mButtons); i++) {
                state->mPrevButtons[i] = state->mButtons[i];
            }
        }
    }
}
