#line 2 "c:/ad/jack/src/elem/rancid/gamecube/rancid.cpp"
// The GameCube renderer's core: video and GX setup, the frame buffers and the end of a frame,
// fog, the viewport, render targets (copies of the frame buffer into textures), vertex formats and
// descriptions, indexed and display list drawing (with vertex lighting or environment mapping
// computed on the CPU into two rotating scratch buffers), and the GX verify callback's report.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);

extern "C" {
struct GXColor {
    unsigned char r, g, b, a;
};
struct GXRenderModeObj {
    int unk0;
    unsigned short fbWidth;
    unsigned short efbHeight;
    unsigned short xfbHeight;
    unsigned short viXOrigin;
    unsigned short viYOrigin;
    unsigned short viWidth;
    unsigned short viHeight;
    char unk12[0x2A];
};
struct GXFifoObj;
extern GXRenderModeObj GXNtsc480Int;
extern GXRenderModeObj GXNtsc480Prog;
extern GXRenderModeObj GXMpal480Int;
extern GXRenderModeObj GXPal528Int;
extern GXRenderModeObj GXEurgb60Hz480Int;
void OSReport(const char* fmt, ...);
void OSPanic(const char* file, int line, const char* fmt, ...);
void VIInit();
void VIConfigure(const GXRenderModeObj* rm);
void VIFlush();
void VIWaitForRetrace();
void VISetBlack(int black);
void VISetNextFrameBuffer(void* fb);
GXFifoObj* GXInit(void* base, unsigned long size);
void GXSetFog(int type, float startz, float endz, float nearz, float farz, GXColor color);
void GXSetZMode(unsigned char compare, int func, unsigned char update);
void GXSetZCompLoc(unsigned char before);
void GXSetDispCopyGamma(int gamma);
void GXSetDrawDoneCallback(void (*cb)());
unsigned short GXGetNumXfbLines(unsigned short efbHeight, float yScale);
void GXSetViewport(float x, float y, float w, float h, float n, float f);
void GXSetScissor(unsigned long x, unsigned long y, unsigned long w, unsigned long h);
void GXSetScissorBoxOffset(int x, int y);
void GXSetTexCopySrc(unsigned short x, unsigned short y, unsigned short w, unsigned short h);
void GXSetTexCopyDst(unsigned short w, unsigned short h, int fmt, unsigned char mipmap);
void GXCopyTex(void* dest, unsigned char clear);
void GXInvalidateTexAll();
void GXSetDispCopySrc(unsigned short x, unsigned short y, unsigned short w, unsigned short h);
void GXSetDispCopyDst(unsigned short w, unsigned short h);
void GXSetCopyClear(GXColor color, unsigned long z);
void GXSetCopyClamp(int clamp);
void GXCopyDisp(void* dest, unsigned char clear);
void GXDrawDone();
void GXWaitDrawDone();
void GXFlush();
void GXSetVtxAttrFmt(int fmt, int attr, int cnt, int type, unsigned char frac);
void GXClearVtxDesc();
void GXSetVtxDescv(const void* list);
void GXSetArray(int attr, const void* base, unsigned char stride);
void GXBegin(int type, int fmt, unsigned short n);
void GXSetClipMode(int mode);
void GXCallDisplayList(const void* list, unsigned long size);
void GXSetDrawSync(unsigned short token);
unsigned short GXReadDrawSync();
unsigned long GXGetTexBufferSize(unsigned short w, unsigned short h, unsigned long fmt, unsigned char mipmap,
                                 unsigned char maxLod);
void PPCSync();
void DCFlushRangeNoSync(void* p, unsigned long n);
void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
}

union Union_CC008000 {
    float f;
    unsigned long u;
    unsigned short h;
};

// the graphics FIFO, as a member of the processor interface's registers (elem/unk_8015FB00.cpp)
struct Struct_CC000000 {
    char pad[0x8000];
    Union_CC008000 unk8000;
};

#define GX_FIFO (((volatile Struct_CC000000*)0xCC000000)->unk8000)

// the SDK's immediate-mode vertex writes
static inline void GXPosition3f32(float x, float y, float z)
{
    GX_FIFO.f = x;
    GX_FIFO.f = y;
    GX_FIFO.f = z;
}
static inline void GXNormal3f32(float x, float y, float z)
{
    GX_FIFO.f = x;
    GX_FIFO.f = y;
    GX_FIFO.f = z;
}
static inline void GXColor1u32(unsigned long c) { GX_FIFO.u = c; }
static inline void GXTexCoord2f32(float s, float t)
{
    GX_FIFO.f = s;
    GX_FIFO.f = t;
}
static inline void GXPosition1x16(unsigned short i) { GX_FIFO.h = i; }
static inline void GXNormal1x16(unsigned short i) { GX_FIFO.h = i; }
static inline void GXColor1x16(unsigned short i) { GX_FIFO.h = i; }
static inline void GXTexCoord1x16(unsigned short i) { GX_FIFO.h = i; }

// a direct vertex
struct Struct_80166620 {
    float unk0;
    float unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    unsigned long unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
};

