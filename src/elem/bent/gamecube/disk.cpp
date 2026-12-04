#line 2 "c:/ad/jack/src/elem/bent/gamecube/disk.cpp"
// DVD file access: four file slots, each with a 16 KB read buffer and a queue of pending reads.
// A task services the queues every frame and calls back when a read is done. s_fileInfos, open,
// pendingReads and f come from assert strings.
#include <new>
#include <string.h>
#include "elem/macros.h"
#include "elem/bent/debug.h"
#include "elem/bent/memdebug.h"
#include "elem/bent/circular.h"
#include "elem/bent/taskmanager.h"
#include "elem/bent/gamecube/disk.h"

struct DVDFileInfo;
typedef void (*DVDCallback)(long result, DVDFileInfo* fileInfo);

struct DVDFileInfo {
    /* 0x00 */ char cb[0x30];  // DVDCommandBlock
    /* 0x30 */ unsigned long startAddr;
    /* 0x34 */ unsigned long length;
    /* 0x38 */ DVDCallback callback;
};

extern "C" long DVDConvertPathToEntrynum(const char* path);
extern "C" int DVDFastOpen(long entrynum, DVDFileInfo* fileInfo);
extern "C" int DVDClose(DVDFileInfo* fileInfo);
extern "C" int DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, long length, long offset,
                                DVDCallback callback, long prio);
extern "C" long DVDGetDriveStatus(void);

// Calls go to the first copy of these helpers in the link (elem/mud/ResourceFile.cpp and
// elem/mud/gamecube/streaming-lowlevel.cpp); this file's own copies are at its end.
extern "C" int roundUp(int value, int align);
extern "C" int roundDown(int value, int align);

class DiskRequest : public CircularNode {
public:
    DiskRequest() {}

    /* 0x08 */ int mOffset;  // in the file
    /* 0x0C */ char* mDest;
    /* 0x10 */ int mLeft;  // bytes left to read
    /* 0x14 */ int mDestLeft;  // room left at mDest
    /* 0x18 */ int mResult;  // bytes the caller gets
    /* 0x1C */ DiskCallback* mCallback;
};

struct DiskFile {
    DiskFile()
        : open(0), mBuffer((char*)memAllocAligned(32, 0x4000)), mBufferPos(-1), mBufferSize(0)
    {
        mReading = 0;
    }

    /* 0x00 */ DVDFileInfo mInfo;
    /* 0x3C */ int open;  // real (assert)
    /* 0x40 */ char* mBuffer;  // 16 KB
    /* 0x44 */ int mBufferPos;  // the file offset of the buffer's data
    /* 0x48 */ int mBufferSize;
    /* 0x4C */ CircularNode pendingReads;  // real (assert); DiskRequests
    /* 0x54 */ volatile int mReading;  // a DVD read is in progress
};

class DiskTask : public Task {
public:
    // 0x80197484: the implicit destructor
    DiskTask();
    virtual void update();
};

static DiskFile s_fileInfos[4];  // real (assert)
static DiskTask s_diskTask;
static CircularNode s_freeRequests;
int g_diskFatalError = 0;  // the drive reported a fatal error

static void onBufferRead(long result, DVDFileInfo* fileInfo);
static void onDirectRead(long result, DVDFileInfo* fileInfo);

// 0x801974A4
DiskTask::DiskTask() : Task(getTaskManager(), 8)
{
}

// 0x801974F0
void diskOpen(const char* path, DiskCallback* callback)
{
    long entry = DVDConvertPathToEntrynum(path);
    if (entry == -1) {
        callback->onDone(-1);
        return;
    }
    for (int fd = 0; fd < ARRAY_SIZE(s_fileInfos); fd++) {
        DiskFile* f = &s_fileInfos[fd];
        if (!f->open) {
            if (!DVDFastOpen(entry, &f->mInfo)) {
                fatalError("DVDFastOpen failed.");
            }
            f->open = 1;
            f->mBufferPos = -1;
            f->mBufferSize = 0;
            f->mReading = 0;
            callback->onDone(fd);
            return;
        }
    }
    fatalError("Too many open files.");
}

// 0x801975C0
// The callback gets the file's length
void diskGetLength(int fd, DiskCallback* callback)
{
    ELEM_ASSERT(123, s_fileInfos[fd].open);
    DiskFile* f = &s_fileInfos[fd];
    callback->onDone(f->mInfo.length);
}

static inline DiskFile* getFile(int fd)
{
    return &s_fileInfos[fd];
}

static inline void queueRequest(CircularNode* list, CircularNode* node)
{
    moveToBack(list, node);
}

// 0x80196DB4
void diskQueueRead(int fd, int offset, void* buf, int size, DiskCallback* callback)
{
    DiskFile* f = getFile(fd);
    ELEM_ASSERT(138, f->open);
    int length = f->mInfo.length;
    CircularNode* node = s_freeRequests.next;
    DiskRequest* request;
    if (node->next == node) {
        request = 0;
    } else {
        unlinkNode(node);
        request = (DiskRequest*)node;
    }
    if (request == 0) {
        request = new DiskRequest;
    }
    request->mDest = (char*)buf;
    request->mOffset = offset;
    if (offset >= length) {
        request->mLeft = 0;
    } else if (offset + size >= length) {
        request->mLeft = length - offset;
    } else {
        request->mLeft = size;
    }
    request->mDestLeft = size;
    request->mResult = request->mLeft;
    request->mCallback = callback;
    queueRequest(&f->pendingReads, request);
    scheduleNextFrameIfIdle(&s_diskTask);
}

