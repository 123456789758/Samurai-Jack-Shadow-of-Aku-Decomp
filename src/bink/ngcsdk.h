#ifndef BINK_NGCSDK_H
#define BINK_NGCSDK_H

// The Dolphin SDK headers in include/dolphin are MWCC-only, so the Bink units declare the SDK
// types and functions they use here (April 2003 SDK layouts). The basic types are Dolphin's
// (dolphin/types.h), except that s32/u32 are int rather than long, as in RAD's own types.

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
typedef int BOOL;
typedef s64 OSTime;

#ifdef NULL
#undef NULL
#endif
#define NULL 0

// OS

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

typedef int OSHeapHandle;
extern volatile OSHeapHandle __OSCurrHeap;

BOOL OSDisableInterrupts(void);
BOOL OSEnableInterrupts(void);
BOOL OSRestoreInterrupts(BOOL level);
void OSYieldThread(void);
OSTime OSGetTime(void);
void OSSetPeriodicAlarm(OSAlarm* alarm, OSTime start, OSTime period, OSAlarmHandler handler);
void OSCancelAlarm(OSAlarm* alarm);
void* OSAllocFromHeap(OSHeapHandle heap, u32 size);
void OSFreeToHeap(OSHeapHandle heap, void* ptr);

// DVD

typedef struct DVDDiskID DVDDiskID;
typedef struct DVDCommandBlock DVDCommandBlock;
typedef struct DVDFileInfo DVDFileInfo;
typedef void (*DVDCBCallback)(s32 result, DVDCommandBlock* block);
typedef void (*DVDCallback)(s32 result, DVDFileInfo* fileInfo);

struct DVDCommandBlock {
    DVDCommandBlock* next;
    DVDCommandBlock* prev;
    u32 command;
    s32 state;
    u32 offset;
    u32 length;
    void* addr;
    u32 currTransferSize;
    u32 transferredSize;
    DVDDiskID* id;
    DVDCBCallback callback;
    void* userData;
};

struct DVDFileInfo {
    DVDCommandBlock cb;
    u32 startAddr;
    u32 length;
    DVDCallback callback;
};

s32 DVDConvertPathToEntrynum(char* pathPtr);
BOOL DVDFastOpen(s32 entrynum, DVDFileInfo* fileInfo);
BOOL DVDClose(DVDFileInfo* fileInfo);
BOOL DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset,
                      DVDCallback callback, s32 prio);
BOOL DVDCancel(DVDCommandBlock* block);
s32 DVDGetDriveStatus(void);

// Cache

void DCFlushRangeNoSync(void* addr, u32 nBytes);
void PPCSync(void);

// ARQ

typedef void (*ARQCallback)(u32 pointerToARQRequest);

typedef struct ARQRequest {
    struct ARQRequest* next;
    u32 owner;
    u32 type;
    u32 priority;
    u32 source;
    u32 dest;
    u32 length;
    ARQCallback callback;
} ARQRequest;

void ARQPostRequest(ARQRequest* request, u32 owner, u32 type, u32 priority, u32 source, u32 dest,
                    u32 length, ARQCallback callback);

// AX

typedef struct AXPBMIX {
    u16 vL;
    u16 vDeltaL;
    u16 vR;
    u16 vDeltaR;
    u16 vAuxAL;
    u16 vDeltaAuxAL;
    u16 vAuxAR;
    u16 vDeltaAuxAR;
    u16 vAuxBL;
    u16 vDeltaAuxBL;
    u16 vAuxBR;
    u16 vDeltaAuxBR;
    u16 vAuxBS;
    u16 vDeltaAuxBS;
    u16 vS;
    u16 vDeltaS;
    u16 vAuxAS;
    u16 vDeltaAuxAS;
} AXPBMIX;

typedef struct AXPBITD {
    u16 flag;
    u16 bufferHi;
    u16 bufferLo;
    u16 shiftL;
    u16 shiftR;
    u16 targetShiftL;
    u16 targetShiftR;
} AXPBITD;

