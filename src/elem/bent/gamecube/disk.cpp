#line 2 "c:/ad/jack/src/elem/bent/gamecube/disk.cpp"
// DVD file access: four file slots, each with a 16 KB read buffer and a queue of pending reads.
// A task of the timer/event manager services the queues every frame and calls back when a read
// is done. Class and function names are placeholders (see CLAUDE.md); s_fileInfos, open,
// pendingReads and f come from assert strings.
#include <new>
#include <string.h>
#include "elem/bent/debug.h"
#include "elem/bent/memdebug.h"
#include "elem/bent/circular.h"
#include "elem/bent/unk_80190F58.h"

struct DVDFileInfo;
typedef void (*DVDCallback)(long result, DVDFileInfo* fileInfo);

struct DVDFileInfo {
    char unk0[0x34];  // DVDCommandBlock, startAddr
    unsigned long length;
    DVDCallback callback;
};

extern "C" long DVDConvertPathToEntrynum(const char* path);
extern "C" int DVDFastOpen(long entrynum, DVDFileInfo* fileInfo);
extern "C" int DVDClose(DVDFileInfo* fileInfo);
extern "C" int DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, long length, long offset,
                                DVDCallback callback, long prio);
extern "C" long DVDGetDriveStatus(void);

// Calls go to the first copy of these helpers in the link (elem/mud/ResourceFile.cpp and
// elem/mud/gamecube/streaming-lowlevel.cpp); this file's own copies are at its end.
extern "C" int fn_8013C274(int x, int align);
extern "C" int fn_80153668(int x, int align);

// Completion callback; gets the result (a file descriptor, a length or the bytes read)
class Class_80196DB4_Callback {
public:
    virtual void fn(int result);
};

class Class_80196DB4_Request : public Class_80182020 {
public:
    Class_80196DB4_Request() {}
    int unk8;   // file offset
    char* unkC; // destination
    int unk10;  // bytes left to read
    int unk14;  // bytes left in the destination
    int unk18;  // bytes the caller gets
    Class_80196DB4_Callback* unk1C;
};

struct Struct_8038B25C {
    Struct_8038B25C()
        : open(0), unk40((char*)fn_8018BA84(32, 0x4000)), unk44(-1), unk48(0)
    {
        unk54 = 0;
    }

    DVDFileInfo unk0;
    int open;
    char* unk40;  // read buffer
    int unk44;    // file offset of the buffer
    int unk48;    // bytes in the buffer
    Class_80182020 pendingReads;
    volatile int unk54;    // a DVD read is in progress
};

class Class_801974A4 : public Class_80191558 {
public:
    Class_801974A4();
    virtual void fn_801916B8();
};

static Struct_8038B25C s_fileInfos[4];
static Class_801974A4 lbl_8038B3BC;
static Class_80182020 lbl_803C0408;  // free requests
int lbl_803BF3B4 = 0;  // the drive reported a fatal error

static void fn_80197750(long result, DVDFileInfo* fileInfo);
static void fn_80197768(long result, DVDFileInfo* fileInfo);

Class_801974A4::Class_801974A4() : Class_80191558(fn_80192DE8(), 8)
{
}

void fn_801974F0(const char* path, Class_80196DB4_Callback* cb)
{
    long entry = DVDConvertPathToEntrynum(path);
    if (entry == -1) {
        cb->fn(-1);
        return;
    }
    for (int fd = 0; fd <= 3; fd++) {
        Struct_8038B25C* f = &s_fileInfos[fd];
        if (!f->open) {
            if (!DVDFastOpen(entry, &f->unk0)) {
                fn_801969F4("DVDFastOpen failed.");
            }
            f->open = 1;
            f->unk44 = -1;
            f->unk48 = 0;
            f->unk54 = 0;
            cb->fn(fd);
            return;
        }
    }
    fn_801969F4("Too many open files.");
}

void fn_801975C0(int fd, Class_80196DB4_Callback* cb)
{
#line 123
    ELEM_ASSERT(s_fileInfos[fd].open);
    Struct_8038B25C* f = &s_fileInfos[fd];
    cb->fn(f->unk0.length);
}

static inline Struct_8038B25C* fn_80196DB4_inline(int fd)
{
    return &s_fileInfos[fd];
}

static inline void fn_80196DB4_inline2(Class_80182020* list, Class_80182020* node)
{
    fn_801821CC(list, node);
}

void fn_80196DB4(int fd, int offset, void* buf, int size, Class_80196DB4_Callback* cb)
{
    Struct_8038B25C* f = fn_80196DB4_inline(fd);
#line 138
    ELEM_ASSERT(f->open);
    int length = f->unk0.length;
    Class_80182020* n = lbl_803C0408.next;
    Class_80196DB4_Request* r;
    if (n->next == n) {
        r = 0;
    } else {
        fn_80182258(n);
        r = (Class_80196DB4_Request*)n;
    }
    if (r == 0) {
        r = new Class_80196DB4_Request;
    }
    r->unkC = (char*)buf;
    r->unk8 = offset;
    if (offset >= length) {
        r->unk10 = 0;
    } else if (offset + size >= length) {
        r->unk10 = length - offset;
    } else {
        r->unk10 = size;
    }
    r->unk14 = size;
    r->unk18 = r->unk10;
    r->unk1C = cb;
    fn_80196DB4_inline2(&f->pendingReads, r);
    fn_80191558_inline2(&lbl_8038B3BC);
}