// 0x80196F34
void diskClose(int fd, DiskCallback* callback)
{
    ELEM_ASSERT(183, s_fileInfos[fd].open);
    ELEM_ASSERT(184, s_fileInfos[fd].pendingReads.empty());
    if (!DVDClose(&s_fileInfos[fd].mInfo)) {
        fatalError("DVDClose failed");
    }
    s_fileInfos[fd].open = 0;
    callback->onDone(0);
}

// The memcpy goes through void pointers: called with two char pointers, ProDG would emit it like
// a varargs call (crclr)
static inline void copyBytes(void* dst, const void* src, int size)
{
    memcpy(dst, src, size);
}

// 0x80197060
// Serves the first pending read from the buffer, or starts a DVD read for it
static void serviceRead(DiskFile* f)
{
    DiskRequest* request = (DiskRequest*)f->pendingReads.next;
    if (request->mOffset >= f->mBufferPos && request->mOffset < f->mBufferPos + f->mBufferSize) {
        int avail = f->mBufferPos + f->mBufferSize - request->mOffset;
        int count;
        if (avail >= request->mLeft) {
            count = request->mLeft;
        } else if (((unsigned long)request->mDest & 3) == (request->mOffset & 3)) {
            count = (((unsigned long)request->mDest + avail) & ~31) - (unsigned long)request->mDest;
        } else {
            count = avail;
        }
        if (count != 0) {
            copyBytes(request->mDest, f->mBuffer + (request->mOffset - f->mBufferPos), count);
            request->mOffset += count;
            request->mDest += count;
            request->mLeft -= count;
            request->mDestLeft -= count;
            return;
        }
    }
    int count = roundUp(request->mLeft, 32);
    if ((request->mOffset & 3) == 0 && (count > 0x4000 || count <= request->mDestLeft) && ((unsigned long)request->mDest & 31) == 0) {
        int max = roundDown(request->mDestLeft, 32);
        int len = count;
        if (len > max) {
            len = max;
        }
        f->mReading = 1;
        DVDReadAsyncPrio(&f->mInfo, request->mDest, len, request->mOffset, onDirectRead, 2);
    } else {
        int pos = request->mOffset & ~3;
        f->mReading = 1;
        f->mBufferSize = 0;
        f->mBufferPos = pos;
        int len = roundUp(f->mInfo.length - pos, 32);
        if (len > 0x4000) {
            len = 0x4000;
        }
        DVDReadAsyncPrio(&f->mInfo, f->mBuffer, len, f->mBufferPos, onBufferRead, 2);
    }
}

// 0x80197220
void DiskTask::update()
{
    bool busy = false;
    for (int fd = 0; fd < ARRAY_SIZE(s_fileInfos); fd++) {
        DiskFile* f = &s_fileInfos[fd];
        while (!f->pendingReads.empty()) {
            DiskRequest* request = (DiskRequest*)f->pendingReads.next;
            if (f->mReading != 0) {
                busy = true;
                break;
            }
            if (request->mLeft > 0) {
                serviceRead(f);
            } else {
                DiskCallback* callback = request->mCallback;
                int result = request->mResult;
                moveToBack(&s_freeRequests, request);
                callback->onDone(result);
            }
        }
    }
    if (busy) {
        scheduleNextFrameIfIdle(this);
    }
}

// 0x80197670
void diskRead(int fd, int offset, void* buf, int size, DiskCallback* callback)
{
    diskQueueRead(fd, offset, buf, size, callback);
}

// 0x80197690
void diskReadAlt(int fd, int offset, void* buf, int size, DiskCallback* callback)
{
    diskQueueRead(fd, offset, buf, size, callback);
}

// 0x801976B0
// 0 fine, 1 cover open, 2 no disc, 3 wrong disc, 4 another error, 5 fatal
int diskGetStatus()
{
    switch (DVDGetDriveStatus()) {
    case -1:
        g_diskFatalError = 1;
        return 5;
    case 0:
    case 1:
        return 0;
    case 4:
        return 2;
    case 5:
        return 1;
    case 6:
        return 3;
    case 7:
        return 0;
    case 8:
        return 0;
    case 9:
    default:
        return 4;
    }
}

// 0x80197750
static void onBufferRead(long result, DVDFileInfo* fileInfo)
{
    if (result >= 0) {
        DiskFile* f = (DiskFile*)fileInfo;
        f->mBufferSize = result;
        f->mReading = 0;
    }
}

// 0x80197768
static void onDirectRead(long result, DVDFileInfo* fileInfo)
{
    if (result >= 0) {
        DiskFile* f = (DiskFile*)fileInfo;
        DiskRequest* request = (DiskRequest*)f->pendingReads.next;
        request->mOffset += result;
        request->mDest += result;
        request->mLeft -= result;
        request->mDestLeft -= result;
        f->mReading = 0;
    }
}

// 0x801977B0
// This file's own copies of the rounding helpers (nothing calls them)
int diskRoundUp(int value, int align)
{
    return (value + align - 1) & -align;
}

// 0x801977C4
int diskRoundDown(int value, int align)
{
    return value & -align;
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
