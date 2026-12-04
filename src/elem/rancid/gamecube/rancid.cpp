#line 2 "c:/ad/jack/src/elem/rancid/gamecube/rancid.cpp"
// The GameCube renderer's core: video and GX setup, the frame buffers and the end of a frame,
// fog, the viewport, render targets (copies of the frame buffer into textures), vertex formats and
// descriptions, indexed and display list drawing (with vertex lighting or environment mapping
// computed on the CPU into two rotating scratch buffers), and the GX verify callback's report.
// s_frameBuffers and m_sizeMax are real (assert text); the other names are made up, and the
// unmatched functions and most of the vertex and skinning structs keep their address names.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"
#include "elem/settings.h"
#include "elem/rancid/meshbatch.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);

extern "C" {
struct GXColor {
    unsigned char r, g, b, a;
};
struct GXRenderModeObj {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned short fbWidth;
    /* 0x06 */ unsigned short efbHeight;
    /* 0x08 */ unsigned short xfbHeight;
    /* 0x0A */ unsigned short viXOrigin;
    /* 0x0C */ unsigned short viYOrigin;
    /* 0x0E */ unsigned short viWidth;
    /* 0x10 */ unsigned short viHeight;
    /* 0x12 */ char unk12[0x2A];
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
    /* 0x00 */ float f;
    /* 0x00 */ unsigned long u;
    /* 0x00 */ unsigned short h;
};

// the graphics FIFO, as a member of the processor interface's registers (elem/particlequads.cpp)
struct Struct_CC000000 {
    /* 0x0000 */ char pad[0x8000];
    /* 0x8000 */ Union_CC008000 unk8000;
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
struct DirectVertex {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ unsigned long unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
};

extern "C" int fn_801967E8(const char* expr, const char* msg, const char* file, int line);  // a failed assert
void* memAllocAligned(unsigned long align, unsigned long size, const char* file, int line);  // aligned alloc
void memFreeAligned(void* p);  // aligned free
extern "C" int roundUp(int x, int align);  // rounds up
int gxTextureFormat(int fmt);
void fn_801605C4();
void fn_80160FD0();
void fn_801645E8();
void releaseTextureObjects(void* t);
void fn_8016AD5C();
void fn_8016ABFC(float a, const Vec& v);
void setGQR6(int a, int b, int c, int d);
void setGQR7(int a, int b, int c, int d);
void fn_8016B020(void* palette, void* skin);
void initLockedCache();
extern "C" {
// the reflection vectors (hand-written assembly, elem/animchannels.cpp)
void reflectPacked(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void reflectFloat(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void reflectIndexed(const Vec* eye, const unsigned short* idx, const void* pos, const void* nrm, void* dst, int n,
                 const float m[4][4], int kind);
}
struct VideoMode;
int fn_8015D6A8(VideoMode* v, int mode);
void invertMatrix(const Mat& m, Mat& out);  // inverse

// A texture resource made at run time
// A self-relative pointer (1: none)
struct ImagePtr {
    void* get() const { return (char*)this + mOffset; }
    void* getOrNull() const { return mOffset == 1 ? 0 : get(); }
    void set(void* p)
    {
        if (p) {
            mOffset = (char*)p - (char*)this;
        } else {
            mOffset = 1;
        }
    }

    /* 0x00 */ int mOffset;
};

struct TextureData {
    /* 0x00 */ void* mObjects;
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned char mFormat;
    /* 0x09 */ unsigned char mImageCount;
    /* 0x0A */ unsigned char unkA;
    /* 0x0B */ unsigned char mMipLevels;
    /* 0x0C */ unsigned short mWidth;
    /* 0x0E */ unsigned short mHeight;
    /* 0x10 */ int mPalette;
    /* 0x14 */ ImagePtr mImage;  // (elem/materials.cpp: mImages)
};

// The display (its mode is elem/videomode.cpp's)
struct DisplayState {
    /* 0x00 */ void* mInfo;
    /* 0x04 */ int mWidth;
    /* 0x08 */ int mHeight;
    /* 0x0C */ int mLetterboxHeight;
    /* 0x10 */ int mId;  // the first 0x34 bytes are the VideoMode
    /* 0x14 */ int mFrameWidth;
    /* 0x18 */ int mFrameHeight;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x24 */ int unk24;
    /* 0x28 */ int mProgressive;
    /* 0x2C */ int mLetterboxed;
    /* 0x30 */ int unk30;
    /* 0x34 */ int mRenderToTexture;
    /* 0x38 */ int mRefractionCopy;  // a copy of the frame for refraction
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
};

// The display: its mode, flags and render mode
class Display : public DisplayState {
public:
    Display()
    {
        mRenderToTexture = 0;
        mRefractionCopy = 0;
        unk3C = 1;
        unk40 = 0;
        fn_8015D6A8((VideoMode*)this, 0);  // (DisplayState is this file's view of it)
    }

    /* 0x44 */ GXRenderModeObj mRenderMode;
};

// The viewport
struct Viewport {
    Viewport()
    {
        mRect[0] = 0.0f;
        mRect[1] = 0.0f;
        mRect[2] = 0.0f;
        mRect[3] = 0.0f;
    }

    /* 0x00 */ float mRect[4];
};

// The display's size
struct DisplaySize {
    DisplaySize(float x, float y)
    {
        mWidth = x;
        mHeight = y;
    }

    /* 0x00 */ float mWidth;
    /* 0x04 */ float mHeight;
};

// The frame buffers and the FIFO
struct FrameBufferSet {
    FrameBufferSet()
    {
        m_stride = roundUp(0x280, 0x10);
        m_lines = GXGetNumXfbLines(0x210, 1.0f);
        m_sizeMax = m_stride * m_lines * 2;
        m_buffers[0] = memAllocAligned(0x20, m_sizeMax, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        m_buffers[1] = memAllocAligned(0x20, m_sizeMax, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        m_fifo = memAllocAligned(0x20, 0x80000, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
        memset(m_buffers[0], 0, m_sizeMax);
        memset(m_buffers[1], 0, m_sizeMax);
    }
    ~FrameBufferSet()
    {
        memFreeAligned(m_fifo);
        memFreeAligned(m_buffers[1]);
        memFreeAligned(m_buffers[0]);
    }

    /* 0x00 */ int m_stride;
    /* 0x04 */ int m_lines;
    /* 0x08 */ unsigned long m_sizeMax;  // real (assert): each buffer's size
    /* 0x0C */ void* m_buffers[2];
    /* 0x14 */ void* m_fifo;  // the graphics FIFO's
};

Vec g_eye;
Quat g_cameraRotation;
Mat g_projection;
Mat g_view;  // the camera's (elem/projection.cpp)
// The view matrices (a stack of ten: elem/projection.cpp sets entry i). Not an array of Mat: that
// adds an empty construction loop to the static initializer, which the original doesn't have. But
// the original's .bss has it among the objects with constructors (in definition order), so it had
// a class type with one: a struct with an empty constructor reproduces both.
struct ModelMatrixStack {
    ModelMatrixStack() {}
    /* 0x00 */ float mMatrices[10][4][4];
};
ModelMatrixStack g_modelMatrices;
Vec g_worldOffset;  // added to the view and model translations (elem/projection.cpp sets it)
// The statistics (triangles, vertices, textures, texture size; elem/texformat.cpp returns its
// address). The original's .bss has it among the class objects (in definition order), not with the
// plain arrays at the end, so it had a class type: an empty constructor stands in for that.
struct DrawStats {
    DrawStats() {}
    /* 0x00 */ int unk0[4];
};
DrawStats g_drawStats;
Display g_display;
Viewport g_viewport;
DisplaySize g_displaySize(0.0f, 0.0f);  // (in .sbss)
FrameBufferSet s_frameBuffers;  // real (assert)
extern Vec4 g_whiteF;
extern Vec4 g_blackF;  // the background color
Vec4 g_activeClearColor = g_blackF;  // the clear color in use
Vec4 g_clearColor = g_blackF;
Vec4 g_savedViewport;  // the viewport before a render target (a class object, like g_drawStats)
Vec4 g_targetClearColor;  // a render target's clear color
// The water effect's parameters (set by the materials, elem/materials.cpp; see the water code below)
Mat g_waterWaves;  // the water effect's parameters, from a material's texture matrices
Mat g_waterScroll;
Vec4 g_waterColor;  // from a material's operation color
Vec4 g_waterDeepColor;  // the color at full depth
int g_inFrame = 0;  // between the start of a frame and its swap
int g_vertexLighting = 0;  // 0 none, 1-2 lit, 3 environment mapped
int lbl_803BF274 = 0;  // unreferenced
void* g_envMapCoords = 0;  // the environment map's texture coordinates (scratch)
void* g_scratchVertices = 0;  // computed texture coordinates
void* g_litColors = 0;  // computed colors
int lbl_803BF284 = 0;  // unreferenced
TextureData* g_renderTarget = 0;
int g_clearFlagMask = 0;  // the clear flags in effect
int g_clearFlags = 0;
TextureData* g_screenTexture = 0;  // the copy of the frame
TextureData* g_distortionTexture = 0;
int g_skinLerpOn = 0;  // probably: the skinning lerps with the previous result by g_skinLerp
float g_skinLerp = 0.0f;
unsigned long g_lastVerifyMessage = 0xFFFFFFFF;  // the last GX verify message (none yet)
unsigned long g_verifyRepeats = 0;  // its repeats
int g_drawPending = 0;  // a draw is pending
unsigned short g_scratchIndex = 0;  // the scratch buffer in use
unsigned short g_drawSyncToken = 0;
int g_clearTargetToColor = 0;  // the next render target is cleared to g_targetClearColor
// Six unreferenced words at the end of the file's .sdata (how they were grouped is unknown)
int lbl_803BF2B8 = 0;
int lbl_803BF2BC = 0;
int lbl_803BF2C0 = 0;
int lbl_803BF2C4 = 0;
int lbl_803BF2C8 = 0;
int lbl_803BF2CC = 0;
GXFifoObj* g_fifo;
int g_drawBuffer;  // the frame buffer drawn to
int g_clipEnabled;  // the clip mode set (elem/materials.cpp)
void* g_scratchBuffers[2];
int g_scratchUsed;  // the scratch buffer's use
int g_scratchBufferSize;  // its size
extern unsigned char g_zCompare;
extern int g_zFunc;
extern unsigned char g_zUpdate;
extern unsigned char g_zCompLoc;
extern int g_clipMode;
extern const void* g_vertexDesc;  // the vertex description
// the SDK's vertex description list entry
struct GXVtxDescList {
    /* 0x00 */ int attr;
    /* 0x04 */ int type;
};
// the SDK's vertex attribute format list entry
struct GXVtxAttrFmtList {
    /* 0x00 */ int attr;
    /* 0x04 */ int cnt;
    /* 0x08 */ int type;
    /* 0x0C */ unsigned char frac;
};

// The vertex descriptions (position, normal, colors, texture coordinates; 0xFF ends a list) and
// the attribute formats. File-scope static tables: the original has them at the end of .rodata,
// after the static initializer's constants.
static const GXVtxDescList s_descIndexed[] = {{9, 3}, {10, 3}, {11, 3}, {13, 3}, {14, 3}, {0xFF, 3}};
static const GXVtxDescList s_descEnvIndexed[] = {{9, 3}, {11, 3}, {12, 3}, {13, 3}, {14, 3}, {0xFF, 3}};
static const GXVtxDescList s_descDirect[] = {{9, 1}, {10, 1}, {11, 1}, {13, 1}, {14, 1}, {0xFF, 1}};
static const GXVtxDescList s_descUnlitIndexed[] = {{9, 3}, {10, 3}, {13, 3}, {14, 3}, {0xFF, 3}};
static const GXVtxDescList s_descUnlitDirect[] = {{9, 1}, {10, 1}, {13, 1}, {14, 1}, {0xFF, 1}};
static const GXVtxDescList s_descSkinned[] = {{9, 3}, {10, 3}, {13, 3}, {14, 3}, {0xFF, 3}};
static const GXVtxAttrFmtList s_attrFormat1[] = {
    {9, 1, 3, 11}, {10, 0, 3, 14}, {13, 1, 4, 0}, {14, 1, 4, 0}, {0xFF, 1, 4, 0},
};
static const GXVtxAttrFmtList s_attrFormat0[] = {
    {9, 1, 4, 0}, {10, 0, 4, 0}, {11, 1, 5, 0}, {12, 1, 5, 0}, {13, 1, 4, 0}, {14, 1, 4, 0}, {0xFF, 1, 4, 0},
};
static const GXVtxAttrFmtList s_attrFormat2[] = {
    {9, 1, 4, 0}, {10, 0, 4, 0}, {13, 1, 4, 0}, {14, 1, 4, 0}, {0xFF, 1, 4, 0},
};
static const int s_vertexFormats[8] = {0, 1, 2, 3, 4};

// The attribute format lists by vertex format, and the primitives by type (in .data: not const)
const GXVtxAttrFmtList* g_attrFormats[7] = {s_attrFormat0, s_attrFormat1, s_attrFormat2};
int g_primitiveTypes[7] = {0xB8, 0xB8, 0xA8, 0xB0, 0x90, 0x98, 0xA0};  // points, lines, ..., fans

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
    g.r = fn_80164910_inline(c.mX);
    g.g = fn_80164910_inline(c.mY);
    g.b = fn_80164910_inline(c.mZ);
    g.a = fn_80164910_inline(c.mW);
    return g;
}

void* allocScratch(int size);  // takes scratch memory

// 0x80164910
void disableFog()
{
    GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, fn_80164910_inline2(g_blackF));
}

extern SettingHandle g_renderFog;  // "render/fog" (elem/rendersettings.cpp)

// 0x80164A84
void setGXFog(float start, float end, const Vec4& color)
{
    if (end > 0.0f && g_renderFog.getValue()) {
        GXSetFog(2, start, end, 0.1f, 10000.0f, fn_80164910_inline2(color));
    } else {
        GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, fn_80164910_inline2(g_blackF));
    }
}

void fn_80164D7C(int level, unsigned long id, const char* msg)
{
    if (id == g_lastVerifyMessage) {
        g_verifyRepeats++;
        if (g_verifyRepeats % 500 == 0) {
            OSReport("   ... %d duplicate%s suppressed\n", g_verifyRepeats, !(g_verifyRepeats < 2) ? "s" : "");
        }
        return;
    }
    if (g_verifyRepeats) {
        OSReport("   ... %d duplicate%s suppressed\n", g_verifyRepeats, !(g_verifyRepeats < 2) ? "s" : "");
    }
    g_verifyRepeats = 0;
    g_lastVerifyMessage = id;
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
    char buf[260];
    sprintf(buf, "GXvf/%d %s: ", id, l);
    int n = strlen(buf);
    int m = 0x3C;
    int w = n;
    if (w < m) {
        w = m;
    }
    int line = w + 0x14;
    int left = strlen(msg);
    int k = line - n;
    if (k > left) {
        k = left;
    }
    OSReport("%s%.*s\n", buf, k, msg);
    for (left -= k; left; left -= k) {
        msg += k;
        k = line - n;
        if (k > left) {
            k = left;
        }
        OSReport("%*s%.*s\n", n, "", k, msg);
    }
}

void setViewport(const float* v);
void fn_801659E8();
void fn_80169264();
void initScratchBuffers();
void createDistortionTexture();
unsigned short roundUpShort(short x, short a);
TextureData* fn_80166F34(unsigned short w, unsigned short h, int fmt);

void fn_80164F74(float gamma, const DisplayState* mode)
{
    // NON-MATCHING: 56 of 361 instructions differ (ours has 1 fewer), starting before the call to
    // GXGetNumXfbLines.
    fn_8016AD5C();
    (DisplayState&)g_display = *mode;
    switch (g_display.mId) {
    case 0:
    case 1:
    case 3:
        g_display.mRenderMode = GXNtsc480Int;
        if (g_display.mFrameWidth < 0x280) {
            g_display.mRenderMode.viXOrigin += (0x280 - g_display.mFrameWidth) >> 1;
        }
        if (g_display.mFrameHeight < 0x1E0) {
            g_display.mRenderMode.viYOrigin += (0x1E0 - g_display.mFrameHeight) >> 1;
        }
        break;
    case 4:
        g_display.mRenderMode = GXMpal480Int;
        if (g_display.mFrameWidth < 0x280) {
            g_display.mRenderMode.viXOrigin += (0x280 - g_display.mFrameWidth) >> 1;
        }
        if (g_display.mFrameHeight < 0x1E0) {
            g_display.mRenderMode.viYOrigin += (0x1E0 - g_display.mFrameHeight) >> 1;
        }
        break;
    case 5:
        g_display.mRenderMode = GXEurgb60Hz480Int;
        if (g_display.mFrameWidth < 0x280) {
            g_display.mRenderMode.viXOrigin += (0x280 - g_display.mFrameWidth) >> 1;
        }
        if (g_display.mFrameHeight < 0x1E0) {
            g_display.mRenderMode.viYOrigin += (0x1E0 - g_display.mFrameHeight) >> 1;
        }
        break;
    case 2:
        g_display.mRenderMode = GXPal528Int;
        if (g_display.mFrameWidth < 0x280) {
            g_display.mRenderMode.viXOrigin += (0x280 - g_display.mFrameWidth) >> 1;
        }
        if (g_display.mFrameHeight < 0x210) {
            g_display.mRenderMode.viYOrigin += (0x210 - g_display.mFrameHeight) >> 1;
        }
        break;
    case 6:
        g_display.mRenderMode = g_display.unk24 ? GXNtsc480Int : GXNtsc480Prog;
        if (g_display.mFrameWidth < 0x280) {
            g_display.mRenderMode.viXOrigin += (0x280 - g_display.mFrameWidth) >> 1;
        }
        if (g_display.mFrameHeight < 0x1E0) {
            g_display.mRenderMode.viYOrigin += (0x1E0 - g_display.mFrameHeight) >> 1;
        }
        break;
    }
    g_viewport.mRect[2] = g_display.mFrameWidth;
    g_viewport.mRect[0] = 0.0f;
    g_viewport.mRect[1] = 0.0f;
    g_viewport.mRect[3] = g_display.mFrameHeight;
    g_display.mRenderMode.fbWidth = g_display.mFrameWidth;
    g_display.mRenderMode.efbHeight = g_display.mFrameHeight;
    g_displaySize.mWidth = g_viewport.mRect[2];
    g_displaySize.mHeight = g_viewport.mRect[3];
    __typeof__(g_display.mRenderMode)& r = g_display.mRenderMode;
    r.xfbHeight = GXGetNumXfbLines(g_display.mFrameHeight, 1.0f);
    r.viWidth = g_display.mFrameWidth;
    r.viHeight = g_display.mFrameHeight;
    if (g_display.mRenderToTexture) {
        g_screenTexture = fn_80166F34(0x100, 0x100, 0x11);
    }
    createDistortionTexture();
    if ((unsigned long)(roundUpShort(g_display.mRenderMode.fbWidth, 0x10) * g_display.mRenderMode.xfbHeight * 2) > s_frameBuffers.m_sizeMax &&
        fn_801967E8("fbSize <= s_frameBuffers.m_sizeMax", "Display is too big for pre-allocated frame buffers",
                    __FILE__, 0x1F1) == 1) {
        OSPanic(__FILE__, 0x1F1, "");
    }
    g_drawBuffer = 0;
    VIInit();
    VIConfigure(&g_display.mRenderMode);
    VIFlush();
    VIWaitForRetrace();
    VISetBlack(0);
    g_fifo = GXInit(s_frameBuffers.m_fifo, 0x80000);
    if (g_zCompare != 1 || g_zFunc != 3 || g_zUpdate != 1) {
        g_zUpdate = 1;
        g_zCompare = 1;
        g_zFunc = 3;
        GXSetZMode(1, 3, 1);
    }
    if (g_zCompLoc != 1) {
        g_zCompLoc = 1;
        GXSetZCompLoc(1);
    }
    fn_801659E8();
    initScratchBuffers();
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

// 0x80165518
void setViewport(const float* rect)
{
    g_viewport.mRect[0] = rect[0];
    g_viewport.mRect[1] = rect[1];
    g_viewport.mRect[2] = rect[2];
    g_viewport.mRect[3] = rect[3];
    GXSetViewport((int)g_viewport.mRect[0], (int)g_viewport.mRect[1], (int)g_viewport.mRect[2], (int)g_viewport.mRect[3], 0.0f, 1.0f);
    GXSetScissorBoxOffset(-(int)g_viewport.mRect[0], -(int)g_viewport.mRect[1]);
    GXSetScissor(0, 0, (int)g_viewport.mRect[2], (int)g_viewport.mRect[3]);
}

int fn_8016569C(int clear)
{
    // NON-MATCHING: 24 of 211 instructions differ (ours has 3 fewer), starting before the call to
    // GXSetZMode.
    if (g_display.mRenderToTexture) {
        int x = (int)g_viewport.mRect[2] - g_screenTexture->mWidth * 2;
        GXSetTexCopySrc(x / 2, 0, g_screenTexture->mWidth * 2, g_screenTexture->mHeight * 2);
        GXSetTexCopyDst(g_screenTexture->mWidth, g_screenTexture->mHeight, gxTextureFormat(g_screenTexture->mFormat), 1);
        GXCopyTex(g_screenTexture->mImage.getOrNull(), 0);
        GXInvalidateTexAll();
    }
    PPCSync();
    g_drawBuffer ^= 1;
    if (g_zCompare != 1 || g_zFunc != 3 || g_zUpdate != 1) {
        g_zUpdate = 1;
        g_zCompare = 1;
        g_zFunc = 3;
        GXSetZMode(1, 3, 1);
    }
    GXSetDispCopySrc(0, 0, g_display.mRenderMode.fbWidth, g_display.mRenderMode.efbHeight);
    GXSetDispCopyDst(g_display.mRenderMode.fbWidth, g_display.mRenderMode.xfbHeight);
    GXSetCopyClear(fn_80164910_inline2(g_clearColor), 0xFFFFFF);
    if (clear && g_clearFlags) {
        g_activeClearColor = g_clearColor;
        g_clearFlagMask = 3;
    } else {
        g_clearFlagMask = 0;
        clear = 0;
    }
    GXCopyDisp(s_frameBuffers.m_buffers[g_drawBuffer], clear);
    GXDrawDone();
    GXFlush();
    VISetNextFrameBuffer(s_frameBuffers.m_buffers[g_drawBuffer]);
    VIFlush();
    VIWaitForRetrace();
    g_drawPending = 1;
    g_inFrame = 0;
    extern int g_textureFrame;
    g_textureFrame++;
    return 0;
}

void setupVertices(int n, int kind, const void* v, int direct);

// the vertex formats' cached state (elem/rancid)
struct VertexFormatCache {
    /* 0x00 */ int mCount;
    /* 0x04 */ int mType;
    /* 0x08 */ unsigned char mFraction;
    /* 0x09 */ char unk9[0x3];
};

extern VertexFormatCache g_vertexFormatStates[8][26];  // per format and attribute (elem/skinning.cpp)

static inline void fn_801659E8_inline(int fmt, int attr, int cnt, int type, unsigned char frac)
{
    VertexFormatCache* s = &g_vertexFormatStates[fmt][attr];
    if (s->mCount != cnt || s->mType != type || s->mFraction != frac) {
        s->mCount = cnt;
        s->mType = type;
        s->mFraction = frac;
        GXSetVtxAttrFmt(fmt, attr, cnt, type, frac);
    }
}

// A vertex format's attributes from a list (the cached GXSetVtxAttrFmtv)
static inline void fn_801659E8_inline2(int fmt, const GXVtxAttrFmtList* a)
{
    VertexFormatCache* row = g_vertexFormatStates[fmt];
    for (; a->attr != 0xFF; a++) {
        int attr = a->attr;
        int cnt = a->cnt;
        int type = a->type;
        unsigned char frac = a->frac;
        VertexFormatCache* s = &row[attr];
        if (s->mCount != cnt || s->mType != type || s->mFraction != frac) {
            s->mCount = cnt;
            s->mType = type;
            s->mFraction = frac;
            GXSetVtxAttrFmt(fmt, attr, cnt, type, frac);
        }
    }
}

void fn_801659E8()
{
    // NON-MATCHING: the original reuses the loop test's load of `attr` in the body and reads the
    // entry through a second pointer register (`mr r6, r31`); ours reloads it.
    for (int fmt = 0; fmt < 7; fmt++) {
        const GXVtxAttrFmtList* a = g_attrFormats[fmt];
        if (a) {
            fn_801659E8_inline2(fmt, a);
        }
    }
    setupVertices(0, 0, 0, 1);
}

static inline void fn_80165AD8_inline(const void* desc)  // sets the vertex description
{
    if (!(g_vertexDesc != desc)) {
        return;
    }
    g_vertexDesc = desc;
    GXClearVtxDesc();
    GXSetVtxDescv(desc);
}

void computeReflections(int n, const void* v, int kind);

// 0x80165AD8
void setupVertices(int count, int kind, const void* vertices, int direct)
{
    if (kind == 0) {
        if (g_vertexLighting) {
            g_scratchVertices = allocScratch((((count + 1) * 8 & ~0xF) + 0x1F) & ~0x1F);
            computeReflections(count, vertices, 0);
        }
        if (direct) {
            fn_80165AD8_inline(s_descDirect);
        } else {
            fn_80165AD8_inline(s_descIndexed);
            GXSetArray(9, vertices, 0x2C);
            GXSetArray(10, (const char*)vertices + 0xC, 0x2C);
            GXSetArray(11, (const char*)vertices + 0x18, 0x2C);
            GXSetArray(13, (const char*)vertices + 0x1C, 0x2C);
            if (g_vertexLighting) {
                GXSetArray(14, g_scratchVertices, 8);
            } else {
                GXSetArray(14, (const char*)vertices + 0x24, 0x2C);
            }
        }
        fn_801659E8_inline(s_vertexFormats[0], 9, 1, 4, 0);
        fn_801659E8_inline(s_vertexFormats[0], 10, 0, 4, 0);
        fn_801659E8_inline(s_vertexFormats[0], 13, 1, 4, 0);
        fn_801659E8_inline(s_vertexFormats[0], 14, 1, 4, 0);
    } else if (kind == 1) {
    } else if (kind == 2) {
        if (direct) {
            fn_80165AD8_inline(s_descUnlitDirect);
        } else {
            fn_80165AD8_inline(s_descUnlitIndexed);
            GXSetArray(9, vertices, 0x30);
            GXSetArray(10, (const char*)vertices + 0x10, 0x30);
            GXSetArray(13, (const char*)vertices + 0x20, 0x30);
            if (g_vertexLighting) {
                GXSetArray(14, g_scratchVertices, 8);
            } else {
                GXSetArray(14, (const char*)vertices + 0x28, 0x30);
            }
        }
    }
}

// A display list mesh
struct DisplayListMesh {
    /* 0x00 */ int mPositions;  // self-relative offsets
    /* 0x04 */ int mNormals;
    /* 0x08 */ int mColors;
    /* 0x0C */ int mTexCoords;  // texture coordinates
    /* 0x10 */ int unk10;
    /* 0x14 */ unsigned char mPositionFormat;
    /* 0x15 */ unsigned char mTexCoordFormats;  // the texture coordinates' formats
    /* 0x16 */ unsigned char unk16;
};

// Position and texture coordinate formats: the component type (a word), the stride and the
// fraction bits
extern const unsigned char g_positionFormats[3][8] = {{0, 0, 0, 4, 12, 0}, {0, 0, 0, 3, 6, 10}, {0, 0, 0, 1, 3, 10}};
extern const unsigned char g_texCoordFormats[2][8] = {{0, 0, 0, 4, 8, 0}, {0, 0, 0, 3, 4, 12}};

void fn_80167674(DisplayListMesh* m, const void* list, const void* b, int fmt);
void fn_80167B30(DisplayListMesh* m, const void* list, const void* b, int fmt);

static inline const void* fn_80165E7C_rel(const int* off)  // a self-relative offset
{
    return (const char*)off + *off;
}

// 1 is the null offset
static inline const void* fn_80165E7C_inline(const int* off)
{
    return *off == 1 ? 0 : fn_80165E7C_rel(off);
}

// 0x80165E7C
void setMeshArrays(int unused1, int unused2, DisplayListMesh* mesh, const void* list, const void* colors)
{
    switch (g_vertexLighting) {
    case 0:
        break;
    case 1:
    case 2:
        fn_80167674(mesh, list, colors, mesh->mPositionFormat);
        break;
    case 3:
        fn_80167B30(mesh, list, colors, mesh->mPositionFormat);
        break;
    }
    if (g_vertexLighting == 3) {
        fn_80165AD8_inline(s_descEnvIndexed);
    } else {
        fn_80165AD8_inline(s_descIndexed);
    }
    const unsigned char* pf = g_positionFormats[mesh->mPositionFormat];
    const unsigned char* t0 = g_texCoordFormats[mesh->mTexCoordFormats];
    const unsigned char* t1 = g_texCoordFormats[mesh->unk16];
    GXSetArray(9, fn_80165E7C_inline(&mesh->mPositions), pf[4]);
    fn_801659E8_inline(s_vertexFormats[0], 9, 1, *(const int*)pf, pf[5]);
    switch (g_vertexLighting) {
    case 0:
        GXSetArray(10, fn_80165E7C_inline(&mesh->mNormals), 3);
        GXSetArray(11, fn_80165E7C_inline(&mesh->mColors), 4);
        GXSetArray(13, fn_80165E7C_inline(&mesh->mTexCoords), t0[4]);
        GXSetArray(14, fn_80165E7C_inline(&mesh->unk10), t1[4]);
        fn_801659E8_inline(s_vertexFormats[0], 10, 0, 1, 6);
        fn_801659E8_inline(s_vertexFormats[0], 13, 1, *(const int*)t0, t0[5]);
        fn_801659E8_inline(s_vertexFormats[0], 14, 1, *(const int*)t1, t1[5]);
        break;
    case 1:
    case 2:
        GXSetArray(10, fn_80165E7C_inline(&mesh->mNormals), 3);
        GXSetArray(11, fn_80165E7C_inline(&mesh->mColors), 4);
        GXSetArray(13, fn_80165E7C_inline(&mesh->mTexCoords), t0[4]);
        GXSetArray(14, g_scratchVertices, 8);
        fn_801659E8_inline(s_vertexFormats[0], 10, 0, 1, 6);
        fn_801659E8_inline(s_vertexFormats[0], 13, 1, *(const int*)t0, t0[5]);
        fn_801659E8_inline(s_vertexFormats[0], 14, 1, 4, 0);
        break;
    case 3:
        GXSetArray(11, g_litColors, 4);
        GXSetArray(12, fn_80165E7C_inline(&mesh->mColors), 4);
        GXSetArray(13, g_envMapCoords, 8);
        GXSetArray(14, g_scratchVertices, 8);
        fn_801659E8_inline(s_vertexFormats[0], 13, 1, 4, 0);
        fn_801659E8_inline(s_vertexFormats[0], 14, 1, 4, 0);
        break;
    }
}

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int kind, int type,
                 int direct);
struct Struct_80166870;
void fn_80166870(const Struct_80166870* skin);

void fn_80166508(const MeshBatch* d)
{
    // NON-MATCHING: the original's second fn_8016ABFC call sets no vector argument (r4 is left
    // as it is), and its first loads the float after building the vector.
    unsigned short f = d->mFlags;
    if (f & 1) {
        fn_8016ABFC(d->mLevelData[0], Vec(0.0f, 0.0f, 0.0f));
        fn_80160FD0();
        if (g_clipMode != 1) {
            g_clipMode = 1;
            GXSetClipMode(1);
        }
        fn_80166870((const Struct_80166870*)d->mVertices);
    } else {
        if (f & 2) {
            fn_8016ABFC(d->mLevelData[3], Vec(0.0f, 0.0f, 0.0f));
            fn_80160FD0();
            if (g_clipMode != g_clipEnabled) {
                g_clipMode = g_clipEnabled;
                GXSetClipMode(g_clipEnabled);
            }
            setMeshArrays(d->mVertexCount, d->mVertexFormat, (DisplayListMesh*)d->mVertices, d->mIndices,
                          (const void*)d->mIndexCount);
            GXCallDisplayList(d->mIndices, d->mIndexCount);
            g_drawStats.unk0[0] += d->mVertexCount;
        } else {
            fn_80166620(d->mIndexCount, (const unsigned short*)d->mIndices, d->mVertexCount, d->mVertices,
                        d->mVertexFormat, d->mPrimitive, (f >> 2) & 1);
        }
    }
}

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* v, int kind, int type,
                 int direct)
{
    // NON-MATCHING: the address copies, the texture coordinates' registers
    fn_8016ABFC(1.0f, Vec(0.0f, 0.0f, 0.0f));
    fn_80160FD0();
    if (g_clipMode != g_clipEnabled) {
        g_clipMode = g_clipEnabled;
        GXSetClipMode(g_clipEnabled);
    }
    g_drawStats.unk0[0] += nVertices;
    setupVertices(nVertices, kind, v, direct);
    if (kind == 0) {
        if (!direct) {
            GXBegin(g_primitiveTypes[type], s_vertexFormats[kind], nIndices);
            for (int i = 0; i < nIndices; i++) {
                GXPosition1x16(indices[i]);
                GXNormal1x16(indices[i]);
                GXColor1x16(indices[i]);
                GXTexCoord1x16(indices[i]);
                GXTexCoord1x16(indices[i]);
            }
        } else {
            const DirectVertex* p = (const DirectVertex*)v;
            GXBegin(g_primitiveTypes[type], s_vertexFormats[kind], nIndices);
            for (int i = 0; i < nIndices; i++) {
                GXPosition3f32(p[indices[i]].unk0, p[indices[i]].unk4, p[indices[i]].unk8);
                GXNormal3f32(p[indices[i]].unkC, p[indices[i]].unk10, p[indices[i]].unk14);
                GXColor1u32(p[indices[i]].unk18);
                GXTexCoord2f32(p[indices[i]].unk1C, p[indices[i]].unk20);
                if (g_vertexLighting) {
                    const float* t = (const float*)g_scratchVertices + indices[i] * 2;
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
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short mMatrix;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mVertexCount;  // number of vertices
    /* 0x08 */ int mPositionsNormals;             // positions and normals
    /* 0x0C */ char unkC[0x3];
    /* 0x0F */ unsigned char mCacheOffset;   // offset in the cache buffer
};

struct Struct_80166870_G2 {  // 0x18
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short mFirstMatrix;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mSecondMatrix;
    /* 0x08 */ unsigned short unk8;
    /* 0x0A */ unsigned short mVertexCount;  // number of vertices
    /* 0x0C */ int mWeights;
    /* 0x10 */ int mPositionsNormals;            // positions and normals
    /* 0x14 */ char unk14[0x3];
    /* 0x17 */ unsigned char mCacheOffset;  // offset in the cache buffer
};

struct Struct_80166870_G3 {  // 0x14
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short mMatrix;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mVertexCount;  // number of vertices
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
};

static inline const char* fn_80166870_inline(const int* p)  // a self-relative pointer
{
    return (const char*)p + *p;
}

// a counted list at a self-relative offset
template <class T>
struct Struct_80166870_List {
    const T& operator[](int i) const { return ((const T*)((const char*)&unk4 + unk4))[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int unk4;
};

// an inline: setupVertices calls its out-of-line copy, the later functions inline it. Defined after
// fn_80166620 (which doesn't use it): its assert string follows that function's constants in .rodata.
// 0x80169464
inline void* allocScratch(int size)
{
    do {
        if (!(size <= g_scratchBufferSize) && fn_801967E8("size <= gBufferSize", 0, __FILE__, 0x5C8) == 1)
            OSPanic(__FILE__, 0x5C8, "");
    } while (0);
    size = (size + 0x1F) & ~0x1F;
    if (size > g_scratchBufferSize - g_scratchUsed) {
        GXSetDrawSync(g_drawSyncToken);
        GXFlush();
        while ((g_drawSyncToken - GXReadDrawSync()) > 1) {
        }
        g_drawSyncToken++;
        g_scratchUsed = 0;
        g_scratchIndex = (g_scratchIndex + 1) & 1;
    }
    void* buffer = ((char*)g_scratchBuffers[g_scratchIndex]) + g_scratchUsed;
    g_scratchUsed += size;
    return buffer;
}

struct Struct_80166870 {
    /* 0x00 */ Struct_80166870_List<Struct_80166870_G1> mSingleMatrixGroups;
    /* 0x08 */ Struct_80166870_List<Struct_80166870_G2> mTwoMatrixGroups;
    /* 0x10 */ Struct_80166870_List<Struct_80166870_G3> mSummedGroups;
    /* 0x18 */ int mSummedStart;  // where the summed groups' output starts
    /* 0x1C */ int mPositionsNormals;  // the positions and normals
    /* 0x20 */ int mTexCoords;  // the texture coordinates (two pairs per vertex)
    /* 0x24 */ int mVertexCount;  // number of vertices
    /* 0x28 */ int mDisplayListSize;
    /* 0x2C */ int mDisplayList;
    /* 0x30 */ char unk30[0x3];
    /* 0x33 */ unsigned char mFixedPointScale;  // the fixed-point scale of the positions
};


// The skinning tables (elem/skinning.cpp's layout)
struct Struct_8037F554 {  // 0x40
    /* 0x00 */ float unk0[3][4];
    /* 0x30 */ const void* unk30;
    /* 0x34 */ void* unk34;
    /* 0x38 */ unsigned short unk38;
    /* 0x3A */ unsigned short unk3A;
    /* 0x3C */ unsigned char unk3C;
    /* 0x3D */ char unk3D[0x3];
};

struct Struct_80381AD4 {  // 0x74
    /* 0x00 */ float unk0[3][4];
    /* 0x30 */ float unk30[3][4];
    /* 0x60 */ const void* unk60;
    /* 0x64 */ const void* unk64;
    /* 0x68 */ void* unk68;
    /* 0x6C */ unsigned short unk6C;
    /* 0x6E */ unsigned short unk6E;
    /* 0x70 */ unsigned short unk70;
    /* 0x72 */ unsigned char unk72;
    /* 0x73 */ char unk73;
};

struct Struct_80385ECC {  // 0x44
    /* 0x00 */ float unk0[3][4];
    /* 0x30 */ const void* unk30;
    /* 0x34 */ const void* unk34;
    /* 0x38 */ void* unk38;
    /* 0x3C */ const void* unk3C;
    /* 0x40 */ unsigned short unk40;
    /* 0x42 */ unsigned short unk42;
};

struct Struct_803886A4 {
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned char unk6;
    /* 0x07 */ char unk7;
    /* 0x08 */ void* unk8;
    /* 0x0C */ void* unkC;
    /* 0x10 */ void* unk10;
    /* 0x14 */ void* mSummedOutput;
    /* 0x18 */ unsigned long unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x24 */ float mBlendPrevious;  // blends with the previous positions when positive
};

Struct_8037F554 g_skinGroups1[150];
Struct_80381AD4 g_skinGroups2[150];
Struct_80385ECC g_skinGroups3[150];
Struct_803886A4 g_skinState;
extern float g_matrixPalette[256][4][3];

void fn_80166870(const Struct_80166870* skin)
{
    // NON-MATCHING: 96 of 434 instructions differ (ours has 1 more), starting before the call to
    // fn_801967E8.
    int n = skin->mSingleMatrixGroups.mCount;
    if (150 < n) {
        n = 150;
    }
    g_skinState.unk0 = n;
    n = skin->mTwoMatrixGroups.mCount;
    if (n > 150) {
        n = 150;
    }
    g_skinState.unk2 = n;
    n = skin->mSummedGroups.mCount;
    if (n > 150) {
        n = 150;
    }
    g_skinState.unk4 = n;
    unsigned int nv = (skin->mVertexCount + 1) & ~1;
    int size = (nv * 0xC + 0x1F) & ~0x1F;
    char* buf;
    if (!(!g_vertexLighting)) {
        int all = size + ((0x1F + (nv * 8)) & ~0x1F);
        buf = (char*)allocScratch(all);
        g_scratchVertices = buf + size;
    } else {
        buf = (char*)allocScratch(size);
    }
    const char* pos = fn_80166870_inline(&skin->mPositionsNormals);
    for (int i = 0; i < g_skinState.unk0; i++) {
        Struct_8037F554* d = &g_skinGroups1[i];
        const char* p = fn_80166870_inline(&skin->mSingleMatrixGroups[i].mPositionsNormals);
        d->unk30 = p;
        d->unk34 = buf + (p - pos);
        d->unk38 = skin->mSingleMatrixGroups[i].mMatrix;
        d->unk3A = skin->mSingleMatrixGroups[i].mVertexCount;
        d->unk3C = skin->mSingleMatrixGroups[i].mCacheOffset;
    }
    for (int i = 0; i < g_skinState.unk2; i++) {
        Struct_80381AD4* d = &g_skinGroups2[i];
        const char* p = fn_80166870_inline(&skin->mTwoMatrixGroups[i].mPositionsNormals);
        d->unk60 = p;
        d->unk68 = buf + (p - pos);
        d->unk64 = fn_80166870_inline(&skin->mTwoMatrixGroups[i].mWeights);
        d->unk6C = skin->mTwoMatrixGroups[i].mFirstMatrix;
        d->unk6E = skin->mTwoMatrixGroups[i].mSecondMatrix;
        d->unk70 = skin->mTwoMatrixGroups[i].mVertexCount;
        d->unk72 = skin->mTwoMatrixGroups[i].mCacheOffset;
    }
    for (int i = 0; i < g_skinState.unk4; i++) {
        Struct_80385ECC* d = &g_skinGroups3[i];
        d->unk30 = fn_80166870_inline(&skin->mSummedGroups[i].unk8);
        d->unk38 = buf;
        d->unk34 = fn_80166870_inline(&skin->mSummedGroups[i].unkC);
        d->unk3C = fn_80166870_inline(&skin->mSummedGroups[i].unk10);
        d->unk40 = skin->mSummedGroups[i].mMatrix;
        d->unk42 = skin->mSummedGroups[i].mVertexCount;
    }
    g_skinState.unk6 = skin->mFixedPointScale;
    g_skinState.mSummedOutput = buf + skin->mSummedStart;
    g_skinState.unk20 = 0;
    g_skinState.unk1C = 0;
    g_skinState.unk18 = skin->mVertexCount * 0xC - skin->mSummedStart;
    if (g_skinLerpOn) {
        g_skinState.mBlendPrevious = g_skinLerp;
    } else {
        g_skinState.mBlendPrevious = 0.0f;
    }
    fn_8016B020(g_matrixPalette, &g_skinState);
    if (g_vertexLighting) {
        computeReflections(nv, buf, 4);
    }
    fn_80165AD8_inline(s_descSkinned);
    GXSetArray(9, buf, 0xC);
    GXSetArray(10, buf + 6, 0xC);
    GXSetArray(13, fn_80166870_inline(&skin->mTexCoords), 0x10);
    if (g_vertexLighting) {
        GXSetArray(14, g_scratchVertices, 8);
    } else {
        GXSetArray(14, fn_80166870_inline(&skin->mTexCoords) + 8, 0x10);
    }
    fn_801659E8_inline(s_vertexFormats[1], 9, 1, 3, g_skinState.unk6);
    fn_801659E8_inline(s_vertexFormats[1], 10, 0, 3, g_skinState.unk6);
    DCFlushRangeNoSync(buf, skin->mVertexCount * 0xC);
    GXCallDisplayList(fn_80166870_inline(&skin->mDisplayList), skin->mDisplayListSize);
    g_drawStats.unk0[1] += skin->mVertexCount;
}

TextureData* fn_80166F34(unsigned short w, unsigned short h, int fmt)
{
    // NON-MATCHING: 11 of 52 instructions differ (ours has 4 fewer), starting before the call to
    // __builtin_new.
    TextureData* t = new TextureData;
    void* img = memAllocAligned(0x20, GXGetTexBufferSize(w, h, gxTextureFormat(fmt), 0, 0), "c:/ad/jack/src/elem/bent/memdebug.h",
                            0x4E);
    t->mObjects = 0;
    t->mFormat = fmt;
    t->mWidth = w;
    t->mHeight = h;
    t->unk4 = 1;
    t->mImageCount = 1;
    t->unkA = 1;
    t->mMipLevels = 1;
    t->mPalette = 1;
    t->mImage.set(img);
    return t;
}

// 0x80167004
int beginRenderTarget(TextureData* target)
{
    g_savedViewport.mX = g_viewport.mRect[0];
    g_savedViewport.mY = g_viewport.mRect[1];
    g_savedViewport.mZ = g_viewport.mRect[2];
    g_savedViewport.mW = g_viewport.mRect[3];
    Vec4 rect;
    rect[0] = 0.0f;
    rect[1] = 0.0f;
    rect[2] = target->mWidth;
    g_renderTarget = target;
    rect[3] = target->mHeight;
    setViewport(&rect.mX);
    if (g_clearTargetToColor) {
        GXSetCopyClear(fn_80164910_inline2(g_targetClearColor), 0xFFFFFF);
        GXSetTexCopySrc(0, 0, g_renderTarget->mWidth, g_renderTarget->mHeight);
        GXSetTexCopyDst(g_renderTarget->mWidth, g_renderTarget->mHeight, gxTextureFormat(g_renderTarget->mFormat), 0);
        GXCopyTex(g_renderTarget->mImage.getOrNull(), 1);
        GXSetScissor(0, 0, g_renderTarget->mWidth - 1, g_renderTarget->mHeight - 1);
        g_clearTargetToColor = 0;
    } else {
        GXSetCopyClear(fn_80164910_inline2(g_whiteF), 0xFFFFFF);
        GXSetTexCopySrc(0, 0, g_renderTarget->mWidth, g_renderTarget->mHeight);
        GXSetTexCopyDst(g_renderTarget->mWidth, g_renderTarget->mHeight, gxTextureFormat(g_renderTarget->mFormat), 0);
        GXCopyTex(g_renderTarget->mImage.getOrNull(), 1);
        GXSetScissor(2, 2, g_renderTarget->mWidth - 5, g_renderTarget->mHeight - 5);
    }
    GXInvalidateTexAll();
    return 1;
}

// 0x80167464
void endRenderTarget()
{
    GXSetCopyClear(fn_80164910_inline2(g_blackF), 0xFFFFFF);
    GXSetTexCopySrc(0, 0, g_renderTarget->mWidth, g_renderTarget->mHeight);
    GXSetTexCopyDst(g_renderTarget->mWidth, g_renderTarget->mHeight, gxTextureFormat(g_renderTarget->mFormat), 0);
    GXCopyTex(g_renderTarget->mImage.getOrNull(), 1);
    g_renderTarget = 0;
    setViewport(&g_savedViewport.mX);
    GXSetScissor(0, 0, (int)g_savedViewport.mZ, (int)g_savedViewport.mW);
    GXInvalidateTexAll();
}

void transformPoint4(const Mat& m, const Vec& p, Vec4& out);  // transforms a point (with w)

static inline Mat operator*(const Mat& a, const Mat& b)
{
    Mat r;
    PSMTX44Concat(a.mValues, b.mValues, r.mValues);
    return r;
}

// the eye, transformed by the inverse of a view (inverted in place)
static inline Vec fn_80167674_inline(Mat& m)
{
    invertMatrix(m, m);
    Vec r;
    transformPoint(m, g_eye, r);
    return Vec(r.mX, r.mY, r.mZ);
}

void fn_80167674(DisplayListMesh* m, const void* list, const void* b, int fmt)
{
    // NON-MATCHING: the original reads g_scratchVertices for the last two calls through its address
    // in a register (`li r30, g_scratchVertices@sda21`, set after the switch); a reference local
    // there is hoisted to the top and takes a saved register of its own
    const unsigned short* idx = (const unsigned short*)((const char*)list + 4);
    int n = (*(const unsigned short*)((const char*)list + 2) + 1) & ~1;
    unsigned long size = (n * 8 + 0x1F) & ~0x1F;
    g_scratchVertices = allocScratch(size);
    Mat view = *(const Mat*)g_modelMatrices.mMatrices[0];
    transformPoint4(view, g_worldOffset, *(Vec4*)view.mValues[3]);
    Mat inv = view;
    Vec eye = fn_80167674_inline(inv);
    Mat mv;
    if (g_vertexLighting == 1) {
        mv = view;
    } else {
        mv = view * g_view;
    }
    int kind = 0;
    switch (fmt) {
    case 0:
        setGQR6(0, 0, 0, 0);
        kind = 4;
        break;
    case 1:
        setGQR6(10, 7, 10, 7);
        kind = 2;
        break;
    case 2:
        setGQR6(10, 6, 10, 6);
        kind = 1;
        break;
    }
    setGQR7(6, 6, 6, 6);
    reflectIndexed(&eye, idx, fn_80165E7C_inline(&m->mPositions),
                fn_80165E7C_inline(&m->mNormals), g_scratchVertices, n >> 1, mv.mValues, kind);
    setGQR6(8, 4, 8, 4);
    DCFlushRangeNoSync(g_scratchVertices, size);
}

// The water effect's parameters (set by the materials, elem/materials.cpp): the first matrix's
// rows are the environment map's scale (and the fresnel term in z), the refraction's scale (and the
// waves' height and frequency), the environment map's offset, and the waves' direction and phase;
// the second's are the screen's scale (and the refraction's offset in z) and, in row 2, its offset
// (g_waterWaves, g_waterScroll and the color at full depth g_waterDeepColor, defined at the top)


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

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

typedef Class_80167B30_Vec2 Vec2;

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return Vec4(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ, a.mW - b.mW);
}

static inline float fn_80167B30_inline3(const Vec& a, const Vec& b)  // dot
{
    return a.mX * b.mX + a.mY * b.mY + b.mZ * a.mZ;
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
    transformPoint(model, p, w);
    Vec4 c;
    transformPoint4(mvp, p, c);
    c.mW = 1.0f / c.mW;
    const Vec2& dir = *(const Vec2*)g_waterWaves.mValues[3];
    float k = cosf((w.mX * dir.unk0 + w.mY * dir.unk4 + (*(g_waterWaves.mValues + 3))[2]) * (*(g_waterWaves.mValues + 1))[2]);
    Vec n;
    Vec2& g = (Vec2&)n;  // the slope
    g = dir * k;
    g *= g_waterWaves.mValues[1][1];
    g *= a;
    float s = fastRsqrt(g.unk0 * g.unk0 + g.unk4 * g.unk4 + 1.0f);
    g *= s;
    n.mZ = s;
    Vec d = w - eye;
    float l = d.lengthSquared();
    if (l != 0.0f) {
        d *= fastRsqrt(l);
    }
    float dot = fn_80167B30_inline3(d, n);
    Vec r = -(n * (2.0f * dot) - d);
    Vec2 e(fn_80167B30_inline3(right, r), fn_80167B30_inline3(up, r));
    Vec4 col;
    float f = -(fabsf(dot) * g_waterWaves.mValues[0][2] - 1.0f);
    col.mW = f * f;
    Vec2 env = e * *(const Vec2*)g_waterWaves.mValues[0] + *(const Vec2*)(*(g_waterWaves.mValues + 2));
    (Vec&)col = (const Vec&)delta * a + (const Vec&)white;
    e.unk4 += (*(g_waterScroll.mValues + 0))[2];
    Vec2 refr = e * *(const Vec2*)g_waterWaves.mValues[1] * c.mW;
    e = (const Vec2&)c * c.mW + *(const Vec2*)g_waterScroll.mValues[2];
    e = refr + (e * *(const Vec2*)g_waterScroll.mValues[0]);
    e.unk4 = fn_80167B30_inline4(e.unk4, 0.93359375f);
    t0[i] = e;
    t1[i] = env;
    cl[i] = fn_80164910_inline(col.mX) << 24 | fn_80164910_inline(col.mY) << 16 |
            fn_80164910_inline(col.mZ) << 8 | fn_80164910_inline(col.mW);
}

// Environment mapping on the CPU for a list of vertices with 16-bit (format 1) or float (0) positions
void fn_80167B30(DisplayListMesh* m, const void* list, const void* b, int fmt)
{
    // NON-MATCHING: the original's stack frame is 0x68 bytes smaller; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 744 of
    // 1064 instructions differ (ours has 58 fewer), starting before the call to fn_801967E8.
    const unsigned short* e = (const unsigned short*)((const char*)list + 4);
    unsigned int n = *(const unsigned short*)((const char*)list + 2);
    unsigned long nv = (n + 1) & ~1;
    unsigned long t = (~0x1F) & (nv * 8 + 0x1F);
    unsigned long size = (t << 1) + ((nv * 4 + 0x1F) & ~0x1F);
    g_envMapCoords = allocScratch(size);
    g_scratchVertices = (char*)g_envMapCoords + t;
    g_litColors = (char*)g_scratchVertices + t;
    const char* pos = (const char*)fn_80165E7C_inline(&m->mPositions);
    const unsigned char* cols = (const unsigned char*)fn_80165E7C_inline(&m->mColors);
    Mat cam;
    g_cameraRotation.toTransform(g_eye, cam);
    Vec2* t0 = (Vec2*)g_envMapCoords;
    Vec2* t1 = (Vec2*)g_scratchVertices;
    unsigned long* cl = (unsigned long*)g_litColors;
    Vec right = *(const Vec*)cam.mValues[0];
    Vec up = *(const Vec*)cam.mValues[1];
    Vec eye = *(const Vec*)cam.mValues[3];
    Mat model = *(const Mat*)g_modelMatrices.mMatrices[0];
    transformPoint4(model, g_worldOffset, *(Vec4*)model.mValues[3]);
    Mat mvp = model * g_view * g_projection;
    Vec4 delta;
    Vec4 white(1.0f, 1.0f, 1.0f, 1.0f);
    delta = g_waterDeepColor - white;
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
    DCFlushRangeNoSync(g_envMapCoords, size);
}

// 0x80168BD0
void computeReflections(int count, const void* vertices, int kind)
{
    Mat inv = *(const Mat*)g_modelMatrices.mMatrices[0];
    Vec eye = fn_80167674_inline(inv);
    Mat mv;
    if (g_vertexLighting == 1) {
        mv = *(const Mat*)g_modelMatrices.mMatrices[0];
    } else {
        mv = *(const Mat*)g_modelMatrices.mMatrices[0] * g_view;
    }
    if (kind == 4) {
        reflectPacked(&eye, vertices, g_scratchVertices, count >> 1, mv.mValues);
    } else if (kind == 0) {
        reflectFloat(&eye, vertices, g_scratchVertices, count >> 1, mv.mValues);
    }
    DCFlushRangeNoSync(g_scratchVertices, count << 3);
}

// 0x80168E78
void copyDistortionTexture()
{
    if (g_display.mRefractionCopy) {
        int width = (int)g_viewport.mRect[2];
        int left = (width - g_distortionTexture->mWidth * 2) / 2;
        GXSetCopyClamp(3);
        GXSetTexCopySrc(left, 0, g_distortionTexture->mWidth * 2, 0x1E0);
        int fmt = gxTextureFormat(g_distortionTexture->mFormat);
        GXSetTexCopyDst(g_distortionTexture->mWidth, 0xF0, fmt, 1);
        GXCopyTex(g_distortionTexture->mImage.getOrNull(), 0);
        GXInvalidateTexAll();
    }
}

struct FrameBuffers {
    /* 0x00 */ void* unk0;
    /* 0x04 */ void* unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
};

// 0x80169170
FrameBuffers* getFrameBuffers(FrameBuffers* out)
{
    const FrameBufferSet& buffers = s_frameBuffers;
    out->unk0 = (*(buffers.m_buffers + 0));
    out->unk4 = buffers.m_buffers[1];
    out->unk8 = g_display.mFrameWidth;
    out->unkC = g_display.mFrameHeight;
    out->unk10 = g_display.mFrameWidth * 2;
    out->unk14 = g_display.mFrameWidth * g_display.mFrameHeight * 2;
    return out;
}

// 0x801691C8
void fn_801691C8(float value, int on)
{
    g_skinLerpOn = on;
    g_skinLerp = value;
}

// 0x801691D4
void fn_801691D4(const Vec4& color, int flags)  // empty (jackmain/game.cpp passes a colour and flags)
{
}

// 0x801691D8
void setClearColor(const Vec4& color, int flags)
{
    // The original keeps the flag tests and the four float compares though nothing depends on
    // them: both outcomes did something that only flow removed (after the jump passes), perhaps
    // a compiled-out debug print. The dead stores to the masked flags stand in for it.
    g_clearColor.mX = color.mX;
    g_clearFlags = flags;
    g_clearColor.mY = color.mY;
    g_clearColor.mZ = color.mZ;
    g_clearColor.mW = color.mW;
    int masked = flags & g_clearFlagMask;
    if (masked == flags && (masked & 1) && color.mX == g_activeClearColor.mX
        && color.mY == g_activeClearColor.mY && color.mZ == g_activeClearColor.mZ && color.mW == g_activeClearColor.mW) {
        masked = 0;
    } else {
        masked = 1;
    }
}

// 0x80169264
void fn_80169264()
{
    if (!g_drawPending) {
        return;
    }
    g_drawPending = 0;
}

void freeScratchBuffers();
void deleteDistortionTexture();

// 0x8016927C
void finishFrame()
{
    if (g_drawPending) {
        GXWaitDrawDone();
    }
    deleteDistortionTexture();
    freeScratchBuffers();
    fn_8016AD5C();
}

// 0x801692B4
int fn_801692B4()
{
    return 0;
}

// 0x801692BC
float* getScreenSizeFloats()
{
    return &g_displaySize.mWidth;
}

// 0x801692C4
float* getViewportFloats()
{
    return g_viewport.mRect;
}

// 0x801692D0
void getViewport(int* x, int* y, int* width, int* height)
{
    *x = (int)g_viewport.mRect[0];
    *y = (int)g_viewport.mRect[1];
    *width = (int)g_viewport.mRect[2];
    *height = (int)g_viewport.mRect[3];
}

// 0x80169340
void setViewportRect(int x, int y, int width, int height)
{
    Vec4 rect((float)x, (float)y, (float)width, (float)height);
    setViewport(&rect.mX);
}

// 0x801693F0
int fn_801693F0()
{
    return g_display.mProgressive;
}

// 0x801693FC
int fn_801693FC()
{
    return g_display.mProgressive;
}

// 0x80169408
DisplayState* getVideoMode()
{
    return (DisplayState*)&g_display.unk1C;
}

// 0x80169414
void fn_80169414()
{
    memset(&g_drawStats, 0, sizeof(g_drawStats));
    g_inFrame = 1;
    fn_801605C4();
    setViewport(g_viewport.mRect);
    g_clearFlags = 0;
}

// 0x80169550
void initScratchBuffers()
{
    g_skinState.unk8 = g_skinGroups1;
    g_skinState.unkC = g_skinGroups2;
    g_skinState.unk10 = g_skinGroups3;
    g_scratchBufferSize = 0x30000;
    for (int i = 0; i < 2; i++) {
        g_scratchBuffers[i] = memAllocAligned(0x20, g_scratchBufferSize + 0x3F, "c:/ad/jack/src/elem/bent/memdebug.h", 0x4E);
    }
    g_scratchUsed = 0;
    initLockedCache();
}

// 0x801695E8
void freeScratchBuffers()
{
    for (int i = 0; i < 2; i++) {
        memFreeAligned(g_scratchBuffers[i]);
    }
}

void releaseRenderTarget(TextureData* t, int a);

// 0x80169628
void deleteRenderTarget(TextureData* target)
{
    releaseRenderTarget(target, 0);
    ImagePtr* image = &target->mImage;
    memFreeAligned((char*)image + image->mOffset);
    delete target;
}

// 0x80169670
void saveScreenshot(const char* name)  // saves a screenshot (compiled out)
{
}

// 0x80169674
void fn_80169674()
{
    fn_801645E8();
}

// 0x80169694
void releaseRenderTarget(TextureData* target, int unused)
{
    releaseTextureObjects(target);
}

// 0x801696B4
TextureData* getScreenTexture()
{
    return g_screenTexture;
}

// 0x801696BC
int fn_801696BC()
{
    return 0;
}

// 0x801696C4
TextureData* getDistortionTexture()
{
    return g_distortionTexture;
}

// 0x801696CC
void createDistortionTexture()
{
    if (g_display.mRefractionCopy) {
        g_distortionTexture = fn_80166F34(0x100, 0x100, 0x11);
    }
}

// 0x8016970C
void deleteDistortionTexture()
{
    if (g_display.mRefractionCopy) {
        TextureData* texture = g_distortionTexture;
        releaseRenderTarget(texture, 0);
        const int* image = &texture->mImage.mOffset;
        memFreeAligned((char*)image + *image);
        delete texture;
        g_distortionTexture = 0;
    }
}

// 0x80169770
unsigned long roundUpInt(int value, int align)
{
    return (value + align - 1) & -align;
}

// 0x80169784
unsigned short roundUpShort(short value, short align)
{
    return (value + align - 1) & -align;
}


#include "elem/unk_static48.h"
