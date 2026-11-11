#include <string.h>
#include "binkngc.h"
#include "radmem.h"
#include "yuv.h"
#include "yuvstate.h"

typedef void (*BLITFN)(long n);
typedef void (*ROWFN)(unsigned long x, unsigned long count);
typedef long (*COLFN)(unsigned long count, long x);

typedef struct BLITALIGN
{
    u32 align;
    BLITFN fn;
} BLITALIGN;

typedef struct BLITS
{
    u32 bpp;
    BLITALIGN even;
    BLITALIGN odd;
    BLITALIGN m;
    BLITALIGN x2even;
    BLITALIGN x2odd;
    BLITALIGN mx2;
    ROWFN row;
    COLFN col;
    ROWFN rowm;
    COLFN colm;
    ROWFN row2w;
    COLFN col2w;
    ROWFN rowm2w;
    COLFN colm2w;
    ROWFN row2h;
    COLFN col2h;
    ROWFN rowm2h;
    COLFN colm2h;
    ROWFN row2wh;
    COLFN col2wh;
    ROWFN rowm2wh;
    COLFN colm2wh;
} BLITS;

#define ALIGN32 __attribute__((aligned(32)))

extern "C" {
void YUV_32_4x2_even(long n);
void YUV_32_4x2_odd(long n);
void YUV_32m_4x2(long n);
void YUV_32x2_4x2_even(long n);
void YUV_32x2_4x2_odd(long n);
void YUV_32mx2_4x2(long n);
void YUV_32a_4x2_even(long n);
void YUV_32a_4x2_odd(long n);
void YUV_32am_4x2(long n);
void YUV_32ax2_4x2_even(long n);
void YUV_32ax2_4x2_odd(long n);
void YUV_32amx2_4x2(long n);
void YUV_16_4x2_even(long n);
void YUV_16_4x2_odd(long n);
void YUV_16m_4x2(long n);
void YUV_16x2_4x2_even(long n);
void YUV_16x2_4x2_odd(long n);
void YUV_16mx2_4x2(long n);
void YUV_16a4_4x2_even(long n);
void YUV_16a4_4x2_odd(long n);
void YUV_16a4m_4x2(long n);
void YUV_16a4x2_4x2_even(long n);
void YUV_16a4x2_4x2_odd(long n);
void YUV_16a4mx2_4x2(long n);
void YUY2_4x2(long n);
void YUY2_m_4x2(long n);
void YUY2_x2_4x2(long n);
void YUY2_mx2_4x2(long n);
}


extern "C" {
s32 ytable[260] ALIGN32 = { 0 };
s32 ytable_x4[260] ALIGN32 = { 0 };
u32* clamp_ytable[260] ALIGN32 = { 0 };
u32 clamptable[772] ALIGN32 = { 0 };
u32 clamp_a4[260] ALIGN32 = { 0 };
u32 clamp_r[772] ALIGN32 = { 0 };
u32 clamp_g[772] ALIGN32 = { 0 };
u32 clamp_b[772] ALIGN32 = { 0 };
u32 clamp_rh[772] ALIGN32 = { 0 };
u32 clamp_gh[772] ALIGN32 = { 0 };
u32 clamp_bh[772] ALIGN32 = { 0 };
u32 clamp_rr[772] ALIGN32 = { 0 };
u32 clamp_gg[772] ALIGN32 = { 0 };
u32 clamp_bb[772] ALIGN32 = { 0 };
u32 mono16[256] ALIGN32 = { 0 };
u32 mono16x2[256] ALIGN32 = { 0 };
u32 mono32[256] ALIGN32 = { 0 };
YUVSTATE S ALIGN32 = { 0 };
s32 YUVTables[4][256] ALIGN32 = { 0 };
u32 RGBshift[6][2] ALIGN32 = { 0 };
}

static s32 whichyuv = 0;
s32 rgb_layout = -1;
static u32 z2hsize = 0;
static u8* z2hbuf1 = 0;
static u8* z2hbuf2 = 0;
static s32 donetables = 0;

static BLITFN EVEN;
static BLITFN ODD;
static BLITFN EVENx;
static BLITFN ODDx;
static ROWFN dounalignedrow;
static COLFN dounalignedcol;
static u32 align;
static u32 alignm1;
static u32 alignshift;
static u32 testing;

static s32 origYUVTables[4][256];

static void checkzoombufs(unsigned long size)
{
    unsigned long len = (size + 31) & ~31;

    if (len * 2 > z2hsize)
    {
        if (z2hbuf1)
        {
            radfree(z2hbuf1);
            z2hbuf1 = 0;
        }
        z2hbuf1 = (u8*)radmalloc(len * 2);
        z2hsize = len * 2;
    }
    z2hbuf2 = z2hbuf1 + len;
}

// Samurai Jack's Bink only (n100f's build has no such function): frees the zoom buffers.
// BinkClose calls it.
extern "C" void fn_801C8064(void)
{
    if (z2hbuf1)
    {
        radfree(z2hbuf1);
        z2hbuf1 = 0;
        z2hsize = 0;
    }
}

#define ZOOM2H(name, FN)                    \
    static void name(long n)                \
    {                                       \
        u8* dst0 = S.dst0;                  \
        u8* dst1 = S.dst1;                  \
        u8* y0 = S.y0;                      \
        u8* y1 = S.y1;                      \
        u8* a0 = S.a0;                      \
        u8* a1 = S.a1;                      \
        u8* u = S.u;                        \
        u8* v = S.v;                        \
        long d;                             \
                                            \
        FN(n);                              \
        S.y0 = y0;                          \
        S.y1 = y1;                          \
        S.a0 = a0;                          \
        S.a1 = a1;                          \
        S.u = u;                            \
        S.v = v;                            \
        d = S.dst1 - dst1;                  \
        S.dst0 = dst0 + S.pitch;            \
        S.dst1 = dst1 + S.pitch;            \
        FN(n);                              \
        S.dst0 = dst0 + d;                  \
        S.dst1 = dst1 + d;                  \
    }

ZOOM2H(zoom2heven, EVENx)
ZOOM2H(zoom2hodd, ODDx)

