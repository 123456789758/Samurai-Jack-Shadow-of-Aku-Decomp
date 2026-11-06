#line 2 "c:/ad/jack/src/elem/bent/unk_80194040.cpp"
// Random numbers from the current R250 generator, four-character codes, byte-swapping copies and
// a few helpers. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include "elem/bent/gamecube/unk_801992F4.h"

extern "C" long long OSGetTime(void);

static Class_801992F4 lbl_8038A690;
static u32 lbl_8038AA7C[256];  // random words for fn_801943AC
static Class_801992F4* lbl_803BF39C = &lbl_8038A690;  // current generator
static int lbl_803BF3A0 = 0;

// Makes rng the current generator; returns the previous one
Class_801992F4* fn_80194080(Class_801992F4* rng)
{
    Class_801992F4* old = lbl_803BF39C;
    lbl_803BF39C = rng;
    return old;
}

void fn_80194090()
{
    lbl_803BF39C->fn_80199430(OSGetTime());
}

// In [0, x)
float fn_801940CC(float x)
{
    return x * ((float)lbl_803BF39C->fn_80199450() * (1.0f / 4294967296.0f));
}

// In [lo, hi)
float fn_8019412C(float lo, float hi)
{
    return lo + (hi - lo) * ((float)lbl_803BF39C->fn_80199450() * (1.0f / 4294967296.0f));
}

u32 fn_8019419C()
{
    return lbl_803BF39C->fn_80199450();
}

// In [0, n)
u32 fn_801941C0(u32 n)
{
    return ((unsigned long long)lbl_803BF39C->fn_80199450() * n) >> 32;
}

// In [lo, hi)
int fn_801941FC(int lo, int hi)
{
    u32 n = hi - lo;
    return (((unsigned long long)lbl_803BF39C->fn_80199450() * n) >> 32) + lo;
}

// The first four characters as a big-endian code
int fn_8019423C(const char* s)
{
    if (!s || !*s) {
        return 0;
    }
    int code = *s << 24;
    if (!*++s) {
        return code;
    }
    code |= *s << 16;
    if (!*++s) {
        return code;
    }
    code |= *s << 8;
    if (!*++s) {
        return code;
    }
    code |= *s;
    return code;
}

// The same with at most n characters
int fn_801942A8(const char* s, int n)
{
    if (!s || !*s || n <= 0) {
        return 0;
    }
    int code = *s << 24;
    if (!*++s || !--n) {
        return code;
    }
    code |= *s << 16;
    if (!*++s || !--n) {
        return code;
    }
    code |= *s << 8;
    if (!*++s || !--n) {
        return code;
    }
    code |= *s;
    return code;
}

// Copies elements of elemSize bytes, reversing the bytes of each
void fn_80194334(void* dst, const void* src, int size, int elemSize)
{
    if (elemSize <= 1) {
        memcpy(dst, src, size);
        return;
    }
    char* d = (char*)dst;
    const char* s = (const char*)src;
    int n = size / elemSize;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < elemSize; j++) {
            *d++ = s[elemSize - 1 - j];
        }
        s += elemSize;
    }
}

static inline u32 fn_801943AC_inline(u32 key)
{
    u32 hash = 0;
    for (int i = 0; i < 4; i++) {
        hash = ((hash >> 7) | (hash << 25)) ^ lbl_8038AA7C[key & 0xFF];
        key >>= 8;
    }
    return hash;
}

u32 fn_801943AC(u32 key)
{
    if (!lbl_803BF3A0) {
        for (int i = 0; i < 256; i++) {
            lbl_8038AA7C[i] = lbl_803BF39C->fn_80199450();
        }
        lbl_803BF3A0 = 1;
    }
    return fn_801943AC_inline(key);
}

// Moves *x towards target at speed for dt; returns the integral of x over that time
static inline float fn_80194440_inline(float* x, float cur, float target, float dt, float speed, float d)
{
    float t = d / speed;
    float sum = (cur + target) * 0.5f * t + target * (dt - t);
    *x = target;
    return sum;
}

float fn_80194440(float* x, float target, float dt, float speed)
{
    float cur = *x;
    if (cur < target) {
        float next = cur + speed * dt;
        if (next <= target) {
            *x = next;
            return (cur + next) * 0.5f * dt;
        }
        return fn_80194440_inline(x, cur, target, dt, speed, target - cur);
    } else {
        float next = cur - speed * dt;
        if (next >= target) {
            *x = next;
            return (cur + next) * 0.5f * dt;
        }
        return fn_80194440_inline(x, cur, target, dt, speed, cur - target);
    }
}

// The power of two above the highest set bit
u32 fn_801944E0(u32 x)
{
    if (!x) {
        return 1;
    }
    while (x & (x - 1)) {
        x &= x - 1;
    }
    return x << 1;
}
