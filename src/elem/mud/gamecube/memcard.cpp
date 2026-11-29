#line 2 "c:/ad/jack/src/elem/mud/gamecube/memcard.cpp"
// Memory cards: operations (probe, format, free space, find, create, read, write, verify, delete)
// that a worker thread runs one at a time, and the buffered file writer/reader with an MD5 of
// what goes through them. The names slot, s_operation, mc::SLOT_A/SLOT_B and MAX_FILENAME_LENGTH
// come from assert strings; all other names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <vector>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);

// The CARD and OS libraries (declared here: the SDK headers are MWCC-only)
struct CARDFileInfo {
    long chan;
    long fileNo;
    long offset;
    long length;
    unsigned short iBlock;
};

struct CARDStat {
    char fileName[32];
    unsigned long length;
    unsigned long time;
    unsigned char gameName[4];
    unsigned char company[2];
    unsigned char bannerFormat;  // 0x2E
    unsigned char unk2F;
    unsigned long iconAddr;
    unsigned short iconFormat;  // 0x34
    unsigned short iconSpeed;   // 0x36
    unsigned long commentAddr;  // 0x38
    char unk3C[0x30];
};

struct OSThread {
    char unk0[0x318];
};
struct OSMutex {
    char unk0[0x18];
};
struct OSCond {
    char unk0[0x8];
};
struct OSSemaphore {
    char unk0[0x10];
};
struct OSAlarm {
    char unk0[0x30];
};

extern "C" {
long CARDProbeEx(long chan, long* memSize, long* sectorSize);
long CARDMount(long chan, void* work, void (*detach)(long chan, long result));
long CARDUnmount(long chan);
long CARDGetStatus(long chan, long fileNo, CARDStat* stat);
long CARDSetStatus(long chan, long fileNo, CARDStat* stat);
long CARDOpen(long chan, const char* name, CARDFileInfo* file);
long CARDCreate(long chan, const char* name, unsigned long size, CARDFileInfo* file);
long CARDClose(CARDFileInfo* file);
long CARDRead(CARDFileInfo* file, void* buf, long length, long offset);
long CARDWrite(CARDFileInfo* file, const void* buf, long length, long offset);
long CARDDelete(long chan, const char* name);
long CARDFormat(long chan);
long CARDCheck(long chan);
long CARDFreeBlocks(long chan, long* bytes, long* files);
void CARDInit();
long long OSGetTime();
void OSInitMutex(OSMutex* m);
void OSLockMutex(OSMutex* m);
void OSUnlockMutex(OSMutex* m);
void OSInitCond(OSCond* c);
void OSWaitCond(OSCond* c, OSMutex* m);
void OSSignalCond(OSCond* c);
void OSInitSemaphore(OSSemaphore* s, long count);
long OSWaitSemaphore(OSSemaphore* s);
long OSSignalSemaphore(OSSemaphore* s);
void OSCreateAlarm(OSAlarm* a);
void OSSetAlarm(OSAlarm* a, long long tick, void (*handler)(OSAlarm* a, void* context));
int OSCreateThread(OSThread* t, void* (*func)(void*), void* param, void* stack, unsigned long size, long prio,
                   unsigned short attr);
long OSResumeThread(OSThread* t);
unsigned long fn_8013C274(unsigned long n, unsigned long align);  // rounds up (elem/mud/ResourceFile.cpp)
}

struct Struct_80000000 {
    char unk0[0xF8];
    unsigned long unkF8;  // the bus clock
};

// MD5 (elem/bent)
struct Struct_8018AC40 {
    char unk0[0x58];
};
void fn_8018B9A4(Struct_8018AC40* c);
void fn_8018AC40(Struct_8018AC40* c, const void* p, unsigned long n);
void fn_8018AE10(Struct_8018AC40* c, unsigned char* digest);
int fn_8018B90C(const void* a, const void* b);  // the digests are equal

void fn_80197864();  // waits a frame

namespace mc {
enum Slot { SLOT_A, SLOT_B };
}

#define MAX_FILENAME_LENGTH 31

// A file name
struct Struct_8014CA14_Name {
    void fn_8014CA14_inline(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, sizeof(unk0));
        } else {
            unk0[0] = 0;
        }
    }
    Struct_8014CA14_Name() { unk0[0] = 0; }
    Struct_8014CA14_Name(const char* s) { fn_8014CA14_inline(s); }
    Struct_8014CA14_Name(const Struct_8014CA14_Name& o) { fn_8014CA14_inline(o.unk0); }

    char unk0[0x20];
};