static void setevenodd(unsigned long flags, unsigned long* pitch, unsigned long width,
                       unsigned long height, BLITS* b, unsigned long* skip)
{
    // NON-MATCHING: n100f's version; same length as Samurai Jack's, 33 instructions differ
    unsigned long mode;

    testing = 0;
    S.pitch = *pitch;

    if (flags & 0x10000)
    {
        if (whichyuv != 1)
        {
            whichyuv = 1;
            memcpy(YUVTables[3], origYUVTables[0], sizeof(YUVTables[3]));
            memcpy(YUVTables[1], origYUVTables[2], sizeof(YUVTables[1]));
            memcpy(YUVTables[2], origYUVTables[1], sizeof(YUVTables[2]));
            memcpy(YUVTables[0], origYUVTables[3], sizeof(YUVTables[0]));
        }
    }
    else
    {
        if (whichyuv != 0)
        {
            whichyuv = 0;
            memcpy(YUVTables, origYUVTables, sizeof(YUVTables));
        }
    }

    mode = flags & 0x70000000;
    if (mode == 0x10000000)
    {
        checkzoombufs(width * b->bpp);
        *pitch *= 2;
        *skip = *pitch - width * b->bpp;
        if (flags & 0x20000)
        {
            EVEN = zoom2heven;
            ODD = zoom2hodd;
            dounalignedrow = b->rowm2h;
            dounalignedcol = b->colm2h;
            ODDx = EVENx = b->m.fn;
            alignshift = b->m.align;
        }
        else
        {
            EVEN = zoom2heven;
            ODD = zoom2hodd;
            dounalignedrow = b->row2h;
            dounalignedcol = b->col2h;
            EVENx = b->even.fn;
            ODDx = b->odd.fn;
            alignshift = (b->odd.align >= b->even.align) ? b->odd.align : b->even.align;
        }
    }
    else if (mode == 0x30000000 || mode == 0x50000000)
    {
        *skip = *pitch - width * b->bpp * 2;
        if (flags & 0x20000)
        {
            dounalignedrow = b->rowm2w;
            dounalignedcol = b->colm2w;
            ODD = EVEN = b->mx2.fn;
            alignshift = b->mx2.align;
        }
        else
        {
            dounalignedrow = b->row2w;
            dounalignedcol = b->col2w;
            EVEN = b->x2even.fn;
            ODD = b->x2odd.fn;
            alignshift = (b->x2odd.align >= b->x2even.align) ? b->x2odd.align : b->x2even.align;
        }
    }
    else if (mode == 0x40000000)
    {
        checkzoombufs(width * b->bpp * 2);
        *pitch *= 2;
        *skip = *pitch - width * b->bpp * 2;
        if (flags & 0x20000)
        {
            EVEN = zoom2heven;
            ODD = zoom2hodd;
            dounalignedrow = b->rowm2wh;
            dounalignedcol = b->colm2wh;
            ODDx = EVENx = b->mx2.fn;
            alignshift = b->mx2.align;
        }
        else
        {
            EVEN = zoom2heven;
            ODD = zoom2hodd;
            dounalignedrow = b->row2wh;
            dounalignedcol = b->col2wh;
            EVENx = b->x2even.fn;
            ODDx = b->x2odd.fn;
            alignshift = (b->x2odd.align >= b->x2even.align) ? b->x2odd.align : b->x2even.align;
        }
    }
    else
    {
        *skip = *pitch - width * b->bpp;
        if (flags & 0x20000)
        {
            dounalignedrow = b->rowm;
            dounalignedcol = b->colm;
            ODD = EVEN = b->m.fn;
            alignshift = b->m.align;
        }
        else
        {
            dounalignedrow = b->row;
            dounalignedcol = b->col;
            EVEN = b->even.fn;
            ODD = b->odd.fn;
            alignshift = (b->odd.align >= b->even.align) ? b->odd.align : b->even.align;
        }
    }

    align = 1 << alignshift;
    alignm1 = align - 1;
}

#define NEXTROWS(n)                         \
    S.y0 = S.y1 + yskip;                    \
    S.y1 = S.y0 + width;                    \
    S.a0 = S.a1 + yskip;                    \
    S.a1 = S.a0 + width;                    \
    S.u += uvskip;                          \
    S.v += uvskip;                          \
    S.dst0 = S.dst1 + skip;                 \
    S.dst1 = S.dst0 + pitch;

