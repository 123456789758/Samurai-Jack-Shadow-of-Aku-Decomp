#line 2 "c:/ad/jack/src/elem/bent/gamecube/unk_80198E48.cpp"
// GameCube platform glue: the heap (dlmalloc on the OS arena), and the controller state kept per
// pad (elem/bent/unk_801960B8.cpp). All names are placeholders (see CLAUDE.md).
// Built without automatic inlining (cflags_game_O2): the functions are in source order.
#include <new>
#include <stddef.h>
#include "elem/bent/unk_801960B8.h"

extern "C" void* OSGetArenaLo(void);
extern "C" void* OSGetArenaHi(void);
extern "C" void OSSetArenaLo(void* addr);

struct mallinfo {
    int arena;
    int ordblks;
    int smblks;
    int hblks;
    int hblkhd;
    int usmblks;
    int fsmblks;
    int uordblks;
    int fordblks;
    int keepcost;
};

extern "C" void* malloc(size_t size);
extern "C" void free(void* p);
extern "C" void* realloc(void* p, size_t size);
extern "C" size_t malloc_usable_size(void* p);
extern "C" struct mallinfo mallinfo(void);


// Called from C (dlmalloc and elem/bent/unk_8018BA3C.h), so these have C linkage
static void* lbl_803BF3B8 = 0;
static int lbl_803BF3BC = 1;

extern "C" void fn_80198E48(const char* fmt, ...)
{
}

// MORECORE for dlmalloc: the first call hands out the whole arena
extern "C" void* fn_80198E94(int increment)
{
    if (lbl_803BF3B8 == 0) {
        void* lo = OSGetArenaLo();
        OSSetArenaLo(lbl_803BF3B8 = OSGetArenaHi());
        return lo;
    }
    if (increment != 0) {
        return (void*)-1;
    }
    return lbl_803BF3B8;
}

extern "C" void* fn_80198EF4(size_t size)
{
    return malloc(size);
}

extern "C" void fn_80198F14(void* p)
{
    if (p != 0) {
        free(p);
    }
}

extern "C" void* fn_80198F3C(void* p, size_t size)
{
    return realloc(p, size);
}

extern "C" size_t fn_80198F5C(void* p)
{
    return malloc_usable_size(p);
}

int fn_80198F7C()
{
    return mallinfo().arena;
}

int fn_80198FA4()
{
    return mallinfo().fordblks;
}

void fn_80198FCC()
{
    int enabled = lbl_803BF3BC;
    for (int pad = 0; pad <= 3; pad++) {
        Class_80199134* state = fn_801967A8(pad);
        if (state->unk88 == 0) {
            if (state->unk8C != 0 && enabled) {
                state->fn_80199134_inline();
                state->unk8C = 1;
            }
        } else {
            for (int i = 0; i < 9; i++) {
                if (state->unk64[i] != 0 && state->unk18[i] == 0.0f) {
                    state->unk64[i] = 0;
                }
            }
        }
    }
}

void fn_80199120(int enabled)
{
    lbl_803BF3BC = enabled;
}

void fn_80199128(int* enabled)
{
    *enabled = lbl_803BF3BC;
}

void fn_80199134(Class_80199134* state)
{
    state->fn_80199134_inline();
}

void fn_801991C4(Class_80199134* state)
{
    for (int i = 0; i < 9; i++) {
        state->unk64[i] = state->unk18[i] > 0.0f;
    }
}

static inline float fn_801991F8_inline(float a, float b)
{
    return a >= b ? a : b;
}

// Rescales a stick position so that its (square-ish) magnitude maps to [lo, hi]
void fn_801991F8(Class_801991F8* out, const Class_801991F8* in, float lo, float hi)
{
    // NON-MATCHING: both max() compares have their operands (and the branch) the other way round
    float x = in->unk0;
    float y = in->unk4;
    float ay = __builtin_fabsf(y);
    float ax = __builtin_fabsf(x);
    if (fn_801991F8_inline(ay, ax) < 0.001f) {
        out->unk4 = out->unk0 = 0.0f;
        return;
    }
    float scale = ((ax + ay) / fn_801991F8_inline(ay, ax) - 1.0f) * (hi - lo) + lo;
    out->unk0 = x * scale;
    out->unk4 = y * scale;
}

void fn_80199280()
{
    for (int pad = 0; pad <= 3; pad++) {
        Class_80199134* state = fn_801967A8(pad);
        if ((state->unk8C = state->unk88) != 0) {
            for (int i = 0; i < 9; i++) {
                state->unk3C[i] = state->unk18[i];
            }
        }
    }
}
