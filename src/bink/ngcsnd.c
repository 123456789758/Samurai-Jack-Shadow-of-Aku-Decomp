// Bink's GameCube sound backend, Samurai Jack's version.
//
// This build's backend differs from the one in Night of 100 Frights (mitsevox/n100f's ngcsnd.c):
// it keeps a ring buffer of the decoded samples in main memory and streams it to ARAM in chunks
// with ARQ (the first transfer's callback starts the voices), Lock hands out a staging buffer that
// one of three Unlock variants copies or splits into the ring, the voices are set up through
// AXSetVoiceAdpcm, ARAM comes from an allocator pair passed to BinkOpenNGCSound, and Ready detects
// starvation from the play position. It was written for this project from the DOL, with n100f's
// file as the guide; the names of the BinkSnd callbacks and of the helpers whose bodies are the
// same as n100f's (MyAXSetVoiceState, SetStreamVolumePan, NGC_SoundVolume, ConvDataToStereo8/16,
// ...) are n100f's, the others keep their addresses, and the NGCSND field names are this
// project's own.
#include "ngcsdk.h"
#include <math.h>
#include "binkngc.h"
#include "binksnd.h"
#include "radmem.h"

typedef u32 (*RADARAMALLOC)(u32 size);
typedef void (*RADARAMFREE)(u32 addr);

// The ARAM allocator, from BinkOpenNGCSound's parameter
typedef struct RADARAMMEM {
    RADARAMALLOC alloc;
    RADARAMFREE free;
} RADARAMMEM;

static RADARAMMEM aramalloc = {0, 0};

// BinkSnd.priv (0xA4 bytes)
typedef struct NGCSND {
    s32 volume;               // 0x00
    s32 left;                 // 0x04
    s32 right;                // 0x08
    ARQRequest task;          // 0x0C first channel's transfer
    ARQRequest task2;         // 0x2C second channel's
    volatile s32 busy;        // 0x4C a transfer is in flight
    AXVPB* voices[2];         // 0x50
    u32 aram;                 // 0x58
    u32 aram2;                // 0x5C
    u32 shift;                // 0x60 1 for 16-bit samples (ARAM addresses count samples)
    u32 bufsize;              // 0x64 ring size, per channel
    u32 chunk;                // 0x68 transfer granule
    u8* buf;                  // 0x6C ring, first channel
    u8* buf2;                 // 0x70 ring, second channel
    u8* staging;              // 0x74 what Lock hands out
    u32 writepos;             // 0x78
    volatile u32 sendpos;     // 0x7C next byte to transfer
    volatile s32 status;      // 0x80 0 = stopped, 1 = first transfer sent, 2 = playing
    s32 paused;               // 0x84
    u32 pending;              // 0x88 written but not transferred
    u32 prime;                // 0x8C bytes to buffer before starting
    u32 next;                 // 0x90 bytes needed for the next transfer
    u32 lastpos;              // 0x94
    u32 lowwater;             // 0x98
    u32 lasttime;             // 0x9C
    u32 timeout;              // 0xA0
} NGCSND;

#define P ((NGCSND*)snd->priv)

void* memset();
void* memcpy();

static void MyAXSetVoiceState(NGCSND* p, u16 state)
{
    if (p->voices[0])
        AXSetVoiceState(p->voices[0], state);
    if (p->voices[1])
        AXSetVoiceState(p->voices[1], state);
}

// The play position, as a byte offset into the ring
static u32 fn_801C1E94(NGCSND* p)
{
    return (*(u32*)&p->voices[0]->pb.addr.currentAddressHi << p->shift) - p->aram;
}

