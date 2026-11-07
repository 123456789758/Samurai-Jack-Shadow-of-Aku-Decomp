#line 2 "c:/ad/jack/src/elem/mud/gamecube/streaming-lowlevel.cpp"
// Low-level music streaming on the AX voices: one looping voice per channel playing a ring buffer
// in ARAM, with volume ramps. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('musc', 2, 8);
ELEM_RESTYPE('mdat', 2, 0x1000);

// The parts of the AX structures used here (dolphin/ax.h is MWCC-only)
struct AXPBMIX {
    unsigned short vL;
    unsigned short vDeltaL;
    unsigned short vR;
    unsigned short vDeltaR;
    unsigned short rest[14];
};

struct AXPBVE {
    unsigned short currentVolume;
    short currentDelta;
};

struct AXPBADDR {
    unsigned short loopFlag;
    unsigned short format;
    unsigned long loopAddress;
    unsigned long endAddress;
    unsigned long currentAddress;
};

struct AXPBSRC {
    unsigned long ratio;
    unsigned short rest[5];
};

struct AXPBADPCM {
    unsigned short a[8][2];
    unsigned short gain;
    unsigned short pred_scale;
    unsigned short yn1;
    unsigned short yn2;
    unsigned short rest[3];
};

struct AXPBADPCMLOOP {
    unsigned short loop_pred_scale;
    unsigned short loop_yn1;
    unsigned short loop_yn2;
};

struct AXVPB {
    char unk0[0x24];
    unsigned long sync;
    char unk28[0x11E];
    unsigned short unk146;  // state
    char unk148[0x60];
    unsigned short unk1A8;  // format
    unsigned short loopAddressHi;
    unsigned short loopAddressLo;
    unsigned short unk1AE;
    unsigned short unk1B0;
    unsigned short currentAddressHi;
    unsigned short currentAddressLo;
};

extern "C" {
AXVPB* AXAcquireVoice(unsigned long priority, void (*callback)(void* p), unsigned long user);
void AXFreeVoice(AXVPB* p);
void AXSetVoiceAddr(AXVPB* p, AXPBADDR* addr);
void AXSetVoiceSrc(AXVPB* p, AXPBSRC* src);
void AXSetVoiceAdpcm(AXVPB* p, AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* p, AXPBADPCMLOOP* loop);
void AXSetVoiceType(AXVPB* p, unsigned short type);
void AXSetVoiceVe(AXVPB* p, AXPBVE* ve);
void AXSetVoiceMix(AXVPB* p, AXPBMIX* mix);
void AXSetVoiceState(AXVPB* p, unsigned short state);
int OSDisableInterrupts();
int OSRestoreInterrupts(int level);
void DCStoreRange(void* p, unsigned long n);
}

// An ARAM block
struct Struct_8014BEAC {
    char unk0[0x14];
    unsigned long unk14;  // address
    unsigned long unk18;  // size
};

Struct_8014BEAC* fn_8014BEAC(unsigned long size);
void fn_8014C0B0(Struct_8014BEAC* b);
void fn_8014C4F0(unsigned long aram, void* p, unsigned long n, void (*callback)(), int a);
unsigned long fn_8013C260(unsigned long x, unsigned long a);
unsigned long fn_8013C274(unsigned long x, unsigned long a);
void fn_80191DC4(void* a, unsigned long size, void* b, unsigned long n, int channels, int unit);
void fn_80191DFC();
void fn_80191E0C();

// A volume ramp
class Class_80153230 {
public:
    Class_80153230(unsigned short v)
    {
        unk2 = v;
        unk4 = 0;
        unk0 = v;
    }
    void fn_80153248()
    {
        unk2 = 0;
        unk4 = 1;
    }
    void fn_8015325C(unsigned short v)
    {
        unk0 = v;
        unk4 = 3;
    }
    int fn_8015326C()
    {
        int n = unk4;
        if (n == 0) {
            return 0;
        }
        unk4 = n - 1;
        int d = (int)(unk0 - unk2) / n;
        unk2 += d;
        return d;
    }

    unsigned short unk0;  // target
    unsigned short unk2;  // current
    int unk4;             // steps left
};

struct Struct_80378F94 {
    AXVPB* unk0;
    Struct_8014BEAC* unk4;
};