extern "C" int fn_801967E8(const char* expr, const char* msg, const char* file, int line);  // a failed assert
void* fn_8018BA84(unsigned long align, unsigned long size, const char* file, int line);  // aligned alloc
void fn_8018BAD8(void* p);  // aligned free
extern "C" int fn_8013C274(int x, int align);  // rounds up
int fn_80164840(int fmt);
void fn_801605C4();
void fn_80160FD0();
void fn_801645E8();
void fn_80164574(void* t);
void fn_8016AD5C();
void fn_8016ABFC(float a, const Vec& v);
void fn_8016AFD8(int a, int b, int c, int d);
void fn_8016AFFC(int a, int b, int c, int d);
void fn_8016B020(void* palette, void* skin);
void fn_8016B9C0();
extern "C" {
// the reflection vectors (hand-written assembly, elem/unk_8016C46C.cpp)
void fn_8016C46C(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void fn_8016C600(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void fn_8016C76C(const Vec* eye, const unsigned short* idx, const void* pos, const void* nrm, void* dst, int n,
                 const float m[4][4], int kind);
}
struct Struct_8015D6A8;
int fn_8015D6A8(Struct_8015D6A8* v, int mode);
void fn_8018F144(const Mat& m, Mat& out);  // inverse

// A texture resource made at run time
// A self-relative pointer (1: none)
struct Struct_80166F34_Ptr {
    void* fn_80166F34_inline() const { return unk0 == 1 ? 0 : (char*)this + unk0; }
    void fn_80166F34_inline2(void* p)
    {
        if (p) {
            unk0 = (char*)p - (char*)this;
        } else {
            unk0 = 1;
        }
    }

    int unk0;
};

struct Struct_80166F34 {
    void* unk0;
    int unk4;
    unsigned char unk8;  // format
    unsigned char unk9;
    unsigned char unkA;
    unsigned char unkB;
    unsigned short unkC;  // width
    unsigned short unkE;  // height
    int unk10;
    Struct_80166F34_Ptr unk14;  // its image
};

// The display (its mode is elem/unk_8015D6A8.cpp's)
struct Struct_8037F3CC {
    void* unk0;
    int unk4;
    int unk8;
    int unkC;
    int unk10;  // the mode
    int unk14;  // width
    int unk18;  // height
    int unk1C;
    int unk20;
    int unk24;  // progressive
    int unk28;
    int unk2C;
    int unk30;
    int unk34;  // render to texture
    int unk38;  // a copy of the frame for refraction
    int unk3C;
    int unk40;
};

// The display: its mode, flags and render mode
class Class_8037F3CC : public Struct_8037F3CC {
public:
    Class_8037F3CC()
    {
        unk34 = 0;
        unk38 = 0;
        unk3C = 1;
        unk40 = 0;
        fn_8015D6A8((Struct_8015D6A8*)this, 0);  // (Struct_8037F3CC is this file's view of it)
    }

    GXRenderModeObj unk44;
};

// The viewport
struct Struct_8037F44C {
    Struct_8037F44C()
    {
        unk0[0] = 0.0f;
        unk0[1] = 0.0f;
        unk0[2] = 0.0f;
        unk0[3] = 0.0f;
    }

    float unk0[4];
};

// The display's size
struct Struct_803C033C {
    Struct_803C033C(float x, float y)
    {
        unk0 = x;
        unk4 = y;
    }

    float unk0;
    float unk4;
};

// The frame buffers and the FIFO
struct Struct_8037F45C {
    Struct_8037F45C()
    {
        unk0 = fn_8013C274(0x280, 0x10);
        unk4 = GXGetNumXfbLines(0x210, 1.0f);
        unk8 = unk0 * unk4 * 2;
        unkC[0] = fn_8018BA84(0x20, unk8, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        unkC[1] = fn_8018BA84(0x20, unk8, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        unk14 = fn_8018BA84(0x20, 0x80000, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        memset(unkC[0], 0, unk8);
        memset(unkC[1], 0, unk8);
    }
    ~Struct_8037F45C()
    {
        fn_8018BAD8(unk14);
        fn_8018BAD8(unkC[1]);
        fn_8018BAD8(unkC[0]);
    }

    int unk0;  // stride
    int unk4;  // lines
    unsigned long unk8;  // size
    void* unkC[2];  // the frame buffers
    void* unk14;  // the FIFO
};

Vec lbl_8037F094;  // the eye
float lbl_8037F0A0[4][4];
float lbl_8037F0B0[4][4];
float lbl_8037F0F0[4][4];  // the model
float lbl_8037F130[4][4];  // the view
float lbl_8037F3B0[4][4];
int lbl_8037F3BC[4];  // statistics: triangles, vertices, textures, texture size
Class_8037F3CC lbl_8037F3CC;
Struct_8037F44C lbl_8037F44C;
Struct_803C033C lbl_803C033C(0.0f, 0.0f);  // (in .sbss)
Struct_8037F45C lbl_8037F45C;
extern Vec4 lbl_80389154;
extern Vec4 lbl_80389164;  // the background color
Vec4 lbl_8037F474 = lbl_80389164;  // the clear color in use
Vec4 lbl_8037F484 = lbl_80389164;  // the clear color
float lbl_8037F494[4];  // the viewport before a render target
Vec4 lbl_8037F4A4;  // a render target's clear color
int lbl_803BF26C = 0;
int lbl_803BF270 = 0;  // vertex lighting: 0 none, 1-2 lit, 3 environment mapped
void* lbl_803BF278 = 0;
void* lbl_803BF27C = 0;  // computed texture coordinates
void* lbl_803BF280 = 0;  // computed colors
Struct_80166F34* lbl_803BF288 = 0;  // the render target
int lbl_803BF28C = 0;
int lbl_803BF290 = 0;
Struct_80166F34* lbl_803BF294 = 0;  // the copy of the frame
Struct_80166F34* lbl_803BF298 = 0;
int lbl_803BF29C = 0;
float lbl_803BF2A0 = 0.0f;
unsigned long lbl_803BF2A4 = 0;  // the last GX verify message
unsigned long lbl_803BF2A8 = 0;  // its repeats
int lbl_803BF2AC = 0;  // a draw is pending
unsigned short lbl_803BF2B0 = 0;  // the scratch buffer in use
unsigned short lbl_803BF2B2 = 0;  // draw sync token
int lbl_803BF2B4 = 0;
GXFifoObj* lbl_803C032C;
int lbl_803C0344;  // the frame buffer drawn to
void* lbl_803C034C[2];  // scratch buffers
int lbl_803C0354;  // the scratch buffer's use
int lbl_803C0358;  // its size
extern unsigned char lbl_803C0906;
extern int lbl_803C0908;
extern unsigned char lbl_803C090C;
extern unsigned char lbl_803C0905;
extern int lbl_803C091C;  // clip mode
extern int lbl_803C0348;
extern const void* lbl_803C0920;  // the vertex description
extern const unsigned char lbl_8023E748[];
extern const unsigned char lbl_8023E778[];
extern const unsigned char lbl_8023E7A8[];
extern const unsigned char lbl_8023E7D8[];
extern const unsigned char lbl_8023E800[];
extern const unsigned char lbl_8023E828[];
extern const int lbl_802B14A8[];  // primitives
// the SDK's vertex attribute format list entry
struct GXVtxAttrFmtList {
    int attr;
    int cnt;
    int type;
    unsigned char frac;
};
extern const GXVtxAttrFmtList* const lbl_802B148C[7];  // vertex formats
extern const int lbl_8023E960[];  // vertex formats

static inline int fn_80164910_inline(float c)  // a color component as a byte
{
    int i = (int)floor(c * 256.0f);
    int v;
    if (i > 0) {
        v = 0xFF;
        if (v > i) {
            v = i;
        }
    } else {
        v = 0;
    }
    return v;
}

static inline GXColor fn_80164910_inline2(const Vec4& c)
{
    GXColor g;
    g.r = fn_80164910_inline(c.unk0);
    g.g = fn_80164910_inline(c.unk4);
    g.b = fn_80164910_inline(c.unk8);
    g.a = fn_80164910_inline(c.unkC);
    return g;
}

void* fn_80169464(int size);  // takes scratch memory

void fn_80164910()
{
    // NON-MATCHING: first draft
    GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, fn_80164910_inline2(lbl_80389164));
}

void fn_80164A84(float start, float end, const Vec4& color)
{
    // NON-MATCHING: first draft
    extern int* lbl_803C0304;  // "render/fog"
    if (end > 0.0f && lbl_803C0304[1]) {
        GXSetFog(2, start, end, 0.1f, 1000.0f, fn_80164910_inline2(color));
    } else {
        GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, fn_80164910_inline2(lbl_80389164));
    }
}

void fn_80164D7C(int level, unsigned long id, const char* msg)
{
    // NON-MATCHING: first draft
    if (id == lbl_803BF2A4) {
        lbl_803BF2A8++;
        if (lbl_803BF2A8 % 500 == 0) {
            OSReport("   ... %d duplicate%s suppressed\n", lbl_803BF2A8, !(lbl_803BF2A8 < 2) ? "s" : "");
        }
        return;
    }
    if (lbl_803BF2A8) {
        OSReport("   ... %d duplicate%s suppressed\n", lbl_803BF2A8, !(lbl_803BF2A8 < 2) ? "s" : "");
    }
    lbl_803BF2A8 = 0;
    const char* l;
    switch (level) {
    case 0:
        l = "NONE";
        break;
    case 1:
        l = "SEVERE";
        break;
    case 2:
        l = "MEDIUM";
        break;
    case 3:
        l = "ALL";
        break;
    default:
        l = "<unknown>";
        break;
    }
    lbl_803BF2A4 = id;
    char buf[260];
    sprintf(buf, "GXvf/%d %s: ", id, l);
    int n = strlen(buf);
    int w = n;
    if (w < 0x3C) {
        w = 0x3C;
    }
    int left = strlen(msg);
    int k = w + 0x14 - n;
    if (left < k) {
        k = left;
    }
    OSReport("%s%.*s\n", buf, k, msg);
    for (left -= k; left; left -= k) {
        msg += k;
        k = w + 0x14 - n;
        if (left < k) {
            k = left;
        }
        OSReport("%*s%.*s\n", n, "", k, msg);
    }
}

void fn_80165518(const float* v);
void fn_801659E8();
void fn_80169264();
void fn_80169550();
void fn_801696CC();
unsigned short fn_80169784(short x, short a);
Struct_80166F34* fn_80166F34(unsigned short w, unsigned short h, int fmt);

void fn_80164F74(float gamma, const Struct_8037F3CC* mode)
{
    // NON-MATCHING: first draft
    fn_8016AD5C();
    (Struct_8037F3CC&)lbl_8037F3CC = *mode;
    switch (lbl_8037F3CC.unk10) {
    case 0:
    case 1:
    case 3:
        lbl_8037F3CC.unk44 = GXNtsc480Int;
        if (lbl_8037F3CC.unk14 < 0x280) {
            lbl_8037F3CC.unk44.viXOrigin += (0x280 - lbl_8037F3CC.unk14) >> 1;
        }
        if (lbl_8037F3CC.unk18 < 0x1E0) {
            lbl_8037F3CC.unk44.viYOrigin += (0x1E0 - lbl_8037F3CC.unk18) >> 1;
        }
        break;
    case 4:
        lbl_8037F3CC.unk44 = GXMpal480Int;
        if (lbl_8037F3CC.unk14 < 0x280) {
            lbl_8037F3CC.unk44.viXOrigin += (0x280 - lbl_8037F3CC.unk14) >> 1;
        }
        if (lbl_8037F3CC.unk18 < 0x1E0) {
            lbl_8037F3CC.unk44.viYOrigin += (0x1E0 - lbl_8037F3CC.unk18) >> 1;
        }
        break;
    case 5:
        lbl_8037F3CC.unk44 = GXEurgb60Hz480Int;
        if (lbl_8037F3CC.unk14 < 0x280) {
            lbl_8037F3CC.unk44.viXOrigin += (0x280 - lbl_8037F3CC.unk14) >> 1;
        }
        if (lbl_8037F3CC.unk18 < 0x1E0) {
            lbl_8037F3CC.unk44.viYOrigin += (0x1E0 - lbl_8037F3CC.unk18) >> 1;
        }
        break;
    case 2:
        lbl_8037F3CC.unk44 = GXPal528Int;
        if (lbl_8037F3CC.unk14 < 0x280) {
            lbl_8037F3CC.unk44.viXOrigin += (0x280 - lbl_8037F3CC.unk14) >> 1;
        }
        if (lbl_8037F3CC.unk18 < 0x210) {
            lbl_8037F3CC.unk44.viYOrigin += (0x210 - lbl_8037F3CC.unk18) >> 1;
        }
        break;
    case 6:
        lbl_8037F3CC.unk44 = lbl_8037F3CC.unk24 ? GXNtsc480Int : GXNtsc480Prog;
        if (lbl_8037F3CC.unk14 < 0x280) {
            lbl_8037F3CC.unk44.viXOrigin += (0x280 - lbl_8037F3CC.unk14) >> 1;
        }
        if (lbl_8037F3CC.unk18 < 0x1E0) {
            lbl_8037F3CC.unk44.viYOrigin += (0x1E0 - lbl_8037F3CC.unk18) >> 1;
        }
        break;
    }
    lbl_8037F44C.unk0[2] = lbl_8037F3CC.unk14;
    lbl_8037F44C.unk0[0] = 0.0f;
    lbl_8037F44C.unk0[1] = 0.0f;
    lbl_8037F44C.unk0[3] = lbl_8037F3CC.unk18;
    lbl_8037F3CC.unk44.fbWidth = lbl_8037F3CC.unk14;
    lbl_8037F3CC.unk44.efbHeight = lbl_8037F3CC.unk18;
    lbl_803C033C.unk0 = lbl_8037F44C.unk0[2];
    lbl_803C033C.unk4 = lbl_8037F44C.unk0[3];
    __typeof__(lbl_8037F3CC.unk44)& r = lbl_8037F3CC.unk44;
    r.xfbHeight = GXGetNumXfbLines(lbl_8037F3CC.unk18, 1.0f);
    r.viWidth = lbl_8037F3CC.unk14;
    r.viHeight = lbl_8037F3CC.unk18;
    if (lbl_8037F3CC.unk34) {
        lbl_803BF294 = fn_80166F34(0x100, 0x100, 0x11);
    }
    fn_801696CC();
    if ((unsigned long)(fn_80169784(lbl_8037F3CC.unk44.fbWidth, 0x10) * lbl_8037F3CC.unk44.xfbHeight * 2) > lbl_8037F45C.unk8 &&
        fn_801967E8("fbSize <= s_frameBuffers.m_sizeMax", "Display is too big for pre-allocated frame buffers",
                    __FILE__, 0x1F1) == 1) {
        OSPanic(__FILE__, 0x1F1, "");
    }
    lbl_803C0344 = 0;
    VIInit();
    VIConfigure(&lbl_8037F3CC.unk44);
    VIFlush();
    VIWaitForRetrace();
    VISetBlack(0);
    lbl_803C032C = GXInit(lbl_8037F45C.unk14, 0x80000);
    if (lbl_803C0906 != 1 || lbl_803C0908 != 3 || lbl_803C090C != 1) {
        lbl_803C090C = 1;
        lbl_803C0906 = 1;
        lbl_803C0908 = 3;
        GXSetZMode(1, 3, 1);
    }
    if (lbl_803C0905 != 1) {
        lbl_803C0905 = 1;
        GXSetZCompLoc(1);
    }
    fn_801659E8();
    fn_80169550();
    int g = 0;
    if (gamma != 1.0f) {
        if (gamma == 1.7f) {
            g = 1;
        } else if (gamma == 2.2f) {
            g = 2;
        }
    }
    GXSetDispCopyGamma(g);
    GXSetDrawDoneCallback(fn_80169264);
}

void fn_80165518(const float* v)
{
    lbl_8037F44C.unk0[0] = v[0];
    lbl_8037F44C.unk0[1] = v[1];
    lbl_8037F44C.unk0[2] = v[2];
    lbl_8037F44C.unk0[3] = v[3];
    GXSetViewport((int)lbl_8037F44C.unk0[0], (int)lbl_8037F44C.unk0[1], (int)lbl_8037F44C.unk0[2], (int)lbl_8037F44C.unk0[3], 0.0f, 1.0f);
    GXSetScissorBoxOffset(-(int)lbl_8037F44C.unk0[0], -(int)lbl_8037F44C.unk0[1]);
    GXSetScissor(0, 0, (int)lbl_8037F44C.unk0[2], (int)lbl_8037F44C.unk0[3]);
}

int fn_8016569C(int clear)
{
    // NON-MATCHING: first draft
    if (lbl_8037F3CC.unk34) {
        int x = (int)lbl_8037F44C.unk0[2] - lbl_803BF294->unkC * 2;
        GXSetTexCopySrc(x / 2, 0, lbl_803BF294->unkC * 2, lbl_803BF294->unkE * 2);
        GXSetTexCopyDst(lbl_803BF294->unkC, lbl_803BF294->unkE, fn_80164840(lbl_803BF294->unk8), 1);
        GXCopyTex(lbl_803BF294->unk14.fn_80166F34_inline(), 0);
        GXInvalidateTexAll();
    }
    PPCSync();
    lbl_803C0344 ^= 1;
    if (lbl_803C0906 != 1 || lbl_803C0908 != 3 || lbl_803C090C != 1) {
        lbl_803C090C = 1;
        lbl_803C0906 = 1;
        lbl_803C0908 = 3;
        GXSetZMode(1, 3, 1);
    }
    GXSetDispCopySrc(0, 0, lbl_8037F3CC.unk44.fbWidth, lbl_8037F3CC.unk44.efbHeight);
    GXSetDispCopyDst(lbl_8037F3CC.unk44.fbWidth, lbl_8037F3CC.unk44.xfbHeight);
    GXSetCopyClear(fn_80164910_inline2(lbl_8037F484), 0xFFFFFF);
    if (clear && lbl_803BF290) {
        lbl_8037F474 = lbl_8037F484;
        lbl_803BF28C = 3;
    } else {
        lbl_803BF28C = 0;
        clear = 0;
    }
    GXCopyDisp(lbl_8037F45C.unkC[lbl_803C0344], clear);
    GXDrawDone();
    GXFlush();
    VISetNextFrameBuffer(lbl_8037F45C.unkC[lbl_803C0344]);
    VIFlush();
    VIWaitForRetrace();
    lbl_803BF26C = 0;
    lbl_803BF2AC = 1;
    extern int lbl_803BF268;
    lbl_803BF268++;
    return 0;
}

void fn_80165AD8(int n, int kind, const void* v, int direct);

// the vertex formats' cached state (elem/rancid)
struct Struct_803BD8B0 {
    int unk0;  // count
    int unk4;  // type
    unsigned char unk8;  // fraction
    char unk9[0x3];
};

extern Struct_803BD8B0 lbl_803BD8B0[8][26];  // per format and attribute (elem/unk_8016AD5C.cpp)

static inline void fn_801659E8_inline(int fmt, int attr, int cnt, int type, unsigned char frac)
{
    Struct_803BD8B0* s = &lbl_803BD8B0[fmt][attr];
    if (s->unk0 != cnt || s->unk4 != type || s->unk8 != frac) {
        s->unk0 = cnt;
        s->unk4 = type;
        s->unk8 = frac;
        GXSetVtxAttrFmt(fmt, attr, cnt, type, frac);
    }
}

void fn_801659E8()
{
    // NON-MATCHING: first draft
    for (int fmt = 0; fmt < 7; fmt++) {
        const GXVtxAttrFmtList* a = lbl_802B148C[fmt];
        if (a) {
            for (; a->attr != 0xFF; a++) {
                fn_801659E8_inline(fmt, a->attr, a->cnt, a->type, a->frac);
            }
        }
    }
    fn_80165AD8(0, 0, 0, 1);
}

static inline void fn_80165AD8_inline(const void* desc)  // sets the vertex description
{
    if (!(lbl_803C0920 != desc)) {
        return;
    }
    lbl_803C0920 = desc;
    GXClearVtxDesc();
    GXSetVtxDescv(desc);
}

void fn_80168BD0(int n, const void* v, int kind);

void fn_80165AD8(int n, int kind, const void* v, int direct)
{
    // NON-MATCHING: first draft
    if (kind == 0) {
        if (lbl_803BF270) {
            lbl_803BF27C = fn_80169464((((n + 1) * 8 & ~0xF) + 0x1F) & ~0x1F);
            fn_80168BD0(n, v, 0);
        }
        if (direct) {
            fn_80165AD8_inline(lbl_8023E7A8);
        } else {
            fn_80165AD8_inline(lbl_8023E748);
            GXSetArray(9, v, 0x2C);
            GXSetArray(10, (const char*)v + 0xC, 0x2C);
            GXSetArray(11, (const char*)v + 0x18, 0x2C);
            GXSetArray(13, (const char*)v + 0x1C, 0x2C);
            if (lbl_803BF270) {
                GXSetArray(14, lbl_803BF27C, 8);
            } else {
                GXSetArray(14, (const char*)v + 0x24, 0x2C);
            }
        }
        fn_801659E8_inline(lbl_8023E960[0], 9, 1, 4, 0);
        fn_801659E8_inline(lbl_8023E960[0], 10, 0, 4, 0);
        fn_801659E8_inline(lbl_8023E960[0], 13, 1, 4, 0);
        fn_801659E8_inline(lbl_8023E960[0], 14, 1, 4, 0);
    } else if (kind != 1 && kind == 2) {
        if (direct) {
            fn_80165AD8_inline(lbl_8023E800);
        } else {
            fn_80165AD8_inline(lbl_8023E7D8);
            GXSetArray(9, v, 0x30);
            GXSetArray(10, (const char*)v + 0x10, 0x30);
            GXSetArray(13, (const char*)v + 0x20, 0x30);
            if (lbl_803BF270) {
                GXSetArray(14, lbl_803BF27C, 8);
            } else {
                GXSetArray(14, (const char*)v + 0x28, 0x30);
            }
        }
    }
}

// an inline: fn_80165AD8 calls its out-of-line copy, the later functions inline it
inline void* fn_80169464(int size)
{
    if (size > lbl_803C0358 && fn_801967E8("size <= gBufferSize", 0, __FILE__, 0x5C8) == 1) {
        OSPanic(__FILE__, 0x5C8, "");
    }
    size = (size + 0x1F) & ~0x1F;
    if (size > lbl_803C0358 - lbl_803C0354) {
        GXSetDrawSync(lbl_803BF2B2);
        GXFlush();
        while ((lbl_803BF2B2 - GXReadDrawSync()) > 1) {
        }
        lbl_803BF2B2++;
        lbl_803C0354 = 0;
        lbl_803BF2B0 = (lbl_803BF2B0 + 1) & 1;
    }
    void* p = ((char*)lbl_803C034C[lbl_803BF2B0]) + lbl_803C0354;
    lbl_803C0354 += size;
    return p;
}

// A display list mesh
struct Struct_80165E7C {
    int unk0;  // positions (self-relative offsets)
    int unk4;  // normals
    int unk8;  // colors
    int unkC;  // texture coordinates
    int unk10;
    unsigned char unk14;  // the position format
    unsigned char unk15;  // the texture coordinates' formats
    unsigned char unk16;
};

extern const unsigned char lbl_8023E67C[][8];  // position formats: type, stride, fraction
extern const unsigned char lbl_8023E694[][8];  // texture coordinate formats

void fn_80167674(Struct_80165E7C* m, const void* list, const void* b, int fmt);
void fn_80167B30(Struct_80165E7C* m, const void* list, const void* b, int fmt);

static inline const void* fn_80165E7C_inline(const int* off)  // a self-relative offset
{
    const void* p;
    if (*off == 1) {
        p = 0;
    } else {
        p = (const char*)off + *off;
    }
    return p;
}

void fn_80165E7C(int a, int b, Struct_80165E7C* m, const void* list, const void* c)
{
    // NON-MATCHING: first draft
    switch (lbl_803BF270) {
    case 0:
        break;
    case 1:
    case 2:
        fn_80167674(m, list, c, m->unk14);
        break;
    case 3:
        fn_80167B30(m, list, c, m->unk14);
        break;
    }
    if (lbl_803BF270 == 3) {
        fn_80165AD8_inline(lbl_8023E778);
    } else {
        fn_80165AD8_inline(lbl_8023E748);
    }
    const unsigned char* pf = lbl_8023E67C[m->unk14];
    const unsigned char* t0 = lbl_8023E694[m->unk15];
    const unsigned char* t1 = lbl_8023E694[m->unk16];
    GXSetArray(9, fn_80165E7C_inline(&m->unk0), pf[4]);
    fn_801659E8_inline(lbl_8023E960[0], 9, 1, *(const int*)pf, pf[5]);
    switch (lbl_803BF270) {
    case 0:
        GXSetArray(10, fn_80165E7C_inline(&m->unk4), 3);
        GXSetArray(11, fn_80165E7C_inline(&m->unk8), 4);
        GXSetArray(13, fn_80165E7C_inline(&m->unkC), t0[4]);
        GXSetArray(14, fn_80165E7C_inline(&m->unk10), t1[4]);
        fn_801659E8_inline(lbl_8023E960[0], 10, 0, 1, 6);
        fn_801659E8_inline(lbl_8023E960[0], 13, 1, *(const int*)t0, t0[5]);
        fn_801659E8_inline(lbl_8023E960[0], 14, 1, *(const int*)t1, t1[5]);
        break;
    case 1:
    case 2:
        GXSetArray(10, fn_80165E7C_inline(&m->unk4), 3);
        GXSetArray(11, fn_80165E7C_inline(&m->unk8), 4);
        GXSetArray(13, fn_80165E7C_inline(&m->unkC), t0[4]);
        GXSetArray(14, lbl_803BF27C, 8);
        fn_801659E8_inline(lbl_8023E960[0], 10, 0, 1, 6);
        fn_801659E8_inline(lbl_8023E960[0], 13, 1, *(const int*)t0, t0[5]);
        fn_801659E8_inline(lbl_8023E960[0], 14, 1, 4, 0);
        break;
    case 3:
        GXSetArray(11, lbl_803BF280, 4);
        GXSetArray(12, fn_80165E7C_inline(&m->unk8), 4);
        GXSetArray(13, lbl_803BF278, 8);
        GXSetArray(14, lbl_803BF27C, 8);
        fn_801659E8_inline(lbl_8023E960[0], 13, 1, 4, 0);
        fn_801659E8_inline(lbl_8023E960[0], 14, 1, 4, 0);
        break;
    }
}

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int kind, int type,
                 int direct);
struct Struct_80166870;
void fn_80166870(const Struct_80166870* skin);

// A draw call
struct Struct_80166508 {
    // NON-MATCHING: first draft
    unsigned short unk0;  // 1 skinned, 2 a display list, 4 direct
    short unk2;  // primitive
    int unk4;
    int unk8;
    int unkC;
    const void* unk10;
    const void* unk14;
    const float* unk18;
    int unk1C;
};

void fn_80166508(const Struct_80166508* d)
{
    // NON-MATCHING: first draft
    unsigned short f = d->unk0;
    if (f & 1) {
        fn_8016ABFC(d->unk18[0], Vec(0.0f, 0.0f, 0.0f));
        fn_80160FD0();
        if (lbl_803C091C != 1) {
            lbl_803C091C = 1;
            GXSetClipMode(1);
        }
        fn_80166870((const Struct_80166870*)d->unk14);
    } else {
        if (f & 2) {
            fn_8016ABFC(d->unk18[3], Vec(0.0f, 0.0f, 0.0f));
            fn_80160FD0();
            if (lbl_803C091C != lbl_803C0348) {
                lbl_803C091C = lbl_803C0348;
                GXSetClipMode(lbl_803C0348);
            }
            fn_80165E7C(d->unk8, d->unkC, (Struct_80165E7C*)d->unk14, d->unk10, (const void*)d->unk4);
            GXCallDisplayList(d->unk10, d->unk4);
            lbl_8037F3BC[0] += d->unk8;
        } else {
            fn_80166620(d->unk4, (const unsigned short*)d->unk10, d->unk8, d->unk14, d->unkC, d->unk2, (f >> 2) & 1);
        }
    }
}

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int kind, int type,
                 int direct)
{
    // NON-MATCHING: the address copies, the texture coordinates' registers
    fn_8016ABFC(1.0f, Vec(0.0f, 0.0f, 0.0f));
    fn_80160FD0();
    if (lbl_803C091C != lbl_803C0348) {
        lbl_803C091C = lbl_803C0348;
        GXSetClipMode(lbl_803C0348);
    }
    lbl_8037F3BC[0] += nVertices;
    fn_80165AD8(nVertices, kind, v, direct);
    if (kind == 0) {
        if (!direct) {
            GXBegin(lbl_802B14A8[type], lbl_8023E960[kind], nIndices);
            for (int i = 0; i < nIndices; i++) {
                GXPosition1x16(indices[i]);
                GXNormal1x16(indices[i]);
                GXColor1x16(indices[i]);
                GXTexCoord1x16(indices[i]);
                GXTexCoord1x16(indices[i]);
            }
        } else {
            const Struct_80166620* p = (const Struct_80166620*)v;
            GXBegin(lbl_802B14A8[type], lbl_8023E960[kind], nIndices);
            for (int i = 0; i < nIndices; i++) {
                GXPosition3f32(p[indices[i]].unk0, p[indices[i]].unk4, p[indices[i]].unk8);
                GXNormal3f32(p[indices[i]].unkC, p[indices[i]].unk10, p[indices[i]].unk14);
                GXColor1u32(p[indices[i]].unk18);
                GXTexCoord2f32(p[indices[i]].unk1C, p[indices[i]].unk20);
                if (lbl_803BF270) {
                    const float* t = (const float*)lbl_803BF27C + indices[i] * 2;
                    GXTexCoord2f32(t[0], t[1]);
                } else {
                    GXTexCoord2f32(p[indices[i]].unk24, p[indices[i]].unk28);
                }
            }
        }
    }
}

// A skinned mesh ('bmsh'): vertex groups on one matrix, on two with weights, and on several summed
// into the output, then the texture coordinates and the display list. Offsets are self-relative.
struct Struct_80166870_G1 {  // 0x10
    unsigned short unk0;
    unsigned short unk2;  // matrix
    unsigned short unk4;
    unsigned short unk6;  // number of vertices
    int unk8;             // positions and normals
    char unkC[0x3];
    unsigned char unkF;   // offset in the cache buffer
};

struct Struct_80166870_G2 {  // 0x18
    unsigned short unk0;
    unsigned short unk2;  // first matrix
    unsigned short unk4;
    unsigned short unk6;  // second matrix
    unsigned short unk8;
    unsigned short unkA;  // number of vertices
    int unkC;             // weights
    int unk10;            // positions and normals
    char unk14[0x3];
    unsigned char unk17;  // offset in the cache buffer
};

struct Struct_80166870_G3 {  // 0x14
    unsigned short unk0;
    unsigned short unk2;  // matrix
    unsigned short unk4;
    unsigned short unk6;  // number of vertices
    int unk8;
    int unkC;
    int unk10;
};

static inline const char* fn_80166870_inline(const int* p)  // a self-relative pointer
{
    return (const char*)p + *p;
}

// a counted list at a self-relative offset
template <class T>
struct Struct_80166870_List {
    const T& operator[](int i) const { return ((const T*)((const char*)&unk4 + unk4))[i]; }

    int unk0;  // count
    int unk4;
};

struct Struct_80166870 {
    Struct_80166870_List<Struct_80166870_G1> unk0;   // the single-matrix groups
    Struct_80166870_List<Struct_80166870_G2> unk8;   // the two-matrix groups
    Struct_80166870_List<Struct_80166870_G3> unk10;  // the summed groups
    int unk18;  // where the summed groups' output starts
    int unk1C;  // the positions and normals
    int unk20;  // the texture coordinates (two pairs per vertex)
    int unk24;  // number of vertices
    int unk28;  // the display list's size
    int unk2C;  // the display list
    char unk30[0x3];
    unsigned char unk33;  // the fixed-point scale of the positions
};


// The skinning tables (elem/unk_8016AD5C.cpp's layout)
struct Struct_8037F554 {  // 0x40
    float unk0[3][4];
    const void* unk30;
    void* unk34;
    unsigned short unk38;
    unsigned short unk3A;
    unsigned char unk3C;
    char unk3D[0x3];
};

struct Struct_80381AD4 {  // 0x74
    float unk0[3][4];
    float unk30[3][4];
    const void* unk60;
    const void* unk64;
    void* unk68;
    unsigned short unk6C;
    unsigned short unk6E;
    unsigned short unk70;
    unsigned char unk72;
    char unk73;
};

struct Struct_80385ECC {  // 0x44
    float unk0[3][4];
    const void* unk30;
    const void* unk34;
    void* unk38;
    const void* unk3C;
    unsigned short unk40;
    unsigned short unk42;
};

struct Struct_803886A4 {
    unsigned short unk0;
    unsigned short unk2;
    unsigned short unk4;
    unsigned char unk6;
    char unk7;
    void* unk8;
    void* unkC;
    void* unk10;
    void* unk14;  // the summed output
    unsigned long unk18;
    int unk1C;
    int unk20;
    float unk24;  // blends with the previous positions when positive
};

extern Struct_8037F554 lbl_8037F554[150];
extern Struct_80381AD4 lbl_80381AD4[150];
extern Struct_80385ECC lbl_80385ECC[150];
extern Struct_803886A4 lbl_803886A4;
extern float lbl_8037BAC8[256][4][3];  // the matrix palette

void fn_80166870(const Struct_80166870* skin)
{
    // NON-MATCHING: first draft
    int n = skin->unk0.unk0;
    if (150 < n) {
        n = 150;
    }
    lbl_803886A4.unk0 = n;
    n = skin->unk8.unk0;
    if (n > 150) {
        n = 150;
    }
    lbl_803886A4.unk2 = n;
    n = skin->unk10.unk0;
    if (n > 150) {
        n = 150;
    }
    lbl_803886A4.unk4 = n;
    unsigned int nv = (skin->unk24 + 1) & ~1;
    int size = (nv * 0xC + 0x1F) & ~0x1F;
    char* buf;
    if (!(!lbl_803BF270)) {
        int all = size + ((0x1F + (nv * 8)) & ~0x1F);
        buf = (char*)fn_80169464(all);
        lbl_803BF27C = buf + size;
    } else {
        buf = (char*)fn_80169464(size);
    }
    const char* pos = fn_80166870_inline(&skin->unk1C);
    for (int i = 0; i < lbl_803886A4.unk0; i++) {
        Struct_8037F554* d = &lbl_8037F554[i];
        const char* p = fn_80166870_inline(&skin->unk0[i].unk8);
        d->unk30 = p;
        d->unk34 = buf + (p - pos);
        d->unk38 = skin->unk0[i].unk2;
        d->unk3A = skin->unk0[i].unk6;
        d->unk3C = skin->unk0[i].unkF;
    }
    for (int i = 0; i < lbl_803886A4.unk2; i++) {
        Struct_80381AD4* d = &lbl_80381AD4[i];
        const char* p = fn_80166870_inline(&skin->unk8[i].unk10);
        d->unk60 = p;
        d->unk68 = buf + (p - pos);
        d->unk64 = fn_80166870_inline(&skin->unk8[i].unkC);
        d->unk6C = skin->unk8[i].unk2;
        d->unk6E = skin->unk8[i].unk6;
        d->unk70 = skin->unk8[i].unkA;
        d->unk72 = skin->unk8[i].unk17;
    }
    for (int i = 0; i < lbl_803886A4.unk4; i++) {
        Struct_80385ECC* d = &lbl_80385ECC[i];
        d->unk30 = fn_80166870_inline(&skin->unk10[i].unk8);
        d->unk38 = buf;
        d->unk34 = fn_80166870_inline(&skin->unk10[i].unkC);
        d->unk3C = fn_80166870_inline(&skin->unk10[i].unk10);
        d->unk40 = skin->unk10[i].unk2;
        d->unk42 = skin->unk10[i].unk6;
    }
    lbl_803886A4.unk6 = skin->unk33;
    lbl_803886A4.unk14 = buf + skin->unk18;
    lbl_803886A4.unk20 = 0;
    lbl_803886A4.unk1C = 0;
    lbl_803886A4.unk18 = skin->unk24 * 0xC - skin->unk18;
    if (lbl_803BF29C) {
        lbl_803886A4.unk24 = lbl_803BF2A0;
    } else {
        lbl_803886A4.unk24 = 0.0f;
    }
    fn_8016B020(lbl_8037BAC8, &lbl_803886A4);
    if (lbl_803BF270) {
        fn_80168BD0(nv, buf, 4);
    }
    fn_80165AD8_inline(lbl_8023E828);
    GXSetArray(9, buf, 0xC);
    GXSetArray(10, buf + 6, 0xC);
    GXSetArray(13, fn_80166870_inline(&skin->unk20), 0x10);
    if (lbl_803BF270) {
        GXSetArray(14, lbl_803BF27C, 8);
    } else {
        GXSetArray(14, fn_80166870_inline(&skin->unk20) + 8, 0x10);
    }
    fn_801659E8_inline(lbl_8023E960[1], 9, 1, 3, lbl_803886A4.unk6);
    fn_801659E8_inline(lbl_8023E960[1], 10, 0, 3, lbl_803886A4.unk6);
    DCFlushRangeNoSync(buf, skin->unk24 * 0xC);
    GXCallDisplayList(fn_80166870_inline(&skin->unk2C), skin->unk28);
    lbl_8037F3BC[1] += skin->unk24;
}

Struct_80166F34* fn_80166F34(unsigned short w, unsigned short h, int fmt)
{
    // NON-MATCHING: first draft
    Struct_80166F34* t = new Struct_80166F34;
    void* img = fn_8018BA84(0x20, GXGetTexBufferSize(w, h, fn_80164840(fmt), 0, 0), "c:/ad/jack/src/elem/bent/memdebug.h",
                            0x4E);
    t->unk0 = 0;
    t->unk8 = fmt;
    t->unkC = w;
    t->unkE = h;
    t->unk4 = 1;
    t->unk9 = 1;
    t->unkA = 1;
    t->unkB = 1;
    t->unk10 = 1;
    t->unk14.fn_80166F34_inline2(img);
    return t;
}

int fn_80167004(Struct_80166F34* t)
{
    // NON-MATCHING: first draft
    lbl_8037F494[0] = lbl_8037F44C.unk0[0];
    lbl_8037F494[3] = lbl_8037F44C.unk0[3];
    lbl_8037F494[1] = lbl_8037F44C.unk0[1];
    lbl_8037F494[2] = lbl_8037F44C.unk0[2];
    float v[4];
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = t->unkC;
    v[3] = t->unkE;
    lbl_803BF288 = t;
    fn_80165518(v);
    if (lbl_803BF2B4) {
        GXSetCopyClear(fn_80164910_inline2(lbl_8037F4A4), 0xFFFFFF);
        GXSetTexCopySrc(0, 0, lbl_803BF288->unkC, lbl_803BF288->unkE);
        GXSetTexCopyDst(lbl_803BF288->unkC, lbl_803BF288->unkE, fn_80164840(lbl_803BF288->unk8), 0);
        GXCopyTex(lbl_803BF288->unk14.fn_80166F34_inline(), 1);
        GXSetScissor(0, 0, lbl_803BF288->unkC - 1, lbl_803BF288->unkE - 1);
        lbl_803BF2B4 = 0;
    } else {
        GXSetCopyClear(fn_80164910_inline2(lbl_80389154), 0xFFFFFF);
        GXSetTexCopySrc(0, 0, lbl_803BF288->unkC, lbl_803BF288->unkE);
        GXSetTexCopyDst(lbl_803BF288->unkC, lbl_803BF288->unkE, fn_80164840(lbl_803BF288->unk8), 0);
        GXCopyTex(lbl_803BF288->unk14.fn_80166F34_inline(), 1);
        GXSetScissor(2, 2, lbl_803BF288->unkC - 5, lbl_803BF288->unkE - 5);
    }
    GXInvalidateTexAll();
    return 1;
}

void fn_80167464()
{
    // NON-MATCHING: first draft
    GXSetCopyClear(fn_80164910_inline2(lbl_80389164), 0xFFFFFF);
    GXSetTexCopySrc(0, 0, lbl_803BF288->unkC, lbl_803BF288->unkE);
    GXSetTexCopyDst(lbl_803BF288->unkC, lbl_803BF288->unkE, fn_80164840(lbl_803BF288->unk8), 0);
    GXCopyTex(lbl_803BF288->unk14.fn_80166F34_inline(), 1);
    lbl_803BF288 = 0;
    fn_80165518(lbl_8037F494);
    GXSetScissor(0, 0, (int)lbl_8037F494[2], (int)lbl_8037F494[3]);
    GXInvalidateTexAll();
}

void fn_80195D10(const Mat& m, const Vec& p, Vec4& out);  // transforms a point (with w)

static inline Mat operator*(const Mat& a, const Mat& b)
{
    Mat r;
    PSMTX44Concat(a.unk0, b.unk0, r.unk0);
    return r;
}

// the eye, transformed by the inverse of a view (inverted in place)
static inline Vec fn_80167674_inline(Mat& m)
{
    fn_8018F144(m, m);
    Vec r;
    fn_80195C18(m, lbl_8037F094, r);
    return Vec(r.unk0, r.unk4, r.unk8);
}

void fn_80167674(Struct_80165E7C* m, const void* list, const void* b, int fmt)
{
    // NON-MATCHING: first draft
    unsigned int n = (*(const unsigned short*)((const char*)list + 2) + 1) & ~1;
    unsigned long size = (n * 8 + 0x1F) & ~0x1F;
    lbl_803BF27C = fn_80169464(size);
    Mat view = *(const Mat*)lbl_8037F130;
    fn_80195D10(view, *(const Vec*)lbl_8037F3B0, *(Vec4*)view.unk0[3]);
    Mat inv = view;
    Vec eye = fn_80167674_inline(inv);
    Mat mv;
    if (lbl_803BF270 == 1) {
        mv = view;
    } else {
        mv = view * *(const Mat*)lbl_8037F0F0;
    }
    int kind = 0;
    switch (fmt) {
    case 0:
        fn_8016AFD8(0, 0, 0, 0);
        kind = 4;
        break;
    case 1:
        fn_8016AFD8(10, 7, 10, 7);
        kind = 2;
        break;
    case 2:
        fn_8016AFD8(10, 6, 10, 6);
        kind = 1;
        break;
    }
    fn_8016AFFC(6, 6, 6, 6);
    fn_8016C76C(&eye, (const unsigned short*)((const char*)list + 4), fn_80165E7C_inline(&m->unk0),
                fn_80165E7C_inline(&m->unk4), lbl_803BF27C, n >> 1, mv.unk0, kind);
    fn_8016AFD8(8, 4, 8, 4);
    DCFlushRangeNoSync(lbl_803BF27C, size);
}

// The water effect's parameters (set by the materials, elem/unk_801605F4.cpp): the first matrix's
// rows are the environment map's scale (and the fresnel term in z), the refraction's scale (and the
// waves' height and frequency), the environment map's offset, and the waves' direction and phase;
// the second's are the screen's scale (and the refraction's offset in z) and, in row 2, its offset
extern Mat lbl_8037F4B4;
extern Mat lbl_8037F4F4;
extern Vec4 lbl_8037F544;  // the color at full depth


// A 2D vector (texture coordinates). The original copies it as words: a user-written copy
// constructor makes it BLKmode.
class Class_80167B30_Vec2 {
public:
    Class_80167B30_Vec2() {}
    Class_80167B30_Vec2(float x, float y)
    {
        unk0 = x;
        unk4 = y;
    }
    Class_80167B30_Vec2(const Class_80167B30_Vec2& o)
    {
        unk0 = o.unk0;
        unk4 = o.unk4;
    }
    Class_80167B30_Vec2 operator*(float s) const { return Class_80167B30_Vec2(unk0 * s, s * unk4); }
    Class_80167B30_Vec2 operator*(const Class_80167B30_Vec2& o) const
    {
        return Class_80167B30_Vec2(unk0 * o.unk0, unk4 * o.unk4);
    }
    Class_80167B30_Vec2 operator+(const Class_80167B30_Vec2& o) const
    {
        return Class_80167B30_Vec2(unk0 + o.unk0, unk4 + o.unk4);
    }
    Class_80167B30_Vec2& operator*=(float s)
    {
        unk0 *= s;
        unk4 *= s;
        return *this;
    }

    float unk0;
    float unk4;
};

typedef Class_80167B30_Vec2 Vec2;

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.unk0 + b.unk0, a.unk4 + b.unk4, b.unk8 + a.unk8);
}

static inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return Vec4(a.unk0 - b.unk0, a.unk4 - b.unk4, a.unk8 - b.unk8, a.unkC - b.unkC);
}

static inline float fn_80167B30_inline3(const Vec& a, const Vec& b)  // dot
{
    return a.unk0 * b.unk0 + a.unk4 * b.unk4 + b.unk8 * a.unk8;
}

static inline float fn_80167B30_inline4(float a, float b)  // the smaller
{
    if (a <= b) {
        return a;
    }
    return b;
}

// One vertex: the refraction's and the environment map's texture coordinates and the color
static inline void fn_80167B30_inline2(const Mat& model, const Mat& mvp, const Vec& right, const Vec& up,
                                       const Vec& eye, const Vec4& white, const Vec4& delta, const Vec& p,
                                       float a, Vec2* t0, Vec2* t1, unsigned long* cl, int i)
{
    Vec w;
    fn_80195C18(model, p, w);
    Vec4 c;
    fn_80195D10(mvp, p, c);
    c.unkC = 1.0f / c.unkC;
    const Vec2& dir = *(const Vec2*)lbl_8037F4B4.unk0[3];
    float k = cosf((w.unk0 * dir.unk0 + w.unk4 * dir.unk4 + (*(lbl_8037F4B4.unk0 + 3))[2]) * lbl_8037F4B4.unk0[1][2]);
    Vec n;
    Vec2& g = (Vec2&)n;  // the slope
    g = dir * k;
    g *= lbl_8037F4B4.unk0[1][1];
    g *= a;
    float s = fn_80194800_inline(g.unk0 * g.unk0 + g.unk4 * g.unk4 + 1.0f);
    g *= s;
    n.unk8 = s;
    Vec d = w - eye;
    float l = d.fn_80194800_inline2();
    if (l != 0.0f) {
        d *= fn_80194800_inline(l);
    }
    float dot = fn_80167B30_inline3(d, n);
    Vec r = -(n * (2.0f * dot) - d);
    Vec2 e(fn_80167B30_inline3(right, r), fn_80167B30_inline3(up, r));
    Vec4 col;
    float f = -(fabsf(dot) * lbl_8037F4B4.unk0[0][2] - 1.0f);
    col.unkC = f * f;
    Vec2 env = e * *(const Vec2*)lbl_8037F4B4.unk0[0] + *(const Vec2*)lbl_8037F4B4.unk0[2];
    (Vec&)col = (const Vec&)delta * a + (const Vec&)white;
    e.unk4 += lbl_8037F4F4.unk0[0][2];
    Vec2 refr = e * *(const Vec2*)lbl_8037F4B4.unk0[1] * c.unkC;
    e = (const Vec2&)c * c.unkC + *(const Vec2*)lbl_8037F4F4.unk0[2];
    e = e * *(const Vec2*)lbl_8037F4F4.unk0[0] + refr;
    e.unk4 = fn_80167B30_inline4(e.unk4, 0.93359375f);
    t0[i] = e;
    t1[i] = env;
    cl[i] = fn_80164910_inline(col.unk0) << 24 | fn_80164910_inline(col.unk4) << 16 |
            fn_80164910_inline(col.unk8) << 8 | fn_80164910_inline(col.unkC);
}