// A texture as the banner or icon of a save
struct Struct_8014D0E8_Tex {
    char unk0[0x8];
    unsigned char unk8;  // format
    unsigned char unk9;  // frames
    unsigned char unkA;
    unsigned char unkB;
    unsigned long unkC;  // width << 16 | height
    int unk10;  // the palette (self-relative)
    int unk14;  // the pixels (self-relative, 1 for none)
};

// The pictures of a save
struct Struct_8014F944 {
    Struct_8014F944();

    const Struct_8014D0E8_Tex* unk0;  // banner
    const Struct_8014D0E8_Tex* unk4;  // icon
    int unk8[8];  // icon frame speeds
    int unk28;  // the comment is shown
};

// What a save is
struct Struct_8014F978 {
    Struct_8014F978();

    Struct_8014CA14_Name unk0;   // game name
    Struct_8014CA14_Name unk20;  // comment
    const void* unk40;  // data
    unsigned long unk44;  // its size
    const void* unk48;  // more data
    unsigned long unk4C;  // its size
    Struct_8014F944 unk50;
};

// A save's header
struct Struct_8014D6AC_Header {
    unsigned long unk0;  // the size of the data
    unsigned long unk4;  // where it is
    unsigned long unk8;  // the size of the second data
    unsigned long unkC;  // where it is
    Struct_8014CA14_Name unk10[2];
};

// What reading a save's header gives
struct Struct_8014CF40 {
    unsigned long unk0;
    unsigned long unk4;
    Struct_8014CA14_Name unk8;
    Struct_8014CA14_Name unk28;
};

// Writes a file through a buffer
struct Struct_8014F164 {
    Struct_8014F164(CARDFileInfo* f, char* buf, unsigned long size);
    long fn_8014F1BC() const;
    void fn_8014F1D4(long align);
    void fn_8014F27C(const void* p, unsigned long n);
    void fn_8014F30C();
    void fn_8014F330(unsigned char* digest);
    void fn_8014F354();  // flushes

    CARDFileInfo* unk0;
    char* unk4;  // buffer
    char* unk8;  // its end
    char* unkC;  // cursor
    long unk10;  // file offset of the buffer
    Struct_8018AC40 unk14;
    int unk6C;  // result
};

// Reads a file through a buffer
struct Struct_8014F3F8 {
    Struct_8014F3F8(CARDFileInfo* f, unsigned long size, char* buf, unsigned long bufSize);
    void fn_8014DD54(void* p, unsigned long n);
    void fn_8014F454(long offset);
    void fn_8014F488(unsigned char* digest);

    CARDFileInfo* unk0;
    unsigned long unk4;  // file size
    char* unk8;  // buffer
    char* unkC;  // its end
    char* unk10;  // cursor
    long unk14;  // file offset of the buffer
    Struct_8018AC40 unk18;
    int unk70;  // result
};

// An operation
class Class_8014E084 {
public:
    virtual int fn_v01() = 0;  // runs it
    void fn_8014E084();  // starts it

    mc::Slot slot;
};

// Probes the slot
class Class_8014C808 : public Class_8014E084 {
public:
    virtual int fn_v01();
    int* unk8;
};

// Mounts the card around fn_v02
class Class_8014C910 : public Class_8014E084 {
public:
    virtual int fn_v01();
    virtual int fn_v02() = 0;
};

class Class_8014EE84 : public Class_8014C910 {
public:
    virtual int fn_v02();  // formats
};

// Checks the card around fn_v03
class Class_8014EEE8 : public Class_8014C910 {
public:
    virtual int fn_v02();
    virtual int fn_v03() = 0;
};

class Class_8014EF8C : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // free blocks
    int* unk8;
};

class Class_8014F008 : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // room for files
    int unk8;
    long unkC;
    int* unk10;
};

class Class_8014CA14 : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // finds files
    Struct_8014CA14_Name unk8;  // pattern
    std::vector<Struct_8014CA14_Name>* unk28;
};

class Class_8014CE30 : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // creates a name no file has
    Struct_8014CA14_Name unk8;  // prefix
    Struct_8014CA14_Name* unk28;
};

class Class_8014CF40 : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // reads a header
    Struct_8014CA14_Name unk8;
    Struct_8014CF40* unk28;
};

