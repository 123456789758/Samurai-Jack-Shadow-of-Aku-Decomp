#line 2 "c:/ad/jack/src/elem/unk_80145348.cpp"
// Streamed music: tracks ('musc' entries of "streams.res") are queued by name, read in pieces
// into a buffer and copied from there into the stream's ring buffer in ARAM
// (elem/mud/gamecube/streaming-lowlevel.cpp), with a fade in and out. A timer task runs the
// update every frame. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string>
#include <string.h>
#include <math.h>
void* operator new[](unsigned int size, const char* file, int line);
#include "elem/bent/circular.h"
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/unk_8018BE6C.h"
#include "elem/unk_8008D2AC.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('musc', 2, 8);
ELEM_RESTYPE('mdat', 2, 0x1000);
ELEM_RESTYPE('indx', 4, 8);

extern "C" long long OSGetTime();
extern "C" int fn_8013C274(int x, int align);  // rounds x up
void fn_80192208(std::string& s, const char* fmt, ...);  // appends

class Class_800F04A4;
class Class_8018D108;
struct AXPBADPCM;
#include "game/unk_800F0344.h"  // the sound buses

// A resource file (elem/mud/ResourceFile.cpp)
class Class_8013A414 {
public:
    virtual ~Class_8013A414();
    virtual int fn_8013B720();  // state: 0 loading, 1 failed, 2 loaded
    virtual const char* fn_8013B728();  // name
    virtual char* fn_8013B86C();  // data
    virtual void* fn_8013B8FC();
    virtual void fn_8013B904(int offset, void* buf, unsigned long n, void* cb);
    virtual void fn_8013AEF0(void* out);
    virtual void fn_8013A50C();  // releases it
};

Class_8013A414* fn_8013A698(const char* name, unsigned long flags, int wait, Class_8018D108* pool);

// An entry of a resource file's directory
struct Struct_80145348_Entry {
    int unk0;
    unsigned long unk4;  // type
    int unk8;  // the data (self-relative)
};

// elem/unk_8016EB18.cpp: finds a name in a resource file's index
struct Struct_8016F43C;
void* fn_8016F43C(const Struct_8016F43C* d, const char* name);

// The low-level stream (elem/mud/gamecube/streaming-lowlevel.cpp)
int fn_80152644(int a, int b, unsigned long rate, const AXPBADPCM* adpcm);  // opens it
void fn_80152884(float left, float right);  // volume
int fn_80152BAC();  // state
int fn_80152C58(unsigned long* play, unsigned long* end);
int fn_80152FB0();
void fn_80153058();
void fn_801532A8();
unsigned long fn_801532DC();  // the ring buffer's size
void fn_8015338C();
void fn_80153408();  // closes it
int fn_8015353C(void* pos, void* src, unsigned long n);  // copies to ARAM
int fn_801535A0(void* pos, unsigned long n);  // clears
int fn_80153600();  // the copy is done

// A stopwatch (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was started

    long long unk0;
};

// A track's format
struct Struct_80145348_Fmt {
    char unk0[0x5C];
};

struct Struct_80145348_Hdr {
    unsigned short unk0;
    unsigned short unk2;
    unsigned long unk4;  // sample rate
    int unk8;  // size
    int unkC;  // offset
    Struct_80145348_Fmt unk10;
};

// A queued track
struct Struct_80145348 : public Class_80182020 {
    Class_8008D2AC<0x104> unk8;  // name
    Struct_80145348_Hdr* unk10C;
    int unk110;
    int unk114;  // stopped
    int unk118;  // paused
    int unk11C;  // where it ends in the ring buffer, or -1
};

// Runs the update every frame
class Class_80146E8C : public Class_80191558 {
public:
    Class_80146E8C();
    virtual void fn_801916B8();
};

Class_80146E8C::Class_80146E8C() : Class_80191558(fn_80192DE8(), 0x14) {}

