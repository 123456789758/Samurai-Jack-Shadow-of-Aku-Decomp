#line 2 "c:/ad/jack/src/elem/bent/aramstream.cpp"
// The file name is made up (the original's isn't known).
// Streams interleaved sample data to ARAM one channel at a time: each pass gathers one channel's
// samples into a 32-byte aligned buffer (the bytes past the last 32-byte boundary are kept for the
// next pass) and hands it to the audio code.
#include <new>
#include <string.h>

// Calls go to the first copy of the round-up in the link (elem/mud/ResourceFile.cpp); this file's
// own copy is roundUpCopy, which nothing calls.
extern "C" int roundUp(int x, int align);
extern "C" void streamUploadChannel(int channel, int offset, void* buf, int size);  // streaming-lowlevel

const char* g_uploadSrc = 0;  // interleaved; null uploads silence
unsigned long g_uploadPos = 0;  // bytes, all channels
int g_uploadChannelSize = 0;
int g_uploadLeft = 0;  // bytes, all channels
int g_uploadChannels = 0;
int g_uploadSampleSize = 0;  // 1, 2 or 8 bytes
int g_uploadChannel = 0;  // the one being uploaded
int g_uploadKept = 0;  // bytes kept from the previous pass
int g_uploadDstOffset = 0;  // in the channel's ARAM buffer, 32-aligned
int g_uploadPassSize = 0;  // bytes per channel in this pass
int g_uploadTail = 0;  // bytes past the last 32-byte boundary
int g_uploadTailOffset = 0;  // where the kept bytes belong
int g_uploadNextTailOffset = 0;
int lbl_803BF388 = 0;  // unused
int lbl_803BF38C = 0;
int lbl_803BF390 = 0;

char g_uploadBuffer[0x1000] __attribute__((aligned(32)));
char g_uploadTails[2][32];  // each channel's kept bytes

void gatherChannel();

// 0x80191CA8
void uploadPass()
{
    if (g_uploadKept != 0) {
        if (g_uploadDstOffset == g_uploadTailOffset) {
            memcpy(g_uploadBuffer, g_uploadTails[g_uploadChannel], g_uploadKept);
        } else {
            memset(g_uploadBuffer, 0, g_uploadKept);
        }
    }
    if (g_uploadSrc != 0) {
        gatherChannel();
        if (g_uploadTail != 0) {
            memcpy(g_uploadTails[g_uploadChannel],
                   g_uploadBuffer + g_uploadKept + g_uploadPassSize - g_uploadTail, g_uploadTail);
        }
    } else {
        memset(g_uploadBuffer + g_uploadKept, 0, g_uploadPassSize);
    }
    streamUploadChannel(g_uploadChannel, g_uploadDstOffset, g_uploadBuffer,
                roundUp(g_uploadPassSize + g_uploadKept, 32));
}

void setupUploadPass();

// 0x80191DC4
void startUpload(unsigned long pos, int size, const char* src, int left, int channels, int sampleSize)
{
    g_uploadPos = pos;
    g_uploadChannelSize = size;
    g_uploadSrc = src;
    g_uploadLeft = left;
    g_uploadChannels = channels;
    g_uploadSampleSize = sampleSize;
    setupUploadPass();
}

// 0x80191DFC
int isUploadDone()
{
    return g_uploadLeft == 0;
}

// 0x80191E0C
// Uploads the next channel, or sets up the next pass; 0 when everything is uploaded
int continueUpload()
{
    g_uploadChannel++;
    if (g_uploadChannel >= g_uploadChannels) {
        int passBytes = g_uploadPassSize * g_uploadChannels;
        if (g_uploadSrc != 0) {
            g_uploadSrc += passBytes;
            g_uploadTailOffset = g_uploadNextTailOffset;
        }
        g_uploadPos += passBytes;
        if (g_uploadPos == g_uploadChannelSize * g_uploadChannels) {
            g_uploadPos = 0;
        }
        g_uploadLeft -= passBytes;
        if (g_uploadLeft != 0) {
            setupUploadPass();
        } else {
            return 0;
        }
    } else {
        uploadPass();
    }
    return 1;
}

// 0x80191EB4
void setupUploadPass()
{
    unsigned long pos = g_uploadPos / g_uploadChannels;
    int count = g_uploadLeft / g_uploadChannels;
    g_uploadChannel = 0;
    int kept = pos & 31;
    int space = 0x1000 - kept;
    g_uploadKept = kept;
    g_uploadDstOffset = pos - kept;
    int left = g_uploadChannelSize - pos;
    if (count > space) {
        count = space;
    }
    if (count > left) {
        count = left;
    }
    g_uploadPassSize = count;
    int end = kept + count;
    g_uploadTail = end % 32;
    g_uploadNextTailOffset = pos + count - g_uploadTail;
    uploadPass();
}

void gather8();
void gather16();
void gather64();

// The memcpy goes through void pointers (see elem/bent/gamecube/disk.cpp)
static inline void copyBytes(void* dst, const void* src, int size)
{
    memcpy(dst, src, size);
}

// 0x80191F54
void gatherChannel()
{
    if (g_uploadChannels == 1) {
        copyBytes(g_uploadBuffer + g_uploadKept, g_uploadSrc, g_uploadPassSize);
    } else {
        switch (g_uploadSampleSize) {
        case 1:
            gather8();
            break;
        case 2:
            gather16();
            break;
        case 8:
            gather64();
            break;
        }
    }
}

// 0x80191FD8
int roundUpCopy(int value, int align)
{
    return (value + align - 1) & -align;
}

// 0x80191FEC
void gather8()
{
    unsigned char* dst = (unsigned char*)(g_uploadBuffer + g_uploadKept);
    unsigned char* end = (unsigned char*)(g_uploadBuffer + g_uploadKept + g_uploadPassSize);
    const unsigned char* src = (const unsigned char*)g_uploadSrc + g_uploadChannel;
    while (dst < end) {
        *dst++ = *src;
        src += g_uploadChannels;
    }
}

// 0x8019203C
void gather16()
{
    unsigned short* dst = (unsigned short*)(g_uploadBuffer + g_uploadKept);
    unsigned short* end = (unsigned short*)(g_uploadBuffer + g_uploadKept + g_uploadPassSize);
    const unsigned short* src = (const unsigned short*)g_uploadSrc + g_uploadChannel;
    while (dst < end) {
        *dst++ = *src;
        src += g_uploadChannels;
    }
}

// 0x80192094
void gather64()
{
    long long* dst = (long long*)(g_uploadBuffer + g_uploadKept);
    long long* end = (long long*)(g_uploadBuffer + g_uploadKept + g_uploadPassSize);
    const long long* src = (const long long*)g_uploadSrc + g_uploadChannel;
    while (dst < end) {
        *dst++ = *src;
        src += g_uploadChannels;
    }
}
