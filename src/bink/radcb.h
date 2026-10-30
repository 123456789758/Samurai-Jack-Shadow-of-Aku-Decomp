#ifndef RADCB_H
#define RADCB_H

// The Dolphin SDK headers in include/dolphin are MWCC-only, so declare what ProDG needs here
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef int BOOL;
typedef s64 OSTime;

#ifndef NULL
#define NULL 0
#endif

typedef struct OSContext OSContext;
typedef struct OSAlarm OSAlarm;
typedef void (*OSAlarmHandler)(OSAlarm* alarm, OSContext* context);

struct OSAlarm {
    OSAlarmHandler handler;
    u32 tag;
    OSTime fire;
    OSAlarm* prev;
    OSAlarm* next;
    OSTime period;
    OSTime start;
};

// Read as a member of the low-memory globals (lis 0x8000 + lwz 0xF8), not a constant address
typedef struct RADLOWMEM {
    u8 pad[0xF8];
    u32 bus_clock;
} RADLOWMEM;

#define OS_BUS_CLOCK (((RADLOWMEM*)0x80000000)->bus_clock)
#define OS_TIMER_CLOCK (OS_BUS_CLOCK / 4)
#define OSMillisecondsToTicks(msec) ((msec) * (OS_TIMER_CLOCK / 1000))

BOOL OSDisableInterrupts(void);
BOOL OSEnableInterrupts(void);
BOOL OSRestoreInterrupts(BOOL level);
void OSYieldThread(void);
OSTime OSGetTime(void);
void OSSetPeriodicAlarm(OSAlarm* alarm, OSTime start, OSTime period, OSAlarmHandler handler);
void OSCancelAlarm(OSAlarm* alarm);

typedef struct RADCB RADCB;

// Asks whether the callback wants to run this tick; nonzero results run, highest first
typedef u32 (*RADCBCHECK)(RADCB* cb, u32 tick);
typedef void (*RADCBRUN)(RADCB* cb, u32 tick);

struct RADCB {
    RADCB* next;                 // 0x00 registration list
    RADCB* run_next;             // 0x04 per-tick list, sorted by priority
    u32 priority;                // 0x08 last RADCBCHECK result
    volatile s32 state;          // 0x0C 1 = active, 2 = suspended
    volatile s32 suspend_count;  // 0x10
    RADCBCHECK check;            // 0x14
    RADCBRUN run;                // 0x18
};

typedef struct RADCBHANDLER {
    volatile s32 state;          // 0x00 0 = timer never started, 1 = running, 2 = suspended
    volatile s32 suspend_count;  // 0x04
    OSAlarm alarm;               // 0x08
    RADCB* callbacks;            // 0x30
    u32 tick;                    // 0x34
    u32 count;                   // 0x38
    u32 hz;                      // 0x3C
} RADCBHANDLER;

RADCBHANDLER* RADCB_allocate_handler(s32 hz);
void RADCB_register_callback(RADCBHANDLER* h, RADCB* cb, RADCBCHECK check, RADCBRUN run);
u32 RADCB_unregister_callback(RADCBHANDLER* h, RADCB* cb, u32 flags);
u32 RADCB_unregister_2_callbacks(RADCBHANDLER* h1, RADCB* cb1, RADCBHANDLER* h2, RADCB* cb2, u32 flags);
u32 RADCB_registered_count(RADCBHANDLER* h);
u32 RADCB_try_to_suspend_handler(RADCBHANDLER* h);
void RADCB_suspend_handler(RADCBHANDLER* h);
void RADCB_resume_handler(RADCBHANDLER* h);
u32 RADCB_try_to_suspend_callback(RADCBHANDLER* h, RADCB* cb);
void RADCB_suspend_callback(RADCBHANDLER* h, RADCB* cb);
void RADCB_suspend_2_callbacks(RADCBHANDLER* h1, RADCB* cb1, RADCBHANDLER* h2, RADCB* cb2);
void RADCB_resume_callback(RADCBHANDLER* h, RADCB* cb);
void RADCB_suspend_2_handlers(RADCBHANDLER* h1, RADCBHANDLER* h2);
void RADCB_free_handler(RADCBHANDLER* h);
void RADCB_free_2_handlers(RADCBHANDLER* h1, RADCBHANDLER* h2);
void RADCB_idle_on_callbacks(void);
u32 RADCB_callback_size(void);

void* radmalloc(u32 size);
void radfree(void* ptr);

#endif