class Class_8014D6AC : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // writes a save
    Struct_8014CA14_Name unk8;
    Struct_8014F978 unk28;
};

class Class_8014DE78 : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // reads a save and checks it
    Struct_8014CA14_Name unk8;
    void* unk28;
    unsigned long unk2C;
    int unk30;  // the second data
};

class Class_8014F4AC : public Class_8014EEE8 {
public:
    virtual int fn_v03();  // deletes
    Struct_8014CA14_Name unk8;
};

static char lbl_8036CF00[0xA000];  // the CARD library's work area
static char lbl_80376F00[0x2000];  // the file buffer
static OSThread lbl_8036CB90;
static OSMutex lbl_8036CEA8;
static OSSemaphore lbl_8036CEC0;
static OSAlarm lbl_8036CED0;
static OSCond lbl_803C0274;
int lbl_803BF1B0 = 0;  // initialized
// Shared with the card thread: volatile (the stores keep their source order on both sides)
Class_8014E084* volatile s_operation = 0;
volatile int lbl_803BF1B8 = 0;  // the last result
volatile float lbl_803BF1BC = 0.0f;  // progress

static void fn_8014EE58(OSAlarm* a, void* context);
static void fn_8014EE80(long chan, long result);

int Class_8014C808::fn_v01()
{
    long mem;
    long sector;
    for (;;) {
        switch (CARDProbeEx(slot, &mem, &sector)) {
        case -3:
            *unk8 = 1;
            return 11;
        case -2:
            *unk8 = 2;
            return 11;
        case 0:
            if (sector == 0x2000) {
                *unk8 = 3;
            } else {
                *unk8 = 2;
            }
            return 11;
        case -1:
            OSSetAlarm(&lbl_8036CED0, (((Struct_80000000*)0x80000000)->unkF8 / 4000) * 16, fn_8014EE58);
            OSWaitSemaphore(&lbl_8036CEC0);
            break;
        default:
            return 12;
        }
    }
}

int Class_8014C910::fn_v01()
{
#line 267
    ELEM_ASSERT((slot==mc::SLOT_A)||(slot==mc::SLOT_B));
    int r;
    switch (CARDMount(slot, lbl_8036CF00, fn_8014EE80)) {
    case -3:
    case -2:
        return 1;
    case -5:
        return 2;
    case 0:
    case -6:
    case -13:
        r = fn_v02();
        CARDUnmount(slot);
        return r;
    default:
        return 12;
    }
}

// Whether s matches the pattern (? and *)
static int fn_8014F09C(const char* s, const char* p)
{
    for (;;) {
        char c = *p++;
        switch (c) {
        case 0:
            return *s == 0;
        case '?':
            if (*s) {
                s++;
            }
            break;
        case '*':
            do {
                if (fn_8014F09C(s, p)) {
                    return 1;
                }
            } while (*s++);
            return 0;
        default:
            if (*s++ != c) {
                return 0;
            }
            break;
        }
    }
}

int Class_8014CA14::fn_v03()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 26 of 186 instructions differ
    // (ours has 1 fewer), starting before the call to CARDGetStatus.
    for (int i = 0; i < 127; i++) {
        CARDStat st;
        switch (CARDGetStatus(slot, i, &st)) {
        case 0:
            if (fn_8014F09C(st.fileName, unk8.unk0)) {
                unk28->push_back(Struct_8014CA14_Name(st.fileName));
            }
            break;
        case -4:
        case -10:
            break;
        default:
            return 12;
        }
    }
    return 11;
}

// A file name: the prefix and characters from an MD5 of n and the time
// The MD5 of n and the time
static inline void fn_8014CCFC_inline(int n, unsigned char* d)
{
    Struct_8018AC40 c;
    fn_8018B9A4(&c);
    fn_8018AC40(&c, &n, 4);
    long long t = OSGetTime();
    fn_8018AC40(&c, &t, 8);
    fn_8018AE10(&c, d);
}