// Environment mapping on the CPU for a list of vertices with 16-bit (format 1) or float (0) positions
void fn_80167B30(Struct_80165E7C* m, const void* list, const void* b, int fmt)
{
    // NON-MATCHING: first draft
    const unsigned short* e = (const unsigned short*)((const char*)list + 4);
    int n = *(const unsigned short*)((const char*)list + 2);
    unsigned long nv = (n + 1) & ~1;
    unsigned long t = (~0x1F) & (nv * 8 + 0x1F);
    unsigned long size = (t << 1) + ((nv * 4 + 0x1F) & ~0x1F);
    lbl_803BF278 = fn_80169464(size);
    lbl_803BF27C = (char*)lbl_803BF278 + t;
    lbl_803BF280 = (char*)lbl_803BF27C + t;
    const char* pos = (const char*)fn_80165E7C_inline(&m->unk0);
    const unsigned char* cols = (const unsigned char*)fn_80165E7C_inline(&m->unk8);
    Mat cam;
    ((const Quat*)lbl_8037F0A0)->fn_8018EDFC(lbl_8037F094, cam);
    Vec2* t0 = (Vec2*)lbl_803BF278;
    Vec2* t1 = (Vec2*)lbl_803BF27C;
    unsigned long* cl = (unsigned long*)lbl_803BF280;
    Vec right = *(const Vec*)cam.unk0[0];
    Vec up = *(const Vec*)cam.unk0[1];
    Vec eye = *(const Vec*)cam.unk0[3];
    Mat model = *(const Mat*)lbl_8037F130;
    fn_80195D10(model, *(const Vec*)lbl_8037F3B0, *(Vec4*)model.unk0[3]);
    Mat mvp = model * *(const Mat*)lbl_8037F0F0 * *(const Mat*)lbl_8037F0B0;
    Vec4 white(1.0f, 1.0f, 1.0f, 1.0f);
    Vec4 delta;
    delta = lbl_8037F544 - white;
    int i;
    switch (fmt) {
    case 0:
        for (i = 0; i < n; i++, e += 5) {
            const Vec& p = *(const Vec*)(pos + e[0] * 0xC);
            float a = cols[e[2] * 4 + 3] / 255.0f;
            fn_80167B30_inline2(model, mvp, right, up, eye, white, delta, p, a, t0, t1, cl, i);
        }
        break;
    case 1:
        for (i = 0; i < n; i++, e += 5) {
            const short* s = (const short*)(pos + e[0] * 6);
            Vec p(s[0] * (1.0f / 1024.0f), s[1] * (1.0f / 1024.0f), s[2] * (1.0f / 1024.0f));
            float a = cols[e[2] * 4 + 3] / 255.0f;
            fn_80167B30_inline2(model, mvp, right, up, eye, white, delta, p, a, t0, t1, cl, i);
        }
        break;
    case 2:
        break;
    }
    DCFlushRangeNoSync(lbl_803BF278, size);
}

