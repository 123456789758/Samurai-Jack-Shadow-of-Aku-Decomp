#line 2 "c:/ad/jack/src/elem/mud/gamecube/unk_8014FA34.cpp"
// Bink movie playback: decodes frames straight into the frame buffers (doubled when there is room),
// with RAD's memory going through the game's allocator. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/unk_80119DF0.h"
#include "elem/bent/memdebug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);

struct Struct_Bink {
    unsigned long unk0;  // width
    unsigned long unk4;  // height
    unsigned long unk8;  // frames
    unsigned long unkC;  // the current frame
};

extern "C" {
int BinkDoFrame(Struct_Bink* bink);
void BinkNextFrame(Struct_Bink* bink);
int BinkWait(Struct_Bink* bink);
Struct_Bink* BinkOpen(const char* name, unsigned long flags);
void BinkClose(Struct_Bink* bink);
void BinkSetVolume(Struct_Bink* bink, unsigned long track, int volume);
int BinkCopyToBufferRect(Struct_Bink* bink, void* dest, int pitch, unsigned long height, unsigned long x,
                         unsigned long y, unsigned long sx, unsigned long sy, unsigned long sw, unsigned long sh,
                         unsigned long flags);
int BinkSetSoundSystem(void* open, void* param);
void RADSetMemory(void* (*alloc)(unsigned long size), void (*free)(void* p));
void DCStoreRange(void* p, unsigned long n);
void VISetNextFrameBuffer(void* fb);
void VIFlush();
void OSReport(const char* msg, ...);
int vsnprintf(char* buf, unsigned int size, const char* fmt, va_list args);
int BinkOpenNGCSound();  // takes the ARAM allocator pair passed to BinkSetSoundSystem
}

// The frame buffers
struct Struct_80169170 {
    void* unk0[2];
    int unk8;           // width
    int unkC;           // height
    int unk10;          // pitch
    unsigned long unk14;  // size
};

// An allocator
class Class_8014FD78 {
public:
    virtual void* fn_v01(unsigned long size);
    virtual void fn_v02(void* p);
};

struct Struct_8014FD78 {
    Class_8014FD78* unk0;
    void* unk4;  // the allocator's block
    void* unk8;
};

struct Struct_8014FBB8 {
    char unk0[0x8];
    float unk8;
    float unkC;
    Class_8014FD78* unk10;
};

struct Struct_8014FD1C {
    char unk0[0x14];
    void* unk14;
};

void fn_80169170(Struct_80169170* fb);
Struct_8014FD1C* fn_8014BEAC();
void fn_8014C40C(void* p);
int fn_801976B0();  // disk status
void fn_8004E8B8(char* buf, const char* fmt, ...);
void fn_8018BAD8(void* p);

static Struct_Bink* lbl_803BF1D0 = 0;
static Class_8014FD78* lbl_803BF1D4 = 0;
static int lbl_803C027C;  // the frame buffer being drawn to

static void* fn_8014FD78(unsigned long size);
static void fn_8014FE0C(void* p);
static void* fn_8014FD1C();
static void fn_8014FD50(void* p);

void fn_8014FA34(const float* scale)
{
    // NON-MATCHING: 38 of 98 instructions differ (ours has 1 more), starting before the call to
    // BinkDoFrame.
    if (!BinkDoFrame(lbl_803BF1D0)) {
        lbl_803C027C = lbl_803C027C == 0;
        Struct_80169170 fb;
        fn_80169170(&fb);
        unsigned long bw = lbl_803BF1D0->unk0;
        unsigned long bh = lbl_803BF1D0->unk4;
        unsigned long flags = 0;
        int w = bw;
        int h = bh;
        if (scale[0] >= 2.0f && scale[1] >= 2.0f) {
            flags = 0x40000000;
            w = (bw << 1);
            h = (bh << 1);
        }
        int dx = w - fb.unk8;
        int dy = h - fb.unkC;
        int x;
        int sw = fb.unk8;
        if (dx < 0) {
            x = -dx >> 1;
            dx = 0;
            sw = bw;
        } else {
            x = 0;
            dx >>= 1;
            if (flags) {
                sw >>= 1;
            }
        }
        int y;
        int sh = bh;
        if (dy < 0) {
            y = -dy >> 1;
            dy = 0;
        } else {
            y = 0;
            dy >>= 1;
            sh = fb.unkC;
            if (flags) {
                sh = fb.unkC >> 1;
            }
        }
        BinkCopyToBufferRect(lbl_803BF1D0, fb.unk0[lbl_803C027C], fb.unk10, fb.unkC, x, y, dx, dy, sw, sh,
                             flags | 0x8000000D);
        DCStoreRange(fb.unk0[lbl_803C027C], fb.unk14);
        VISetNextFrameBuffer(fb.unk0[lbl_803C027C]);
        VIFlush();
    }
    if (lbl_803BF1D0->unkC < lbl_803BF1D0->unk8) {
        BinkNextFrame(lbl_803BF1D0);
    }
}