static void YUV_blit(void* dest, unsigned long destx, unsigned long desty, unsigned long pitch,
                     void* src, unsigned long srcx, unsigned long srcy, unsigned long srcw,
                     unsigned long srch, unsigned long width, unsigned long height,
                     unsigned long flags, void* alpha, BLITS* b)
{
    unsigned long opitch = pitch;
    unsigned long skip;
    unsigned long yskip, uvskip;
    s32 y, last;
    unsigned long lead;

    if ((flags & 0x70000000) == 0x60000000)
    {
        pitch *= 2;
        srcy >>= 1;
        srch >>= 1;
        height >>= 1;
        width *= 2;
    }

    S.base = (u8*)dest;
    if (b->bpp == 2)
    {
        if (((u32)dest & 3) == 2)
        {
            destx++;
            dest = (void*)((u32)dest & ~3);
        }
    }
    else if (b->bpp == 3)
    {
        if ((((u32)dest - 3) & 3) == 0)
        {
            dest = (u8*)dest - 3;
            destx += 1;
        }
        else if ((((u32)dest - 6) & 3) == 0)
        {
            dest = (u8*)dest - 6;
            destx += 2;
        }
        else if ((((u32)dest - 9) & 3) == 0)
        {
            dest = (u8*)dest - 9;
            destx += 3;
        }
    }

    S.dst0 = (u8*)dest + (desty * opitch + destx * b->bpp);

    if ((flags & 0x70000000) == 0x20000000 || (flags & 0x70000000) == 0x50000000)
        pitch *= 2;

    setevenodd(flags, &pitch, srcw, srch, b, &skip);

    S.dst1 = S.dst0 + pitch;
    S.y0 = (u8*)src + srcx + srcy * width;
    S.y1 = S.y0 + width;
    S.a0 = (u8*)alpha + srcx + srcy * width;
    S.a1 = S.a0 + width;

    yskip = width - srcw;
    uvskip = (width >> 1) - (srcw >> 1);
    if ((srcw & 1) && (srcx & 1))
        uvskip--;

    if (flags & 0x10000)
    {
        S.u = (u8*)src + width * height;
        S.v = S.u + (width >> 1) * (height >> 1);
    }
    else
    {
        S.v = (u8*)src + width * height;
        S.u = S.v + (width >> 1) * (height >> 1);
    }
    S.u = S.u + (srcx >> 1) + (srcy >> 1) * (width >> 1);
    S.v = S.v + (srcx >> 1) + (srcy >> 1) * (width >> 1);

    y = srcy;
    last = srcy + srch - 1;

    if ((y & 1) && y <= last)
    {
        dounalignedrow(srcx, srcw);
        y++;
        S.y0 += yskip;
        S.y1 = S.y0 + width;
        S.a0 += yskip;
        S.a1 = S.a0 + width;
        S.u += uvskip;
        S.v += uvskip;
        S.dst0 += skip;
        S.dst1 = S.dst0 + pitch;
    }

    lead = (4 - (destx & 3)) & 3;
    if (lead > srcw)
        lead = srcw;

    while (y < last)
    {
        unsigned long w = srcw;
        long x = srcx;
        unsigned long n, groups;

        if (lead)
        {
            w = srcw - lead;
            x = dounalignedcol(lead, srcx);
        }

        n = w;
        groups = (n & ~alignm1) >> 2;
        n -= groups * 4;
        if (groups)
        {
            if (x & 1)
                ODD(groups);
            else
                EVEN(groups);
        }
        x += groups * 4;
        if (n)
            dounalignedcol(n, x);

        y += 2;
        NEXTROWS(n)
    }

    if (y <= last)
        dounalignedrow(srcx, srcw);
}

#define NEXTBAND(yskip, uvskip, skip)    \
    S.y0 = S.y1 + yskip;                \
    S.y1 = S.y0 + width;                \
    S.a0 = S.a1 + yskip;                \
    S.a1 = S.a0 + width;                \
    S.u += uvskip;                      \
    S.v += uvskip;                      \
    S.dst0 = S.dst1 + skip;             \
    S.dst1 = S.dst0 + pitch;

#define MASKBLOCK(n, yskip, uvskip, skip)   \
    for (i = 0; i < 8; i++)                 \
    {                                       \
        EVEN(n);                            \
        NEXTBAND(yskip, uvskip, skip)       \
    }

#define ADVANCE(w, d)                       \
    S.y0 += w;                              \
    S.y1 += w;                              \
    S.a0 += w;                              \
    S.a1 += w;                              \
    S.u += w / 2;                           \
    S.v += w / 2;                           \
    S.dst0 += d;                            \
    S.dst1 += d;

static void YUV_blit_mask(void* dest, unsigned long destx, unsigned long desty,
                          unsigned long pitch, u8* mask, unsigned long mpitch, void* src,
                          unsigned long srcx, unsigned long srcy, unsigned long srcw,
                          unsigned long srch, unsigned long width, unsigned long height,
                          unsigned long flags, void* alpha, BLITS* b)
{
    // NON-MATCHING: n100f's version; Samurai Jack's is 821 instructions to this one's 816
    unsigned long tmp, skip16, skip32;
    unsigned long mskip;
    unsigned long uvskip32;
    unsigned long ybandskip, uvbandskip, dbandskip;
    unsigned long opitch = pitch;
    unsigned long owidth = width;
    unsigned long osrch = srch;
    unsigned long oheight = height;
    unsigned long xs;
    s32 lasty;
    unsigned long mrow2;
    unsigned long bx;
    unsigned long uvw;
    unsigned long yskip16, yskip32, uvskip16;
    s32 x, y, lastx;
    s32 i;
    u8* mrow;

    if ((flags & 0x70000000) == 0x60000000)
    {
        pitch *= 2;
        srcy >>= 1;
        srch >>= 1;
        height >>= 1;
        width *= 2;
        mrow2 = mpitch;
        mpitch *= 2;
    }
    else
        mrow2 = 0;

    S.base = (u8*)dest;
    S.dst0 = (u8*)dest + (desty * opitch + destx * b->bpp);

    if ((flags & 0x70000000) == 0x20000000 || (flags & 0x70000000) == 0x50000000)
        pitch *= 2;

    mskip = mpitch - (srcw >> 4);
    tmp = pitch;
    setevenodd(flags, &tmp, 16, srch, b, &skip16);
    setevenodd(flags, &pitch, 32, srch, b, &skip32);

    if ((flags & 0x70000000) == 0x30000000 || (flags & 0x70000000) == 0x50000000 ||
        (flags & 0x70000000) == 0x30000000 || (flags & 0x70000000) == 0x40000000)
        xs = 2;
    else
        xs = 1;

    uvw = width / 2;
    bx = (b->bpp * xs) << 4;
    yskip16 = width - 16;
    uvskip32 = uvw - 16;
    S.y0 = srcx + (u8*)src + srcy * width;
    S.a0 = (u8*)alpha + srcx + srcy * width;
    S.dst1 = pitch + S.dst0;
    tmp = width - srcw;
    uvskip16 = uvw - 8;
    uvbandskip = uvw - (srcw / 2) + ((srcw & 15) >> 1);
    yskip32 = width - 32;
    S.y1 = S.y0 + width;
    ybandskip = tmp + (srcw & 15);
    dbandskip = pitch - srcw * (bx / 16) + (srcw & 15) * (bx / 16);
    S.a1 = S.a0 + width;
    ybandskip += 14 * width;
    uvbandskip += 7 * uvw;
    dbandskip += 14 * pitch;
    if (flags & 0x10000)
    {
        S.u = (u8*)src + width * height;
        S.v = S.u + uvw * (height >> 1);
    }
    else
    {
        S.v = (u8*)src + width * height;
        S.u = S.v + uvw * (height >> 1);
    }
    S.u = S.u + (srcx >> 1) + (srcy >> 1) * (width >> 1);
    x = srcx;
    y = srcy;
    lasty = srch + y - 1;
    S.v = S.v + (srcx >> 1) + (srcy >> 1) * (width >> 1);
    lastx = srcw + x - 1;
    mrow = mask + mpitch * (srcy >> 4) + x / 16;

    for (; y + 15 <= lasty; y += 16)
    {
        x = srcx;
        while (x + 31 <= lastx)
        {
            s32 bits = (mrow[1] ? 2 : 0) + (mrow[0] ? 1 : 0);
            YUVSTATE save;

            if (mrow2)
                bits |= (mrow[mrow2 + 1] ? 2 : 0) + (mrow[mrow2] ? 1 : 0);

            switch (bits)
            {
                case 1:
                    save = S;
                    MASKBLOCK(4, yskip16, uvskip16, skip16)
                    S = save;
                    break;

                case 2:
                    save = S;
                    ADVANCE(16, bx)
                    MASKBLOCK(4, yskip16, uvskip16, skip16)
                    S = save;
                    break;

                case 3:
                    save = S;
                    MASKBLOCK(8, yskip32, uvskip32, skip32)
                    S = save;
                    break;
            }

            ADVANCE(32, bx * 2)
            mrow += 2;
            x += 32;
        }

        if (x + 15 <= lastx)
        {
            u32 bits = mrow[0];

            if (mrow2)
                bits |= mrow[mrow2];
            mrow++;
            if (bits)
            {
                YUVSTATE save = S;
                s32 i;

                MASKBLOCK(4, yskip16, uvskip16, skip16)
                S = save;
            }
            ADVANCE(16, bx)
        }

        S.y0 = S.y1 + ybandskip;
        S.y1 = S.y0 + width;
        S.a0 = S.a1 + ybandskip;
        S.a1 = S.a0 + width;
        S.u += uvbandskip;
        S.v += uvbandskip;
        S.dst0 = S.dst1 + dbandskip;
        S.dst1 = S.dst0 + pitch;
        mrow += mskip;
    }

    if (srcw & 15)
        YUV_blit(dest, (srcw & ~15) * xs + destx, desty, opitch, src, srcw & ~15, 0, srcw - (srcw & ~15),
                 osrch, owidth, oheight, flags, alpha, b);

    if (srch & 15)
    {
        unsigned long olast = osrch - 1;
        unsigned long sy = mult64anddiv(srch & ~15, osrch, srch);

        YUV_blit(dest, destx, mult64anddiv(sy, pitch * owidth, opitch * width) + desty, opitch, src, 0,
                 sy, srcw, olast - sy + 1, owidth, oheight, flags, alpha, b);
    }
}

