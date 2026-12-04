#line 2 "c:/ad/jack/src/elem/mud/gamecube/streaming-lowlevel.cpp"
// Low-level music streaming on the AX voices: one looping voice per channel playing a ring buffer
// in ARAM, with volume ramps.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include "elem/bent/debug.h"
#include "elem/twig/restype.h"
#include "elem/unk_lock.h"

ELEM_RESTYPE(FOURCC('m', 'u', 's', 'c'), 2, 8);
ELEM_RESTYPE(FOURCC('m', 'd', 'a', 't'), 2, 0x1000);

// The parts of the AX structures used here (dolphin/ax.h is MWCC-only)
struct AXPBMIX {
    /* 0x00 */ unsigned short vL;
    /* 0x02 */ unsigned short vDeltaL;
    /* 0x04 */ unsigned short vR;
    /* 0x06 */ unsigned short vDeltaR;
    /* 0x08 */ unsigned short rest[14];
};

struct AXPBVE {
    /* 0x00 */ unsigned short currentVolume;
    /* 0x02 */ short currentDelta;
};

struct AXPBADDR {
    /* 0x00 */ unsigned short loopFlag;
    /* 0x02 */ unsigned short format;
    /* 0x04 */ unsigned long loopAddress;
    /* 0x08 */ unsigned long endAddress;
    /* 0x0C */ unsigned long currentAddress;
};

struct AXPBSRC {
    /* 0x00 */ unsigned short ratioHi;
    /* 0x02 */ unsigned short ratioLo;
    /* 0x04 */ unsigned short currentAddressFrac;
    /* 0x06 */ unsigned short last_samples[4];
};

struct AXPBADPCM {
    /* 0x00 */ unsigned short a[8][2];
    /* 0x20 */ unsigned short gain;
    /* 0x22 */ unsigned short pred_scale;
    /* 0x24 */ unsigned short yn1;
    /* 0x26 */ unsigned short yn2;
    /* 0x28 */ unsigned short rest[3];
};

struct AXPBADPCMLOOP {
    /* 0x00 */ unsigned short loop_pred_scale;
    /* 0x02 */ unsigned short loop_yn1;
    /* 0x04 */ unsigned short loop_yn2;
};

struct AXVPB {
    /* 0x000 */ char unk0[0x1C];
    /* 0x01C */ unsigned long sync;
    /* 0x020 */ char unk20[0x126];
    /* 0x146 */ unsigned short unk146;  // state
    /* 0x148 */ char unk148[0x60];
    /* 0x1A8 */ unsigned short unk1A8;  // format
    /* 0x1AA */ unsigned short loopAddressHi;
    /* 0x1AC */ unsigned short loopAddressLo;
    /* 0x1AE */ unsigned short unk1AE;
    /* 0x1B0 */ unsigned short unk1B0;
    /* 0x1B2 */ unsigned short currentAddressHi;
    /* 0x1B4 */ unsigned short currentAddressLo;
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
struct AramBlock {
    /* 0x00 */ char unk0[0x14];
    /* 0x14 */ unsigned long mAddress;
    /* 0x18 */ unsigned long mSize;
};

AramBlock* allocAram(unsigned long size);
void freeAramBlock(AramBlock* b);
void copyToAram(unsigned long aram, const void* src, unsigned long size, void (*cb)(void* arg), void* arg);
extern "C" unsigned long roundUpUnsigned(unsigned long x, unsigned long a);
extern "C" int roundUp(int x, int align);
void startUpload(unsigned long pos, int size, const char* src, int left, int channels, int sampleSize);
void isUploadDone();
void continueUpload();

// A volume ramp: steps towards its target over a few updates
class VolumeRamp {
public:
    VolumeRamp(unsigned short volume);
    void startFromSilence();
    void rampTo(unsigned short volume);
    int step();  // the change