// The streamer
class Class_80146B78 {
public:
    Class_80146B78() : unk8(16)
    {
        unk0 = fn_800F03EC(2);
        unk100 = 0.0f;
        unkF0 = 0;
        unk4 = 0;
        unk18 = 0;
        unk1C = 0;
        unk28 = 0;
        unk2C = 0;
        unk30 = 0;
        unk34 = 0;
        unk38 = 0;
        unk3C = 0;
        unk40 = 0;
        unk50 = 0;
        unk54 = 0;
        unkB4 = 0;
        unkB8 = 0;
        unkBC = 0;
        unkC0 = 0;
        unkC4 = 0;
        unkC8 = 0;
        unkCC = 0;
        unkD0 = 0;
        unkD4 = 0;
        unkD8 = 0.0f;
        unkDC = 0.0f;
        unkE0 = 0.0f;
        unkE4 = 0.0f;
        unkF4 = 0.0f;
        unkF8 = 0.0f;
        unkFC = 0.0f;
    }

    Class_800F04A4* unk0;
    Class_8013A414* unk4;
    Class_80182020_Free<Struct_80145348> unk8;
    int unk18;  // paused
    int unk1C;  // tracks in use
    Class_8018BE6C_List unk20;  // queued
    Struct_80145348* unk28;  // the one being read
    int unk2C;  // read offset
    int unk30;  // left to read
    int unk34;  // a read is pending
    int unk38;  // bytes in the buffer
    int unk3C;  // bytes copied from it
    int unk40;  // ready to play
    Class_8018BE6C_List unk44;  // buffered
    int unk4C;
    int unk50;
    unsigned long unk54;
    Struct_80145348_Fmt unk58;
    int unkB4;  // the format is compatible
    int unkB8;  // a copy is pending
    int unkBC;
    int unkC0;  // the size of the copy
    unsigned long unkC4;  // the ring buffer's size
    int unkC8;  // play position last frame
    int unkCC;  // play position
    int unkD0;  // end
    int unkD4;  // cleared up to here
    float unkD8;  // fade in time
    float unkDC;  // fade
    float unkE0;  // what it fades to
    float unkE4;  // fade time
    Class_80193504 unkE8;
    int unkF0;
    float unkF4;
    float unkF8;
    float unkFC;
    float unk100;
    Class_80146E8C unk104;
};

class Class_80146ED8;
extern Class_80146ED8 lbl_803C0218;

// Told when a read is done
class Class_8013B904_Cb {
public:
    virtual void fn_8013B0B0(int n) = 0;
};

class Class_80146ED8 : public Class_8013B904_Cb {
public:
    virtual void fn_8013B0B0(int n);
};

Class_80146B78 lbl_8035C7E0;
char lbl_8035C900[0x10000] __attribute__((aligned(32)));  // read buffer
Class_80146ED8 lbl_803C0218;

// takes the first one off a list
static inline Struct_80145348* fn_80145348_inline(Class_80182020* list)
{
    Class_80182020* const node = list->next;
    if (node->empty()) {
        return 0;
    }
    fn_80182258(node);
    return static_cast<Struct_80145348*>(node);
}

// whether x is in (lo, hi] on the ring
static inline bool fn_80145348_inline2(int lo, int hi, int x)
{
    const int t = (lo < x) != (hi < x);
    if (hi < lo) {
        return !t;
    }
    return t;
}

// x mod n, for negative x too
static inline int fn_80145348_inline3(int x, unsigned long n)
{
    if (x < 0) {
        unsigned long y = x + 1;
        unsigned long r = (n - y) % n + 1;
        return n - r;
    }

    return (unsigned long)x % n;
}

// x clamped to [lo, hi]
// The smaller of two counts (an inline: the original keeps a second, redundant branch on the
// same compare in fn_80145CE0)
static inline int fn_80145CE0_inline(int a, int b)
{
    if (a > b) {
        a = b;
    }
    return a;
}

static inline float fn_80145FDC_inline(float x, float lo, float hi)
{
    return x > lo ? (x < hi ? x : hi) : lo;
}