void YUV_init(s32 layout)
{
    s32 i;

    if (!donetables)
    {
        for (i = 0; i < 256; i++)
        {
            s32 c;

            ytable[i] = (i > 16) ? ((i <= 234) ? ((i - 16) * 38154) / 32768 : 254) : 0;
            ytable_x4[i] = ytable[i] << 2;
            c = i - 128;
            YUVTables[1][i] = -((c * 26639) / 32768);
            YUVTables[2][i] = -((c * 12837) / 32768);
            YUVTables[3][i] = (c * 52299) / 32768;
            YUVTables[0][i] = (c * 66101) / 32768;
        }
        for (i = 0; i < 256; i++)
        {
            clamptable[i] = 0;
            clamptable[i + 256] = i;
            clamptable[i + 512] = 255;
            clamp_ytable[i] = &clamptable[256] + ytable[i];
        }
        donetables = 1;
        memcpy(origYUVTables, YUVTables, sizeof(YUVTables));
    }

    if (rgb_layout != layout && layout != -1)
    {
        s32 rbits;
        s32 gbits;
        s32 bbits;
        s32 rshift;
        s32 gshift;
        s32 bshift;
        u32 white;
        u32 rmax;
        u32 gmax;
        u32 bmax;

        rgb_layout = layout;
        switch (layout)
        {
            case 10:
                rbits = 5; rshift = 0;
                gbits = 6; gshift = 5;
                bbits = 5; bshift = 11;
                break;
            case 8:
            case 9:
                rbits = 5; rshift = 0;
                gbits = 5; gshift = 5;
                bbits = 5; bshift = 10;
                break;
            case 7:
                rbits = 4; rshift = 0;
                gbits = 4; gshift = 4;
                bbits = 4; bshift = 8;
                break;
            case 12:
                rbits = 6; rshift = 0;
                gbits = 6; gshift = 6;
                bbits = 4; bshift = 12;
                break;
            case 11:
                rbits = 6; rshift = 0;
                gbits = 5; gshift = 6;
                bbits = 5; bshift = 11;
                break;
            default:
                rbits = 0; rshift = 0;
                gbits = 0; gshift = 0;
                bbits = 0; bshift = 0;
                break;
        }

        RGBshift[0][0] = rshift;
        RGBshift[0][1] = 0;
        RGBshift[1][0] = gshift;
        RGBshift[1][1] = 0;
        RGBshift[2][0] = bshift;
        RGBshift[2][1] = 0;
        RGBshift[3][0] = 8 - rbits;
        RGBshift[3][1] = 0;
        RGBshift[4][0] = 8 - gbits;
        RGBshift[4][1] = 0;
        RGBshift[5][0] = 8 - bbits;
        RGBshift[5][1] = 0;

        for (i = 0; i < 256; i++)
        {
            if (i <= 16)
            {
                mono16[i] = 0;
                mono16x2[i] = 0;
                mono32[i] = 0;
            }
            else if (i > 234)
            {
                white = (0xff >> (8 - rbits)) | ((0xff >> (8 - gbits)) << gshift) | ((0xff >> (8 - bbits)) << bshift);
                mono16[i] = white;
                mono16x2[i] = white | (white << 16);
                mono32[i] = 0xffffff;
            }
            else
            {
                u32 y = ((i - 16) * 255) / 219;
                u32 m = (y >> (8 - rbits)) | ((y >> (8 - gbits)) << gshift) | ((y >> (8 - bbits)) << bshift);

                mono16x2[i] = m | (m << 16);
                mono32[i] = (y << 16) | (y << 8) | y;
                mono16[i] = m;
            }

            rmax = (1 << rbits) - 1;
            gmax = ((1 << gbits) - 1) << gshift;
            bmax = ((1 << bbits) - 1) << bshift;
            clamp_r[i] = 0;
            clamp_g[i] = 0;
            clamp_b[i] = 0;
            clamp_r[i + 256] = i >> (8 - rbits);
            clamp_g[i + 256] = (i >> (8 - gbits)) << gshift;
            clamp_b[i + 256] = (i >> (8 - bbits)) << bshift;
            clamp_r[i + 512] = rmax;
            clamp_g[i + 512] = gmax;
            clamp_b[i + 512] = bmax;
            clamp_a4[i] = (i >> 5) << 12;
            clamp_rr[i] = 0;
            clamp_gg[i] = 0;
            clamp_rr[i + 256] = ((i >> (8 - rbits)) << 16) + (i >> (8 - rbits));
            clamp_gg[i + 256] = (((i >> (8 - gbits)) << gshift) << 16) + ((i >> (8 - gbits)) << gshift);
            clamp_rr[i + 512] = (rmax << 16) + rmax;
            clamp_gg[i + 512] = (gmax << 16) + gmax;
            clamp_bb[i] = 0;
            clamp_bb[i + 256] = (((i >> (8 - bbits)) << bshift) << 16) + ((i >> (8 - bbits)) << bshift);
            clamp_bb[i + 512] = (bmax << 16) + bmax;
            clamp_rh[i] = clamp_r[i] << 16;
            clamp_rh[i + 256] = clamp_r[i + 256] << 16;
            clamp_rh[i + 512] = rmax << 16;
            clamp_gh[i] = clamp_g[i] << 16;
            clamp_gh[i + 256] = clamp_g[i + 256] << 16;
            clamp_gh[i + 512] = gmax << 16;
            clamp_bh[i] = clamp_b[i] << 16;
            clamp_bh[i + 256] = clamp_b[i + 256] << 16;
            clamp_bh[i + 512] = bmax << 16;
        }
    }
}

