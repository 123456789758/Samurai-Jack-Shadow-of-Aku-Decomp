#ifndef BINK_BINKIO_H
#define BINK_BINKIO_H

#include "ngcsdk.h"
#include "radcb.h"

typedef struct Bink Bink;
typedef struct BinkIO BinkIO;

typedef s32 (*BinkIOOpen)(BinkIO* io, const char* name, u32 flags);

struct BinkIO {
    u32 (*read_header)(BinkIO* io, s32 offset, void* dest, u32 size);
    u32 (*read_frame)(BinkIO* io, u32 frame, s32 offset, void* dest, u32 size);
    u32 (*get_buffer_size)(BinkIO* io, u32 size);
    void (*set_info)(BinkIO* io, void* buf, u32 size, u32 filesize, u32 simulate);
    u32 (*idle)(BinkIO* io);
    void (*close)(BinkIO* io);
    Bink* bink;
    volatile u32 error;
    volatile u32 reading;
    volatile u32 bytes_read;
    volatile u32 busy;
    volatile u32 total_time;
    volatile u32 fg_time;
    volatile u32 idle_time;
    volatile u32 bg_time;
    volatile u32 buf_size;
    volatile u32 buf_peak;
    volatile u32 cur_size;
    volatile u32 cur_used;
    u8 priv[160];
    void (*suspend)(BinkIO* io);
    s32 (*try_suspend)(BinkIO* io);
    void (*resume)(BinkIO* io);
    void (*idle_on)(BinkIO* io);
    RADCB cb;
    u8 unk118[36];
};

s32 BinkFileOpen(BinkIO* io, const char* name, u32 flags);

#endif