void fn_80196F34(int fd, Class_80196DB4_Callback* cb)
{
#line 183
    ELEM_ASSERT(s_fileInfos[fd].open);
    ELEM_ASSERT(s_fileInfos[fd].pendingReads.empty());
    if (!DVDClose(&s_fileInfos[fd].unk0)) {
        fn_801969F4("DVDClose failed");
    }
    s_fileInfos[fd].open = 0;
    cb->fn(0);
}

// The memcpy goes through void pointers: called with two char pointers, ProDG would emit it like
// a varargs call (crclr)
static inline void fn_80197060_inline(void* dst, const void* src, int n)
{
    memcpy(dst, src, n);
}

// Serves the first pending read from the buffer, or starts a DVD read for it
static void fn_80197060(Struct_8038B25C* f)
{
    Class_80196DB4_Request* r = (Class_80196DB4_Request*)f->pendingReads.next;
    if (r->unk8 >= f->unk44 && r->unk8 < f->unk44 + f->unk48) {
        int avail = f->unk44 + f->unk48 - r->unk8;
        int n;
        if (avail >= r->unk10) {
            n = r->unk10;
        } else if (((unsigned long)r->unkC & 3) == (r->unk8 & 3)) {
            n = (((unsigned long)r->unkC + avail) & ~31) - (unsigned long)r->unkC;
        } else {
            n = avail;
        }
        if (n != 0) {
            fn_80197060_inline(r->unkC, f->unk40 + (r->unk8 - f->unk44), n);
            r->unk8 += n;
            r->unkC += n;
            r->unk10 -= n;
            r->unk14 -= n;
            return;
        }
    }
    int n = fn_8013C274(r->unk10, 32);
    if ((r->unk8 & 3) == 0 && (n > 0x4000 || n <= r->unk14) && ((unsigned long)r->unkC & 31) == 0) {
        int max = fn_80153668(r->unk14, 32);
        int len = n;
        if (len > max) {
            len = max;
        }
        f->unk54 = 1;
        DVDReadAsyncPrio(&f->unk0, r->unkC, len, r->unk8, fn_80197768, 2);
    } else {
        int pos = r->unk8 & ~3;
        f->unk54 = 1;
        f->unk48 = 0;
        f->unk44 = pos;
        int len = fn_8013C274(f->unk0.length - pos, 32);
        if (len > 0x4000) {
            len = 0x4000;
        }
        DVDReadAsyncPrio(&f->unk0, f->unk40, len, f->unk44, fn_80197750, 2);
    }
}

void Class_801974A4::fn_801916B8()
{
    bool busy = false;
    for (int fd = 0; fd <= 3; fd++) {
        Struct_8038B25C* f = &s_fileInfos[fd];
        while (!f->pendingReads.empty()) {
            Class_80196DB4_Request* r = (Class_80196DB4_Request*)f->pendingReads.next;
            if (f->unk54 != 0) {
                busy = true;
                break;
            }
            if (r->unk10 > 0) {
                fn_80197060(f);
            } else {
                Class_80196DB4_Callback* cb = r->unk1C;
                int result = r->unk18;
                fn_801821CC(&lbl_803C0408, r);
                cb->fn(result);
            }
        }
    }
    if (busy) {
        fn_80191558_inline2(this);
    }
}

void fn_80197670(int fd, int offset, void* buf, int size, Class_80196DB4_Callback* cb)
{
    fn_80196DB4(fd, offset, buf, size, cb);
}

void fn_80197690(int fd, int offset, void* buf, int size, Class_80196DB4_Callback* cb)
{
    fn_80196DB4(fd, offset, buf, size, cb);
}

int fn_801976B0()
{
    switch (DVDGetDriveStatus()) {
    case -1:
        lbl_803BF3B4 = 1;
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

static void fn_80197750(long result, DVDFileInfo* fileInfo)
{
    if (result >= 0) {
        Struct_8038B25C* f = (Struct_8038B25C*)fileInfo;
        f->unk48 = result;
        f->unk54 = 0;
    }
}

static void fn_80197768(long result, DVDFileInfo* fileInfo)
{
    if (result >= 0) {
        Struct_8038B25C* f = (Struct_8038B25C*)fileInfo;
        Class_80196DB4_Request* r = (Class_80196DB4_Request*)f->pendingReads.next;
        r->unk8 += result;
        r->unkC += result;
        r->unk10 -= result;
        r->unk14 -= result;
        f->unk54 = 0;
    }
}

int fn_801977B0(int x, int align)
{
    return (x + align - 1) & -align;
}

int fn_801977C4(int x, int align)
{
    return x & -align;
}

// Last: the zero block comes after this file's own constants in .rodata (see unk_static48.h)
#include "elem/unk_static48.h"
