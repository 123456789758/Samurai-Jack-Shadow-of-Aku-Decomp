#include <dolphin.h>
#include <dolphin/os.h>
#include <dolphin/dvd.h>
#include <dolphin/ai.h>

#include "__os.h"
#include "../dvd/__dvd.h"

// April 2003 version, based on bfbbdecomp's decompilation of the same SDK build

#define OS_BOOTROM_ADDR 0x81300000

// Apploader header (size 0x20)
typedef struct _ApploaderHeader {
    char date[16];
    u32 entry;
    u32 size;
    u32 rebootSize;
    u32 reserved2;
} ApploaderHeader;

static ApploaderHeader Header ATTRIBUTE_ALIGN(32);

extern void* __OSSavedRegionStart;
extern void* __OSSavedRegionEnd;
extern BOOL __OSIsGcam;

static void* SaveStart = NULL;
static void* SaveEnd = NULL;

extern u32 UNK_817FFFF8 AT_ADDRESS(0x817FFFF8);
extern u32 UNK_817FFFFC AT_ADDRESS(0x817FFFFC);
extern u32 BOOT_REGION_START AT_ADDRESS(0x812FDFF0);
extern u32 BOOT_REGION_END AT_ADDRESS(0x812FDFEC);
extern u8 OS_REBOOT_BOOL AT_ADDRESS(0x800030E2);

static BOOL Prepared = FALSE;

static BOOL IsStreamEnabled(void) {
    if (DVDGetCurrentDiskID()->streaming) {
        return TRUE;
    }
    return FALSE;
}

static asm void Run(register void* entry) {
    nofralloc
    sync
    isync
    mtlr entry
    blr
}

static inline void CheckApploaderTimeout(OSTime start) {
    if (DVDCheckDisk() == 0 || OSGetTime() - start > OS_TIMER_CLOCK) {
        __OSDoHotReset(UNK_817FFFFC);
    }
}

// Not called by __OSReboot (which reads inline), but present in the original object
static void ReadApploader(void* addr, s32 length, s32 offset) {
    DVDCommandBlock block;
    OSTime start;

    DVDReadAbsAsyncPrio(&block, addr, length, offset + 0x2440, NULL, 0);
    start = OSGetTime();
    while (DVDGetCommandBlockStatus(&block)) {
        CheckApploaderTimeout(start);
    }
}

static void Callback(s32 result, DVDCommandBlock* block) {
    Prepared = TRUE;
}

void __OSReboot(u32 resetCode, u32 bootDol) {
    OSContext exceptionContext;
    OSTime time;
    DVDCommandBlock dvdCmd;
    DVDCommandBlock dvdCmd2;
    DVDCommandBlock dvdCmd3;
    u32 numBytes;
    u32 offset;

    OSDisableInterrupts();
    UNK_817FFFFC = 0;
    UNK_817FFFF8 = 0;
    OS_REBOOT_BOOL = TRUE;
    BOOT_REGION_START = (u32)SaveStart;
    BOOT_REGION_END = (u32)SaveEnd;
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    DVDInit();
    DVDSetAutoInvalidation(TRUE);
    DVDResume();
    Prepared = FALSE;
    __DVDPrepareResetAsync(Callback);
    __OSMaskInterrupts(~0x1F);
    __OSUnmaskInterrupts(0x400);
    OSEnableInterrupts();

    time = OSGetTime();
    while (Prepared != TRUE) {
        CheckApploaderTimeout(time);
    }

    if (!__OSIsGcam && IsStreamEnabled()) {
        AISetStreamVolLeft(0);
        AISetStreamVolRight(0);
        DVDCancelStreamAsync(&dvdCmd, NULL);
        time = OSGetTime();
        while (DVDGetCommandBlockStatus(&dvdCmd)) {
            CheckApploaderTimeout(time);
        }
        AISetStreamPlayState(0);
    }

    DVDReadAbsAsyncPrio(&dvdCmd2, &Header, 32, 0x2440, NULL, 0);
    time = OSGetTime();
    while (DVDGetCommandBlockStatus(&dvdCmd2)) {
        CheckApploaderTimeout(time);
    }

    offset = Header.size + 0x20;
    numBytes = OSRoundUp32B(Header.rebootSize);
    DVDReadAbsAsyncPrio(&dvdCmd3, (void*)OS_BOOTROM_ADDR, numBytes, offset + 0x2440, NULL, 0);
    time = OSGetTime();
    while (DVDGetCommandBlockStatus(&dvdCmd3)) {
        CheckApploaderTimeout(time);
    }

    ICInvalidateRange((void*)OS_BOOTROM_ADDR, numBytes);
    OSDisableInterrupts();
    ICFlashInvalidate();
    Run((void*)OS_BOOTROM_ADDR);
}

void OSSetSaveRegion(void* start, void* end) {
    SaveStart = start;
    SaveEnd = end;
}

void OSGetSaveRegion(void** start, void** end) {
    *start = SaveStart;
    *end = SaveEnd;
}

void OSGetSavedRegion(void** start, void** end) {
    *start = __OSSavedRegionStart;
    *end = __OSSavedRegionEnd;
}
