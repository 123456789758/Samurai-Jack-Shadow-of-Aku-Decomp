#ifndef BINK_BINKSND_H
#define BINK_BINKSND_H

#include "ngcsdk.h"

struct Bink;
typedef struct BinkSnd BinkSnd;

typedef s32 (*BinkSndOpen)(BinkSnd* snd, u32 freq, s32 bits, s32 chans, u32 flags, struct Bink* bink);
typedef BinkSndOpen (*BinkSndSysOpen)(u32 param);

struct BinkSnd {
    s32 (*ready)(BinkSnd* snd);
    s32 (*lock)(BinkSnd* snd, u8** addr, u32* len);
    s32 (*unlock)(BinkSnd* snd, u32 len);
    void (*volume)(BinkSnd* snd, s32 volume);
    void (*pan)(BinkSnd* snd, s32 pan);
    s32 (*pause)(BinkSnd* snd, s32 status);
    s32 (*set_onoff)(BinkSnd* snd, s32 status);
    void (*close)(BinkSnd* snd);
    void (*mix_bins)(BinkSnd* snd, u32* bins, u32 total);
    void (*mix_bin_vols)(BinkSnd* snd, u32* bins, s32* vols, u32 total);
    u32 buf_size;
    u8* buf;
    u8* buf_end;
    u8* write_ptr;
    u8* read_ptr;
    void* decomp;
    u32 buffered;
    s32 convert8;
    s32 end_frame;
    u32 prime;
    u32 unk50;
    u32 best_size;
    s32 size_mask;
    s32 starved;
    s32 on;
    u32 latency;
    u32 speed;
    u32 freq;
    s32 bits;
    s32 chans;
    u8 priv[256];
};

BinkSndOpen BinkOpenNGCSound(u32 param);

#endif