// Points the voices at the ring, from its start if reset is set
static void fn_801C1EB0(NGCSND* p, s32 bits, s32 reset)
{
    AXPBADDR addr;
    u32 start;
    u32 end;
    u32 cur;

    addr.loopFlag = 1;
    addr.format = (bits == 16) ? 10 : 25;

    start = p->aram >> p->shift;
    end = ((p->aram + p->bufsize) >> p->shift) - 1;
    cur = reset ? start : *(u32*)&p->voices[0]->pb.addr.currentAddressHi;
    addr.loopAddressHi = start >> 16;
    addr.loopAddressLo = start;
    addr.endAddressHi = end >> 16;
    addr.endAddressLo = end;
    addr.currentAddressHi = cur >> 16;
    addr.currentAddressLo = cur;
    AXSetVoiceAddr(p->voices[0], &addr);

    if (p->voices[1])
    {
        start = p->aram2 >> p->shift;
        end = ((p->aram2 + p->bufsize) >> p->shift) - 1;
        cur = reset ? start : *(u32*)&p->voices[1]->pb.addr.currentAddressHi;
        addr.loopAddressHi = start >> 16;
        addr.loopAddressLo = start;
        addr.endAddressHi = end >> 16;
        addr.endAddressLo = end;
        addr.currentAddressHi = cur >> 16;
        addr.currentAddressLo = cur;
        AXSetVoiceAddr(p->voices[1], &addr);
    }
}

static void SetStreamVolumePan(AXVPB* v, s32 volume, s32 left, s32 right)
{
    AXPBMIX* mix = &v->pb.mix;

    memset(mix, 0, sizeof(*mix));
    mix->vL = left;
    mix->vR = right;
    v->pb.ve.currentVolume = volume;
    v->pb.ve.currentDelta = 0;
    v->pb.mixerCtrl = 3;
    v->sync |= AX_SYNC_FLAG_COPYVOL | AX_SYNC_FLAG_COPYAXPBMIX | AX_SYNC_FLAG_COPYMXRCTRL;
}

static void NGC_SoundVolume(BinkSnd* snd)
{
    if (P->voices[0])
        SetStreamVolumePan(P->voices[0], P->volume, P->left, (snd->chans == 1) ? P->right : 0);
    if (P->voices[1])
        SetStreamVolumePan(P->voices[1], P->volume, 0, P->right);
}

static s32 NGC_SoundInit(BinkSnd* snd, u32 frames, u32 rate, u32 div)
{
    // NON-MATCHING: first draft (239 instructions to the DOL's 236; register allocation and the
    // failure paths' layout differ)
    AXPBADPCM adpcm;
    u32 bytes;
    u32 i;

    if (aramalloc.alloc == 0)
        return 0;

    P->timeout = 720;
    P->status = 0;

    bytes = (snd->freq * snd->bits) >> 3;
    P->chunk = ((bytes / 20) + 63) & ~63;
    P->bufsize = P->chunk * 16;
    P->prime = P->chunk * 12;
    P->next = P->chunk * 12;
    P->lowwater = P->bufsize * 90 / 100;

    // Don't wait for more than the whole movie's sound
    if (rate && div)
    {
        u32 total = (u32)((f64)frames * (f64)div * (f64)bytes / (f64)rate);
        if (total < P->prime)
            P->prime = total;
    }

    snd->best_size = P->chunk * snd->chans;
    if (snd->bits != 16)
        snd->best_size *= 2;
    snd->size_mask = -(snd->chans * 32);

    P->buf = radmalloc((P->bufsize + P->chunk) * snd->chans);
    if (P->buf == 0)
        return 0;
    P->staging = P->buf + P->bufsize;

    P->aram = aramalloc.alloc(P->bufsize * snd->chans);
    if (P->aram == 0)
    {
        radfree(P->buf);
        return 0;
    }

    if (snd->chans > 1)
    {
        P->aram2 = P->aram + P->bufsize;
        P->buf2 = P->staging + P->chunk * snd->chans;
    }

    P->sendpos = 0;
    P->pending = 0;
    P->shift = (snd->bits == 16);
    P->writepos = 0;

    memset(&adpcm, 0, sizeof(adpcm));
    adpcm.gain = (snd->bits == 16) ? 0x800 : 0x100;

    for (i = 0; i < snd->chans; i++)
    {
        P->voices[i] = AXAcquireVoice(31, 0, 0);
        if (P->voices[i] == 0)
        {
            radfree(P->buf);
            aramalloc.free(P->aram);
            return 0;
        }
    }

    fn_801C1EB0(P, snd->bits, 1);

    for (i = 0; i < snd->chans; i++)
    {
        AXPBSRC src;

        src.ratioHi = 1;
        src.ratioLo = 0;
        src.currentAddressFrac = 0;
        src.last_samples[0] = 0;
        src.last_samples[1] = 0;
        src.last_samples[2] = 0;
        src.last_samples[3] = 0;
        AXSetVoiceSrcType(P->voices[i], 1);
        AXSetVoiceSrc(P->voices[i], &src);
        AXSetVoiceSrcRatio(P->voices[i], snd->freq / 32028.666666666668);
        AXSetVoiceAdpcm(P->voices[i], &adpcm);
    }

    NGC_SoundVolume(snd);
    return 1;
}