void fn_80145348()
{
    // NON-MATCHING: 10 of 109 instructions differ (ours has 1 more), starting before the call to
    // fn_80182258.
    if (lbl_8035C7E0.unk28) {
        return;
    }
    if (!lbl_8035C7E0.unk40 && !lbl_8035C7E0.unk20.empty()) {
        while (static_cast<Struct_80145348*>(lbl_8035C7E0.unk20.next)->unk114) {
            Struct_80145348* t = fn_80145348_inline(&lbl_8035C7E0.unk20);
            if (lbl_8035C7E0.unk44.empty()) {
                lbl_8035C7E0.unk8.fn_80182020_inline3(t);
                lbl_8035C7E0.unk1C--;
            } else {
                t->unk110 = 1;
                fn_801821CC(&lbl_8035C7E0.unk44, t);
            }
            if (lbl_8035C7E0.unk20.empty()) {
                break;
            }
        }
    }
    if (!lbl_8035C7E0.unk20.empty()) {
        Struct_80145348* t = fn_80145348_inline(&lbl_8035C7E0.unk20);
        lbl_8035C7E0.unk28 = t;
        lbl_8035C7E0.unk2C = t->unk10C->unkC;
        lbl_8035C7E0.unk30 = t->unk10C->unk8;
        if (lbl_8035C7E0.unkC4) {
            Struct_80145348_Hdr* h = t->unk10C;
            if (h->unk0 == lbl_8035C7E0.unk4C && h->unk2 == lbl_8035C7E0.unk50 && h->unk4 == lbl_8035C7E0.unk54 && memcmp(&h->unk10, &lbl_8035C7E0.unk58, sizeof(Struct_80145348_Fmt)) == 0) {
                lbl_8035C7E0.unkB4 = 1;
            } else {
                lbl_8035C7E0.unkB4 = 0;
            }
        }
    }
}

void fn_801454F8()
{
    if (!lbl_8035C7E0.unk28 || lbl_8035C7E0.unk34) {
        return;
    }
    if (lbl_8035C7E0.unk3C < lbl_8035C7E0.unk38 || !lbl_8035C7E0.unk30) {
        return;
    }
    int n = fn_8013C274(lbl_8035C7E0.unk30, 0x800);
    if (n > 0x10000) {
        n = 0x10000;
    }
    lbl_8035C7E0.unk4->fn_8013B904(lbl_8035C7E0.unk2C, lbl_8035C900, n, &lbl_803C0218);
    lbl_8035C7E0.unk34 = 1;
}

void fn_801455AC()
{
    float base = lbl_8035C7E0.unk0->fn_800F0518();
    float db;
    if (lbl_8035C7E0.unkDC != 0.0f) {
        db = log10f(lbl_8035C7E0.unkDC) * 20.0f + base;
    } else {
        db = base + -100.0f;
    }
    float l = fn_80145FDC_inline(lbl_8035C7E0.unkF4 + db, -100.0f, 0.0f);
    float r = fn_80145FDC_inline(lbl_8035C7E0.unkF8 + db, -100.0f, 0.0f);
    if (l != lbl_8035C7E0.unkFC || r != lbl_8035C7E0.unk100) {
        fn_80152884(l, r);
        lbl_8035C7E0.unkFC = l;
        lbl_8035C7E0.unk100 = r;
    }
}

void fn_801456D8()
{
    if (!lbl_8035C7E0.unkC4 && lbl_8035C7E0.unk28) {
        Struct_80145348_Hdr* h = lbl_8035C7E0.unk28->unk10C;
        if (!fn_80152644(h->unk0, h->unk2, h->unk4, (const AXPBADPCM*)&h->unk10)) {
            Struct_80145348* t = lbl_8035C7E0.unk28;
            lbl_8035C7E0.unk28 = 0;
            lbl_8035C7E0.unk38 = 0;
            lbl_8035C7E0.unk3C = 0;
            lbl_8035C7E0.unk30 = 0;
            lbl_8035C7E0.unk8.fn_80182020_inline3(t);
            lbl_8035C7E0.unk1C--;
        } else {
            lbl_8035C7E0.unkC4 = fn_801532DC();
            lbl_8035C7E0.unkC8 = 0;
            lbl_8035C7E0.unkCC = 0;
            lbl_8035C7E0.unkD0 = 0;
            lbl_8035C7E0.unkD4 = 0;
            lbl_8035C7E0.unk4C = lbl_8035C7E0.unk28->unk10C->unk0;
            lbl_8035C7E0.unk50 = lbl_8035C7E0.unk28->unk10C->unk2;
            lbl_8035C7E0.unk54 = lbl_8035C7E0.unk28->unk10C->unk4;
            lbl_8035C7E0.unk58 = lbl_8035C7E0.unk28->unk10C->unk10;
            lbl_8035C7E0.unkB4 = 1;
            lbl_8035C7E0.unk28->unk11C = -1;
            fn_801821CC(&lbl_8035C7E0.unk44, lbl_8035C7E0.unk28);
        }
    }
}

