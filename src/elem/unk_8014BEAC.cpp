#line 2 "c:/ad/jack/src/elem/unk_8014BEAC.cpp"
// ARAM memory: blocks in address order, the free ones also on a free list; a block is split when
// it is allocated from and merged with its free neighbours when it's freed. Copies to ARAM go
// through a ring of four queue requests. All names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/circular.h"

void* operator new[](unsigned int size, const char* file, int line);  // elem/bent: the debug heap

extern "C" {
struct OSMutex {
    char unk0[0x18];
};
struct ARQRequest {
    char unk0[0x20];
};
typedef void (*ARQCallback)(unsigned long request);
unsigned long ARInit(unsigned long* stack, unsigned long n);
void ARQInit();
unsigned long ARGetBaseAddress();
unsigned long ARGetSize();
void ARQPostRequest(ARQRequest* r, unsigned long owner, unsigned long type, unsigned long priority,
                    unsigned long source, unsigned long dest, unsigned long length, ARQCallback cb);
void OSInitMutex(OSMutex* m);
void OSLockMutex(OSMutex* m);
void OSUnlockMutex(OSMutex* m);
unsigned long fn_8013C260(unsigned long x, unsigned long a);  // rounds x up
}

// A block of ARAM
struct Struct_8014BEAC : public Class_80182020 {
    Struct_8014BEAC() : unk8(0), unkC(0), unk10(0), unk14(0), unk18(0) {}

    int unk8;  // 0 unused, 1 free, 2 allocated
    Struct_8014BEAC* unkC;   // previous in address order
    Struct_8014BEAC* unk10;  // next
    unsigned long unk14;  // its ARAM address
    unsigned long unk18;  // size
};

// A copy to ARAM
struct Struct_8014C4F0 {
    ARQRequest unk0;
    int unk20;  // busy
    void (*unk24)(void* arg);  // called when it's done
    void* unk28;
};

Class_80182020_Free<Struct_8014BEAC> lbl_8036C900(64);  // unused blocks
OSMutex lbl_8036C910;
Struct_8014C4F0 lbl_8036C928[4];
Struct_8014BEAC* lbl_803BF1A8 = 0;  // the first block
int lbl_803BF1AC = 0;  // unreferenced
Class_80182020 lbl_803C0238;        // free blocks

static void fn_8014C764(unsigned long request);
static void fn_8014C7A4(void* arg);

static inline void fn_8014BEAC_inline()  // sets up the memory the first time
{
    if (!lbl_803BF1A8) {
        ARInit(0, 0);
        ARQInit();
        OSInitMutex(&lbl_8036C910);
        Struct_8014BEAC* b = lbl_8036C900.fn_80182020_inline();
        b->unk8 = 1;
        b->unk10 = b->unkC = 0;
        b->unk14 = ARGetBaseAddress();
        b->unk18 = ARGetSize();
        lbl_803BF1A8 = b;
        fn_801821CC(&lbl_803C0238, b);
    }
}

Struct_8014BEAC* fn_8014BEAC(unsigned long size)
{
    // The block is read through the iterator at every use (it lives in memory)
    fn_8014BEAC_inline();
    Struct_8014BEAC* r = 0;
    OSLockMutex(&lbl_8036C910);
    size = fn_8013C260(size, 0x20);
    for (Class_80182020_It it(lbl_803C0238.next); it != Class_80182020_It(&lbl_803C0238); ++it) {
        if (((Struct_8014BEAC*)it.unk0)->unk18 > size) {
            if ((int)(((Struct_8014BEAC*)it.unk0)->unk18 - size) >= 0x400) {
                r = lbl_8036C900.fn_80182020_inline();
                if (!r) {
                    r = new Struct_8014BEAC;
                }
                r->unk8 = 2;
                r->unkC = ((Struct_8014BEAC*)it.unk0)->unkC;
                r->unk10 = (Struct_8014BEAC*)it.unk0;
                r->unk14 = ((Struct_8014BEAC*)it.unk0)->unk14;
                r->unk18 = size;
                if (((Struct_8014BEAC*)it.unk0)->unkC) {
                    ((Struct_8014BEAC*)it.unk0)->unkC->unk10 = r;
                } else {
                    lbl_803BF1A8 = r;
                }
                ((Struct_8014BEAC*)it.unk0)->unkC = r;
                ((Struct_8014BEAC*)it.unk0)->unk14 += size;
                ((Struct_8014BEAC*)it.unk0)->unk18 -= size;
            } else {
                ((Struct_8014BEAC*)it.unk0)->unk8 = 2;
                fn_80182258(it.unk0);
                r = (Struct_8014BEAC*)it.unk0;
            }
            break;
        }
    }
    OSUnlockMutex(&lbl_8036C910);
    return r;
}