void fn_80168BD0(int n, const void* v, int kind)
{
    // NON-MATCHING: first draft
    Mat inv = *(const Mat*)lbl_8037F130;
    Vec eye = fn_80167674_inline(inv);
    Mat mv;
    if (lbl_803BF270 == 1) {
        mv = *(const Mat*)lbl_8037F130;
    } else {
        mv = *(const Mat*)lbl_8037F130 * *(const Mat*)lbl_8037F0F0;
    }
    if (kind == 4) {
        fn_8016C46C(&eye, v, lbl_803BF27C, n >> 1, mv.unk0);
    } else if (kind == 0) {
        fn_8016C600(&eye, v, lbl_803BF27C, n >> 1, mv.unk0);
    }
    DCFlushRangeNoSync(lbl_803BF27C, n << 3);
}

void fn_80168E78()
{
    // NON-MATCHING: first draft
    if (lbl_8037F3CC.unk38) {
        int w = (int)lbl_8037F44C.unk0[2];
        int x = (w - lbl_803BF298->unkC * 2) / 2;
        GXSetCopyClamp(3);
        GXSetTexCopySrc(x, 0, lbl_803BF298->unkC * 2, 0x1E0);
        int fmt = fn_80164840(lbl_803BF298->unk8);
        GXSetTexCopyDst(lbl_803BF298->unkC, 0xF0, fmt, 1);
        GXCopyTex(lbl_803BF298->unk14.fn_80166F34_inline(), 0);
        GXInvalidateTexAll();
    }
}