static void NGC_SoundShutdown(BinkSnd* snd)
{
    P->paused = 1;
    MyAXSetVoiceState(P, 0);

    if (P->voices[0])
        AXFreeVoice(P->voices[0]);
    if (P->voices[1])
        AXFreeVoice(P->voices[1]);

    while (P->busy)
        ;

    radfree(P->buf);
    aramalloc.free(P->aram);
    memset(P, 0, sizeof(NGCSND));
}

static void ConvDataToStereo8(u32* src, u16* l, u16* r, u32 len)
{
    u32 i;
    u32 n = len >> 1;

    for (i = 0; i < n; i++)
    {
        u32 v = *src++;
        *l++ = ((v >> 16) & 0xFF00) | ((v >> 8) & 0xFF);
        *r++ = ((v >> 8) & 0xFF00) | (v & 0xFF);
    }

    if (len & 1)
    {
        u16 v = *(u16*)src;
        *(u8*)l = v >> 8;
        *(u8*)r = v;
    }
}

static void ConvDataToStereo16(u32* src, u32* l, u32* r, u32 len)
{
    u32 i;
    u32 n = len >> 2;

    for (i = 0; i < n; i++)
    {
        u32 a = src[0];
        u32 b = src[1];
        src += 2;
        *l++ = (b >> 16) | (a & 0xFFFF0000);
        *r++ = (b & 0xFFFF) | (a << 16);
    }

    if (len & 3)
    {
        u32 v = *src;
        *(u16*)l = v >> 16;
        *(u16*)r = v;
    }
}

// Transfers whole chunks of the ring to ARAM, up to its end
static u32 fn_801C25D0(BinkSnd* snd, u32 amt, ARQCallback cb)
{
    u32 len = (amt / P->chunk) * P->chunk;

    if (P->sendpos + len > P->bufsize)
        len = P->bufsize - P->sendpos;

    if (P->voices[1])
        DCFlushRangeNoSync(P->buf2 + P->sendpos, len);
    DCFlushRangeNoSync(P->buf + P->sendpos, len);
    PPCSync();

    if (P->voices[1])
        ARQPostRequest(&P->task2, 0, 0, 1, (u32)(P->buf2 + P->sendpos), P->aram2 + P->sendpos, len, 0);
    P->task.owner = (u32)snd;
    ARQPostRequest(&P->task, (u32)snd, 0, 1, (u32)(P->buf + P->sendpos), P->aram + P->sendpos, len, cb);

    P->sendpos += len;
    if (P->sendpos >= P->bufsize)
        P->sendpos -= P->bufsize;
    return len;
}

// Completion of a transfer
static void fn_801C2700(u32 req)
{
    BinkSnd* snd = (BinkSnd*)((ARQRequest*)req)->owner;

    P->busy = 0;
}

// Completion of the first transfer: starts the voices
static void fn_801C2710(u32 req)
{
    BinkSnd* snd = (BinkSnd*)((ARQRequest*)req)->owner;

    if (!P->paused && snd->on && P->status)
    {
        P->lastpos = fn_801C1E94(P);
        P->lasttime = RADTimerRead();
        P->status = 2;
        MyAXSetVoiceState(P, 1);
    }
    P->busy = 0;
}

static void NGC_SoundPause(BinkSnd* snd)
{
    MyAXSetVoiceState(P, 0);
}

// Starts the next transfer when enough is pending and none is in flight
static void fn_801C27B8(BinkSnd* snd)
{
    // NON-MATCHING: first draft; the DOL loads pending once and stores it before loading chunk
    if (P->pending >= P->next && !P->paused && !P->busy)
    {
        ARQCallback cb;
        u32 len;

        P->busy = 1;
        if (P->status == 0)
        {
            P->status = 1;
            cb = fn_801C2710;
        }
        else
            cb = fn_801C2700;
        len = fn_801C25D0(snd, P->pending, cb);
        P->pending -= len;
        P->next = P->chunk;
    }
}

