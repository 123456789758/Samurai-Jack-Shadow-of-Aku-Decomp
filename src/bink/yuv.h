#ifndef BINK_YUV_H
#define BINK_YUV_H

#include "ngcsdk.h"

#ifdef __cplusplus
extern "C" {
#endif

void YUV_init(s32 layout);
// Samurai Jack's Bink only (no counterpart in n100f's build); BinkClose calls it
void fn_801C8064(void);
void YUV_blit_32bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u32 flags);
void YUV_blit_32abpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                     u32 srcw, u32 srch, u32 width, u32 height, u8* alpha, u32 flags);
void YUV_blit_16bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u32 flags);
void YUV_blit_16a4bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                      u32 srcw, u32 srch, u32 width, u32 height, u8* alpha, u32 flags);
void YUV_blit_YUY2(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                   u32 srcw, u32 srch, u32 width, u32 height, u32 flags);
void YUV_blit_32bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                         u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                         u32 flags);
void YUV_blit_32abpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                          u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                          u8* alpha, u32 flags);
void YUV_blit_16bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                         u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                         u32 flags);
void YUV_blit_16a4bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                           u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width,
                           u32 height, u8* alpha, u32 flags);
void YUV_blit_YUY2_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                        u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                        u32 flags);

#ifdef __cplusplus
}
#endif

#endif
