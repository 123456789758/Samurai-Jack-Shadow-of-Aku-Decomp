#line 2 "c:/ad/jack/src/elem/bent/utils.cpp"
// The file name is made up (the original's isn't known).
// Random numbers from the current R250 generator, four-character codes, byte-swapping copies and
// a few helpers.
#include <new>
#include <string.h>
#include "elem/bent/gamecube/r250.h"

extern "C" long long OSGetTime(void);

static R250 s_defaultRandom;
static u32 s_hashWords[256];  // random words for hashWord
static R250* s_random = &s_defaultRandom;
static int s_hashReady = 0;

// 0x80194080
// Makes random the current generator; returns the previous one
R250* setRandomGenerator(R250* random)
{
    R250* previous = s_random;
    s_random = random;
    return previous;
}

// 0x80194090
void seedRandomFromTime()
{
    s_random->setIndex(OSGetTime());
}

// 0x801940CC
// In [0, max)
float randomFloat(float max)
{
    return max * ((float)s_random->next() * (1.0f / 4294967296.0f));
}

// 0x8019412C
// In [lo, hi)
float randomFloat(float low, float high)
{
    return low + (high - low) * ((float)s_random->next() * (1.0f / 4294967296.0f));
}

// 0x8019419C
u32 randomWord()
{
    return s_random->next();
}

// 0x801941C0
// In [0, count)
u32 randomInt(u32 count)
{
    return ((unsigned long long)s_random->next() * count) >> 32;
}

// 0x801941FC
// In [lo, hi)
int randomInt(int low, int high)
{
    u32 range = high - low;
    return (((unsigned long long)s_random->next() * range) >> 32) + low;
}

// 0x8019423C
// The first four characters as a big-endian code
int makeCode(const char* str)
{
    if (!str || !*str) {
        return 0;
    }
    int code = *str << 24;
    if (!*++str) {
        return code;
    }
    code |= *str << 16;
    if (!*++str) {
        return code;
    }
    code |= *str << 8;
    if (!*++str) {
        return code;
    }
    code |= *str;
    return code;
}

// 0x801942A8
// The same with at most count characters
int makeCode(const char* str, int count)
{
    if (!str || !*str || count <= 0) {
        return 0;
    }
    int code = *str << 24;
    if (!*++str || !--count) {
        return code;
    }
    code |= *str << 16;
    if (!*++str || !--count) {
        return code;
    }
    code |= *str << 8;
    if (!*++str || !--count) {
        return code;
    }
    code |= *str;
    return code;
}

// 0x80194334
// Copies elements of elemSize bytes, reversing the bytes of each
void copySwapped(void* dst, const void* src, int size, int elemSize)
{
    if (elemSize <= 1) {
        memcpy(dst, src, size);
        return;
    }
    char* out = (char*)dst;
    const char* in = (const char*)src;
    int count = size / elemSize;
    for (int i = 0; i < count; i++) {
        for (int byte = 0; byte < elemSize; byte++) {
            *out++ = in[elemSize - 1 - byte];
        }
        in += elemSize;
    }
}

static inline u32 hashWordInline(u32 key)
{
    u32 hash = 0;
    for (int i = 0; i < 4; i++) {
        hash = ((hash >> 7) | (hash << 25)) ^ s_hashWords[key & 0xFF];
        key >>= 8;
    }
    return hash;
}

// 0x801943AC
u32 hashWord(u32 key)
{
    if (!s_hashReady) {
        for (int i = 0; i < 256; i++) {
            s_hashWords[i] = s_random->next();
        }
        s_hashReady = 1;
    }
    return hashWordInline(key);
}

static inline float finishMove(float* value, float current, float target, float timeStep, float speed, float distance)
{
    float moveTime = distance / speed;
    float sum = (current + target) * 0.5f * moveTime + target * (timeStep - moveTime);
    *value = target;
    return sum;
}

// 0x80194440
// Moves *value towards target at speed for dt; returns the integral of the value over dt
float moveTowards(float* value, float target, float timeStep, float speed)
{
    float current = *value;
    if (current < target) {
        float next = current + speed * timeStep;
        if (next <= target) {
            *value = next;
            return (current + next) * 0.5f * timeStep;
        }
        return finishMove(value, current, target, timeStep, speed, target - current);
    } else {
        float next = current - speed * timeStep;
        if (next >= target) {
            *value = next;
            return (current + next) * 0.5f * timeStep;
        }
        return finishMove(value, current, target, timeStep, speed, current - target);
    }
}

// 0x801944E0
// The power of two above the highest set bit (1 for 0)
u32 nextPowerOfTwo(u32 value)
{
    if (!value) {
        return 1;
    }
    while (value & (value - 1)) {
        value &= value - 1;
    }
    return value << 1;
}