static void NGC_SoundResume(BinkSnd* snd)
{
    s32 status = P->status;

    fn_801C1EB0(P, snd->bits, 0);
    fn_801C27B8(snd);
    if (status == 2)
        MyAXSetVoiceState(P, 1);
}

static s32 Ready(BinkSnd* snd)
{
    u32 pos;
    u32 now;
    u32 avail;
    u32 end;

    // NON-MATCHING: first draft (132 instructions to the DOL's 137). The DOL's memset calls here
    // have no crclr, unlike every other memset/memcpy call in the file.
    if (P->paused || !snd->on || !P->voices[0] || P->status == 1)
        return 0;

    if (P->status == 0)
        return P->pending < P->prime;

    fn_801C27B8(snd);
    pos = fn_801C1E94(P);
    P->lastpos = pos;
    now = RADTimerRead();

    if (now - P->lasttime >= P->timeout)
        P->lasttime = now;
    else {
        P->lasttime = now;
        if (pos < P->writepos)
            avail = pos + P->bufsize - P->writepos;
        else
            avail = pos - P->writepos;
        if (avail <= 1023)
            avail = 0;
        else
            avail = (avail - 1024) & ~3;

        if (avail < P->lowwater)
        {
            if (avail < P->chunk)
                return 0;
            if (P->prime > P->pending)
                return 1;
            return 0;
        }
    }

    // Starved: restart a chunk of silence after the play position
    snd->starved = 1;
    P->writepos = (pos / P->chunk + 1) * P->chunk;
    if (P->writepos >= P->bufsize)
        P->writepos -= P->bufsize;
    end = P->writepos + P->chunk;
    P->sendpos = P->writepos;
    P->pending = P->chunk;

    if (end >= P->bufsize)
    {
        memset(P->buf + P->writepos, 0, P->bufsize - P->writepos);
        memset(P->buf, 0, end - P->bufsize);
        if (P->voices[1])
        {
            memset(P->buf2 + P->writepos, 0, P->bufsize - P->writepos);
            memset(P->buf2, 0, end - P->bufsize);
        }
        P->writepos = end - P->bufsize;
    }
    else
    {
        memset(P->buf + P->writepos, 0, P->chunk);
        if (P->voices[1])
            memset(P->buf2 + P->writepos, 0, P->chunk);
        P->writepos = end;
    }
    return 1;
}

static s32 Lock(BinkSnd* snd, u8** addr, u32* len)
{
    *addr = P->staging;
    *len = P->chunk * snd->chans;
    return 1;
}

// Unlock for mono sound: copies the staging buffer into the ring
static s32 fn_801C2AF4(BinkSnd* snd, u32 len)
{
    u32 end = P->writepos + len;

    if (end >= P->bufsize)
    {
        memcpy(P->buf + P->writepos, P->staging, P->bufsize - P->writepos);
        memcpy(P->buf, P->staging + P->bufsize - P->writepos, end - P->bufsize);
        P->writepos = end - P->bufsize;
    }
    else
    {
        memcpy(P->buf + P->writepos, P->staging, len);
        P->writepos = end;
    }

    P->pending += len;
    fn_801C27B8(snd);
    return 1;
}

// Unlock for 16-bit stereo: splits the staging buffer into the two rings
static s32 fn_801C2BB4(BinkSnd* snd, u32 len)
{
    u32 half = len >> 1;
    u32 end = P->writepos + half;

    if (end >= P->bufsize)
    {
        ConvDataToStereo16((u32*)P->staging, (u32*)(P->buf + P->writepos), (u32*)(P->buf2 + P->writepos),
                           P->bufsize - P->writepos);
        ConvDataToStereo16((u32*)(P->staging + (P->bufsize - P->writepos) * 2), (u32*)P->buf, (u32*)P->buf2,
                           end - P->bufsize);
        P->writepos = end - P->bufsize;
    }
    else
    {
        ConvDataToStereo16((u32*)P->staging, (u32*)(P->buf + P->writepos), (u32*)(P->buf2 + P->writepos),
                           half);
        P->writepos = end;
    }

    P->pending += half;
    fn_801C27B8(snd);
    return 1;
}