void fn_8014CCFC(const char* prefix, int n, char* out)
{
    // NON-MATCHING: the code matches, but the original isn't inlinable (it is called, not inlined,
    // in Class_8014CE30::fn_v03); ours is 72 insns, under the limit of 88
    unsigned char d[16];
    fn_8014CCFC_inline(n, d);
    if (prefix) {
        fn_80191BC0(out, prefix, 0x20);
    } else {
        *out = 0;
    }
    int len = strlen(out);
    int k = 0x1F - len;
    if (k > 0x10) {
        k = 0x10;
    }
    for (int i = 0; i < k; i++) {
        int ch = d[i] % 92 + 0x20;
        if (ch == '*') {
            ch = '~';
        } else if (ch == '/') {
            ch = '}';
        } else if (ch == '?') {
            ch = '|';
        }
        out[len + i] = ch;
    }
    out[len + k] = 0;
}

int Class_8014CE30::fn_v03()
{
    // NON-MATCHING: largely different code; the original calls fn_8014CCFC where ours inlines it;
    // ours calls OSGetTime, fn_8018AC40, fn_8018AE10 where the original inlines it; the original's
    // stack frame is 0x68 bytes smaller; an if/else is laid out the other way round; 99 of 124
    // instructions differ (ours has 56 more), starting before the call to fn_8014CCFC.
    for (int i = 0; i < 10; i++) {
        Struct_8014CA14_Name n;
        fn_8014CCFC(unk8.unk0, i, n.unk0);
        CARDFileInfo f;
        long r = CARDOpen(slot, n.unk0, &f);
        if (r == -3) {
            return 1;
        }
        if (r == -4) {
            *unk28 = n;
            return 11;
        }
        if (r != 0) {
            return 12;
        }
        CARDClose(&f);
    }
    return 5;
}

int Class_8014CF40::fn_v03()
{
    CARDFileInfo f;
    long r = CARDOpen(slot, unk8.unk0, &f);
    switch (r) {
    case -4:
        return 5;
    case -6:
        return 2;
    case -3:
        return 1;
    case 0:
        break;
    default:
        return 12;
    }
    r = CARDRead(&f, lbl_80376F00, 0x200, 0);
    if (r == -3) {
        CARDClose(&f);
        return 1;
    }
    if (r == 0) {
        const Struct_8014D6AC_Header* h = (const Struct_8014D6AC_Header*)lbl_80376F00;
        unk28->unk0 = h->unk0;
        unk28->unk4 = h->unk8;
        unk28->unk8 = h->unk10[0];
        unk28->unk28 = h->unk10[1];
        r = CARDClose(&f);
        if (r == -3) {
            return 1;
        }
        if (r == 0) {
            return 11;
        }
        return 12;
    }
    return 12;
}

// Whether a texture can be a banner or an icon of that size
static inline int fn_8014D0E8_inline(const Struct_8014D0E8_Tex* t, unsigned long size)
{
    if (t && 3 == t->unk8 && *((const char*)t + t->unk10 + 0x16) == 1 && t->unkC == size) {
        return 1;
    }
    return 0;
}

// The size of a save's file, and where its data go
static int fn_8014D0E8(const Struct_8014F978* d, unsigned long* off1, unsigned long* off2)
{
    // NON-MATCHING: an if/else is laid out the other way round; 43 of 84 instructions differ (ours
    // has 12 more), starting before the call to fn_8013C274.
    unsigned long n = 0x50;
    const Struct_8014F944& pic = d->unk50;
    if (fn_8014D0E8_inline(pic.unk0, 0x600020)) {
        n = 0xE50;
    }
    if (fn_8014D0E8_inline(pic.unk4, 0x200020)) {
        long frames = pic.unk4->unk9;
        if (frames > 8) {
            frames = 8;
        }
        n += 0x200 + frames * 0x400;
    }
    n = fn_8013C274(n, 0x200);
    if (off1) {
        *off1 = n;
    }
    n = fn_8013C274(d->unk44 + n + 0x10, 0x200);
    if (off2) {
        *off2 = n;
    }
    return fn_8013C274(d->unk4C + n + 0x10, 0x2000);
}

Struct_8014F164::Struct_8014F164(CARDFileInfo* f, char* buf, unsigned long size) : unk0(f), unk4(buf), unk8(unk4 + size), unkC(unk4), unk10(0)
{
    fn_8018B9A4(&unk14);
    unk6C = 11;
}

long Struct_8014F164::fn_8014F1BC() const
{
    return unkC + unk10 - unk4;
}

void Struct_8014F164::fn_8014F1D4(long align)
{
    if (align >= unk8 - unk4) {
        fn_8014F354();
        unk10 = (unk10 + align - 1) & -align;
    } else {
        long n = unkC - unk4;
        long m = (n + align - 1) & -align;
        for (; n < m; n++) {
            *unkC++ = 0;
        }
    }
}