void fn_80145848(int* a, int* b)
{
    // NON-MATCHING: the original reads the list head's next through the symbol in the loop
    // (`lwz r4, lbl_8035C7E0+0x44@l(r27)`, the high parts hoisted); ours through the base register
    // (as in elem/unk_801605F4.cpp's fn_801645E8)
    switch (fn_80152BAC()) {
    case 0:
    case 1:
        *a = 0;
        *b = 0;
        break;
    case 3:
        if (!lbl_8035C7E0.unk44.empty()) {
            do {
                if (static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next)->unk11C == -1) {
                    break;
                }
                lbl_8035C7E0.unk8.fn_80182020_inline3(static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next));
                lbl_8035C7E0.unk1C--;
            } while (!lbl_8035C7E0.unk44.empty());
        }
        lbl_8035C7E0.unkCC = 0;

        lbl_8035C7E0.unkD0 = 0;
        lbl_8035C7E0.unkD4 = 0;
        if (fn_80152FB0()) {
            *a = 0;
            *b = 0;
        } else {
            *a = 0;
            *b = 1;
        }
        break;
    case 2:
        *a = 1;
        *b = 0;
        break;
    }
}

void fn_8014594C()
{
    // NON-MATCHING: 19 of 67 instructions differ (ours has 4 fewer).
    unsigned long play;
    unsigned long end;
    if (fn_80152C58(&play, &end)) {
        int old = lbl_8035C7E0.unkCC;
        lbl_8035C7E0.unkCC = play;
        lbl_8035C7E0.unkC8 = old;
        if (fn_80145348_inline2(old, end, lbl_8035C7E0.unkD0)) {
            lbl_8035C7E0.unkD0 = end;
        }
        if (fn_80145348_inline2(lbl_8035C7E0.unkC8, end, lbl_8035C7E0.unkD4)) {
            lbl_8035C7E0.unkD4 = end;
        }
    }
}

void fn_80145A58()
{
    // NON-MATCHING: 15 of 95 instructions differ (ours has 1 fewer), starting before the call to
    // fn_801821CC.
    if (!lbl_8035C7E0.unk40 && lbl_8035C7E0.unk28 && lbl_8035C7E0.unk28->unk114) {
        if (lbl_8035C7E0.unk34) {
            return;
        }
        if (lbl_8035C7E0.unk28->empty()) {
            fn_801821CC(&lbl_8035C7E0.unk44, lbl_8035C7E0.unk28);
        }
        if (lbl_8035C7E0.unkB8) {
            lbl_8035C7E0.unkBC = 1;
        } else {
            lbl_8035C7E0.unk28 = 0;
            lbl_8035C7E0.unk38 = 0;
            lbl_8035C7E0.unk3C = 0;
            lbl_8035C7E0.unk30 = 0;
            lbl_8035C7E0.unkBC = 0;
        }
    }
    while (!lbl_8035C7E0.unk44.empty()) {
        Struct_80145348* t = static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next);
        if (t == lbl_8035C7E0.unk28) {
            break;
        }

        int end = t->unk11C;
        if (!t->unk110 && (!t->unk114 || lbl_8035C7E0.unk40)) {
            if (end == -1) {
                return;
            }
            if (!fn_80145348_inline2(lbl_8035C7E0.unkC8, lbl_8035C7E0.unkCC, end)) {
                return;
            }
        }
        lbl_8035C7E0.unk8.fn_80182020_inline3(t);
        lbl_8035C7E0.unk1C--;
    }
}