#define PUT(T, d, v) *(T*)S.d = v;

#define PUTC(T, d, v)  \
    c = v;              \
    *(T*)S.d = c;

#define PUT2W(T, d, v)      \
    c = v;                  \
    ((T*)S.d)[0] = c;       \
    ((T*)S.d)[1] = c;

#define PUT2H(T, d, v)                 \
    c = v;                             \
    ((T*)S.d)[0] = c;                  \
    *(T*)(S.d + S.pitch) = c;

#define PUT2WH(T, d, v)                \
    c = v;                             \
    ((T*)S.d)[0] = c;                  \
    ((T*)S.d)[1] = c;                  \
    *(T*)(S.d + S.pitch) = c;          \
    ((T*)(S.d + S.pitch))[1] = c;

// Samurai Jack's Bink keeps the colour offsets in locals (its S has no b, g, r fields; n100f's
// build stores them to S)
#define UV32()                                              \
    b = YUVTables[0][*S.u];                                 \
    g = YUVTables[2][*S.u] + YUVTables[1][*S.v];            \
    r = YUVTables[3][*S.v];

#define NEXTUV()       \
    if (!(x & 1))      \
    {                  \
        S.u++;         \
        S.v++;         \
    }

#define Y32(y) cy = clamp_ytable[*S.y++];
#define Y16(y) yv = ytable[*S.y++];

#define M32(y, a) mono32[*S.y++]
#define M32A(y, a) (mono32[*S.y++] | (*S.a++ << 24))
#define M16(y, a) mono16[*S.y++]
#define M16A4(y, a) (mono16[*S.y++] | clamp_a4[*S.a++])

#define C32(a) (cy[b] | (cy[g] << 8) | (cy[r] << 16))
#define C32A(a) (cy[b] | (cy[g] << 8) | (cy[r] << 16) | (*S.a++ << 24))
#define C16(a) (clamp_r[yv + b + 256] | clamp_g[yv + g + 256] | clamp_b[yv + r + 256])
#define C16A4(a)                                                                          \
    (clamp_r[yv + b + 256] | clamp_g[yv + g + 256] | clamp_b[yv + r + 256] |             \
     clamp_a4[*S.a++])

#define ROWM(name, T, PUTF, step, PIX)                      \
    static void name(unsigned long x, unsigned long count)  \
    {                                                       \
        while (count--)                                     \
        {                                                   \
            T c;                                            \
                                                            \
            PUTF(T, dst0, PIX(y0, a0))                      \
            S.dst0 += step;                                 \
        }                                                   \
    }

#define COLM(name, T, PUTF, step, PIX)                      \
    static long name(unsigned long count, long x)           \
    {                                                       \
        unsigned long n = count;                            \
                                                            \
        do                                                  \
        {                                                   \
            T c;                                            \
                                                            \
            PUTF(T, dst0, PIX(y0, a0))                      \
            PUTF(T, dst1, PIX(y1, a1))                      \
            S.dst0 += step;                                 \
            S.dst1 += step;                                 \
        } while (--n);                                      \
                                                            \
        return x + count;                                   \
    }

#define ROW(name, T, PUTF, step, DECL, Y, PIX)              \
    static void name(unsigned long x, unsigned long count)  \
    {                                                       \
        while (count--)                                     \
        {                                                   \
            T c;                                            \
            DECL;                                           \
            s32 b, g, r;                                    \
                                                            \
            x++;                                            \
            UV32()                                          \
            Y(y0)                                           \
            PUTF(T, dst0, PIX(a0))                          \
            S.dst0 += step;                                 \
            NEXTUV()                                        \
        }                                                   \
    }