struct Struct_80169170 {
    void* unk0;
    void* unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
};

void fn_80169170(Struct_80169170* out)
{
    // NON-MATCHING: first draft
    out->unk0 = (*(lbl_8037F45C.unkC + 0));
    out->unk4 = lbl_8037F45C.unkC[1];
    out->unk8 = lbl_8037F3CC.unk14;
    out->unkC = lbl_8037F3CC.unk18;
    out->unk10 = lbl_8037F3CC.unk14 * 2;
    out->unk14 = lbl_8037F3CC.unk14 * lbl_8037F3CC.unk18 * 2;
}

void fn_801691C8(float f, int on)
{
    lbl_803BF29C = on;
    lbl_803BF2A0 = f;
}

void fn_801691D4(const Vec4& c, int flags)  // empty (jackmain/game.cpp passes a colour and flags)
{
}

void fn_801691D8(const Vec4& c, int flags)
{
    // NON-MATCHING: the original keeps the four float compares (and the flag tests before them),
    // though nothing depends on them; ours drops them
    lbl_8037F484.unk0 = c.unk0;
    lbl_803BF290 = flags;
    lbl_8037F484.unk4 = c.unk4;
    lbl_8037F484.unk8 = c.unk8;
    lbl_8037F484.unkC = c.unkC;
    if ((flags & lbl_803BF28C) != flags) {
        return;
    }
    if (!(flags & lbl_803BF28C & 1)) {
        return;
    }
    if (c.unk0 != lbl_8037F474.unk0) {
        return;
    }
    if (c.unk4 != lbl_8037F474.unk4) {
        return;
    }
    if (c.unk8 != lbl_8037F474.unk8) {
        return;
    }
}