#define MAX_CHANNELS 2

static int s_nChannels = 0;  // lbl_803BF1F0 (the name is in an assert)
static unsigned long lbl_803BF1F4 = 0;  // sample rate
static unsigned long lbl_803BF1F8 = 0;  // buffer size
static int lbl_803BF1FC = 0;
static int lbl_803BF200 = 0;
static Class_80153230 lbl_803C02A4(0x8000);
static Class_80153230 lbl_803C02AC(0x8000);
static int lbl_803C02B4;  // format: 0 PCM8, 1 PCM16, 2 ADPCM
static AXPBADPCM lbl_80378F38[2];
static Struct_80378F94 lbl_80378F94[2];

int fn_80152FB0();

int fn_80152644(int format, int channels, unsigned long rate, const AXPBADPCM* adpcm)
{
    // NON-MATCHING: first draft
#line 109
    ELEM_ASSERT(s_nChannels <= MAX_CHANNELS);
    s_nChannels = channels;
    lbl_803BF1F4 = rate;
    lbl_803C02B4 = format;
    lbl_80378F38[0] = adpcm[0];
    lbl_80378F38[1] = adpcm[1];
    switch (format) {
    case 0:
        lbl_803BF200 = 1;
        lbl_803BF1FC = rate;
        break;
    case 1:
        lbl_803BF1FC = rate << 1;
        lbl_803BF200 = 2;
        break;
    case 2:
        lbl_803BF200 = 8;
        lbl_803BF1FC = (int)(rate << 3) / 14;
        break;
    default:
        fn_801969F4("Unsupported music format");
    }
    int size = lbl_803BF1FC * 2;
    if (size < 0x8000 / channels) {
        size = 0x8000 / channels;
    }
    lbl_803BF1F8 = fn_8013C274(size, 0x20);
    for (int i = 0; i < channels; i++) {
        lbl_80378F94[i].unk4 = fn_8014BEAC(lbl_803BF1F8);
        if (!lbl_80378F94[i].unk4) {
            for (int j = i - 1; j >= 0; j--) {
                fn_8014C0B0(lbl_80378F94[j].unk4);
                lbl_80378F94[j].unk4 = 0;
            }
            return 0;
        }
    }
    fn_80152FB0();
    return 1;
}

static inline unsigned short fn_80152884_inline(float db)
{
    float v = powf(10.0f, db * 0.05f) * 32767.0f;
    float c = v > 0.0f ? (v < 32767.0f ? v : 32767.0f) : 0.0f;
    return (unsigned short)(int)floor(c + 0.5);
}

void fn_80152884(float left, float right)
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    lbl_803C02A4.fn_8015325C(fn_80152884_inline(left));
    lbl_803C02AC.fn_8015325C(fn_80152884_inline(right));
    OSRestoreInterrupts(level);
}

void fn_801529A0()
{
    // NON-MATCHING: first draft
    if (s_nChannels == 1) {
        if (lbl_80378F94[0].unk0) {
            AXPBMIX mix;
            memset(&mix, 0, sizeof(mix));
            mix.vL = lbl_803C02A4.unk2;
            mix.vDeltaL = lbl_803C02A4.fn_8015326C() / 160;
            mix.vR = lbl_803C02AC.unk2;
            mix.vDeltaR = lbl_803C02AC.fn_8015326C() / 160;
            AXSetVoiceMix(lbl_80378F94[0].unk0, &mix);
        }
    } else {
        AXPBVE ve;
        if (lbl_80378F94[0].unk0) {
            ve.currentVolume = lbl_803C02A4.unk2;
            ve.currentDelta = lbl_803C02A4.fn_8015326C() / 160;
            AXSetVoiceVe(lbl_80378F94[0].unk0, &ve);
        }
        if (lbl_80378F94[1].unk0) {
            ve.currentVolume = lbl_803C02AC.unk2;
            ve.currentDelta = lbl_803C02AC.fn_8015326C() / 160;
            AXSetVoiceVe(lbl_80378F94[1].unk0, &ve);
        }
    }
}