#define COL(name, T, PUTF, step, DECL, Y, PIX)              \
    static long name(unsigned long count, long x)           \
    {                                                       \
        unsigned long n = count;                            \
                                                            \
        do                                                  \
        {                                                   \
            T c;                                            \
            DECL;                                           \
            s32 b, g, r;                                    \
                                                            \
            x++;                                            \
            UV32()                                          \
            Y(y0)                                           \
            PUTF(T, dst0, PIX(a0))                          \
            Y(y1)                                           \
            PUTF(T, dst1, PIX(a1))                          \
            S.dst0 += step;                                 \
            S.dst1 += step;                                 \
            NEXTUV()                                        \
        } while (--n);                                      \
                                                            \
        return x;                                           \
    }

#define FAMILY32(p, T, M, C, DECL, Y, s)                        \
    ROWM(dounaligned##p##rowm2w, T, PUT2W, 2 * s, M)            \
    COLM(dounaligned##p##colm2w, T, PUT2W, 2 * s, M)            \
    ROWM(dounaligned##p##rowm2h, T, PUT2H, s, M)                \
    COLM(dounaligned##p##colm2h, T, PUT2H, s, M)                \
    ROWM(dounaligned##p##rowm2wh, T, PUT2WH, 2 * s, M)          \
    COLM(dounaligned##p##colm2wh, T, PUT2WH, 2 * s, M)          \
    ROW(dounaligned##p##row2w, T, PUT2W, 2 * s, DECL, Y, C)     \
    COL(dounaligned##p##col2w, T, PUT2W, 2 * s, DECL, Y, C)     \
    ROW(dounaligned##p##row2h, T, PUT2H, s, DECL, Y, C)         \
    COL(dounaligned##p##col2h, T, PUT2H, s, DECL, Y, C)         \
    ROW(dounaligned##p##row2wh, T, PUT2WH, 2 * s, DECL, Y, C)   \
    COL(dounaligned##p##col2wh, T, PUT2WH, 2 * s, DECL, Y, C)   \
    ROWM(dounaligned##p##rowm, T, PUT, s, M)                    \
    COLM(dounaligned##p##colm, T, PUT, s, M)                    \
    ROW(dounaligned##p##row, T, PUT, s, DECL, Y, C)             \
    COL(dounaligned##p##col, T, PUT, s, DECL, Y, C)

#define FAMILY16(p, T, M, C, DECL, Y, s)                        \
    ROWM(dounaligned##p##rowm2h, T, PUT2H, s, M)                \
    COLM(dounaligned##p##colm2h, T, PUT2H, s, M)                \
    ROWM(dounaligned##p##rowm2w, T, PUT2W, 2 * s, M)            \
    COLM(dounaligned##p##colm2w, T, PUT2W, 2 * s, M)            \
    ROWM(dounaligned##p##rowm2wh, T, PUT2WH, 2 * s, M)          \
    COLM(dounaligned##p##colm2wh, T, PUT2WH, 2 * s, M)          \
    ROW(dounaligned##p##row2h, T, PUT2H, s, DECL, Y, C)         \
    COL(dounaligned##p##col2h, T, PUT2H, s, DECL, Y, C)         \
    ROW(dounaligned##p##row2w, T, PUT2W, 2 * s, DECL, Y, C)     \
    COL(dounaligned##p##col2w, T, PUT2W, 2 * s, DECL, Y, C)     \
    ROW(dounaligned##p##row2wh, T, PUT2WH, 2 * s, DECL, Y, C)   \
    COL(dounaligned##p##col2wh, T, PUT2WH, 2 * s, DECL, Y, C)   \
    ROWM(dounaligned##p##rowm, T, PUTC, s, M)                    \
    COLM(dounaligned##p##colm, T, PUTC, s, M)                    \
    ROW(dounaligned##p##row, T, PUT, s, DECL, Y, C)             \
    COL(dounaligned##p##col, T, PUT, s, DECL, Y, C)

// NON-MATCHING: the colour row/column converters of both 32-bit families (row, col, row2w ...
// col2wh) differ from Samurai Jack's: its loops read and step S.y0 between the u and v reads.
// The mono converters and both 16-bit families match.
FAMILY32(32, u32, M32, C32, u32* cy, Y32, 4)

static BLITS blits32 ALIGN32 = {
    4,
    { 2, YUV_32_4x2_even },
    { 2, YUV_32_4x2_odd },
    { 2, YUV_32m_4x2 },
    { 2, YUV_32x2_4x2_even },
    { 2, YUV_32x2_4x2_odd },
    { 2, YUV_32mx2_4x2 },
    dounaligned32row,
    dounaligned32col,
    dounaligned32rowm,
    dounaligned32colm,
    dounaligned32row2w,
    dounaligned32col2w,
    dounaligned32rowm2w,
    dounaligned32colm2w,
    dounaligned32row2h,
    dounaligned32col2h,
    dounaligned32rowm2h,
    dounaligned32colm2h,
    dounaligned32row2wh,
    dounaligned32col2wh,
    dounaligned32rowm2wh,
    dounaligned32colm2wh
};

extern "C" void YUV_blit_32bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u32 flags)
{
    YUV_blit(dest, destx, desty, pitch, src, srcx, srcy, srcw, srch, width, height, flags, 0, &blits32);
}

FAMILY32(32a, u32, M32A, C32A, u32* cy, Y32, 4)

static BLITS blits32a ALIGN32 = {
    4,
    { 2, YUV_32a_4x2_even },
    { 2, YUV_32a_4x2_odd },
    { 2, YUV_32am_4x2 },
    { 2, YUV_32ax2_4x2_even },
    { 2, YUV_32ax2_4x2_odd },
    { 2, YUV_32amx2_4x2 },
    dounaligned32arow,
    dounaligned32acol,
    dounaligned32arowm,
    dounaligned32acolm,
    dounaligned32arow2w,
    dounaligned32acol2w,
    dounaligned32arowm2w,
    dounaligned32acolm2w,
    dounaligned32arow2h,
    dounaligned32acol2h,
    dounaligned32arowm2h,
    dounaligned32acolm2h,
    dounaligned32arow2wh,
    dounaligned32acol2wh,
    dounaligned32arowm2wh,
    dounaligned32acolm2wh
};

extern "C" void YUV_blit_32abpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u8* alpha, u32 flags)
{
    YUV_blit(dest, destx, desty, pitch, src, srcx, srcy, srcw, srch, width, height, flags, alpha, &blits32a);
}

FAMILY16(16, u16, M16, C16, s32 yv, Y16, 2)

static BLITS blits16 ALIGN32 = {
    2,
    { 2, YUV_16_4x2_even },
    { 2, YUV_16_4x2_odd },
    { 2, YUV_16m_4x2 },
    { 2, YUV_16x2_4x2_even },
    { 2, YUV_16x2_4x2_odd },
    { 2, YUV_16mx2_4x2 },
    dounaligned16row,
    dounaligned16col,
    dounaligned16rowm,
    dounaligned16colm,
    dounaligned16row2w,
    dounaligned16col2w,
    dounaligned16rowm2w,
    dounaligned16colm2w,
    dounaligned16row2h,
    dounaligned16col2h,
    dounaligned16rowm2h,
    dounaligned16colm2h,
    dounaligned16row2wh,
    dounaligned16col2wh,
    dounaligned16rowm2wh,
    dounaligned16colm2wh
};

extern "C" void YUV_blit_16bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u32 flags)
{
    YUV_blit(dest, destx, desty, pitch, src, srcx, srcy, srcw, srch, width, height, flags, 0, &blits16);
}

FAMILY16(16a4, u16, M16A4, C16A4, s32 yv, Y16, 2)

static BLITS blits16a4 ALIGN32 = {
    2,
    { 2, YUV_16a4_4x2_even },
    { 2, YUV_16a4_4x2_odd },
    { 2, YUV_16a4m_4x2 },
    { 2, YUV_16a4x2_4x2_even },
    { 2, YUV_16a4x2_4x2_odd },
    { 2, YUV_16a4mx2_4x2 },
    dounaligned16a4row,
    dounaligned16a4col,
    dounaligned16a4rowm,
    dounaligned16a4colm,
    dounaligned16a4row2w,
    dounaligned16a4col2w,
    dounaligned16a4rowm2w,
    dounaligned16a4colm2w,
    dounaligned16a4row2h,
    dounaligned16a4col2h,
    dounaligned16a4rowm2h,
    dounaligned16a4colm2h,
    dounaligned16a4row2wh,
    dounaligned16a4col2wh,
    dounaligned16a4rowm2wh,
    dounaligned16a4colm2wh
};

extern "C" void YUV_blit_16a4bpp(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u8* alpha, u32 flags)
{
    YUV_blit(dest, destx, desty, pitch, src, srcx, srcy, srcw, srch, width, height, flags, alpha, &blits16a4);
}


#define YC(y, i, j) (S.y[i] | (*S.u++ << 8) | (S.y[j] << 16) | (*S.v++ << 24))
#define YCN(w, y, i, j) ((w & 0xFF00FF00) | S.y[i] | (S.y[j] << 16))

#define YROWM(name, BODY)                                   \
    static void name(unsigned long x, unsigned long count)  \
    {                                                       \
        long n = count;                                     \
                                                            \
        while ((n -= 2) >= 0)                               \
        {                                                   \
            BODY                                            \
        }                                                   \
    }

#define YCOL(name, BODY)                                    \
    static long name(unsigned long count, long x)           \
    {                                                       \
        long n = count;                                     \
                                                            \
        do                                                  \
        {                                                   \
            BODY                                            \
        } while ((n -= 2) > 0);                             \
                                                            \
        return x + count;                                   \
    }

#define YMW(w, y, hi, lo)                       \
    {                                           \
        u32 t = (S.y[hi] << 16) | 0x80008000;   \
        w = S.y[lo] | t;                        \
    }

#define YPUT2WH(d, w0, w1)                   \
    ((u32*)S.d)[0] = w0;                    \
    ((u32*)S.d)[1] = w1;                    \
    *(u32*)(S.d + S.pitch) = w0;            \
    ((u32*)(S.d + S.pitch))[1] = w1;

#define YMPUT2WH(d, y)                      \
    YMW(w0, y, 0, 0)                        \
    YMW(w1, y, 1, 1)                        \
    YPUT2WH(d, w0, w1)

#define YMPUT2W(d, y)                       \
    YMW(w, y, 0, 0)                         \
    ((u32*)S.d)[0] = w;                     \
    YMW(w, y, 1, 1)                         \
    S.y += 2;                               \
    ((u32*)S.d)[1] = w;

#define YMPUT2H(d, y)                       \
    YMW(w, y, 1, 0)                         \
    S.y += 2;                               \
    ((u32*)S.d)[0] = w;                     \
    *(u32*)(S.d + S.pitch) = w;

#define YMPUT(d, y)                         \
    YMW(w, y, 1, 0)                         \
    S.y += 2;                               \
    *(u32*)S.d = w;

YROWM(dounalignedYUY2rowm2wh, u32 w0; u32 w1; YMPUT2WH(dst0, y0) S.y0 += 2; S.dst0 += 8;)
YCOL(dounalignedYUY2colm2wh, u32 w0; u32 w1; YMPUT2WH(dst0, y0) YMPUT2WH(dst1, y1) S.y0 += 2; S.y1 += 2; S.dst0 += 8; S.dst1 += 8;)
YROWM(dounalignedYUY2rowm2w, u32 w; YMPUT2W(dst0, y0) S.dst0 += 8;)
YCOL(dounalignedYUY2colm2w, u32 w; YMPUT2W(dst0, y0) YMPUT2W(dst1, y1) S.dst0 += 8; S.dst1 += 8;)
YROWM(dounalignedYUY2rowm2h, u32 w; YMPUT2H(dst0, y0) S.dst0 += 4;)
YCOL(dounalignedYUY2colm2h, u32 w; YMPUT2H(dst0, y0) YMPUT2H(dst1, y1) S.dst0 += 4; S.dst1 += 4;)

YROWM(dounalignedYUY2row2wh,
      u32 w0 = YC(y0, 0, 0);
      u32 w1 = YCN(w0, y0, 1, 1);
      YPUT2WH(dst0, w0, w1)
      S.y0 += 2;
      S.dst0 += 8;)
YCOL(dounalignedYUY2col2wh,
     u32 w0 = YC(y0, 0, 0);
     u32 w1 = YCN(w0, y0, 1, 1);
     YPUT2WH(dst0, w0, w1)
     w0 = YCN(w0, y1, 0, 0);
     w1 = YCN(w1, y1, 1, 1);
     YPUT2WH(dst1, w0, w1)
     S.y0 += 2;
     S.y1 += 2;
     S.dst0 += 8;
     S.dst1 += 8;)
YROWM(dounalignedYUY2row2w,
      u32 w = YC(y0, 0, 0);
      ((u32*)S.dst0)[0] = w;
      w = YCN(w, y0, 1, 1);
      S.y0 += 2;
      ((u32*)S.dst0)[1] = w;
      S.dst0 += 8;)
YCOL(dounalignedYUY2col2w,
     u32 w = YC(y0, 0, 0);
     ((u32*)S.dst0)[0] = w;
     w = YCN(w, y0, 1, 1);
     S.y0 += 2;
     ((u32*)S.dst0)[1] = w;
     w = YCN(w, y1, 0, 0);
     ((u32*)S.dst1)[0] = w;
     w = YCN(w, y1, 1, 1);
     S.y1 += 2;
     ((u32*)S.dst1)[1] = w;
     S.dst0 += 8;
     S.dst1 += 8;)
YROWM(dounalignedYUY2row2h,
      u32 w = YC(y0, 0, 1);
      S.y0 += 2;
      ((u32*)S.dst0)[0] = w;
      *(u32*)(S.dst0 + S.pitch) = w;
      S.dst0 += 4;)
YCOL(dounalignedYUY2col2h,
     u32 w = YC(y0, 0, 1);
     S.y0 += 2;
     ((u32*)S.dst0)[0] = w;
     *(u32*)(S.dst0 + S.pitch) = w;
     w = YCN(w, y1, 0, 1);
     S.y1 += 2;
     ((u32*)S.dst1)[0] = w;
     *(u32*)(S.dst1 + S.pitch) = w;
     S.dst0 += 4;
     S.dst1 += 4;)
YROWM(dounalignedYUY2rowm, u32 w; YMPUT(dst0, y0) S.dst0 += 4;)
YCOL(dounalignedYUY2colm, u32 w; YMPUT(dst0, y0) YMPUT(dst1, y1) S.dst0 += 4; S.dst1 += 4;)
YROWM(dounalignedYUY2row,
      u32 w = YC(y0, 0, 1);
      S.y0 += 2;
      *(u32*)S.dst0 = w;
      S.dst0 += 4;)
YCOL(dounalignedYUY2col,
     u32 w = YC(y0, 0, 1);
     S.y0 += 2;
     *(u32*)S.dst0 = w;
     w = YCN(w, y1, 0, 1);
     S.y1 += 2;
     *(u32*)S.dst1 = w;
     S.dst0 += 4;
     S.dst1 += 4;)

static BLITS blitsyuy2 ALIGN32 = {
    2,
    { 2, YUY2_4x2 },
    { 2, YUY2_4x2 },
    { 2, YUY2_m_4x2 },
    { 2, YUY2_x2_4x2 },
    { 2, YUY2_x2_4x2 },
    { 2, YUY2_mx2_4x2 },
    dounalignedYUY2row,
    dounalignedYUY2col,
    dounalignedYUY2rowm,
    dounalignedYUY2colm,
    dounalignedYUY2row2w,
    dounalignedYUY2col2w,
    dounalignedYUY2rowm2w,
    dounalignedYUY2colm2w,
    dounalignedYUY2row2h,
    dounalignedYUY2col2h,
    dounalignedYUY2rowm2h,
    dounalignedYUY2colm2h,
    dounalignedYUY2row2wh,
    dounalignedYUY2col2wh,
    dounalignedYUY2rowm2wh,
    dounalignedYUY2colm2wh
};

extern "C" void YUV_blit_YUY2(void* dest, u32 destx, u32 desty, s32 pitch, u8* src, u32 srcx, u32 srcy,
                    u32 srcw, u32 srch, u32 width, u32 height, u32 flags)
{
    if (((u32)dest & 3) == 2)
    {
        destx++;
        dest = (void*)((u32)dest & ~3);
    }
    if (destx & 1)
    {
        if (srcx & 1)
            srcx++;
        destx++;
        srcw--;
    }
    else if (srcx & 1)
    {
        srcx++;
        srcw--;
    }
    if (srcw & 1)
        srcw--;

    YUV_blit(dest, destx, desty, pitch, src, srcx, srcy, srcw, srch, width, height, flags, 0, &blitsyuy2);
}

extern "C" void YUV_blit_32bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                    u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                    u32 flags)
{
    YUV_blit_mask(dest, destx, desty, pitch, mask, mpitch, src, srcx, srcy, srcw, srch, width, height,
                  flags, 0, &blits32);
}

extern "C" void YUV_blit_32abpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                    u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height, u8* alpha,
                    u32 flags)
{
    YUV_blit_mask(dest, destx, desty, pitch, mask, mpitch, src, srcx, srcy, srcw, srch, width, height,
                  flags, alpha, &blits32a);
}

extern "C" void YUV_blit_16bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                    u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                    u32 flags)
{
    YUV_blit_mask(dest, destx, desty, pitch, mask, mpitch, src, srcx, srcy, srcw, srch, width, height,
                  flags, 0, &blits16);
}

extern "C" void YUV_blit_16a4bpp_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                    u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height, u8* alpha,
                    u32 flags)
{
    YUV_blit_mask(dest, destx, desty, pitch, mask, mpitch, src, srcx, srcy, srcw, srch, width, height,
                  flags, alpha, &blits16a4);
}

extern "C" void YUV_blit_YUY2_mask(void* dest, u32 destx, u32 desty, s32 pitch, u8* mask, u32 mpitch,
                    u8* src, u32 srcx, u32 srcy, u32 srcw, u32 srch, u32 width, u32 height,
                    u32 flags)
{
    YUV_blit_mask(dest, destx, desty, pitch, mask, mpitch, src, srcx, srcy, srcw, srch, width, height,
                  flags, 0, &blitsyuy2);
}