void Struct_8014F164::fn_8014F27C(const void* p, unsigned long n)
{
    fn_8018AC40(&unk14, p, n);
    while (n) {
        unsigned long avail = unk8 - unkC;
        if (avail) {
            unsigned long k = avail;
            if ((long)k > (long)n) {
                k = n;
            }
            memcpy(unkC, p, k);
            p = (const char*)p + k;
            n -= k;
            unkC += k;
        } else {
            fn_8014F354();
        }
    }
}

void Struct_8014F164::fn_8014F30C()
{
    fn_8018B9A4(&unk14);
}

void Struct_8014F164::fn_8014F330(unsigned char* digest)
{
    fn_8018AE10(&unk14, digest);
}

void Struct_8014F164::fn_8014F354()
{
    if (unk6C == 11) {
        switch (CARDWrite(unk0, unk4, unk8 - unk4, unk10)) {
        case -3:
            unk6C = 1;
            break;
        case -5:
            unk6C = 2;
            break;
        case 0:
            break;
        default:
            unk6C = 12;
            break;
        }
    }
    unkC = unk4;
    unk10 += unk8 - unk4;
}

static inline const void* fn_8014D208_rel1(const int* p)
{
    return 1 == (*p) ? 0 : (const char*)p + *p;
}

// Writes a save's banner and icons, and fills in their part of its status
static void fn_8014D208(const Struct_8014F944* pic, Struct_8014F164* w, CARDStat* st)
{
    // NON-MATCHING: an if/else is laid out the other way round; 122 of 297 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8018AC40.
    st->iconAddr = w->fn_8014F1BC();
    const Struct_8014D0E8_Tex* b = pic->unk0;
    if (b) {
        if (!fn_8014D0E8_inline(b, 0x600020)) {
            st->bannerFormat &= ~3;
        } else {
            st->bannerFormat = (st->bannerFormat & ~3) | 1;
            w->fn_8014F27C(fn_8014D208_rel1(&b->unk14), 0xC00);
            w->fn_8014F27C(fn_8014D208_rel1((const int*)((const char*)&b->unk10 + b->unk10)), 0x200);
        }
    }
    const Struct_8014D0E8_Tex* t = pic->unk4;
    if (!fn_8014D0E8_inline(t, 0x200020)) {
        for (int i = 0; i < 8; i++) {
            short m = ~(3 << (i << 1));
            st->iconFormat &= m;
            st->iconSpeed &= m;
        }
    } else {
        long frames = t->unk9;
        if (frames > 8) {
            frames = 8;
        }
        int i;
        for (i = 0; i < (int)frames; i++) {
            switch (pic->unk8[i]) {
            case 2:
                st->iconSpeed = (st->iconSpeed & ~(3 << i * 2)) | (1 << i * 2);
                break;
            case 1:
                st->iconSpeed = (st->iconSpeed & ~(3 << i * 2)) | (2 << i * 2);
                break;
            default:
                st->iconSpeed |= 3 << i * 2;
                break;
            }
            st->iconFormat = (1 << i * 2) | (st->iconFormat & ~(3 << i * 2));
            w->fn_8014F27C(fn_8014D208_rel1((const int*)((const int*)((const char*)t + 0x14 + i * t->unkA * t->unkB * 4))), 0x400);
        }
        for (; i < 8; i++) {
            st->iconSpeed &= ~(3 << i * 2);
            st->iconFormat &= ~(3 << i * 2);
        }
        w->fn_8014F27C(fn_8014D208_rel1((const int*)((const char*)&t->unk10 + t->unk10)), 0x200);
    }
    if (pic->unk28) {
        st->bannerFormat |= 4;
    } else {
        st->bannerFormat &= ~4;
    }
}

