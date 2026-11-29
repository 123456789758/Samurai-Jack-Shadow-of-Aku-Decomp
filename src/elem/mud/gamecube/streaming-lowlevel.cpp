#line 2 "c:/ad/jack/src/elem/mud/gamecube/streaming-lowlevel.cpp"
// Low-level music streaming on the AX voices: one looping voice per channel playing a ring buffer
// in ARAM, with volume ramps. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"
#include "elem/unk_lock.h"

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
    unsigned short ratioHi;
    unsigned short ratioLo;
    unsigned short currentAddressFrac;
    unsigned short last_samples[4];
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
    char unk0[0x1C];
    unsigned long sync;
    char unk20[0x126];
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
void fn_8014C4F0(unsigned long aram, const void* src, unsigned long size, void (*cb)(void* arg), void* arg);
extern "C" unsigned long fn_8013C260(unsigned long x, unsigned long a);
extern "C" int fn_8013C274(int x, int align);  // rounds up
void fn_80191DC4(unsigned long pos, int size, const char* src, int left, int channels, int sampleSize);
void fn_80191DFC();
void fn_80191E0C();

// A volume ramp
class Class_80153230 {
public:
    Class_80153230(unsigned short v);
    void fn_80153248();
    void fn_8015325C(unsigned short v);
    int fn_8015326C();

    unsigned short unk0;  // target
    unsigned short unk2;  // current
    int unk4;             // steps left
};

Class_80153230::Class_80153230(unsigned short v)
{
    unk0 = v;
    unk2 = v;
    unk4 = 0;
}

void Class_80153230::fn_80153248()
{
    unk2 = 0;
    unk4 = 1;
}

void Class_80153230::fn_8015325C(unsigned short v)
{
    unk0 = v;
    unk4 = 3;
}

int Class_80153230::fn_8015326C()
{
    int n = unk4;
    if (n != 0) {
        unk4 = n - 1;
        int d = (int)(unk0 - unk2) / n;
        unk2 += d;
        return d;
    }
    return 0;
}

struct Struct_80378F94 {
    AXVPB* volatile unk0;  // cleared by the voice's drop callback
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
#line 109
    ELEM_ASSERT(s_nChannels <= MAX_CHANNELS);
    lbl_803C02B4 = format;
    s_nChannels = channels;
    lbl_803BF1F4 = rate;
    memcpy(lbl_80378F38, adpcm, sizeof(lbl_80378F38));
    switch (format) {
    case 0:
        lbl_803BF200 = 1;
        lbl_803BF1FC = rate;
        break;
    case 1:
        lbl_803BF200 = 2;
        lbl_803BF1FC = rate << 1;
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
            while (i-- > 0) {
                fn_8014C0B0(lbl_80378F94[i].unk4);
                lbl_80378F94[i].unk4 = 0;
            }
            return 0;
        }
    }
    fn_80152FB0();
    return 1;
}

// A value clamped to a range
static inline float fn_80152884_inline2(float v, float lo, float hi)
{
    float c;
    if (v > lo) {
        if (v < hi) {
            c = v;
        } else {
            c = hi;
        }
    } else {
        c = lo;
    }
    return c;
}

static inline unsigned short fn_80152884_inline(float db)
{
    float c = fn_80152884_inline2(powf(10.0f, db * 0.05f) * 32767.0f, 0.0f, 32767.0f);
    return (unsigned short)(int)floor(c + 0.5);
}

void fn_80152884(float left, float right)
{
    Struct_80151A6C_Lock lock;
    lbl_803C02A4.fn_8015325C(fn_80152884_inline(left));
    lbl_803C02AC.fn_8015325C(fn_80152884_inline(right));
}

void fn_801529A0()
{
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
    Struct_80151A6C_Lock lock;
    if (!lbl_80378F94[0].unk4) {
        return 0;
    }
    for (int i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
            return 3;
        }
    }
    if (lbl_80378F94[0].unk0->unk146 != 0) {
        return 2;
    }
    return 1;
}

// The play and write positions
int fn_80152C58(unsigned long* play, unsigned long* write)
{
    // The (volatile) voice pointer is read once more, unused, between the address reads and the
    // format test (perhaps a compiled-out debug print's argument).
    Struct_80151A6C_Lock lock;
    if (lbl_80378F94[0].unk0) {
        unsigned long loop = *(const unsigned long*)&lbl_80378F94[0].unk0->loopAddressHi;
        unsigned long n = *(const unsigned long*)&lbl_80378F94[0].unk0->currentAddressHi - loop;
        lbl_80378F94[0].unk0;  // read again, unused
        switch (lbl_80378F94[0].unk0->unk1A8) {
        case 0x19:  // PCM8
            break;
        case 10:
            n <<= 1;
            break;
        case 0:
            n >>= 1;
            break;
        }
        *play = n * s_nChannels;
        if (lbl_80378F94[0].unk0->unk146 != 0) {
            *write = fn_8013C260((n + (lbl_803BF1FC + 29) / 30) % lbl_803BF1F8, 0x20) * s_nChannels;
        } else {
            *write = n * s_nChannels;
        }
        return 1;
    }
    *play = 0;
    *write = 0;
    return 0;
}

static void fn_801532EC(void* p);

