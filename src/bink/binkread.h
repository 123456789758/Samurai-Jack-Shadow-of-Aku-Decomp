#ifndef BINK_BINKREAD_H
#define BINK_BINKREAD_H

#include "ngcsdk.h"
#include "binkio.h"
#include "binksnd.h"
#include "radcb.h"

typedef struct BinkRect {
    s32 x;
    s32 y;
    s32 w;
    s32 h;
} BinkRect;

struct Bink {
    u32 width;
    u32 height;
    u32 frames;
    u32 frame_num;
    u32 last_frame_num;
    u32 frame_rate;
    u32 frame_rate_div;
    u32 read_error;
    u32 open_flags;
    u32 header_flags;
    u32 size;
    u8 unk2C[8];
    BinkRect rects[8];
    s32 num_rects;
    u32 plane_idx;
    u8* planes[2];
    u8* alpha[2];
    u32 ywidth;
    u32 yheight;
    u32 uvwidth;
    u32 uvheight;
    u8* mask;
    u32 mask_pitch;
    u32 mask_size;
    u32 largest_frame;
    u32 num_offsets;
    s32 num_tracks;
    u32 high_rate;
    u32 high_frame;
    s32 paused;
    u32 unk100;
    u8* compframe;
    u8* preload;
    u32* frameoffsets;
    BinkIO io;
    u8* io_buf;
    u32 io_buf_size;
    u32 decode_width;
    u32 decode_height;
    s32* track_index;
    u32* track_max_size;
    s32* track_types;
    s32* track_ids;
    u32 unk26C;
    u32 played_frames;
    u32 start_time;
    u32 frame_start;
    u32 blit_start;
    u32 sync_start_time;
    u32 sync_start_frame;
    u32 resync;
    u32 frame_t0;
    u32 slowest;
    u32 slowest_frame;
    u32 slowest2;
    u32 slowest2_frame;
    s32 sound_on;
    s32 video_on;
    u32 total_mem;
    u32 video_time;
    u32 audio_time;
    u32 blit_time;
    u32 open_time;
    u32 file_rate;
    u32 file_rate_div;
    u32 fps;
    u32 hist_bytes;
    u32* hist_start;
    u32* hist_audio;
    u32* hist_video;
    u32* hist_blit;
    u32* hist_fg;
    u32* hist_idle;
    u32* hist_bg;
    u32 last_blit_flags;
    u32 last_decomp;
    u32 unk2F0; // Samurai Jack's Bink only (n100f's build has num_opened at 0x2F0): when the
                // movie last went back to its first frame
    s32 unk2F4; // Samurai Jack's Bink only: restart the sound on the next frame
    u32 num_opened;
    u32 sound_skips;
    BinkSnd* tracks;
    s32 skip_blit;
    s32 unk300;
    u32 skipped;
    void* bundles[9];
    u32 skip_count;
    u32 sync_adjust;
    u32 sync_step;
    u8 unk338[8];
    u32 last_almost_empty;
    RADCB snd_cb;
    u8 unk360[36];
};

typedef struct BinkSummary {
    u32 width;
    u32 height;
    u32 total_time;
    u32 file_rate;
    u32 file_rate_div;
    u32 frame_rate;
    u32 frame_rate_div;
    u32 open_time;
    u32 frames;
    u32 played_frames;
    u32 skipped_frames;
    u32 skipped_blits;
    u32 sound_skips;
    u32 blit_time;
    u32 read_time;
    u32 video_time;
    u32 audio_time;
    u32 idle_time;
    u32 bg_time;
    u32 read_speed;
    u32 slowest;
    u32 slowest2;
    u32 slowest_frame;
    u32 slowest2_frame;
    u32 data_rate;
    u32 frame_size;
    u32 mem;
    u32 io_mem;
    u32 io_peak;
    u32 high_rate;
    u32 high_frame;
} BinkSummary;

typedef struct BinkRealtime {
    u32 frame_num;
    u32 frame_rate;
    u32 frame_rate_div;
    u32 frames;
    u32 time;
    u32 video_time;
    u32 audio_time;
    u32 read_time;
    u32 idle_time;
    u32 bg_time;
    u32 blit_time;
    u32 io_size;
    u32 io_used;
    u32 data_rate;
} BinkRealtime;

typedef struct BinkTrack {
    u32 freq;
    u32 bits;
    u32 chans;
    u32 max_size;
    Bink* bink;
    void* decomp;
    u32 track_num;
} BinkTrack;

void BinkSetError(const char* err);
char* BinkGetError(void);
s32 BinkSetSoundSystem(BinkSndSysOpen open, u32 param);
void BinkSetFrameRate(u32 rate, u32 div);
void BinkSetIOSize(u32 size);
void BinkSetIO(BinkIOOpen open);
void BinkSetSimulate(u32 sim);
void BinkSetSoundTrack(u32 total, u32* tracks);
Bink* BinkOpen(const char* name, u32 flags);
s32 BinkCopyToBuffer(Bink* bink, void* dest, s32 destpitch, u32 destheight, u32 destx, u32 desty, u32 flags);
s32 BinkCopyToBufferRect(Bink* bink, void* dest, s32 destpitch, u32 destheight, u32 destx, u32 desty, u32 srcx,
                         u32 srcy, u32 srcw, u32 srch, u32 flags);
s32 BinkDoFrame(Bink* bink);
void BinkNextFrame(Bink* bink);
u32 BinkGetKeyFrame(Bink* bink, u32 frame, s32 flags);
void BinkGoto(Bink* bink, u32 frame, s32 flags);
void BinkClose(Bink* bink);
s32 BinkWait(Bink* bink);
s32 BinkPause(Bink* bink, s32 pause);
void BinkGetSummary(Bink* bink, BinkSummary* sum);
void BinkGetRealtime(Bink* bink, BinkRealtime* rt, u32 frames);
s32 BinkGetRects(Bink* bink, u32 flags);
void BinkService(Bink* bink);
void BinkSetVolume(Bink* bink, s32 id, s32 volume);
void BinkSetMixBins(Bink* bink, s32 id, u32* bins, u32 total);
void BinkSetMixBinVolumes(Bink* bink, s32 id, u32* bins, s32* vols, u32 total);
void BinkSetPan(Bink* bink, s32 id, s32 pan);
void* BinkLogoAddress(void);
s32 BinkGetTrackType(Bink* bink, u32 idx);
u32 BinkGetTrackMaxSize(Bink* bink, u32 idx);
s32 BinkGetTrackID(Bink* bink, u32 idx);
BinkTrack* BinkOpenTrack(Bink* bink, u32 idx);
void BinkCloseTrack(BinkTrack* t);
u32 BinkGetTrackData(BinkTrack* t, void* dest);
s32 BinkSetVideoOnOff(Bink* bink, s32 onoff);
s32 BinkSetSoundOnOff(Bink* bink, s32 onoff);

#endif