int Class_8014D6AC::fn_v03()
{
    // NON-MATCHING: an if/else is laid out the other way round; 46 of 427 instructions differ (ours
    // has 1 more), starting before the call to fn_8018B9A4.
    unsigned long off1;
    unsigned long off2;
    unsigned long size = fn_8014D0E8(&unk28, &off1, &off2);
    CARDFileInfo f;
    long r = CARDOpen(slot, unk8.unk0, &f);
    switch (r) {
    case -3:
        return 1;
    case -4:
        r = CARDCreate(slot, unk8.unk0, size, &f);
        switch (r) {
        case -5:
            return 2;
        case -3:
            return 1;
        case -9:
        case -8:
            return 6;
        case 0:
            break;
        default:
            return 12;
        }
        break;
    case 0:
        break;
    default:
        return 12;
    }
    CARDStat st;
    r = CARDGetStatus(slot, f.fileNo, &st);
    if (r == -3) {
        CARDClose(&f);
        return 1;
    }
    if (r != 0) {
        CARDClose(&f);
        return 12;
    }
    if (st.length < size) {
        CARDClose(&f);
        return 6;
    }
    Struct_8014F164 w(&f, lbl_80376F00, sizeof(lbl_80376F00));
    Struct_8014D6AC_Header h;
    h.unk0 = unk28.unk44;
    h.unk4 = off1;
    h.unk8 = unk28.unk4C;
    h.unkC = off2;
    h.unk10[0] = unk28.unk0;
    h.unk10[1] = unk28.unk20;
    w.fn_8014F27C(&h, sizeof(h));
    fn_8014D208(&unk28.unk50, &w, &st);
    w.fn_8014F1D4(0x200);
    unsigned char d[16];
    w.fn_8014F30C();
    w.fn_8014F27C(unk28.unk40, unk28.unk44);
    w.fn_8014F330(d);
    w.fn_8014F27C(d, sizeof(d));
    w.fn_8014F1D4(0x200);
    w.fn_8014F30C();
    if (unk28.unk4C) {
        w.fn_8014F27C(unk28.unk48, unk28.unk4C);
    }
    w.fn_8014F330(d);
    w.fn_8014F27C(d, sizeof(d));
    w.fn_8014F354();
    if (w.unk6C != 11) {
        CARDClose(&f);
        return w.unk6C;
    }
    st.commentAddr = 0x10;
    r = CARDSetStatus(slot, f.fileNo, &st);
    if (r == -3) {
        CARDClose(&f);
        return 1;
    }
    if (r == -5) {
        CARDClose(&f);
        return 2;
    }
    if (r != 0) {
        CARDClose(&f);
        return 12;
    }
    r = CARDClose(&f);
    if (r == -3) {
        return 1;
    }
    if (r != 0) {
        return 12;
    }
    return w.unk6C;
}

Struct_8014F3F8::Struct_8014F3F8(CARDFileInfo* f, unsigned long size, char* buf, unsigned long bufSize) : unk0(f), unk4(size), unk8(buf), unkC(unk8 + bufSize), unk10(unkC), unk14(0)
{
    fn_8018B9A4(&unk18);
    unk70 = 11;
}

void Struct_8014F3F8::fn_8014F454(long offset)
{
    unk14 = offset;
    unk10 = unkC;
    fn_8018B9A4(&unk18);
}

void Struct_8014F3F8::fn_8014F488(unsigned char* digest)
{
    fn_8018AE10(&unk18, digest);
}

void Struct_8014F3F8::fn_8014DD54(void* p, unsigned long n)
{
    // The copy of p is the one insn that keeps this out of line (91 insns, the limit is 88 after
    // the three parameter copies): the original isn't inlinable
    void* dst = p;
    while (n) {
        long avail = unkC - unk10;
        if (avail) {
            long k = avail;
            if (k > (long)n) {
                k = n;
            }
            fn_8018AC40(&unk18, unk10, k);
            if (dst) {
                memcpy(dst, unk10, k);
                dst = (char*)dst + k;
            }
            n -= k;
            unk10 += k;
        } else {
            if (unk70 == 11) {
                long len = unkC - unk8;
                if (len > (long)(unk4 - unk14)) {
                    len = unk4 - unk14;
                }
                int e;
                switch (CARDRead(unk0, unk8, len, unk14)) {
                case -3:
                    e = 1;
                    break;
                case -11:
                    e = 6;
                    break;
                case 0:
                    goto done;
                default:
                    e = 12;
                    break;
                }
                unk70 = e;
            done:;
            }
            unk10 = unk8;
            unk14 += unkC - unk8;
        }
    }
}