typedef struct AXPBUPDATE {
    u16 updNum[5];
    u16 dataHi;
    u16 dataLo;
} AXPBUPDATE;

typedef struct AXPBDPOP {
    s16 aL;
    s16 aAuxAL;
    s16 aAuxBL;
    s16 aR;
    s16 aAuxAR;
    s16 aAuxBR;
    s16 aS;
    s16 aAuxAS;
    s16 aAuxBS;
} AXPBDPOP;

typedef struct AXPBVE {
    u16 currentVolume;
    s16 currentDelta;
} AXPBVE;

typedef struct AXPBFIR {
    u16 numCoefs;
    u16 coefsHi;
    u16 coefsLo;
} AXPBFIR;

typedef struct AXPBADDR {
    u16 loopFlag;
    u16 format;
    u16 loopAddressHi;
    u16 loopAddressLo;
    u16 endAddressHi;
    u16 endAddressLo;
    u16 currentAddressHi;
    u16 currentAddressLo;
} AXPBADDR;

typedef struct AXPBADPCM {
    u16 a[8][2];
    u16 gain;
    u16 pred_scale;
    u16 yn1;
    u16 yn2;
} AXPBADPCM;

typedef struct AXPBSRC {
    u16 ratioHi;
    u16 ratioLo;
    u16 currentAddressFrac;
    u16 last_samples[4];
} AXPBSRC;

typedef struct AXPBADPCMLOOP {
    u16 loop_pred_scale;
    u16 loop_yn1;
    u16 loop_yn2;
} AXPBADPCMLOOP;

typedef struct AXPBLPF {
    u16 on;
    u16 yn1;
    u16 a0;
    u16 b0;
} AXPBLPF;

typedef struct AXPB {
    u16 nextHi;
    u16 nextLo;
    u16 currHi;
    u16 currLo;
    u16 srcSelect;
    u16 coefSelect;
    u16 mixerCtrl;
    u16 state;
    u16 type;
    AXPBMIX mix;           // 0x12
    AXPBITD itd;           // 0x36
    AXPBUPDATE update;     // 0x44
    AXPBDPOP dpop;         // 0x52
    AXPBVE ve;             // 0x64
    AXPBFIR fir;           // 0x68
    AXPBADDR addr;         // 0x6E
    AXPBADPCM adpcm;       // 0x7E
    AXPBSRC src;           // 0xA6
    AXPBADPCMLOOP adpcmLoop;
    AXPBLPF lpf;
    u16 pad[25];
} AXPB;

typedef struct AXVPB {
    void* next;
    void* prev;
    void* next1;
    u32 priority;
    void (*callback)(void*);
    u32 userContext;
    u32 index;
    u32 sync;              // 0x1C
    u32 depop;
    u32 updateMS;
    u32 updateCounter;
    u32 updateTotal;
    u16* updateWrite;
    u16 updateData[128];
    void* itdBuffer;
    AXPB pb;               // 0x138
} AXVPB;

#define AX_SYNC_FLAG_COPYMXRCTRL 0x00000002
#define AX_SYNC_FLAG_COPYAXPBMIX 0x00000010
#define AX_SYNC_FLAG_COPYVOL 0x00000200

AXVPB* AXAcquireVoice(u32 priority, void (*callback)(void*), u32 userContext);
void AXFreeVoice(AXVPB* p);
void AXSetVoiceState(AXVPB* p, u16 state);
void AXSetVoiceAddr(AXVPB* p, AXPBADDR* addr);
void AXSetVoiceAdpcm(AXVPB* p, AXPBADPCM* adpcm);
void AXSetVoiceSrcType(AXVPB* p, u32 type);
void AXSetVoiceSrc(AXVPB* p, AXPBSRC* src);
void AXSetVoiceSrcRatio(AXVPB* p, float ratio);

#endif