void fn_80169264()
{
    if (!lbl_803BF2AC) {
        return;
    }
    lbl_803BF2AC = 0;
}

void fn_801695E8();
void fn_8016970C();

void fn_8016927C()
{
    if (lbl_803BF2AC) {
        GXWaitDrawDone();
    }
    fn_8016970C();
    fn_801695E8();
    fn_8016AD5C();
}

int fn_801692B4()
{
    return 0;
}

float* fn_801692BC()
{
    return &lbl_803C033C.unk0;
}

float* fn_801692C4()
{
    return lbl_8037F44C.unk0;
}

void fn_801692D0(int* x, int* y, int* w, int* h)
{
    *x = (int)lbl_8037F44C.unk0[0];
    *y = (int)lbl_8037F44C.unk0[1];
    *w = (int)lbl_8037F44C.unk0[2];
    *h = (int)lbl_8037F44C.unk0[3];
}

void fn_80169340(int x, int y, int w, int h)
{
    // NON-MATCHING: first draft
    float v[4] = {(float)x, (float)y, (float)w, (float)h};
    fn_80165518(v);
}

int fn_801693F0()
{
    return lbl_8037F3CC.unk28;
}

int fn_801693FC()
{
    return lbl_8037F3CC.unk28;
}

Struct_8037F3CC* fn_80169408()
{
    return (Struct_8037F3CC*)&lbl_8037F3CC.unk1C;
}