// Unlock for 8-bit stereo
static s32 fn_801C2C80(BinkSnd* snd, u32 len)
{
    u32 half = len >> 1;
    u32 end = P->writepos + half;

    if (end >= P->bufsize)
    {
        ConvDataToStereo8((u32*)P->staging, (u16*)(P->buf + P->writepos), (u16*)(P->buf2 + P->writepos),
                          P->bufsize - P->writepos);
        ConvDataToStereo8((u32*)(P->staging + (P->bufsize - P->writepos) * 2), (u16*)P->buf, (u16*)P->buf2,
                          end - P->bufsize);
        P->writepos = end - P->bufsize;
    }
    else
    {
        ConvDataToStereo8((u32*)P->staging, (u16*)(P->buf + P->writepos), (u16*)(P->buf2 + P->writepos),
                          half);
        P->writepos = end;
    }

    P->pending += half;
    fn_801C27B8(snd);
    return 1;
}

static void Volume(BinkSnd* snd, s32 volume)
{
    if (volume < 0)
        volume = 0;
    if (volume > 32767)
        volume = 32767;
    P->volume = powf((f32)volume, 1.6666666f) * 0.000976582368720213;
    NGC_SoundVolume(snd);
}

static void Pan(BinkSnd* snd, s32 pan)
{
    f32 p;

    if (pan < 0)
        pan = 0;
    if (pan > 65536)
        pan = 65536;
    p = (f32)pan * (1.0f / 65536.0f);
    P->left = powf(1.0f - p, 0.3f) * 32768.0f;
    P->right = powf(p, 0.3f) * 32768.0f;
    NGC_SoundVolume(snd);
}

static s32 SetOnOff(BinkSnd* snd, s32 status)
{
    // NON-MATCHING: first draft; same code, the reset stores are scheduled differently
    if (status)
    {
        if (snd->on == 0)
        {
            snd->on = 1;
            P->sendpos = 0;
            P->next = P->prime;
            P->pending = 0;
            P->writepos = 0;
            P->status = 0;
            fn_801C1EB0(P, snd->bits, 1);
        }
    }
    else if (snd->on == 1)
    {
        MyAXSetVoiceState(P, 0);
        snd->on = 0;
    }
    return snd->on;
}

static s32 Pause(BinkSnd* snd, s32 status)
{
    if (status)
    {
        if (P->paused == 0)
        {
            P->paused = 1;
            NGC_SoundPause(snd);
        }
    }
    else if (P->paused == 1)
    {
        P->paused = 0;
        NGC_SoundResume(snd);
    }
    return P->paused;
}

static void Close(BinkSnd* snd)
{
    NGC_SoundShutdown(snd);
}

static s32 Open(BinkSnd* snd, u32 freq, s32 bits, s32 chans, u32 flags, struct Bink* bink)
{
    // NON-MATCHING: first draft; freq and chans get each other's registers, and the DOL shares one
    // NGC_SoundInit call between the two cases
    s32 ok;

    memset(snd, 0, sizeof(*snd));
    snd->freq = freq;
    snd->bits = bits;
    snd->chans = chans;
    snd->starved = 0;
    P->paused = 0;
    P->volume = 32767;
    P->left = 0x67F8;
    P->right = 0x67F8;
    snd->on = 1;
    snd->ready = Ready;
    snd->lock = Lock;
    snd->unlock = (chans == 1) ? fn_801C2AF4 : (bits == 8) ? fn_801C2C80 : fn_801C2BB4;
    snd->volume = Volume;
    snd->pan = Pan;
    snd->pause = Pause;
    snd->set_onoff = SetOnOff;
    snd->close = Close;

    // the movie's frame count and frame rate, at Bink 0x08, 0x14 and 0x18
    ok = bink ? NGC_SoundInit(snd, ((u32*)bink)[2], ((u32*)bink)[5], ((u32*)bink)[6])
              : NGC_SoundInit(snd, 0, 0, 0);
    if (!ok)
        return 0;
    snd->latency = 0;
    return 1;
}

BinkSndOpen BinkOpenNGCSound(u32 param)
{
    if (param == 0)
    {
        aramalloc.alloc = 0;
        aramalloc.free = 0;
    }
    else
        aramalloc = *(RADARAMMEM*)param;
    return Open;
}