int Class_8014DE78::fn_v03()
{
    // NON-MATCHING: the original has `lwz r0, 0x100(r1)` where ours has `lwz r3, 0x100(r1)`; the
    // original has an extra `mr r3, r0` near the call to fn_8018B90C.
    CARDFileInfo f;
    switch (CARDOpen(slot, unk8.unk0, &f)) {
    case -4:
        return 5;
    case -6:
        return 2;
    case -3:
        return 1;
    case 0:
        break;
    default:
        return 12;
    }
    CARDStat st;
    long r = CARDGetStatus(slot, f.fileNo, &st);
    if (r == -3) {
        CARDClose(&f);
        return 1;
    }
    if (r != 0) {
        CARDClose(&f);
        return 12;
    }
    Struct_8014F3F8 rd(&f, st.length, lbl_80376F00, sizeof(lbl_80376F00));
    Struct_8014D6AC_Header h;
    rd.fn_8014DD54(&h, sizeof(h));
    if (unk2C != (unk30 ? h.unk8 : h.unk0)) {
        CARDClose(&f);
        return 9;
    }
    rd.fn_8014F454(unk30 ? h.unkC : h.unk4);
    rd.fn_8014DD54(unk28, unk2C);
    unsigned char d[16];
    unsigned char e[16];
    rd.fn_8014F488(d);
    rd.fn_8014DD54(e, sizeof(e));
    long c = CARDClose(&f);
    if (c == -3) {
        return 1;
    }
    if (c != 0) {
        return 12;
    }
    if (rd.unk70 != 11) {
        return rd.unk70;
    }
    return fn_8018B90C(d, e) == 1 ? 11 : 8;
}

void* fn_8014F528(void* param);

void Class_8014E084::fn_8014E084()
{
#line 1154
    ELEM_ASSERT((slot==mc::SLOT_A)||(slot==mc::SLOT_B));
    if (!lbl_803BF1B0) {
        CARDInit();
        lbl_803BF1B0 = 1;
        OSInitMutex(&lbl_8036CEA8);
        OSInitCond(&lbl_803C0274);
        OSInitSemaphore(&lbl_8036CEC0, 0);
        OSCreateAlarm(&lbl_8036CED0);
        char* stack = new char[0x1000];
        OSCreateThread(&lbl_8036CB90, fn_8014F528, 0, stack + 0x1000, 0x1000, 0x10, 1);
        OSResumeThread(&lbl_8036CB90);
    }
    OSLockMutex(&lbl_8036CEA8);
    s_operation = this;
    lbl_803BF1B8 = 0;
    lbl_803BF1BC = 0.0f;
    OSSignalCond(&lbl_803C0274);
    OSUnlockMutex(&lbl_8036CEA8);
}

void fn_8014E1A8(mc::Slot slot, int n, const Struct_8014F978* saves, int* out)
{
#line 1208
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    static Class_8014F008 op;
    op.unkC = 0;
    op.slot = slot;
    op.unk8 = n;
    for (int i = 0; i < n; i++) {
        op.unkC += fn_8014D0E8(&saves[i], 0, 0);
    }
    op.unk10 = out;
    op.fn_8014E084();
}

void fn_8014E2F4(mc::Slot slot, const char* pattern, std::vector<Struct_8014CA14_Name>* out)
{
#line 1224
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(pattern) <= MAX_FILENAME_LENGTH);
    static Class_8014CA14 op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(pattern);
    op.unk28 = out;
    op.fn_8014E084();
}

void fn_8014E464(mc::Slot slot, const char* prefix, Struct_8014CA14_Name* out)
{
#line 1238
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(prefix) <= MAX_FILENAME_LENGTH);
    static Class_8014CE30 op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(prefix);
    op.unk28 = out;
    op.fn_8014E084();
}

void fn_8014E5D4(mc::Slot slot, const char* filename, Struct_8014CF40* out)
{
#line 1255
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static Class_8014CF40 op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(filename);
    op.unk28 = out;
    op.fn_8014E084();
}

void fn_8014E744(mc::Slot slot, const char* filename, const Struct_8014F978* save)
{
#line 1270
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static Class_8014D6AC op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(filename);
    op.unk28 = *save;
    op.fn_8014E084();
}

void fn_8014E910(mc::Slot slot, const char* filename, void* buf, unsigned long size, int second)
{
#line 1284
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static Class_8014DE78 op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(filename);
    op.unk28 = buf;
    op.unk2C = size;
    op.unk30 = second;
    op.fn_8014E084();
}