void fn_80169414()
{
    memset(lbl_8037F3BC, 0, sizeof(lbl_8037F3BC));
    lbl_803BF26C = 1;
    fn_801605C4();
    fn_80165518(lbl_8037F44C.unk0);
    lbl_803BF290 = 0;
}

extern void* lbl_803886AC;
extern void* lbl_803886B0;
extern void* lbl_803886B4;

void fn_80169550()
{
    // NON-MATCHING: first draft
    lbl_803886B4 = lbl_80385ECC;
    lbl_803886AC = lbl_8037F554;
    lbl_803886B0 = lbl_80381AD4;
    lbl_803C0358 = 0x30000;
    for (void** p = lbl_803C034C; p < lbl_803C034C + 2; p++) {
        *p = fn_8018BA84(0x20, lbl_803C0358 + 0x3F, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
    }
    lbl_803C0354 = 0;
    fn_8016B9C0();
}

void fn_801695E8()
{
    // NON-MATCHING: first draft
    for (void** p = lbl_803C034C; p < lbl_803C034C + 2; p++) {
        fn_8018BAD8(*p);
    }
}

void fn_80169694(Struct_80166F34* t, int a);

void fn_80169628(Struct_80166F34* t)
{
    // NON-MATCHING: first draft
    fn_80169694(t, 0);
    fn_8018BAD8((char*)&t->unk14 + t->unk14.unk0);
    delete t;
}

void fn_80169670(const char* name)  // saves a screenshot (compiled out)
{
}

void fn_80169674()
{
    fn_801645E8();
}

void fn_80169694(Struct_80166F34* t, int a)
{
    fn_80164574(t);
}

Struct_80166F34* fn_801696B4()
{
    return lbl_803BF294;
}

int fn_801696BC()
{
    return 0;
}

Struct_80166F34* fn_801696C4()
{
    return lbl_803BF298;
}

void fn_801696CC()
{
    // NON-MATCHING: first draft
    if (lbl_8037F3CC.unk38) {
        lbl_803BF298 = fn_80166F34(0x100, 0x100, 0x11);
    }
}

void fn_8016970C()
{
    // NON-MATCHING: first draft
    Struct_80166F34* t = lbl_803BF298;
    if (lbl_8037F3CC.unk38) {
        fn_80169694(lbl_803BF298, 0);
        fn_8018BAD8((char*)&t->unk14 + t->unk14.unk0);
        delete t;
        lbl_803BF298 = 0;
    }
}

unsigned long fn_80169770(int x, int a)
{
    return (x + a - 1) & -a;
}

unsigned short fn_80169784(short x, short a)
{
    return (x + a - 1) & -a;
}

