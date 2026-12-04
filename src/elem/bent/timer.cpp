#line 2 "c:/ad/jack/src/elem/bent/timer.cpp"
// Hierarchical profiling timers: a tree of named timers ("a.b.c" paths under a "root"), each
// keeping the ticks of the last 10 frames plus min/max/total, for itself and with its children.
// pushTimer/popTimer charge the time between calls to the timer on top of a stack.
#include <new>
#include <string.h>
#include <stdlib.h>
#include "elem/bent/debug.h"

typedef long long s64;
typedef unsigned long long u64;
typedef unsigned long u32;

extern "C" s64 OSGetTime(void);

// Dolphin OS globals at 0x80000000 (only the bus clock is used here)
struct OSGlobals {
    /* 0x00 */ char mUnused[0xF8];
    /* 0xF8 */ u32 mBusClock;
};
#define OS_TIMER_CLOCK (((OSGlobals*)0x80000000)->mBusClock / 4)

enum { TIMER_FRAMES = 10 };

class Timer {
public:
    Timer(const char* name, Timer* parent);
    ~Timer();
    void computeStats();
    void print(int indent);

    /* 0x000 */ char mName[64];
    /* 0x040 */ Timer* mParent;
    /* 0x044 */ Timer* mFirstChild;  // sorted by name
    /* 0x048 */ Timer* mNextSibling;
    /* 0x050 */ s64 mTicks[TIMER_FRAMES];  // a ring, indexed by s_frameSlot
    /* 0x0A0 */ s64 mMin;  // over the frames (computeStats)
    /* 0x0A8 */ s64 mMax;
    /* 0x0B0 */ s64 mSum;
    /* 0x0B8 */ s64 mTotalTicks[TIMER_FRAMES];  // with the children
    /* 0x108 */ s64 mTotalMin;
    /* 0x110 */ s64 mTotalMax;
    /* 0x118 */ s64 mTotalSum;
};

class Stopwatch {
public:
    float elapsed();
    void reset();

    /* 0x00 */ s64 mStart;
};

float ticksToSeconds(u64 ticks);
void destroyTimersAtExit();
void chargeTimer(Timer* timer);
void pushTimer(Timer* timer);
void popTimer(Timer* timer);
void clearTimerFrame(Timer* timer);
void nextTimerFrame();
void printTimers();
void destroyTimers();

float g_msPerTick = 1000.0f / OS_TIMER_CLOCK;
Timer* g_rootTimer;
static s64 s_lastTime;  // when time was last charged
static int s_frameSlot = 0;
static int s_stackDepth = 0;
static Timer* s_timerStack[20];  // the root at the bottom

// 0x80192F24
Timer* getTimer(const char* path)
{
    static int unused;
    static int registered;  // the atexit cleanup

    if (g_rootTimer == 0) {
        if (registered == 0) {
            registered = 1;
            atexit(destroyTimersAtExit);
        }
        g_rootTimer = new Timer("root", 0);
        s_timerStack[0] = g_rootTimer;
    }

    Timer* node = g_rootTimer;
    const char* cursor = path;
    char buf[64];
    char* dst = buf;
    for (;;) {
        char chr = *cursor;
        if (chr == '.' || chr == '\0') {
            ELEM_ASSERT(184, dst - buf < (signed)sizeof(buf));
            *dst = '\0';

            Timer** link = &node->mFirstChild;
            Timer* child;
            while ((child = *link) != 0) {
                int cmp = strcmp(child->mName, buf);
                if (cmp == 0) {
                    goto found;
                }
                if (cmp > 0) {
                    break;
                }
                link = &child->mNextSibling;
            }
            child = new Timer(buf, node);
            child->mNextSibling = *link;
            *link = child;
        found:
            node = child;
            if (*cursor == '\0') {
                break;
            }
            cursor++;
            dst = buf;
        } else {
            *dst = *cursor;
            cursor++;
            dst++;
        }
    }
    return node;
}