    /* 0x00 */ unsigned short mTarget;
    /* 0x02 */ unsigned short mCurrent;
    /* 0x04 */ int mSteps;  // left
};

// 0x80153230
VolumeRamp::VolumeRamp(unsigned short volume)
{
    mTarget = volume;
    mCurrent = volume;
    mSteps = 0;
}

// 0x80153248
void VolumeRamp::startFromSilence()
{
    mCurrent = 0;
    mSteps = 1;
}

// 0x8015325C
void VolumeRamp::rampTo(unsigned short volume)
{
    mTarget = volume;
    mSteps = 3;
}

// 0x8015326C
int VolumeRamp::step()
{
    int steps = mSteps;
    if (steps != 0) {
        mSteps = steps - 1;
        int delta = (int)(mTarget - mCurrent) / steps;
        mCurrent += delta;
        return delta;
    }
    return 0;
}

struct StreamChannel {
    /* 0x00 */ AXVPB* volatile mVoice;  // cleared by the voice's drop callback
    /* 0x04 */ AramBlock* mBlock;  // its ring buffer
};

#define MAX_CHANNELS 2  // real (assert)

static int s_nChannels = 0;  // real (assert)
static unsigned long s_sampleRate = 0;
static unsigned long s_bufferSize = 0;  // per channel
static int s_bytesPerSecond = 0;
static int s_blockAlign = 0;  // the bytes of the smallest unit: 1, 2 or 8 (an ADPCM frame)
static VolumeRamp s_leftVolume(0x8000);
static VolumeRamp s_rightVolume(0x8000);
static int s_format;  // 0 PCM8, 1 PCM16, 2 ADPCM
static AXPBADPCM s_adpcm[2];
static StreamChannel s_channels[2];

int acquireStreamVoices();

// 0x80152644
// Sets the format up and gets each channel's ring buffer (two seconds, at least 32 KB in all)
int openMusicStream(int format, int channels, unsigned long rate, const AXPBADPCM* adpcm)
{
    ELEM_ASSERT(109, s_nChannels <= MAX_CHANNELS);
    s_format = format;
    s_nChannels = channels;
    s_sampleRate = rate;
    memcpy(s_adpcm, adpcm, sizeof(s_adpcm));
    switch (format) {
    case 0:
        s_blockAlign = 1;
        s_bytesPerSecond = rate;
        break;
    case 1:
        s_blockAlign = 2;
        s_bytesPerSecond = rate << 1;
        break;
    case 2:
        s_blockAlign = 8;
        s_bytesPerSecond = (int)(rate << 3) / 14;
        break;
    default:
        fatalError("Unsupported music format");
    }
    int size = s_bytesPerSecond * 2;
    if (size < 0x8000 / channels) {
        size = 0x8000 / channels;
    }
    s_bufferSize = roundUp(size, 0x20);
    for (int i = 0; i < channels; i++) {
        s_channels[i].mBlock = allocAram(s_bufferSize);
        if (!s_channels[i].mBlock) {
            while (i-- > 0) {
                freeAramBlock(s_channels[i].mBlock);
                s_channels[i].mBlock = 0;
            }
            return 0;
        }
    }
    acquireStreamVoices();
    return 1;
}

static inline float clampBetween(float value, float low, float high)
{
    float result;
    if (value > low) {
        if (value < high) {
            result = value;
        } else {
            result = high;
        }
    } else {
        result = low;
    }
    return result;
}

static inline unsigned short dbToVolume(float decibels)
{
    float volume = clampBetween(powf(10.0f, decibels * 0.05f) * 32767.0f, 0.0f, 32767.0f);
    return (unsigned short)(int)floor(volume + 0.5);
}

// 0x80152884
// In decibels
void setMusicVolume(float left, float right)
{
    InterruptLock lock;
    s_leftVolume.rampTo(dbToVolume(left));
    s_rightVolume.rampTo(dbToVolume(right));
}

// 0x801529A0
// Steps the volume ramps into the voices (a mono stream pans one voice)
void updateMusicVolume()
{
    if (s_nChannels == 1) {
        if (s_channels[0].mVoice) {
            AXPBMIX mix;
            memset(&mix, 0, sizeof(mix));
            mix.vL = s_leftVolume.mCurrent;
            mix.vDeltaL = s_leftVolume.step() / 160;
            mix.vR = s_rightVolume.mCurrent;
            mix.vDeltaR = s_rightVolume.step() / 160;
            AXSetVoiceMix(s_channels[0].mVoice, &mix);
        }
    } else {
        AXPBVE volume;
        if (s_channels[0].mVoice) {
            volume.currentVolume = s_leftVolume.mCurrent;
            volume.currentDelta = s_leftVolume.step() / 160;
            AXSetVoiceVe(s_channels[0].mVoice, &volume);
        }
        if (s_channels[1].mVoice) {
            volume.currentVolume = s_rightVolume.mCurrent;
            volume.currentDelta = s_rightVolume.step() / 160;
            AXSetVoiceVe(s_channels[1].mVoice, &volume);
        }
    }
}

// 0x80152BAC
// 0 not set up, 1 stopped, 2 playing, 3 a voice is missing
int getMusicState()
{
    InterruptLock lock;
    if (!s_channels[0].mBlock) {
        return 0;
    }
    for (int i = 0; i < s_nChannels; i++) {
        if (!s_channels[i].mVoice) {
            return 3;
        }
    }
    if (s_channels[0].mVoice->unk146 != 0) {
        return 2;
    }
    return 1;
}

// 0x80152C58
// The play position and how far ahead it is safe to write
int getMusicPositions(unsigned long* play, unsigned long* write)
{
    // The (volatile) voice pointer is read once more, unused, between the address reads and the
    // format test (perhaps a compiled-out debug print's argument).
    InterruptLock lock;
    if (s_channels[0].mVoice) {
        unsigned long loop = *(const unsigned long*)&s_channels[0].mVoice->loopAddressHi;
        unsigned long offset = *(const unsigned long*)&s_channels[0].mVoice->currentAddressHi - loop;
        s_channels[0].mVoice;  // read again, unused
        switch (s_channels[0].mVoice->unk1A8) {
        case 0x19:  // PCM8
            break;
        case 10:
            offset <<= 1;
            break;
        case 0:
            offset >>= 1;
            break;
        }
        *play = offset * s_nChannels;
        if (s_channels[0].mVoice->unk146 != 0) {
            *write = roundUpUnsigned((offset + (s_bytesPerSecond + 29) / 30) % s_bufferSize, 0x20) * s_nChannels;
        } else {
            *write = offset * s_nChannels;
        }
        return 1;
    }
    *play = 0;
    *write = 0;
    return 0;
}

static void onVoiceDropped(void* p);

// 0x80152D80
// A looping voice on the channel's ring buffer
AXVPB* acquireStreamVoice(AramBlock* block, int channel)
{
    AXVPB* voice = AXAcquireVoice(31, onVoiceDropped, 0);
    if (!voice) {
        return 0;
    }
    unsigned short format;
    unsigned long loop;
    unsigned long cur;
    unsigned long end;
    switch (s_format) {
    case 0:
        format = 0x19;
        s_adpcm[channel].gain = 0x100;
        cur = block->mAddress;
        end = cur + block->mSize - 1;
        loop = cur;
        break;
    case 1:
        format = 10;
        s_adpcm[channel].gain = 0x800;
        cur = block->mAddress >> 1;
        end = ((block->mAddress + block->mSize) >> 1) - 1;
        loop = cur;
        break;
    case 2:
        format = 0;
        cur = (block->mAddress << 1) + 2;
        end = ((block->mAddress + block->mSize) << 1) - 1;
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
    AXSetVoiceAddr(voice, &addr);
    AXPBSRC src;
    memset(&src, 0, sizeof(src));
    *(unsigned long*)&src.ratioHi = (int)(s_sampleRate << 8) / 125;
    AXSetVoiceSrc(voice, &src);
    AXSetVoiceAdpcm(voice, &s_adpcm[channel]);
    AXSetVoiceType(voice, 1);
    AXPBVE volume;
    volume.currentVolume = 0x8000;
    volume.currentDelta = 0;
    AXSetVoiceVe(voice, &volume);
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
    AXSetVoiceMix(voice, &mix);
    return voice;
}

// 0x80152FB0
int acquireStreamVoices()
{
    InterruptLock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (!s_channels[i].mVoice) {
            s_channels[i].mVoice = acquireStreamVoice(s_channels[i].mBlock, i);
            if (!s_channels[i].mVoice) {
                return 0;
            }
        }
    }
    return 1;
}

// 0x80153058
void startMusicVoices()
{
    InterruptLock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (!s_channels[i].mVoice) {
            return;
        }
    }
    s_leftVolume.startFromSilence();
    s_rightVolume.startFromSilence();
    if (s_nChannels == 1) {
        AXPBMIX mix;
        memset(&mix, 0, sizeof(mix));
        mix.vL = s_leftVolume.mCurrent;
        mix.vR = s_rightVolume.mCurrent;
        AXSetVoiceMix(s_channels[0].mVoice, &mix);
    } else {
        AXPBVE volume;
        volume.currentVolume = s_leftVolume.mCurrent;
        volume.currentDelta = 0;
        AXSetVoiceVe(s_channels[0].mVoice, &volume);
        volume.currentVolume = s_rightVolume.mCurrent;
        AXSetVoiceVe(s_channels[1].mVoice, &volume);
    }
    for (int i = 0; i < s_nChannels; i++) {
        AXSetVoiceState(s_channels[i].mVoice, 1);
    }
}