void fn_8014C0B0(Struct_8014BEAC* b)
{
    fn_8014BEAC_inline();
    OSLockMutex(&lbl_8036C910);
    Struct_8014BEAC* prev = b->unkC;
    Struct_8014BEAC* next = b->unk10;
    if (prev && prev->unk8 == 1) {
        prev->unk18 += b->unk18;
        prev->unk10 = b->unk10;
        if (next) {
            next->unkC = prev;
        }
        b->unk8 = 0;
        lbl_8036C900.fn_80182020_inline3(b);
        if (next && next->unk8 == 1) {
            prev->unk18 += next->unk18;
            prev->unk10 = next->unk10;
            if (next->unk10) {
                next->unk10->unkC = prev;
            }
            next->unk8 = 0;
            lbl_8036C900.fn_80182020_inline3(next);
        }
    } else if (next && next->unk8 == 1) {
        next->unk14 = b->unk14;
        next->unk18 += b->unk18;
        next->unkC = prev;
        if (prev) {
            prev->unk10 = next;
        } else {
            lbl_803BF1A8 = next;
        }
        b->unk8 = 0;
        lbl_8036C900.fn_80182020_inline3(b);
    } else {
        b->unk8 = 1;
        fn_801821CC(&lbl_803C0238, b);
    }
    OSUnlockMutex(&lbl_8036C910);
}

void fn_8014C40C(unsigned long aram)
{
    fn_8014BEAC_inline();
    OSLockMutex(&lbl_8036C910);
    for (Struct_8014BEAC* b = lbl_803BF1A8; b; b = b->unk10) {
        if (b->unk14 == aram) {
            fn_8014C0B0(b);
            break;
        }
    }
    OSUnlockMutex(&lbl_8036C910);
}

static inline Struct_8014C4F0* fn_8014C4F0_inline()  // a free request
{
    Struct_8014C4F0* r = lbl_8036C928;
    while (r->unk20) {
        r++;
        if (r >= &lbl_8036C928[4]) {
            r = lbl_8036C928;
        }
    }
    return r;
}

void fn_8014C4F0(unsigned long aram, const void* src, unsigned long size, void (*cb)(void* arg), void* arg)
{
    fn_8014BEAC_inline();
    Struct_8014C4F0* r = fn_8014C4F0_inline();
    r->unk20 = 1;
    r->unk24 = cb;
    r->unk28 = arg;
    ARQPostRequest(&r->unk0, 0, 0, 0, (unsigned long)src, aram, size, fn_8014C764);
}

void fn_8014C614(unsigned long aram, const void* src, unsigned long size)
{
    volatile int done = 0;
    fn_8014C4F0(aram, src, size, fn_8014C7A4, (void*)&done);
    while (!done) {
    }
}

// A copy of ResourceFile.cpp's round-up (unreferenced)
unsigned long fn_8014C750(unsigned long n, unsigned long align)
{
    return (n + align - 1) & -align;
}

static void fn_8014C764(unsigned long request)
{
    Struct_8014C4F0* r = (Struct_8014C4F0*)request;
    r->unk24(r->unk28);
    r->unk20 = 0;
}

static void fn_8014C7A4(void* arg)
{
    *(int*)arg = 1;
}