// 0 not set up, 1 stopped, 2 playing, 3 a voice is missing
int fn_80152BAC()
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    if (!lbl_80378F94[0].unk4) {
        OSRestoreInterrupts(level);
        return 0;
    }
    for (int i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
            OSRestoreInterrupts(level);
            return 3;
        }
    }
    if (lbl_80378F94[0].unk0->unk146 == 0) {
        OSRestoreInterrupts(level);
        return 1;
    }
    OSRestoreInterrupts(level);
    return 2;
}

// The play and write positions
int fn_80152C58(unsigned long* play, unsigned long* write)
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    AXVPB* v = lbl_80378F94[0].unk0;
    if (!v) {
        *play = 0;
        *write = 0;
        OSRestoreInterrupts(level);
        return 0;
    }
    unsigned short format = v->unk1A8;
    unsigned long n = *(unsigned long*)&v->currentAddressHi - *(unsigned long*)&v->loopAddressHi;
    if (format == 10) {
        n *= 2;
    } else if (format == 0) {
        n >>= 1;
    }
    *play = n * s_nChannels;
    if (v->unk146 == 0) {
        *write = n * s_nChannels;
    } else {
        n += (lbl_803BF1FC + 29) / 30;
        *write = fn_8013C260(n % lbl_803BF1F8, 0x20) * s_nChannels;
    }
    OSRestoreInterrupts(level);
    return 1;
}

static void fn_801532EC(void* p);

AXVPB* fn_80152D80(Struct_8014BEAC* b, int channel)
{
    // NON-MATCHING: first draft
    AXVPB* v = AXAcquireVoice(31, fn_801532EC, 0);
    if (!v) {
        return 0;
    }
    AXPBADDR addr;
    switch (lbl_803C02B4) {
    case 1:
        addr.format = 10;
        lbl_80378F38[channel].gain = 0x800;
        addr.loopAddress = b->unk14 >> 1;
        addr.endAddress = ((b->unk14 + b->unk18) >> 1) - 1;
        break;
    case 0:
        addr.format = 0x19;
        lbl_80378F38[channel].gain = 0x100;
        addr.loopAddress = b->unk14;
        addr.endAddress = addr.loopAddress + b->unk18 - 1;
        break;
    case 2:
        addr.format = 0;
        addr.loopAddress = b->unk14 * 2 + 2;
        addr.endAddress = (b->unk14 + b->unk18) * 2 - 1;
        break;
    default:
        addr.format = 0;
        addr.endAddress = 0;
        addr.loopAddress = 0;
        break;
    }
    addr.loopFlag = 1;
    addr.currentAddress = addr.loopAddress;
    AXSetVoiceAddr(v, &addr);
    AXPBSRC src;
    memset(&src, 0, sizeof(src));
    src.ratio = (int)(lbl_803BF1F4 << 8) / 125;
    AXSetVoiceSrc(v, &src);
    AXSetVoiceAdpcm(v, &lbl_80378F38[channel]);
    AXSetVoiceType(v, 1);
    AXPBVE ve;
    ve.currentVolume = 0x8000;
    ve.currentDelta = 0;
    AXSetVoiceVe(v, &ve);
    AXPBMIX mix;
    memset(&mix, 0, sizeof(mix));
    if (s_nChannels == 1) {
        mix.vR = 0x8000;
        mix.vL = 0x8000;
    } else if (channel == 0) {
        mix.vL = 0x8000;
    } else if (channel == 1) {
        mix.vR = 0x8000;
    }
    AXSetVoiceMix(v, &mix);
    return v;
}

int fn_80152FB0()
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    for (int i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
            lbl_80378F94[i].unk0 = fn_80152D80(lbl_80378F94[i].unk4, i);
            if (!lbl_80378F94[i].unk0) {
                OSRestoreInterrupts(level);
                return 0;
            }
        }
    }
    OSRestoreInterrupts(level);
    return 1;
}

void fn_80153058()
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    int i;
    for (i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
            OSRestoreInterrupts(level);
            return;
        }
    }
    lbl_803C02A4.fn_80153248();
    lbl_803C02AC.fn_80153248();
    if (s_nChannels == 1) {
        AXPBMIX mix;
        memset(&mix, 0, sizeof(mix));
        mix.vL = lbl_803C02A4.unk2;
        mix.vR = lbl_803C02AC.unk2;
        AXSetVoiceMix(lbl_80378F94[0].unk0, &mix);
    } else {
        AXPBVE ve;
        ve.currentVolume = 0;
        ve.currentDelta = 0;
        AXSetVoiceVe(lbl_80378F94[0].unk0, &ve);
        ve.currentVolume = lbl_803C02AC.unk2;
        AXSetVoiceVe(lbl_80378F94[1].unk0, &ve);
    }
    for (i = 0; i < s_nChannels; i++) {
        AXSetVoiceState(lbl_80378F94[i].unk0, 1);
    }
    OSRestoreInterrupts(level);
}