struct Struct_8014FBB8_Sound {
    void* (*unk0)();
    void (*unk4)(void* p);
};

static const Struct_8014FBB8_Sound lbl_8023D1EC = {fn_8014FD1C, fn_8014FD50};

// Opens <name>.bik
int fn_8014FBB8(const Struct_8014FBB8* ctx, const char* name)
{
    // NON-MATCHING: an if/else is laid out the other way round; 24 of 66 instructions differ,
    // starting before the call to BinkSetSoundSystem.
    lbl_803BF1D4 = ctx->unk10;
    RADSetMemory(fn_8014FD78, fn_8014FE0C);
    Struct_8014FBB8_Sound s = lbl_8023D1EC;
    BinkSetSoundSystem((void*)BinkOpenNGCSound, &s);
    Struct_80119DF0_Name path;
    fn_8004E8B8(path.unk0, "%s.bik", name);
    for (unsigned long i = 0; i < strlen(path.unk0); i++) {
        if (path.unk0[i] == '\\') {
            path.unk0[i] = '/';
        }
    }
    const char* msg;
    if (fn_801976B0() == 0) {
        lbl_803BF1D0 = BinkOpen(path.unk0, 0);
        if (lbl_803BF1D0) {
            return 1;
        }
        msg = "no bink handle\n";
        lbl_803BF1D0 = 0;
    } else {
        msg = "disk status bad.\n";
    }
    OSReport(msg);
    return 0;
}

static void* fn_8014FD1C()
{
    Struct_8014FD1C* p = fn_8014BEAC();
    void* r = 0;
    if (p) {
        r = p->unk14;
    }
    return r;
}

static void fn_8014FD50(void* p)
{
    if (p) {
        fn_8014C40C(p);
    }
}

static void* fn_8014FD78(unsigned long size)
{
    void* b = 0;
    if (lbl_803BF1D4) {
        b = lbl_803BF1D4->fn_v01(size + 0x20);
    }
    Struct_8014FD78* p;
    if (b) {
        p = (Struct_8014FD78*)((Struct_8014FD78*)b)->unk8;
    } else {
        p = (Struct_8014FD78*)fn_8018BA84(0x20, size + 0x20, "c:/ad/jack/src/elem/bent/memdebug.h", 78);
    }
    p->unk4 = b;
    p->unk0 = lbl_803BF1D4;
    return (char*)p + 0x20;
}

static void fn_8014FE0C(void* q)
{
    Struct_8014FD78* p = (Struct_8014FD78*)((char*)q - 0x20);
    if (p->unk4) {
        p->unk0->fn_v02(p->unk4);
    } else {
        fn_8018BAD8(p);
    }
}

float fn_8014FE60(const Struct_8014FBB8* ctx)
{
    if (!lbl_803BF1D0) {
        return 1.0f;
    }
    return lbl_803BF1D0->unk0;
}

float fn_8014FEA8(const Struct_8014FBB8* ctx)
{
    if (!lbl_803BF1D0) {
        return 1.0f;
    }
    return lbl_803BF1D0->unk4;
}

// Formats into a 0x104-byte path (unused here)
static void fn_8014FEF0(char* buf, const char* fmt, ...)
{
    // NON-MATCHING: it follows the static initializer in the original
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    buf[0x103] = 0;
}

void fn_8014FFA4(const Struct_8014FBB8* ctx)  // ctx is unused
{
    BinkClose(lbl_803BF1D0);
    lbl_803BF1D0 = 0;
}

bool fn_8014FFD0(const Struct_8014FBB8* ctx)  // ctx is unused
{
    if (!lbl_803BF1D0) {
        return false;
    }
    return lbl_803BF1D0->unkC < lbl_803BF1D0->unk8;
}

void fn_8014FFFC(const Struct_8014FBB8* ctx)
{
    if (lbl_803BF1D0) {
        if (!BinkWait(lbl_803BF1D0)) {
            float scale[2];
            scale[0] = ctx->unk8;
            scale[1] = ctx->unkC;
            fn_8014FA34(scale);
        }
        if (lbl_803BF1D0->unkC >= lbl_803BF1D0->unk8) {
            BinkClose(lbl_803BF1D0);
            lbl_803BF1D0 = 0;
        }
    }
}

void fn_8015007C(int a, int volume)
{
    BinkSetVolume(lbl_803BF1D0, 0, volume);
}