void fn_80145BD4()
{
    // NON-MATCHING: the original has `cmpwi r0, 0x0` where ours has `xori r0, r0, 0x1`; the
    // original has an extra `li r0, 0x1`.
    if (!lbl_8035C7E0.unkB8) {
        return;
    }
    if (!fn_80153600()) {
        return;
    }
    lbl_8035C7E0.unkB8 = 0;
    if (!lbl_8035C7E0.unkC0) {
        return;
    }
    lbl_8035C7E0.unk3C += lbl_8035C7E0.unkC0;
    int e = fn_80145348_inline3(lbl_8035C7E0.unkD0 + lbl_8035C7E0.unkC0, lbl_8035C7E0.unkC4);
    if (fn_80145348_inline2(lbl_8035C7E0.unkD0 - 1, e, lbl_8035C7E0.unkD4)) {
        lbl_8035C7E0.unkD4 = e;
    }
    lbl_8035C7E0.unkD0 = e;
}

void fn_80145CE0()
{
    if (lbl_8035C7E0.unk34 || lbl_8035C7E0.unkB8 || lbl_8035C7E0.unkBC) {
        return;
    }
    int n = lbl_8035C7E0.unk38 - lbl_8035C7E0.unk3C;
    if (n == 0) {
        if (lbl_8035C7E0.unk28 && !lbl_8035C7E0.unk30) {
            lbl_8035C7E0.unk28->unk11C = lbl_8035C7E0.unkD0;
            lbl_8035C7E0.unk28 = 0;
            lbl_8035C7E0.unk38 = 0;
            lbl_8035C7E0.unk3C = 0;
            lbl_8035C7E0.unk30 = 0;
        }
    } else if (lbl_8035C7E0.unkB4) {
        int free = fn_80145348_inline3(lbl_8035C7E0.unkCC - lbl_8035C7E0.unkD0 - 1, lbl_8035C7E0.unkC4) - 0xFFF;
        if (free > 0) {
            int used = fn_80145348_inline3(lbl_8035C7E0.unkD0 - lbl_8035C7E0.unkCC, lbl_8035C7E0.unkC4);
            int m = fn_80145CE0_inline(n, free);
            if (n <= free || used < 0x2000 || m > 0x1FFF) {
                if (lbl_8035C7E0.unk28->empty()) {
                    lbl_8035C7E0.unk28->unk11C = -1;
                    fn_801821CC(&lbl_8035C7E0.unk44, lbl_8035C7E0.unk28);
                }
                int w = fn_8015353C((void*)lbl_8035C7E0.unkD0, &lbl_8035C900[lbl_8035C7E0.unk3C], m);
                if (w < 1) {
                    lbl_8035C7E0.unk38 = 0;
                    lbl_8035C7E0.unk3C = 0;
                    lbl_8035C7E0.unk30 = 0;
                } else {
                    lbl_8035C7E0.unkB8 = 1;
                    lbl_8035C7E0.unkC0 = w;
                }
            }
        }
    }
}

void fn_80145EA4()
{
    if (lbl_8035C7E0.unkB8) {
        return;
    }
    if (fn_80145348_inline3(lbl_8035C7E0.unkD4 - lbl_8035C7E0.unkCC, lbl_8035C7E0.unkC4) < 0x2000) {
        int k = fn_80145348_inline3(lbl_8035C7E0.unkCC - lbl_8035C7E0.unkD4 - 1, lbl_8035C7E0.unkC4) - 0xFFF;
        int n = fn_801535A0((void*)lbl_8035C7E0.unkD4, k);
        if (n > 0) {
            lbl_8035C7E0.unkB8 = 1;
            lbl_8035C7E0.unkC0 = 0;
            lbl_8035C7E0.unkD4 = fn_80145348_inline3(lbl_8035C7E0.unkD4 + n, lbl_8035C7E0.unkC4);
        }
    }
}

void fn_80145FDC()
{
    if (lbl_8035C7E0.unkDC != lbl_8035C7E0.unkE0) {
        float step = copysignf(lbl_8035C7E0.unkE4 != 0.0f ? lbl_8035C7E0.unkE8.fn_80193504() / lbl_8035C7E0.unkE4 : 1.0f, lbl_8035C7E0.unkE0 - lbl_8035C7E0.unkDC);
        lbl_8035C7E0.unkE8.unk0 = OSGetTime();
        lbl_8035C7E0.unkDC = fn_80145FDC_inline(lbl_8035C7E0.unkDC + step, 0.0f, 1.0f);
    }
}