void fn_801532A8()
{
    for (Struct_80378F94* p = lbl_80378F94; p < lbl_80378F94 + 2; p++) {
        p->unk0 = 0;
        p->unk4 = 0;
    }
}

unsigned long fn_801532DC()
{
    return lbl_803BF1F8 * s_nChannels;
}

// A voice was dropped: forget it and stop the others
static void fn_801532EC(void* p)
{
    // NON-MATCHING: first draft
    for (int i = 0; i < s_nChannels; i++) {
        if (p == lbl_80378F94[i].unk0) {
            lbl_80378F94[i].unk0 = 0;
        } else if (lbl_80378F94[i].unk0) {
            AXVPB* v = lbl_80378F94[i].unk0;
            AXSetVoiceState(v, 0);
            unsigned short hi = v->loopAddressHi;
            unsigned short lo = v->loopAddressLo;
            v->sync |= 0x10000;
            v->currentAddressHi = hi;
            v->currentAddressLo = lo;
        }
    }
}

void fn_8015338C()
{
    int level = OSDisableInterrupts();
    for (int i = 0; i < s_nChannels; i++) {
        if (lbl_80378F94[i].unk0) {
            AXSetVoiceState(lbl_80378F94[i].unk0, 0);
        }
    }
    OSRestoreInterrupts(level);
}

void fn_80153408()
{
    // NON-MATCHING: first draft
    int level = OSDisableInterrupts();
    for (int i = 0; i < s_nChannels; i++) {
        if (lbl_80378F94[i].unk0) {
            AXFreeVoice(lbl_80378F94[i].unk0);
            lbl_80378F94[i].unk0 = 0;
        }
        fn_8014C0B0(lbl_80378F94[i].unk4);
        lbl_80378F94[i].unk4 = 0;
    }
    OSRestoreInterrupts(level);
}

static void fn_80153648();

// Uploads part of a channel's buffer
// C linkage: elem/bent/unk_80191CA8.cpp calls it
extern "C" void fn_8015349C(int channel, int offset, void* q, int n)
{
    unsigned char* p = (unsigned char*)q;
    // NON-MATCHING: first draft
    DCStoreRange(p, n);
    fn_8014C4F0(lbl_80378F94[channel].unk4->unk14 + offset, p, n, fn_80153648, 0);
    if (offset == 0 && lbl_80378F94[channel].unk0) {
        AXPBADPCMLOOP loop;
        loop.loop_yn2 = 0;
        loop.loop_pred_scale = *p;
        loop.loop_yn1 = 0;
        AXSetVoiceAdpcmLoop(lbl_80378F94[channel].unk0, &loop);
    }
}

extern "C" int fn_80153668(int x, int a);

unsigned long fn_8015353C(void* a, void* b, unsigned long n)
{
    unsigned long m = fn_80153668(n, lbl_803BF200 * s_nChannels);
    fn_80191DC4(a, lbl_803BF1F8, b, m, s_nChannels, lbl_803BF200);
    return m;
}

unsigned long fn_801535A0(void* a, unsigned long n)
{
    unsigned long m = fn_80153668(n, lbl_803BF200 * s_nChannels);
    fn_80191DC4(a, lbl_803BF1F8, 0, m, s_nChannels, lbl_803BF200);
    return m;
}

void fn_80153600()
{
    fn_80191DFC();
}

unsigned long fn_80153620(int x, int a)
{
    return (x + a - 1) & -a;
}

unsigned long fn_80153634(unsigned long x, int a)
{
    return (x + a - 1) & -a;
}

static void fn_80153648()
{
    fn_80191E0C();
}

// C linkage: elem/bent/gamecube/disk.cpp calls it
extern "C" int fn_80153668(int x, int a)
{
    return x & -a;
}
