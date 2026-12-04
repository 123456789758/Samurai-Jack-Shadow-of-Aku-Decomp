#line 2 "c:/ad/jack/src/elem/mud/gamecube/movieplayer.cpp"
// The file name is made up (the original's isn't known).
// Bink movie playback: decodes frames straight into the frame buffers (doubled when there is room),
// with RAD's memory going through the game's allocator.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/levelrequest.h"
#include "elem/bent/memdebug.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

// The start of RAD's movie handle (its names are RAD's, from the Bink SDK)
struct BINK {
    /* 0x00 */ unsigned long Width;
    /* 0x04 */ unsigned long Height;
    /* 0x08 */ unsigned long Frames;
    /* 0x0C */ unsigned long FrameNum;  // 1-based
};

extern "C" {
int BinkDoFrame(BINK* bink);
void BinkNextFrame(BINK* bink);
int BinkWait(BINK* bink);
BINK* BinkOpen(const char* name, unsigned long flags);
void BinkClose(BINK* bink);
void BinkSetVolume(BINK* bink, unsigned long track, int volume);
int BinkCopyToBufferRect(BINK* bink, void* dest, int pitch, unsigned long height, unsigned long x,
                         unsigned long y, unsigned long sx, unsigned long sy, unsigned long sw, unsigned long sh,
                         unsigned long flags);
int BinkSetSoundSystem(void* open, void* param);
void RADSetMemory(void* (*alloc)(unsigned long size), void (*free)(void* p));
void DCStoreRange(void* p, unsigned long n);
void VISetNextFrameBuffer(void* fb);
void VIFlush();
void OSReport(const char* msg, ...);
int vsnprintf(char* buf, size_t size, const char* fmt, va_list args);
int BinkOpenNGCSound();  // takes the ARAM allocator pair passed to BinkSetSoundSystem
}

// The frame buffers
struct FrameBuffers {
    /* 0x00 */ void* mBuffers[2];
    /* 0x08 */ int mWidth;
    /* 0x0C */ int mHeight;
    /* 0x10 */ int mPitch;
    /* 0x14 */ unsigned long mSize;  // of each
};

// A block from the caller's allocator
struct MovieBlock {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ void* mData;
};

// What the movie's memory comes from (the caller's)
class MovieAllocator {
public:
    virtual MovieBlock* fn_v01(unsigned long size);  // allocates
    virtual void fn_v02(void* block);  // frees

    /* 0x00 vtable */
};

// In front of each of RAD's allocations
struct MovieBlockHeader {
    /* 0x00 */ MovieAllocator* mAllocator;
    /* 0x04 */ MovieBlock* mBlock;  // 0: from the heap
    /* 0x08 */ char unk8[0x18];  // keeps the data after it 32-byte aligned
};

// What the callers pass (jackmain/ui.cpp has its own copy)
struct MovieParams {
    /* 0x00 */ char unk0[0x8];  // the position
    /* 0x08 */ float mScaleX;
    /* 0x0C */ float mScaleY;
    /* 0x10 */ MovieAllocator* mAllocator;
};

// A block of audio memory (elem/aram.cpp has the struct)
struct AramBlock {
    /* 0x00 */ char unk0[0x14];
    /* 0x14 */ void* mAddress;  // its ARAM address
};

void getFrameBuffers(FrameBuffers* out);  // elem/rancid/gamecube/rancid.cpp
AramBlock* allocAram();
void freeAram(void* p);
int diskGetStatus();  // disk status
void formatFilePath(char* buf, const char* fmt, ...);
void memFreeAligned(void* p);

static BINK* s_bink = 0;
static MovieAllocator* s_allocator = 0;
static int s_drawBuffer;  // the frame buffer being drawn to (0 or 1)

static void* radAlloc(unsigned long size);
static void radFree(void* p);
static void* allocSoundBuffer();
static void freeSoundBuffer(void* p);

// 0x8014FA34
void fn_8014FA34(const float* scale)
{
    // NON-MATCHING: 38 of 98 instructions differ (ours has 1 more), starting before the call to
    // BinkDoFrame.
    if (!BinkDoFrame(s_bink)) {
        s_drawBuffer = s_drawBuffer == 0;
        FrameBuffers buffers;
        getFrameBuffers(&buffers);
        unsigned long movieWidth = s_bink->Width;
        unsigned long movieHeight = s_bink->Height;
        unsigned long flags = 0;
        int width = movieWidth;
        int height = movieHeight;
        if (scale[0] >= 2.0f && scale[1] >= 2.0f) {
            flags = 0x40000000;
            width = (movieWidth << 1);
            height = (movieHeight << 1);
        }
        int extraX = width - buffers.mWidth;
        int extraY = height - buffers.mHeight;
        int posX;
        int srcWidth = buffers.mWidth;
        if (extraX < 0) {
            posX = -extraX >> 1;
            extraX = 0;
            srcWidth = movieWidth;
        } else {
            posX = 0;
            extraX >>= 1;
            if (flags) {
                srcWidth >>= 1;
            }
        }
        int posY;
        int srcHeight = movieHeight;
        if (extraY < 0) {
            posY = -extraY >> 1;
            extraY = 0;
        } else {
            posY = 0;
            extraY >>= 1;
            srcHeight = buffers.mHeight;
            if (flags) {
                srcHeight = buffers.mHeight >> 1;
            }
        }
        BinkCopyToBufferRect(s_bink, buffers.mBuffers[s_drawBuffer], buffers.mPitch, buffers.mHeight, posX, posY, extraX, extraY, srcWidth, srcHeight,
                             flags | 0x8000000D);
        DCStoreRange(buffers.mBuffers[s_drawBuffer], buffers.mSize);
        VISetNextFrameBuffer(buffers.mBuffers[s_drawBuffer]);
        VIFlush();
    }
    if (s_bink->FrameNum < s_bink->Frames) {
        BinkNextFrame(s_bink);
    }
}

