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
        b->unkC = b->unk10 = 0;
        b->unk14 = ARGetBaseAddress();
        b->unk18 = ARGetSize();
        lbl_803BF1A8 = b;
        fn_801821CC(&lbl_803C0238, b);
    }
}

Struct_8014BEAC* fn_8014BEAC(unsigned long size)
{
    // NON-MATCHING: first draft
    fn_8014BEAC_inline();
    Struct_8014BEAC* r = 0;
    OSLockMutex(&lbl_8036C910);
    size = fn_8013C260(size, 0x20);
    for (Class_80182020* n = lbl_803C0238.next; n != &lbl_803C0238; n = n->next) {
        Struct_8014BEAC* b = static_cast<Struct_8014BEAC*>(n);
        if (size < b->unk18) {
            if ((int)(b->unk18 - size) < 0x400) {
                b->unk8 = 2;
                fn_80182258(b);
                r = b;
            } else {
                Struct_8014BEAC* nb = lbl_8036C900.fn_80182020_inline();
                if (!nb) {
                    nb = new Struct_8014BEAC;
                }
                nb->unk8 = 2;
                nb->unkC = b->unkC;
                nb->unk10 = b;
                nb->unk18 = size;
                nb->unk14 = b->unk14;
                if (b->unkC) {
                    b->unkC->unk10 = nb;
                } else {
                    lbl_803BF1A8 = nb;
                }
                b->unkC = nb;
                b->unk14 += size;
                b->unk18 -= size;
                r = nb;
            }
            break;
        }
    }
    OSUnlockMutex(&lbl_8036C910);
    return r;
}

void fn_8014C0B0(Struct_8014BEAC* b)
{
    // NON-MATCHING: first draft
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
        next->unkC = prev;
        next->unk18 += b->unk18;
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
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
    fn_8014BEAC_inline();
    Struct_8014C4F0* r = fn_8014C4F0_inline();
    r->unk20 = 1;
    r->unk24 = cb;
    r->unk28 = arg;
    ARQPostRequest(&r->unk0, 0, 0, 0, (unsigned long)src, aram, size, fn_8014C764);
}

void fn_8014C614(unsigned long aram, const void* src, unsigned long size)
{
    // NON-MATCHING: first draft
    volatile int done = 0;
    fn_8014BEAC_inline();
    Struct_8014C4F0* r = fn_8014C4F0_inline();
    r->unk20 = 1;
    r->unk24 = fn_8014C7A4;
    r->unk28 = (void*)&done;
    ARQPostRequest(&r->unk0, 0, 0, 0, (unsigned long)src, aram, size, fn_8014C764);
    while (!done) {
    }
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