// 0x80193098
void Timer::computeStats()
{
    int i;
    for (i = 0; i < TIMER_FRAMES; i++) {
        mTotalTicks[i] = mTicks[i];
    }
    for (Timer* child = mFirstChild; child != 0; child = child->mNextSibling) {
        child->computeStats();
        for (i = 0; i < TIMER_FRAMES; i++) {
            mTotalTicks[i] += child->mTotalTicks[i];
        }
    }
    mSum = mMax = mMin = mTicks[0];
    mTotalSum = mTotalMax = mTotalMin = mTotalTicks[0];
    for (i = 1; i < TIMER_FRAMES; i++) {
        s64 ticks = mTicks[i];
        if (mMin > ticks) {
            mMin = ticks;
        }
        if (ticks > mMax) {
            mMax = ticks;
        }
        mSum += ticks;
        ticks = mTotalTicks[i];
        if (mTotalMin > ticks) {
            mTotalMin = ticks;
        }
        if (ticks > mTotalMax) {
            mTotalMax = ticks;
        }
        mTotalSum += ticks;
    }
}

// Formats "<indent spaces><label>:" padded to column 40. The line is then printed by a debug
// print that is compiled out of this build, so only the formatting is left.
static inline void formatLabel(char* buf, int indent, const char* label)
{
    char* cursor = buf;
    for (int i = 0; i < indent; i++) {
        *cursor++ = ' ';
    }
    strcpy(cursor, label);
    cursor += strlen(label);
    *cursor++ = ':';
    int width = 40 - indent;
    while (cursor - buf < width) {
        *cursor++ = ' ';
    }
    *cursor = '\0';
}

// 0x80193278
void Timer::print(int indent)
{
    char buf[128];
    bool hasChildTime = false;

    for (Timer* child = mFirstChild; child != 0; child = child->mNextSibling) {
        if (child->mTotalMax != 0) {
            hasChildTime = true;
            break;
        }
    }

    if (hasChildTime) {
        for (Timer* child = mFirstChild; child != 0; child = child->mNextSibling) {
            child->print(indent + 2);
        }
        if (mSum != 0) {
            formatLabel(buf, indent + 2, "other");
        }
        formatLabel(buf, indent, "total");
    } else if (mMax != 0) {
        formatLabel(buf, indent, mName);
    }
}

// Same body as ticksToSeconds, which is defined later and so can't be inlined here
static inline float ticksToSecondsInline(u64 ticks)
{
    float clock = OS_TIMER_CLOCK;
    return (float)ticks / clock;
}

// 0x80193504
float Stopwatch::elapsed()
{
    return ticksToSecondsInline(OSGetTime() - mStart);
}

// 0x801935D8
float ticksToSeconds(u64 ticks)
{
    return ticksToSecondsInline(ticks);
}

// 0x80193694
void Stopwatch::reset()
{
    mStart = OSGetTime();
}

// 0x801936C8
void destroyTimersAtExit()
{
    destroyTimers();
}

// 0x801936E8
Timer::Timer(const char* name, Timer* parent)
    : mParent(parent), mFirstChild(0), mNextSibling(0)
{
    strncpy(mName, name, sizeof(mName) - 1);
    mName[sizeof(mName) - 1] = '\0';
    for (int i = TIMER_FRAMES - 1; i >= 0; i--) {
        mTicks[i] = 0;
    }
}

// 0x80193754
Timer::~Timer()
{
    delete mFirstChild;
    delete mNextSibling;
}

// 0x801937B8
void chargeTimer(Timer* timer)
{
    s64 now = OSGetTime();
    timer->mTicks[s_frameSlot] += now - s_lastTime;
    s_lastTime = now;
}

// 0x80193824
void pushTimer(Timer* timer)
{
    chargeTimer(s_timerStack[s_stackDepth]);
    s_timerStack[++s_stackDepth] = timer;
}

// 0x801938B8
void popTimer(Timer* timer)
{
    chargeTimer(timer);
    s_stackDepth--;
}

// 0x80193930
void clearTimerFrame(Timer* timer)
{
    timer->mTicks[s_frameSlot] = 0;
    for (Timer* child = timer->mFirstChild; child != 0; child = child->mNextSibling) {
        clearTimerFrame(child);
    }
}

// 0x80193990
void nextTimerFrame()
{
    chargeTimer(g_rootTimer);
    s_frameSlot = (s_frameSlot + 1) % TIMER_FRAMES;
    clearTimerFrame(g_rootTimer);
}

// 0x80193A60
void printTimers()
{
    g_rootTimer->computeStats();
    g_rootTimer->print(0);
}

// 0x80193A90
void destroyTimers()
{
    if (g_rootTimer != 0) {
        delete g_rootTimer;
    }
    s_stackDepth = 0;
}