// The sound backend's buffer functions (src/bink/ngcsnd.c)
struct SoundBufferFuncs {
    /* 0x00 */ void* (*mAlloc)();
    /* 0x04 */ void (*mFree)(void* buffer);
};

static const SoundBufferFuncs s_soundBufferFuncs = {allocSoundBuffer, freeSoundBuffer};

// 0x8014FBB8
// Opens <name>.bik
int openMovie(const MovieParams* ctx, const char* name)
{
    // NON-MATCHING: an if/else is laid out the other way round; 24 of 66 instructions differ,
    // starting before the call to BinkSetSoundSystem.
    s_allocator = ctx->mAllocator;
    RADSetMemory(radAlloc, radFree);
    SoundBufferFuncs funcs = s_soundBufferFuncs;
    BinkSetSoundSystem((void*)BinkOpenNGCSound, &funcs);
    PathBuffer path;
    formatFilePath(path.mText, "%s.bik", name);
    for (unsigned long i = 0; i < strlen(path.mText); i++) {
        if (path.mText[i] == '\\') {
            path.mText[i] = '/';
        }
    }
    const char* msg;
    if (diskGetStatus() == 0) {
        s_bink = BinkOpen(path.mText, 0);
        if (s_bink) {
            return 1;
        }
        msg = "no bink handle\n";
        s_bink = 0;
    } else {
        msg = "disk status bad.\n";
    }
    OSReport(msg);
    return 0;
}

// 0x8014FD1C
// A buffer of the request ring (elem/mud/gamecube/aram.cpp)
static void* allocSoundBuffer()
{
    AramBlock* request = allocAram();
    void* buffer = 0;
    if (request) {
        buffer = request->mAddress;
    }
    return buffer;
}

// 0x8014FD50
static void freeSoundBuffer(void* buffer)
{
    if (buffer) {
        freeAram(buffer);
    }
}

// 0x8014FD78
// From the caller's allocator, or from the heap without one
static void* radAlloc(unsigned long size)
{
    MovieBlock* block = 0;
    if (s_allocator) {
        block = s_allocator->fn_v01(size + sizeof(MovieBlockHeader));
    }
    MovieBlockHeader* header;
    if (block) {
        header = (MovieBlockHeader*)block->mData;
    } else {
        header = (MovieBlockHeader*)memAllocAligned(0x20, size + sizeof(MovieBlockHeader), "c:/ad/jack/src/elem/bent/memdebug.h", 78);
    }
    header->mBlock = block;
    header->mAllocator = s_allocator;
    return header + 1;
}

// 0x8014FE0C
static void radFree(void* ptr)
{
    MovieBlockHeader* header = (MovieBlockHeader*)ptr - 1;
    if (header->mBlock) {
        header->mAllocator->fn_v02(header->mBlock);
    } else {
        memFreeAligned(header);
    }
}

// 0x8014FE60
float getMovieWidth(const MovieParams* params)
{
    if (!s_bink) {
        return 1.0f;
    }
    return s_bink->Width;
}

// 0x8014FEA8
float getMovieHeight(const MovieParams* params)
{
    if (!s_bink) {
        return 1.0f;
    }
    return s_bink->Height;
}

// 0x8014FEF0
// Formats into a 0x104-byte path (unused here)
static void formatPath(char* path, const char* fmt, ...)
{
    // NON-MATCHING: it follows the static initializer in the original
    va_list args;
    va_start(args, fmt);
    vsnprintf(path, 0x104, fmt, args);
    path[0x103] = 0;
}

// 0x8014FFA4
void closeMovie(const MovieParams* params)  // params is unused
{
    BinkClose(s_bink);
    s_bink = 0;
}

// 0x8014FFD0
bool isMoviePlaying(const MovieParams* params)  // params is unused
{
    if (!s_bink) {
        return false;
    }
    return s_bink->FrameNum < s_bink->Frames;
}

// 0x8014FFFC
// Shows the next frame when it is due; closes the movie after the last one
void updateMovie(const MovieParams* params)
{
    if (s_bink) {
        if (!BinkWait(s_bink)) {
            float scale[2];
            scale[0] = params->mScaleX;
            scale[1] = params->mScaleY;
            fn_8014FA34(scale);
        }
        if (s_bink->FrameNum >= s_bink->Frames) {
            BinkClose(s_bink);
            s_bink = 0;
        }
    }
}

// 0x8015007C
void setMovieVolume(int unused, int volume)
{
    BinkSetVolume(s_bink, 0, volume);
}