AXVPB* fn_80152D80(Struct_8014BEAC* b, int channel)
{
    AXVPB* v = AXAcquireVoice(31, fn_801532EC, 0);
    if (!v) {
        return 0;
    }
    unsigned short format;
    unsigned long loop;
    unsigned long cur;
    unsigned long end;
    switch (lbl_803C02B4) {
    case 0:
        format = 0x19;
        lbl_80378F38[channel].gain = 0x100;
        cur = b->unk14;
        end = cur + b->unk18 - 1;
        loop = cur;
        break;
    case 1:
        format = 10;
        lbl_80378F38[channel].gain = 0x800;
        cur = b->unk14 >> 1;
        end = ((b->unk14 + b->unk18) >> 1) - 1;
        loop = cur;
        break;
    case 2:
        format = 0;
        cur = (b->unk14 << 1) + 2;
        end = ((b->unk14 + b->unk18) << 1) - 1;
        loop = cur;
        break;
    default:
        format = 0;
        end = 0;
        loop = 0;
        cur = 0;
        break;
    }
    AXPBADDR addr;
    addr.loopFlag = 1;
    addr.format = format;
    addr.loopAddress = loop;
    addr.endAddress = end;
    addr.currentAddress = cur;
    AXSetVoiceAddr(v, &addr);
    AXPBSRC src;
    memset(&src, 0, sizeof(src));
    *(unsigned long*)&src.ratioHi = (int)(lbl_803BF1F4 << 8) / 125;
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
        mix.vL = 0x8000;
        mix.vR = 0x8000;
    } else {
        switch (channel) {
        case 0:
            mix.vL = 0x8000;
            break;
        case 1:
            mix.vR = 0x8000;
            break;
        }
    }
    AXSetVoiceMix(v, &mix);
    return v;
}

int fn_80152FB0()
{
    Struct_80151A6C_Lock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
            lbl_80378F94[i].unk0 = fn_80152D80(lbl_80378F94[i].unk4, i);
            if (!lbl_80378F94[i].unk0) {
                return 0;
            }
        }
    }
    return 1;
}

void fn_80153058()
{
    Struct_80151A6C_Lock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (!lbl_80378F94[i].unk0) {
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
        ve.currentVolume = lbl_803C02A4.unk2;
        ve.currentDelta = 0;
        AXSetVoiceVe(lbl_80378F94[0].unk0, &ve);
        ve.currentVolume = lbl_803C02AC.unk2;
        AXSetVoiceVe(lbl_80378F94[1].unk0, &ve);
    }
    for (int i = 0; i < s_nChannels; i++) {
        AXSetVoiceState(lbl_80378F94[i].unk0, 1);
    }
}

void fn_801532A8()
{
    for (int i = 0; i < MAX_CHANNELS; i++) {
        lbl_80378F94[i].unk0 = 0;
        lbl_80378F94[i].unk4 = 0;
    }
}

unsigned long fn_801532DC()
{
    return lbl_803BF1F8 * s_nChannels;
}

// A voice was dropped: forget it and stop the others
static void fn_801532EC(void* p)
{
    for (int i = 0; i < s_nChannels; i++) {
        if (p == lbl_80378F94[i].unk0) {
            lbl_80378F94[i].unk0 = 0;
        } else if (lbl_80378F94[i].unk0) {
            AXVPB* v = lbl_80378F94[i].unk0;
            AXSetVoiceState(v, 0);
            *(unsigned long*)&v->currentAddressHi = *(const unsigned long*)&v->loopAddressHi;
            v->sync |= 0x10000;
        }
    }
}

void fn_8015338C()
{
    Struct_80151A6C_Lock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (lbl_80378F94[i].unk0) {
            AXSetVoiceState(lbl_80378F94[i].unk0, 0);
        }
    }
}

void fn_80153408()
{
    Struct_80151A6C_Lock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (lbl_80378F94[i].unk0) {
            AXFreeVoice(lbl_80378F94[i].unk0);
            lbl_80378F94[i].unk0 = 0;
        }
        fn_8014C0B0(lbl_80378F94[i].unk4);
        lbl_80378F94[i].unk4 = 0;
    }
}

static void fn_80153648(void* arg);

// Uploads part of a channel's buffer
// C linkage: elem/bent/unk_80191CA8.cpp calls it
extern "C" void fn_8015349C(int channel, int offset, void* q, int n)
{
    unsigned char* p = (unsigned char*)q;
    DCStoreRange(p, n);
    fn_8014C4F0(lbl_80378F94[channel].unk4->unk14 + offset, p, n, fn_80153648, 0);
    if (offset == 0 && lbl_80378F94[channel].unk0) {
        AXPBADPCMLOOP loop;
        loop.loop_yn1 = 0;
        loop.loop_pred_scale = *p;
        loop.loop_yn2 = 0;
        AXSetVoiceAdpcmLoop(lbl_80378F94[channel].unk0, &loop);
    }
}

extern "C" int fn_80153668(int x, int a);

unsigned long fn_8015353C(void* a, void* b, unsigned long n)
{
    unsigned long m = fn_80153668(n, lbl_803BF200 * s_nChannels);
    fn_80191DC4((unsigned long)a, lbl_803BF1F8, (const char*)b, m, s_nChannels, lbl_803BF200);
    return m;
}

unsigned long fn_801535A0(void* a, unsigned long n)
{
    unsigned long m = fn_80153668(n, lbl_803BF200 * s_nChannels);
    fn_80191DC4((unsigned long)a, lbl_803BF1F8, 0, m, s_nChannels, lbl_803BF200);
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

static void fn_80153648(void* arg)
{
    fn_80191E0C();
}

// C linkage: elem/bent/gamecube/disk.cpp calls it
extern "C" int fn_80153668(int x, int a)
{
    return x & -a;
}
