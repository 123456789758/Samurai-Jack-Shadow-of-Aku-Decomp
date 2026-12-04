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

union FifoWord {
    /* 0x00 */ float f;
    /* 0x00 */ unsigned long u;
    /* 0x00 */ unsigned short h;
};

// the graphics FIFO, as a member of the processor interface's registers (elem/particlequads.cpp)
struct ProcessorInterface {
    /* 0x0000 */ char pad[0x8000];
    /* 0x8000 */ FifoWord mFifo;
};

#define GX_FIFO (((volatile ProcessorInterface*)0xCC000000)->mFifo)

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
    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
    /* 0x08 */ float mZ;
    /* 0x0C */ float mNormalX;
    /* 0x10 */ float mNormalY;
    /* 0x14 */ float mNormalZ;
    /* 0x18 */ unsigned long mColor;
    /* 0x1C */ float mU0;
    /* 0x20 */ float mV0;
    /* 0x24 */ float mU1;
    /* 0x28 */ float mV1;
};

extern "C" int assertFailed(const char* expr, const char* msg, const char* file, int line);  // a failed assert
void* memAllocAligned(unsigned long align, unsigned long size, const char* file, int line);  // aligned alloc
void memFreeAligned(void* p);  // aligned free
extern "C" int roundUp(int x, int align);  // rounds up
int gxTextureFormat(int fmt);
void fn_801605C4();
void loadModelView();
void deleteTextureObjects();
void releaseTextureObjects(void* t);
void resetGXCache();
void setWorldOffset(float a, const Vec& v);
void setGQR6(int a, int b, int c, int d);
void setGQR7(int a, int b, int c, int d);
void skinVertices(void* palette, void* skin);
void initLockedCache();
extern "C" {
// the reflection vectors (hand-written assembly, elem/animchannels.cpp)
void reflectPacked(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void reflectFloat(const Vec* eye, const void* src, void* dst, int n, const float m[4][4]);
void reflectIndexed(const Vec* eye, const unsigned short* idx, const void* pos, const void* nrm, void* dst, int n,
                 const float m[4][4], int kind);
}
struct VideoMode;
int setVideoMode(VideoMode* v, int mode);
void invertMatrix(const Mat& m, Mat& out);  // inverse

// A texture resource made at run time
// A self-relative pointer (1: none)
struct ImagePtr {
    void* get() const { return (char*)this + mOffset; }
    void* getOrNull() const { return mOffset == 1 ? 0 : get(); }
    void set(void* ptr)
    {
        if (ptr) {
            mOffset = (char*)ptr - (char*)this;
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
        setVideoMode((VideoMode*)this, 0);  // (DisplayState is this file's view of it)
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
    DisplaySize(float width, float height)
    {
        mWidth = width;
        mHeight = height;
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
    /* 0x00 */ int mVertexCounts[4];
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

static inline int colorByte(float comp)  // a color component as a byte
{
    int i = (int)floor(comp * 256.0f);
    int value;
    if (i > 0) {
        value = 0xFF;
        if (value > i) {
            value = i;
        }
    } else {
        value = 0;
    }
    return value;
}

static inline GXColor toGXColor(const Vec4& color)
{
    GXColor gxColor;
    gxColor.r = colorByte(color.mX);
    gxColor.g = colorByte(color.mY);
    gxColor.b = colorByte(color.mZ);
    gxColor.a = colorByte(color.mW);
    return gxColor;
}

void* allocScratch(int size);  // takes scratch memory

// 0x80164910
void disableFog()
{
    GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, toGXColor(g_blackF));
}

extern SettingHandle g_renderFog;  // "render/fog" (elem/rendersettings.cpp)

// 0x80164A84
void setGXFog(float start, float end, const Vec4& color)
{
    if (end > 0.0f && g_renderFog.getValue()) {
        GXSetFog(2, start, end, 0.1f, 10000.0f, toGXColor(color));
    } else {
        GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, toGXColor(g_blackF));
    }
}

// 0x80164D7C
void verifyMessage(int level, unsigned long id, const char* msg)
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
    const char* cursor;
    switch (level) {
    case 0:
        cursor = "NONE";
        break;
    case 1:
        cursor = "SEVERE";
        break;
    case 2:
        cursor = "MEDIUM";
        break;
    case 3:
        cursor = "ALL";
        break;
    default:
        cursor = "<unknown>";
        break;
    }
    char buf[260];
    sprintf(buf, "GXvf/%d %s: ", id, cursor);
    int len = strlen(buf);
    int width = 0x3C;
    int written = len;
    if (written < width) {
        written = width;
    }
    int line = written + 0x14;
    int left = strlen(msg);
    int pad = line - len;
    if (pad > left) {
        pad = left;
    }
    OSReport("%s%.*s\n", buf, pad, msg);
    for (left -= pad; left; left -= pad) {
        msg += pad;
        pad = line - len;
        if (pad > left) {
            pad = left;
        }
        OSReport("%*s%.*s\n", len, "", pad, msg);
    }
}

void setViewport(const float* v);
void setUpVertexFormats();
void onDrawDone();
void initScratchBuffers();
void createDistortionTexture();
unsigned short roundUpShort(short x, short a);
TextureData* newTexture(unsigned short w, unsigned short h, int fmt);

// 0x80164F74
void setDisplayMode(float gamma, const DisplayState* mode)
{
    // NON-MATCHING: 56 of 361 instructions differ (ours has 1 fewer), starting before the call to
    // GXGetNumXfbLines.
    resetGXCache();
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
        g_screenTexture = newTexture(0x100, 0x100, 0x11);
    }
    createDistortionTexture();
    if ((unsigned long)(roundUpShort(g_display.mRenderMode.fbWidth, 0x10) * g_display.mRenderMode.xfbHeight * 2) > s_frameBuffers.m_sizeMax &&
        assertFailed("fbSize <= s_frameBuffers.m_sizeMax", "Display is too big for pre-allocated frame buffers",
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
    setUpVertexFormats();
    initScratchBuffers();
    int gammaIndex = 0;
    if (gamma != 1.0f) {
        if (gamma == 1.7f) {
            gammaIndex = 1;
        } else if (gamma == 2.2f) {
            gammaIndex = 2;
        }
    }
    GXSetDispCopyGamma(gammaIndex);
    GXSetDrawDoneCallback(onDrawDone);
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

// 0x8016569C
int endFrame(int clear)
{
    // NON-MATCHING: 24 of 211 instructions differ (ours has 3 fewer), starting before the call to
    // GXSetZMode.
    if (g_display.mRenderToTexture) {
        int left = (int)g_viewport.mRect[2] - g_screenTexture->mWidth * 2;
        GXSetTexCopySrc(left / 2, 0, g_screenTexture->mWidth * 2, g_screenTexture->mHeight * 2);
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
    GXSetCopyClear(toGXColor(g_clearColor), 0xFFFFFF);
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

static inline void setVtxAttrFmt(int fmt, int attr, int cnt, int type, unsigned char frac)
{
    VertexFormatCache* cache = &g_vertexFormatStates[fmt][attr];
    if (cache->mCount != cnt || cache->mType != type || cache->mFraction != frac) {
        cache->mCount = cnt;
        cache->mType = type;
        cache->mFraction = frac;
        GXSetVtxAttrFmt(fmt, attr, cnt, type, frac);
    }
}

// A vertex format's attributes from a list (the cached GXSetVtxAttrFmtv)
static inline void setVtxAttrFmts(int fmt, const GXVtxAttrFmtList* list)
{
    VertexFormatCache* row = g_vertexFormatStates[fmt];
    for (; list->attr != 0xFF; list++) {
        int attr = list->attr;
        int cnt = list->cnt;
        int type = list->type;
        unsigned char frac = list->frac;
        VertexFormatCache* cache = &row[attr];
        if (cache->mCount != cnt || cache->mType != type || cache->mFraction != frac) {
            cache->mCount = cnt;
            cache->mType = type;
            cache->mFraction = frac;
            GXSetVtxAttrFmt(fmt, attr, cnt, type, frac);
        }
    }
}

// 0x801659E8
void setUpVertexFormats()
{
    // NON-MATCHING: the original reuses the loop test's load of `attr` in the body and reads the
    // entry through a second pointer register (`mr r6, r31`); ours reloads it.
    for (int fmt = 0; fmt < 7; fmt++) {
        const GXVtxAttrFmtList* list = g_attrFormats[fmt];
        if (list) {
            setVtxAttrFmts(fmt, list);
        }
    }
    setupVertices(0, 0, 0, 1);
}

static inline void setVtxDesc(const void* desc)  // sets the vertex description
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
// An indexed vertex with a color (kind 0)
struct LitVertex {
    /* 0x00 */ float mPosition[3];
    /* 0x0C */ float mNormal[3];
    /* 0x18 */ unsigned char mColor[4];
    /* 0x1C */ float mTexCoord[2];
    /* 0x24 */ float mTexCoord2[2];
};

// An indexed vertex without one (kind 2)
struct UnlitVertex {
    /* 0x00 */ float mPosition[4];
    /* 0x10 */ float mNormal[4];
    /* 0x20 */ float mTexCoord[2];
    /* 0x28 */ float mTexCoord2[2];
};

void setupVertices(int count, int kind, const void* vertices, int direct)
{
    if (kind == 0) {
        if (g_vertexLighting) {
            g_scratchVertices = allocScratch((((count + 1) * 8 & ~0xF) + 0x1F) & ~0x1F);
            computeReflections(count, vertices, 0);
        }
        if (direct) {
            setVtxDesc(s_descDirect);
        } else {
            setVtxDesc(s_descIndexed);
            const LitVertex* lit = (const LitVertex*)vertices;
            GXSetArray(9, lit->mPosition, sizeof(LitVertex));
            GXSetArray(10, lit->mNormal, sizeof(LitVertex));
            GXSetArray(11, lit->mColor, sizeof(LitVertex));
            GXSetArray(13, lit->mTexCoord, sizeof(LitVertex));
            if (g_vertexLighting) {
                GXSetArray(14, g_scratchVertices, 8);
            } else {
                GXSetArray(14, lit->mTexCoord2, sizeof(LitVertex));
            }
        }
        setVtxAttrFmt(s_vertexFormats[0], 9, 1, 4, 0);
        setVtxAttrFmt(s_vertexFormats[0], 10, 0, 4, 0);
        setVtxAttrFmt(s_vertexFormats[0], 13, 1, 4, 0);
        setVtxAttrFmt(s_vertexFormats[0], 14, 1, 4, 0);
    } else if (kind == 1) {
    } else if (kind == 2) {
        if (direct) {
            setVtxDesc(s_descUnlitDirect);
        } else {
            setVtxDesc(s_descUnlitIndexed);
            const UnlitVertex* unlit = (const UnlitVertex*)vertices;
            GXSetArray(9, unlit->mPosition, sizeof(UnlitVertex));
            GXSetArray(10, unlit->mNormal, sizeof(UnlitVertex));
            GXSetArray(13, unlit->mTexCoord, sizeof(UnlitVertex));
            if (g_vertexLighting) {
                GXSetArray(14, g_scratchVertices, 8);
            } else {
                GXSetArray(14, unlit->mTexCoord2, sizeof(UnlitVertex));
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
    /* 0x10 */ int mTexCoords2;
    /* 0x14 */ unsigned char mPositionFormat;
    /* 0x15 */ unsigned char mTexCoordFormats;  // the texture coordinates' formats
    /* 0x16 */ unsigned char mTexCoordFormats2;
};

// Position and texture coordinate formats: the component type (a word), the stride and the
// fraction bits
extern const unsigned char g_positionFormats[3][8] = {{0, 0, 0, 4, 12, 0}, {0, 0, 0, 3, 6, 10}, {0, 0, 0, 1, 3, 10}};
extern const unsigned char g_texCoordFormats[2][8] = {{0, 0, 0, 4, 8, 0}, {0, 0, 0, 3, 4, 12}};

void drawDisplayListMesh(DisplayListMesh* m, const void* list, const void* b, int fmt);
void envMapVertices(DisplayListMesh* m, const void* list, const void* b, int fmt);

static inline const void* relPtr(const int* off)  // a self-relative offset
{
    return (const char*)off + *off;
}

// 1 is the null offset
static inline const void* relPtrOrNull(const int* off)
{
    return *off == 1 ? 0 : relPtr(off);
}

// 0x80165E7C
void setMeshArrays(int unused1, int unused2, DisplayListMesh* mesh, const void* list, const void* colors)
{
    switch (g_vertexLighting) {
    case 0:
        break;
    case 1:
    case 2:
        drawDisplayListMesh(mesh, list, colors, mesh->mPositionFormat);
        break;
    case 3:
        envMapVertices(mesh, list, colors, mesh->mPositionFormat);
        break;
    }
    if (g_vertexLighting == 3) {
        setVtxDesc(s_descEnvIndexed);
    } else {
        setVtxDesc(s_descIndexed);
    }
    const unsigned char* posFormat = g_positionFormats[mesh->mPositionFormat];
    const unsigned char* texFormat0 = g_texCoordFormats[mesh->mTexCoordFormats];
    const unsigned char* texFormat1 = g_texCoordFormats[mesh->mTexCoordFormats2];
    GXSetArray(9, relPtrOrNull(&mesh->mPositions), posFormat[4]);
    setVtxAttrFmt(s_vertexFormats[0], 9, 1, *(const int*)posFormat, posFormat[5]);
    switch (g_vertexLighting) {
    case 0:
        GXSetArray(10, relPtrOrNull(&mesh->mNormals), 3);
        GXSetArray(11, relPtrOrNull(&mesh->mColors), 4);
        GXSetArray(13, relPtrOrNull(&mesh->mTexCoords), texFormat0[4]);
        GXSetArray(14, relPtrOrNull(&mesh->mTexCoords2), texFormat1[4]);
        setVtxAttrFmt(s_vertexFormats[0], 10, 0, 1, 6);
        setVtxAttrFmt(s_vertexFormats[0], 13, 1, *(const int*)texFormat0, texFormat0[5]);
        setVtxAttrFmt(s_vertexFormats[0], 14, 1, *(const int*)texFormat1, texFormat1[5]);
        break;
    case 1:
    case 2:
        GXSetArray(10, relPtrOrNull(&mesh->mNormals), 3);
        GXSetArray(11, relPtrOrNull(&mesh->mColors), 4);
        GXSetArray(13, relPtrOrNull(&mesh->mTexCoords), texFormat0[4]);
        GXSetArray(14, g_scratchVertices, 8);
        setVtxAttrFmt(s_vertexFormats[0], 10, 0, 1, 6);
        setVtxAttrFmt(s_vertexFormats[0], 13, 1, *(const int*)texFormat0, texFormat0[5]);
        setVtxAttrFmt(s_vertexFormats[0], 14, 1, 4, 0);
        break;
    case 3:
        GXSetArray(11, g_litColors, 4);
        GXSetArray(12, relPtrOrNull(&mesh->mColors), 4);
        GXSetArray(13, g_envMapCoords, 8);
        GXSetArray(14, g_scratchVertices, 8);
        setVtxAttrFmt(s_vertexFormats[0], 13, 1, 4, 0);
        setVtxAttrFmt(s_vertexFormats[0], 14, 1, 4, 0);
        break;
    }
}

void drawPrimitives(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int kind,
                    int type, int direct);
struct SkinnedMesh;
void setUpSkin(const SkinnedMesh* skin);

// 0x80166508
void drawMesh(const MeshBatch* batch)
{
    // NON-MATCHING: the original's second setWorldOffset call sets no vector argument (r4 is left
    // as it is), and its first loads the float after building the vector.
    unsigned short flags = batch->mFlags;
    if (flags & 1) {
        setWorldOffset(batch->mLevelData[0], Vec(0.0f, 0.0f, 0.0f));
        loadModelView();
        if (g_clipMode != 1) {
            g_clipMode = 1;
            GXSetClipMode(1);
        }
        setUpSkin((const SkinnedMesh*)batch->mVertices);
    } else {
        if (flags & 2) {
            setWorldOffset(batch->mLevelData[3], Vec(0.0f, 0.0f, 0.0f));
            loadModelView();
            if (g_clipMode != g_clipEnabled) {
                g_clipMode = g_clipEnabled;
                GXSetClipMode(g_clipEnabled);
            }
            setMeshArrays(batch->mVertexCount, batch->mVertexFormat, (DisplayListMesh*)batch->mVertices, batch->mIndices,
                          (const void*)batch->mIndexCount);
            GXCallDisplayList(batch->mIndices, batch->mIndexCount);
            g_drawStats.mVertexCounts[0] += batch->mVertexCount;
        } else {
            drawPrimitives(batch->mIndexCount, (const unsigned short*)batch->mIndices, batch->mVertexCount, batch->mVertices,
                        batch->mVertexFormat, batch->mPrimitive, (flags >> 2) & 1);
        }
    }
}

// 0x80166620
void drawPrimitives(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int kind, int type,
                 int direct)
{
    // NON-MATCHING: the address copies, the texture coordinates' registers
    setWorldOffset(1.0f, Vec(0.0f, 0.0f, 0.0f));
    loadModelView();
    if (g_clipMode != g_clipEnabled) {
        g_clipMode = g_clipEnabled;
        GXSetClipMode(g_clipEnabled);
    }
    g_drawStats.mVertexCounts[0] += nVertices;
    setupVertices(nVertices, kind, vertices, direct);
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
            const DirectVertex* p = (const DirectVertex*)vertices;
            GXBegin(g_primitiveTypes[type], s_vertexFormats[kind], nIndices);
            for (int i = 0; i < nIndices; i++) {
                GXPosition3f32(p[indices[i]].mX, p[indices[i]].mY, p[indices[i]].mZ);
                GXNormal3f32(p[indices[i]].mNormalX, p[indices[i]].mNormalY, p[indices[i]].mNormalZ);
                GXColor1u32(p[indices[i]].mColor);
                GXTexCoord2f32(p[indices[i]].mU0, p[indices[i]].mV0);
                if (g_vertexLighting) {
                    const float* t = (const float*)g_scratchVertices + indices[i] * 2;
                    GXTexCoord2f32(t[0], t[1]);
                } else {
                    GXTexCoord2f32(p[indices[i]].mU1, p[indices[i]].mV1);
                }
            }
        }
    }
}

// A skinned mesh ('bmsh'): vertex groups on one matrix, on two with weights, and on several summed
// into the output, then the texture coordinates and the display list. Offsets are self-relative.
struct SkinGroup1 {  // 0x10
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short mMatrix;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mVertexCount;  // number of vertices
    /* 0x08 */ int mPositionsNormals;             // positions and normals
    /* 0x0C */ char unkC[0x3];
    /* 0x0F */ unsigned char mCacheOffset;   // offset in the cache buffer
};

struct SkinGroup2 {  // 0x18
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

struct SkinGroupSummed {  // 0x14
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short mMatrix;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mVertexCount;  // number of vertices
    /* 0x08 */ int mSource;
    /* 0x0C */ int mSource2;
    /* 0x10 */ int mSource3;
};

static inline const char* relPointer(const int* msg)  // a self-relative pointer
{
    return (const char*)msg + *msg;
}

// a counted list at a self-relative offset
template <class T>
struct SkinList {
    const T& operator[](int i) const { return ((const T*)((const char*)&mOffset + mOffset))[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// an inline: setupVertices calls its out-of-line copy, the later functions inline it. Defined after
// drawPrimitives (which doesn't use it): its assert string follows that function's constants in .rodata.
// 0x80169464
inline void* allocScratch(int size)
{
    do {
        if (!(size <= g_scratchBufferSize) && assertFailed("size <= gBufferSize", 0, __FILE__, 0x5C8) == 1)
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

struct SkinnedMesh {
    /* 0x00 */ SkinList<SkinGroup1> mSingleMatrixGroups;
    /* 0x08 */ SkinList<SkinGroup2> mTwoMatrixGroups;
    /* 0x10 */ SkinList<SkinGroupSummed> mSummedGroups;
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
struct SkinJob1 {  // 0x40
    /* 0x00 */ float mMatrix[3][4];
    /* 0x30 */ const void* mSource;
    /* 0x34 */ void* mDest;
    /* 0x38 */ unsigned short mMatrixIndex;
    /* 0x3A */ unsigned short mVertexCount;
    /* 0x3C */ unsigned char mCacheOffset;
    /* 0x3D */ char unk3D[0x3];
};

struct SkinJob2 {  // 0x74
    /* 0x00 */ float mMatrix1[3][4];
    /* 0x30 */ float mMatrix2[3][4];
    /* 0x60 */ const void* mSource;
    /* 0x64 */ const void* mWeights;
    /* 0x68 */ void* mDest;
    /* 0x6C */ unsigned short mMatrixIndex1;
    /* 0x6E */ unsigned short mMatrixIndex2;
    /* 0x70 */ unsigned short mVertexCount;
    /* 0x72 */ unsigned char mCacheOffset;
    /* 0x73 */ char unk73;
};

struct SkinJobSummed {  // 0x44
    /* 0x00 */ float mMatrix[3][4];
    /* 0x30 */ const void* mSource;
    /* 0x34 */ const void* mSource2;
    /* 0x38 */ void* mDest;
    /* 0x3C */ const void* mSource3;
    /* 0x40 */ unsigned short mMatrixIndex;
    /* 0x42 */ unsigned short mVertexCount;
};

struct SkinState {
    /* 0x00 */ unsigned short mGroup1Count;
    /* 0x02 */ unsigned short mGroup2Count;
    /* 0x04 */ unsigned short mSummedCount;
    /* 0x06 */ unsigned char mFixedPointScale;
    /* 0x07 */ char unk7;
    /* 0x08 */ void* mGroup1Jobs;
    /* 0x0C */ void* mGroup2Jobs;
    /* 0x10 */ void* mSummedJobs;
    /* 0x14 */ void* mSummedOutput;
    /* 0x18 */ unsigned long mSummedSize;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x24 */ float mBlendPrevious;  // blends with the previous positions when positive
};

SkinJob1 g_skinGroups1[150];
SkinJob2 g_skinGroups2[150];
SkinJobSummed g_skinGroups3[150];
SkinState g_skinState;
extern float g_matrixPalette[256][4][3];

// 0x80166870
void setUpSkin(const SkinnedMesh* skin)
{
    // NON-MATCHING: 96 of 434 instructions differ (ours has 1 more), starting before the call to
    // assertFailed.
    int count = skin->mSingleMatrixGroups.mCount;
    if (150 < count) {
        count = 150;
    }
    g_skinState.mGroup1Count = count;
    count = skin->mTwoMatrixGroups.mCount;
    if (count > 150) {
        count = 150;
    }
    g_skinState.mGroup2Count = count;
    count = skin->mSummedGroups.mCount;
    if (count > 150) {
        count = 150;
    }
    g_skinState.mSummedCount = count;
    unsigned int vertexCount = (skin->mVertexCount + 1) & ~1;
    int size = (vertexCount * 0xC + 0x1F) & ~0x1F;
    char* buf;
    if (!(!g_vertexLighting)) {
        int all = size + ((0x1F + (vertexCount * 8)) & ~0x1F);
        buf = (char*)allocScratch(all);
        g_scratchVertices = buf + size;
    } else {
        buf = (char*)allocScratch(size);
    }
    const char* pos = relPointer(&skin->mPositionsNormals);
    for (int i = 0; i < g_skinState.mGroup1Count; i++) {
        SkinJob1* job = &g_skinGroups1[i];
        const char* str = relPointer(&skin->mSingleMatrixGroups[i].mPositionsNormals);
        job->mSource = str;
        job->mDest = buf + (str - pos);
        job->mMatrixIndex = skin->mSingleMatrixGroups[i].mMatrix;
        job->mVertexCount = skin->mSingleMatrixGroups[i].mVertexCount;
        job->mCacheOffset = skin->mSingleMatrixGroups[i].mCacheOffset;
    }
    for (int i = 0; i < g_skinState.mGroup2Count; i++) {
        SkinJob2* job = &g_skinGroups2[i];
        const char* str = relPointer(&skin->mTwoMatrixGroups[i].mPositionsNormals);
        job->mSource = str;
        job->mDest = buf + (str - pos);
        job->mWeights = relPointer(&skin->mTwoMatrixGroups[i].mWeights);
        job->mMatrixIndex1 = skin->mTwoMatrixGroups[i].mFirstMatrix;
        job->mMatrixIndex2 = skin->mTwoMatrixGroups[i].mSecondMatrix;
        job->mVertexCount = skin->mTwoMatrixGroups[i].mVertexCount;
        job->mCacheOffset = skin->mTwoMatrixGroups[i].mCacheOffset;
    }
    for (int i = 0; i < g_skinState.mSummedCount; i++) {
        SkinJobSummed* job = &g_skinGroups3[i];
        job->mSource = relPointer(&skin->mSummedGroups[i].mSource);
        job->mDest = buf;
        job->mSource2 = relPointer(&skin->mSummedGroups[i].mSource2);
        job->mSource3 = relPointer(&skin->mSummedGroups[i].mSource3);
        job->mMatrixIndex = skin->mSummedGroups[i].mMatrix;
        job->mVertexCount = skin->mSummedGroups[i].mVertexCount;
    }
    g_skinState.mFixedPointScale = skin->mFixedPointScale;
    g_skinState.mSummedOutput = buf + skin->mSummedStart;
    g_skinState.unk20 = 0;
    g_skinState.unk1C = 0;
    g_skinState.mSummedSize = skin->mVertexCount * 0xC - skin->mSummedStart;
    if (g_skinLerpOn) {
        g_skinState.mBlendPrevious = g_skinLerp;
    } else {
        g_skinState.mBlendPrevious = 0.0f;
    }
    skinVertices(g_matrixPalette, &g_skinState);
    if (g_vertexLighting) {
        computeReflections(vertexCount, buf, 4);
    }
    setVtxDesc(s_descSkinned);
    GXSetArray(9, buf, 0xC);
    GXSetArray(10, buf + 6, 0xC);
    GXSetArray(13, relPointer(&skin->mTexCoords), 0x10);
    if (g_vertexLighting) {
        GXSetArray(14, g_scratchVertices, 8);
    } else {
        GXSetArray(14, relPointer(&skin->mTexCoords) + 8, 0x10);
    }
    setVtxAttrFmt(s_vertexFormats[1], 9, 1, 3, g_skinState.mFixedPointScale);
    setVtxAttrFmt(s_vertexFormats[1], 10, 0, 3, g_skinState.mFixedPointScale);
    DCFlushRangeNoSync(buf, skin->mVertexCount * 0xC);
    GXCallDisplayList(relPointer(&skin->mDisplayList), skin->mDisplayListSize);
    g_drawStats.mVertexCounts[1] += skin->mVertexCount;
}

// 0x80166F34
TextureData* newTexture(unsigned short width, unsigned short height, int fmt)
{
    // NON-MATCHING: 11 of 52 instructions differ (ours has 4 fewer), starting before the call to
    // __builtin_new.
    TextureData* made = new TextureData;
    void* img = memAllocAligned(0x20, GXGetTexBufferSize(width, height, gxTextureFormat(fmt), 0, 0), "c:/ad/jack/src/elem/bent/memdebug.h",
                            0x4E);
    made->mObjects = 0;
    made->mFormat = fmt;
    made->mWidth = width;
    made->mHeight = height;
    made->unk4 = 1;
    made->mImageCount = 1;
    made->unkA = 1;
    made->mMipLevels = 1;
    made->mPalette = 1;
    made->mImage.set(img);
    return made;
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
        GXSetCopyClear(toGXColor(g_targetClearColor), 0xFFFFFF);
        GXSetTexCopySrc(0, 0, g_renderTarget->mWidth, g_renderTarget->mHeight);
        GXSetTexCopyDst(g_renderTarget->mWidth, g_renderTarget->mHeight, gxTextureFormat(g_renderTarget->mFormat), 0);
        GXCopyTex(g_renderTarget->mImage.getOrNull(), 1);
        GXSetScissor(0, 0, g_renderTarget->mWidth - 1, g_renderTarget->mHeight - 1);
        g_clearTargetToColor = 0;
    } else {
        GXSetCopyClear(toGXColor(g_whiteF), 0xFFFFFF);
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
    GXSetCopyClear(toGXColor(g_blackF), 0xFFFFFF);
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
static inline Vec eyeInView(Mat& matrix)
{
    invertMatrix(matrix, matrix);
    Vec vec;
    transformPoint(matrix, g_eye, vec);
    return Vec(vec.mX, vec.mY, vec.mZ);
}

// A display list's data: the vertex count, then each vertex's indices (5 shorts: position, normal,
// color, texture coordinates)
struct DisplayListData {
    /* 0x0 */ unsigned short unk0;
    /* 0x2 */ unsigned short mVertexCount;
    /* 0x4 */ unsigned short mIndices[1];
};

// 0x80167674
void drawDisplayListMesh(DisplayListMesh* mesh, const void* list, const void* arrays, int fmt)
{
    // NON-MATCHING: the original reads g_scratchVertices for the last two calls through its address
    // in a register (`li r30, g_scratchVertices@sda21`, set after the switch); a reference local
    // there is hoisted to the top and takes a saved register of its own
    const unsigned short* idx = ((const DisplayListData*)list)->mIndices;
    int count = (((const DisplayListData*)list)->mVertexCount + 1) & ~1;
    unsigned long size = (count * 8 + 0x1F) & ~0x1F;
    g_scratchVertices = allocScratch(size);
    Mat view = *(const Mat*)g_modelMatrices.mMatrices[0];
    transformPoint4(view, g_worldOffset, *(Vec4*)view.mValues[3]);
    Mat inv = view;
    Vec eye = eyeInView(inv);
    Mat matrix;
    if (g_vertexLighting == 1) {
        matrix = view;
    } else {
        matrix = view * g_view;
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
    reflectIndexed(&eye, idx, relPtrOrNull(&mesh->mPositions),
                relPtrOrNull(&mesh->mNormals), g_scratchVertices, count >> 1, matrix.mValues, kind);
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
class Vec2 {
public:
    Vec2() {}
    Vec2(float valueX, float valueY)
    {
        mX = valueX;
        mY = valueY;
    }
    Vec2(const Vec2& other)
    {
        mX = other.mX;
        mY = other.mY;
    }
    Vec2 operator*(float scale) const { return Vec2(mX * scale, scale * mY); }
    Vec2 operator*(const Vec2& other) const
    {
        return Vec2(mX * other.mX, mY * other.mY);
    }
    Vec2 operator+(const Vec2& other) const
    {
        return Vec2(mX + other.mX, mY + other.mY);
    }
    Vec2& operator*=(float scale)
    {
        mX *= scale;
        mY *= scale;
        return *this;
    }

    /* 0x00 */ float mX;
    /* 0x04 */ float mY;
};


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

static inline float dotOf(const Vec& left, const Vec& right)  // dot
{
    return left.mX * right.mX + left.mY * right.mY + right.mZ * left.mZ;
}

static inline float smallerOf(float first, float second)  // the smaller
{
    if (first <= second) {
        return first;
    }
    return second;
}

// One vertex: the refraction's and the environment map's texture coordinates and the color
static inline void envMapVertex(const Mat& model, const Mat& mvp, const Vec& right, const Vec& up,
                                       const Vec& eye, const Vec4& white, const Vec4& delta, const Vec& pos,
                                       float alpha, Vec2* uv0, Vec2* uv1, unsigned long* colorOut, int i)
{
    Vec vec;
    transformPoint(model, pos, vec);
    Vec4 color;
    transformPoint4(mvp, pos, color);
    color.mW = 1.0f / color.mW;
    const Vec2& dir = *(const Vec2*)g_waterWaves.mValues[3];
    float wave = cosf((vec.mX * dir.mX + vec.mY * dir.mY + (*(g_waterWaves.mValues + 3))[2]) * (*(g_waterWaves.mValues + 1))[2]);
    Vec normal;
    Vec2& slope = (Vec2&)normal;  // the slope
    slope = dir * wave;
    slope *= g_waterWaves.mValues[1][1];
    slope *= alpha;
    float norm = fastRsqrt(slope.mX * slope.mX + slope.mY * slope.mY + 1.0f);
    slope *= norm;
    normal.mZ = norm;
    Vec toVertex = vec - eye;
    float distSq = toVertex.lengthSquared();
    if (distSq != 0.0f) {
        toVertex *= fastRsqrt(distSq);
    }
    float dot = dotOf(toVertex, normal);
    Vec reflected = -(normal * (2.0f * dot) - toVertex);
    Vec2 envUV(dotOf(right, reflected), dotOf(up, reflected));
    Vec4 col;
    float fresnel = -(fabsf(dot) * g_waterWaves.mValues[0][2] - 1.0f);
    col.mW = fresnel * fresnel;
    Vec2 env = envUV * *(const Vec2*)g_waterWaves.mValues[0] + *(const Vec2*)(*(g_waterWaves.mValues + 2));
    (Vec&)col = (const Vec&)delta * alpha + (const Vec&)white;
    envUV.mY += (*(g_waterScroll.mValues + 0))[2];
    Vec2 refr = envUV * *(const Vec2*)g_waterWaves.mValues[1] * color.mW;
    envUV = (const Vec2&)color * color.mW + *(const Vec2*)g_waterScroll.mValues[2];
    envUV = refr + (envUV * *(const Vec2*)g_waterScroll.mValues[0]);
    envUV.mY = smallerOf(envUV.mY, 0.93359375f);
    uv0[i] = envUV;
    uv1[i] = env;
    colorOut[i] = colorByte(col.mX) << 24 | colorByte(col.mY) << 16 |
            colorByte(col.mZ) << 8 | colorByte(col.mW);
}

// 0x80167B30
// Environment mapping on the CPU for a list of vertices with 16-bit (format 1) or float (0) positions
void envMapVertices(DisplayListMesh* mesh, const void* list, const void* arrays, int fmt)
{
    // NON-MATCHING: the original's stack frame is 0x68 bytes smaller; the original copies a struct
    // field by field where ours copies words; an if/else is laid out the other way round; 744 of
    // 1064 instructions differ (ours has 58 fewer), starting before the call to assertFailed.
    const unsigned short* entry = ((const DisplayListData*)list)->mIndices;
    unsigned int count = ((const DisplayListData*)list)->mVertexCount;
    unsigned long evenCount = (count + 1) & ~1;
    unsigned long texSize = (~0x1F) & (evenCount * 8 + 0x1F);
    unsigned long size = (texSize << 1) + ((evenCount * 4 + 0x1F) & ~0x1F);
    g_envMapCoords = allocScratch(size);
    g_scratchVertices = (char*)g_envMapCoords + texSize;
    g_litColors = (char*)g_scratchVertices + texSize;
    const char* pos = (const char*)relPtrOrNull(&mesh->mPositions);
    const unsigned char* cols = (const unsigned char*)relPtrOrNull(&mesh->mColors);
    Mat cam;
    g_cameraRotation.toTransform(g_eye, cam);
    Vec2* texCoords0 = (Vec2*)g_envMapCoords;
    Vec2* texCoords1 = (Vec2*)g_scratchVertices;
    unsigned long* colors = (unsigned long*)g_litColors;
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
        for (i = 0; i < count; i++, entry += 5) {
            const Vec& vertexPos = *(const Vec*)(pos + entry[0] * 0xC);
            float alpha = cols[entry[2] * 4 + 3] / 255.0f;
            envMapVertex(model, mvp, right, up, eye, white, delta, vertexPos, alpha, texCoords0, texCoords1, colors, i);
        }
        break;
    case 1:
        for (i = 0; i < count; i++, entry += 5) {
            const short* shortPos = (const short*)(pos + entry[0] * 6);
            Vec vertexPos(shortPos[0] * (1.0f / 1024.0f), shortPos[1] * (1.0f / 1024.0f), shortPos[2] * (1.0f / 1024.0f));
            float alpha = cols[entry[2] * 4 + 3] / 255.0f;
            envMapVertex(model, mvp, right, up, eye, white, delta, vertexPos, alpha, texCoords0, texCoords1, colors, i);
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
    Vec eye = eyeInView(inv);
    Mat matrix;
    if (g_vertexLighting == 1) {
        matrix = *(const Mat*)g_modelMatrices.mMatrices[0];
    } else {
        matrix = *(const Mat*)g_modelMatrices.mMatrices[0] * g_view;
    }
    if (kind == 4) {
        reflectPacked(&eye, vertices, g_scratchVertices, count >> 1, matrix.mValues);
    } else if (kind == 0) {
        reflectFloat(&eye, vertices, g_scratchVertices, count >> 1, matrix.mValues);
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
    /* 0x00 */ void* mBuffer0;
    /* 0x04 */ void* mBuffer1;
    /* 0x08 */ int mWidth;
    /* 0x0C */ int mHeight;
    /* 0x10 */ int mPitch;
    /* 0x14 */ int mSize;
};

// 0x80169170
FrameBuffers* getFrameBuffers(FrameBuffers* out)
{
    const FrameBufferSet& buffers = s_frameBuffers;
    out->mBuffer0 = (*(buffers.m_buffers + 0));
    out->mBuffer1 = buffers.m_buffers[1];
    out->mWidth = g_display.mFrameWidth;
    out->mHeight = g_display.mFrameHeight;
    out->mPitch = g_display.mFrameWidth * 2;
    out->mSize = g_display.mFrameWidth * g_display.mFrameHeight * 2;
    return out;
}

// 0x801691C8
void setSkinLerp(float value, int on)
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
void onDrawDone()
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
    resetGXCache();
}

// 0x801692B4
int isGameOver()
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
void getViewport(int* left, int* top, int* width, int* height)
{
    *left = (int)g_viewport.mRect[0];
    *top = (int)g_viewport.mRect[1];
    *width = (int)g_viewport.mRect[2];
    *height = (int)g_viewport.mRect[3];
}

// 0x80169340
void setViewportRect(int left, int top, int width, int height)
{
    Vec4 rect((float)left, (float)top, (float)width, (float)height);
    setViewport(&rect.mX);
}

// 0x801693F0
int isProgressive()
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
void beginRenderFrame()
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
    g_skinState.mGroup1Jobs = g_skinGroups1;
    g_skinState.mGroup2Jobs = g_skinGroups2;
    g_skinState.mSummedJobs = g_skinGroups3;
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
void freeTextureObjects()
{
    deleteTextureObjects();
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
        g_distortionTexture = newTexture(0x100, 0x100, 0x11);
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