void fn_8014EA94(mc::Slot slot, const char* filename)
{
#line 1300
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    ELEM_ASSERT((int)strlen(filename) <= MAX_FILENAME_LENGTH);
    static Class_8014F4AC op;
    op.slot = slot;
    op.unk8.fn_8014CA14_inline(filename);
    op.fn_8014E084();
}

// The alarm: the probe can go on
static void fn_8014EE58(OSAlarm* a, void* context)
{
    OSSignalSemaphore(&lbl_8036CEC0);
}

// The card was taken out
static void fn_8014EE80(long chan, long result)
{
}

int Class_8014EE84::fn_v02()
{
    switch (CARDFormat(slot)) {
    case -3:
        return 1;
    case -5:
        return 2;
    case 0:
        return 11;
    default:
        return 12;
    }
}

int Class_8014EEE8::fn_v02()
{
    switch (CARDCheck(slot)) {
    case -3:
        return 1;
    case -5:
        return 2;
    case -6:
        return 3;
    case -13:
        return 4;
    case 0:
        return fn_v03();
    default:
        return 12;
    }
}

int Class_8014EF8C::fn_v03()
{
    long bytes;
    long files;
    switch (CARDFreeBlocks(slot, &bytes, &files)) {
    case -3:
        return 1;
    case 0:
        *unk8 = bytes / 0x2000;
        return 11;
    default:
        return 12;
    }
}

int Class_8014F008::fn_v03()
{
    long bytes;
    long files;
    switch (CARDFreeBlocks(slot, &bytes, &files)) {
    case -3:
        return 1;
    case 0:
        *unk10 = unkC <= bytes && unk8 <= files;
        return 11;
    default:
        return 12;
    }
}


int Class_8014F4AC::fn_v03()
{
    switch (CARDDelete(slot, unk8.unk0)) {
    case -3:
        return 1;
    case -4:
        return 5;
    case 0:
        return 11;
    case -5:
        return 2;
    default:
        return 12;
    }
}

// The worker thread
void* fn_8014F528(void* param)
{
    OSLockMutex(&lbl_8036CEA8);
    for (;;) {
        while (!s_operation) {
            OSWaitCond(&lbl_803C0274, &lbl_8036CEA8);
        }
        OSUnlockMutex(&lbl_8036CEA8);
        int r = s_operation->fn_v01();
        OSLockMutex(&lbl_8036CEA8);
        s_operation = 0;
        lbl_803BF1B8 = r;
        lbl_803BF1BC = 1.0f;
    }
}

void fn_8014F5B8(mc::Slot slot, int* out)
{
#line 1170
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    static Class_8014C808 op;
    op.slot = slot;
    op.unk8 = out;
    op.fn_8014E084();
}

void fn_8014F6AC(mc::Slot slot)
{
#line 1181
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    static Class_8014EE84 op;
    op.slot = slot;
    op.fn_8014E084();
}

void fn_8014F78C(mc::Slot slot, int* out)
{
#line 1191
    ELEM_ASSERT(s_operation == __null);
    ELEM_ASSERT(slot == mc::SLOT_A || slot == mc::SLOT_B);
    static Class_8014EF8C op;
    op.slot = slot;
    op.unk8 = out;
    op.fn_8014E084();
}

// The blocks a save needs
int fn_8014F880(const Struct_8014F978* save)
{
    return fn_8014D0E8(save, 0, 0) / 0x2000;
}

int fn_8014F8B8(float* progress)
{
    if (progress) {
        *progress = lbl_803BF1BC;
    }
    return lbl_803BF1B8;
}

// Waits for the operation to finish
int fn_8014F8D0()
{
    OSLockMutex(&lbl_8036CEA8);
    while (s_operation) {
        OSUnlockMutex(&lbl_8036CEA8);
        fn_80197864();
        OSLockMutex(&lbl_8036CEA8);
    }
    int r = lbl_803BF1B8;
    OSUnlockMutex(&lbl_8036CEA8);
    return r;
}

Struct_8014F944::Struct_8014F944()
{
    unk0 = 0;
    unk4 = 0;
    unk28 = 1;
    for (int i = 7; i >= 0; i--) {
        unk8[i] = 0;
    }
}

Struct_8014F978::Struct_8014F978() : unk40(0), unk44(0), unk48(0), unk4C(0)
{
}

// A copy of ResourceFile.cpp's round-up
unsigned long fn_8014F9F4(unsigned long n, unsigned long align)
{
    return (n + align - 1) & -align;
}

#include "elem/unk_static88.h"