// 0x801532A8
void resetStreamChannels()
{
    for (int i = 0; i < MAX_CHANNELS; i++) {
        s_channels[i].mVoice = 0;
        s_channels[i].mBlock = 0;
    }
}

// 0x801532DC
unsigned long getMusicBufferSize()
{
    return s_bufferSize * s_nChannels;
}

// 0x801532EC
// AX dropped a voice: forget it and stop the others at their loop start
static void onVoiceDropped(void* dropped)
{
    for (int i = 0; i < s_nChannels; i++) {
        if (dropped == s_channels[i].mVoice) {
            s_channels[i].mVoice = 0;
        } else if (s_channels[i].mVoice) {
            AXVPB* voice = s_channels[i].mVoice;
            AXSetVoiceState(voice, 0);
            *(unsigned long*)&voice->currentAddressHi = *(const unsigned long*)&voice->loopAddressHi;
            voice->sync |= 0x10000;
        }
    }
}

// 0x8015338C
void stopMusicVoices()
{
    InterruptLock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (s_channels[i].mVoice) {
            AXSetVoiceState(s_channels[i].mVoice, 0);
        }
    }
}

// 0x80153408
void closeMusicStream()
{
    InterruptLock lock;
    for (int i = 0; i < s_nChannels; i++) {
        if (s_channels[i].mVoice) {
            AXFreeVoice(s_channels[i].mVoice);
            s_channels[i].mVoice = 0;
        }
        freeAramBlock(s_channels[i].mBlock);
        s_channels[i].mBlock = 0;
    }
}