void fn_801460B0()
{
    if (lbl_8035C7E0.unkE0 != 0.0f) {
        return;
    }
    if (lbl_8035C7E0.unkDC == 0.0f) {
        lbl_8035C7E0.unk40 = 0;
        return;
    }
    Struct_80145348* t;
    if (!lbl_8035C7E0.unk44.empty()) {
        t = static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next);
    } else if (lbl_8035C7E0.unk28) {
        t = lbl_8035C7E0.unk28;
    } else if (!lbl_8035C7E0.unk20.empty()) {
        t = static_cast<Struct_80145348*>(lbl_8035C7E0.unk20.next);
    } else {
        t = 0;
    }
    if (t && t->unk114) {
        return;
    }
    lbl_8035C7E0.unk40 = 0;
    lbl_8035C7E0.unkDC = 0.0f;
}

void fn_80146154()
{
    fn_80145348();
    fn_801454F8();
    fn_801456D8();
    int a = 0;
    int b = 0;
    fn_80145848(&a, &b);
    if (a) {
        fn_8014594C();
    }
    fn_80145A58();
    fn_80145BD4();
    if (!b) {
        fn_80145CE0();
    }
    if (!lbl_8035C7E0.unk40 && !lbl_8035C7E0.unk44.empty() && !static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next)->unk114 &&
        static_cast<Struct_80145348*>(lbl_8035C7E0.unk44.next)->unk118) {
        lbl_8035C7E0.unkE4 = lbl_8035C7E0.unkD8;
        lbl_8035C7E0.unkE8.unk0 = OSGetTime();
        lbl_8035C7E0.unk40 = 1;
        lbl_8035C7E0.unkE0 = 1.0f;
    }
    if (a) {
        fn_80145EA4();
        fn_80145FDC();
        fn_801455AC();
        if (lbl_8035C7E0.unk44.empty() || lbl_8035C7E0.unkF0) {
            fn_8015338C();
        }
    } else {
        if (lbl_8035C7E0.unk40) {
            if (!lbl_8035C7E0.unkC4) {
                goto end;
            }
            if (lbl_8035C7E0.unkD0 != lbl_8035C7E0.unkCC && !lbl_8035C7E0.unk44.empty() && !lbl_8035C7E0.unkF0) {
                fn_80145EA4();
                fn_801455AC();
                fn_80153058();
            }
        }
        if (lbl_8035C7E0.unkC4 && lbl_8035C7E0.unk44.empty()) {
            fn_80153408();
            lbl_8035C7E0.unkC4 = 0;
        }
    }
end:
    fn_801460B0();
}

void fn_801462F4()
{
    lbl_8035C7E0.unk4 = fn_8013A698("streams.res", 2, 1, 0);
    if (lbl_8035C7E0.unk4->fn_8013B720() != 2) {
        lbl_8035C7E0.unk4->fn_8013A50C();
        lbl_8035C7E0.unk4 = 0;
    } else {
        fn_801532A8();
        lbl_8035C7E0.unk104.fn_80191558_inline6();
    }
}

int fn_801463C0(const char* name)
{
    // NON-MATCHING: 21 of 74 instructions differ, starting before the call to fn_8016F43C.
    if (!lbl_8035C7E0.unk4) {
        return 0;
    }
    char* dir = lbl_8035C7E0.unk4->fn_8013B86C();
    if (!dir) {
        return 0;
    }
    Struct_80145348_Entry* e = (Struct_80145348_Entry*)fn_8016F43C((const Struct_8016F43C*)dir, name);
    if (!e || e->unk4 != 'musc' || lbl_8035C7E0.unk8.empty()) {
        return 0;
    }
    Struct_80145348* t = lbl_8035C7E0.unk8.fn_80182020_inline();
    t->unk8 = name;
    t->unk114 = 0;
    int* d = &e->unk8;
    t->unk10C = (Struct_80145348_Hdr*)((char*)d + *d);
    t->unk110 = 0;
    t->unk118 = lbl_8035C7E0.unk18;
    fn_801821CC(&lbl_8035C7E0.unk20, t);
    lbl_8035C7E0.unk1C++;
    return 1;
}

void fn_801464E8(float t)
{
    lbl_8035C7E0.unkD8 = t;
    lbl_8035C7E0.unk18 = 1;
    Class_8018BE6C_It it;
    for (it = lbl_8035C7E0.unk20.begin(); it != lbl_8035C7E0.unk20.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk118 = 1;
    }
    if (lbl_8035C7E0.unk28 && !lbl_8035C7E0.unk28->unk114) {
        lbl_8035C7E0.unk28->unk118 = 1;
    }
    for (it = lbl_8035C7E0.unk44.begin(); it != lbl_8035C7E0.unk44.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk118 = 1;
    }
}

void fn_801465C0(float t)
{
    lbl_8035C7E0.unk18 = 0;
    lbl_8035C7E0.unkE4 = t;
    if (lbl_8035C7E0.unkE0 != 0.0f) {
        lbl_8035C7E0.unkE8.unk0 = OSGetTime();
        lbl_8035C7E0.unkE0 = 0.0f;
    }
    Class_8018BE6C_It it;
    for (it = lbl_8035C7E0.unk20.begin(); it != lbl_8035C7E0.unk20.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk114 = 1;
    }
    if (lbl_8035C7E0.unk28) {
        lbl_8035C7E0.unk28->unk114 = 1;
    }
    for (it = lbl_8035C7E0.unk44.begin(); it != lbl_8035C7E0.unk44.end(); ++it) {
        static_cast<Struct_80145348&>(*it).unk114 = 1;
    }
}

std::string fn_801466D0()
{
    int pending = 0;
    Class_8018BE6C_It it;
    for (it = lbl_8035C7E0.unk20.begin(); it != lbl_8035C7E0.unk20.end(); ++it) {
        pending++;
    }
    int buffered = 0;
    for (it = lbl_8035C7E0.unk44.begin(); it != lbl_8035C7E0.unk44.end(); ++it) {
        buffered++;
    }
    std::string str;
    fn_80192208(str, "pending=%d, s.openFile%s0, fmtCompat=%s, buffered=%d\n", pending, lbl_8035C7E0.unk28 ? "!=" : "==",
                lbl_8035C7E0.unkB4 ? "true" : "false", buffered);
    fn_80192208(str, "s.fade=%.2f, s.readyToPlay=%s\n", lbl_8035C7E0.unkDC, lbl_8035C7E0.unk40 ? "true" : "false");
    fn_80192208(str, "bufsize=0x%08x, play=0x%08x, end=0x%08x, cleared=0x%08x", lbl_8035C7E0.unkC4, lbl_8035C7E0.unkCC, lbl_8035C7E0.unkD0,
                lbl_8035C7E0.unkD4);
    return str;
}

void Class_80146ED8::fn_8013B0B0(int n)
{
    if (n < 1) {
        lbl_8035C7E0.unk30 = 0;
        lbl_8035C7E0.unk3C = 0;
        lbl_8035C7E0.unk38 = 0;
    } else {
        int left = lbl_8035C7E0.unk30;
        int m = left;
        if (m > n) {
            m = n;
        }
        lbl_8035C7E0.unk30 = left - m;
        lbl_8035C7E0.unk2C += m;
        lbl_8035C7E0.unk3C = 0;
        lbl_8035C7E0.unk38 = m;
    }
    lbl_8035C7E0.unk34 = 0;
}

void fn_80146F48(Class_800F04A4* c)
{
    lbl_8035C7E0.unk0 = c;
}

void fn_80146F54(float left, float right)
{
    lbl_8035C7E0.unkF4 = left;
    lbl_8035C7E0.unkF8 = right;
}

int fn_80146F68()
{
    return lbl_8035C7E0.unk18;
}

void fn_80146F74()
{
    lbl_8035C7E0.unkF0 = 1;
}

void fn_80146F84()
{
    lbl_8035C7E0.unkF0 = 0;
}

int fn_80146F94()
{
    return lbl_8035C7E0.unkF0;
}

namespace streaming {
int queueLength()  // the name is from an assert in jackmain/dynmusic.cpp
{
    return lbl_8035C7E0.unk1C;
}
}

void Class_80146E8C::fn_801916B8()
{
    fn_80146154();
    unkC = unk8->unk0 + 1;
    fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
}

// This file's copy of the round-up (calls go to elem/mud/ResourceFile.cpp's fn_8013C274)
extern "C" int fn_80147010(int x, int align)
{
    return (x + align - 1) & -align;
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