static void onUploadDone(void* arg);

// 0x8015349C
// Uploads part of a channel's buffer (C linkage: elem/bent/aramstream.cpp calls it)
extern "C" void streamUploadChannel(int channel, int offset, void* data, int size)
{
    unsigned char* bytes = (unsigned char*)data;
    DCStoreRange(bytes, size);
    copyToAram(s_channels[channel].mBlock->mAddress + offset, bytes, size, onUploadDone, 0);
    if (offset == 0 && s_channels[channel].mVoice) {
        AXPBADPCMLOOP loop;
        loop.loop_yn1 = 0;
        loop.loop_pred_scale = *bytes;
        loop.loop_yn2 = 0;
        AXSetVoiceAdpcmLoop(s_channels[channel].mVoice, &loop);
    }
}

extern "C" int roundDown(int value, int align);

// 0x8015353C
unsigned long uploadMusic(void* dest, void* src, unsigned long size)
{
    unsigned long whole = roundDown(size, s_blockAlign * s_nChannels);
    startUpload((unsigned long)dest, s_bufferSize, (const char*)src, whole, s_nChannels, s_blockAlign);
    return whole;
}

// 0x801535A0
unsigned long uploadSilence(void* dest, unsigned long size)
{
    unsigned long whole = roundDown(size, s_blockAlign * s_nChannels);
    startUpload((unsigned long)dest, s_bufferSize, 0, whole, s_nChannels, s_blockAlign);
    return whole;
}

// 0x80153600
void pollUpload()
{
    isUploadDone();
}

// 0x80153620
// Unreferenced copies of the round-up
unsigned long streamRoundUp(int value, int align)
{
    return (value + align - 1) & -align;
}

// 0x80153634
unsigned long streamRoundUp2(unsigned long value, int align)
{
    return (value + align - 1) & -align;
}

// 0x80153648
static void onUploadDone(void* arg)
{
    continueUpload();
}

// 0x80153668
// C linkage: elem/bent/gamecube/disk.cpp calls it
extern "C" int roundDown(int value, int align)
{
    return value & -align;
}
