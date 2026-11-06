#line 2 "c:/ad/jack/src/elem/bent/unk_80191CA8.cpp"
// Streams interleaved sample data to ARAM one channel at a time: each pass gathers one channel's
// samples into a 32-byte aligned buffer (the bytes past the last 32-byte boundary are kept for the
// next pass) and hands it to the audio code. All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>

// Calls go to the first copy of the round-up in the link (elem/mud/ResourceFile.cpp); this file's
// own copy is fn_80191FD8.
extern "C" int fn_8013C274(int x, int align);
extern "C" void fn_8015349C(int channel, int offset, void* buf, int size);  // streaming-lowlevel

const char* lbl_803BF354 = 0;    // source (interleaved), null: silence
unsigned long lbl_803BF358 = 0;  // position (bytes, all channels)
int lbl_803BF35C = 0;            // size of one channel
int lbl_803BF360 = 0;            // bytes left
int lbl_803BF364 = 0;            // channel count
int lbl_803BF368 = 0;            // sample size
int lbl_803BF36C = 0;            // current channel
int lbl_803BF370 = 0;            // bytes kept from the previous pass
int lbl_803BF374 = 0;            // destination offset
int lbl_803BF378 = 0;            // bytes per channel in this pass
int lbl_803BF37C = 0;            // bytes past the last 32-byte boundary
int lbl_803BF380 = 0;
int lbl_803BF384 = 0;
int lbl_803BF388 = 0;
int lbl_803BF38C = 0;
int lbl_803BF390 = 0;

char lbl_80389600[0x1000] __attribute__((aligned(32)));
char lbl_8038A600[2][32];

void fn_80191F54();

void fn_80191CA8()
{
    if (lbl_803BF370 != 0) {
        if (lbl_803BF374 == lbl_803BF380) {
            memcpy(lbl_80389600, lbl_8038A600[lbl_803BF36C], lbl_803BF370);
        } else {
            memset(lbl_80389600, 0, lbl_803BF370);
        }
    }
    if (lbl_803BF354 != 0) {
        fn_80191F54();
        if (lbl_803BF37C != 0) {
            memcpy(lbl_8038A600[lbl_803BF36C],
                   lbl_80389600 + lbl_803BF370 + lbl_803BF378 - lbl_803BF37C, lbl_803BF37C);
        }
    } else {
        memset(lbl_80389600 + lbl_803BF370, 0, lbl_803BF378);
    }
    fn_8015349C(lbl_803BF36C, lbl_803BF374, lbl_80389600,
                fn_8013C274(lbl_803BF378 + lbl_803BF370, 32));
}

void fn_80191EB4();

void fn_80191DC4(unsigned long pos, int size, const char* src, int left, int channels, int sampleSize)
{
    lbl_803BF358 = pos;
    lbl_803BF35C = size;
    lbl_803BF354 = src;
    lbl_803BF360 = left;
    lbl_803BF364 = channels;
    lbl_803BF368 = sampleSize;
    fn_80191EB4();
}

int fn_80191DFC()
{
    return lbl_803BF360 == 0;
}

int fn_80191E0C()
{
    lbl_803BF36C++;
    if (lbl_803BF36C >= lbl_803BF364) {
        int n = lbl_803BF378 * lbl_803BF364;
        if (lbl_803BF354 != 0) {
            lbl_803BF354 += n;
            lbl_803BF380 = lbl_803BF384;
        }
        lbl_803BF358 += n;
        if (lbl_803BF358 == lbl_803BF35C * lbl_803BF364) {
            lbl_803BF358 = 0;
        }
        lbl_803BF360 -= n;
        if (lbl_803BF360 != 0) {
            fn_80191EB4();
        } else {
            return 0;
        }
    } else {
        fn_80191CA8();
    }
    return 1;
}

void fn_80191EB4()
{
    unsigned long pos = lbl_803BF358 / lbl_803BF364;
    int n = lbl_803BF360 / lbl_803BF364;
    lbl_803BF36C = 0;
    int kept = pos & 31;
    int space = 0x1000 - kept;
    lbl_803BF370 = kept;
    lbl_803BF374 = pos - kept;
    int left = lbl_803BF35C - pos;
    if (n > space) {
        n = space;
    }
    if (n > left) {
        n = left;
    }
    lbl_803BF378 = n;
    int end = kept + n;
    lbl_803BF37C = end % 32;
    lbl_803BF384 = pos + n - lbl_803BF37C;
    fn_80191CA8();
}

void fn_80191FEC();
void fn_8019203C();
void fn_80192094();

// The memcpy goes through void pointers (see elem/bent/gamecube/disk.cpp)
static inline void fn_80191F54_inline(void* dst, const void* src, int n)
{
    memcpy(dst, src, n);
}

void fn_80191F54()
{
    if (lbl_803BF364 == 1) {
        fn_80191F54_inline(lbl_80389600 + lbl_803BF370, lbl_803BF354, lbl_803BF378);
    } else {
        switch (lbl_803BF368) {
        case 1:
            fn_80191FEC();
            break;
        case 2:
            fn_8019203C();
            break;
        case 8:
            fn_80192094();
            break;
        }
    }
}

int fn_80191FD8(int x, int align)
{
    return (x + align - 1) & -align;
}

void fn_80191FEC()
{
    unsigned char* dst = (unsigned char*)(lbl_80389600 + lbl_803BF370);
    unsigned char* end = (unsigned char*)(lbl_80389600 + lbl_803BF370 + lbl_803BF378);
    const unsigned char* src = (const unsigned char*)lbl_803BF354 + lbl_803BF36C;
    while (dst < end) {
        *dst++ = *src;
        src += lbl_803BF364;
    }
}

void fn_8019203C()
{
    unsigned short* dst = (unsigned short*)(lbl_80389600 + lbl_803BF370);
    unsigned short* end = (unsigned short*)(lbl_80389600 + lbl_803BF370 + lbl_803BF378);
    const unsigned short* src = (const unsigned short*)lbl_803BF354 + lbl_803BF36C;
    while (dst < end) {
        *dst++ = *src;
        src += lbl_803BF364;
    }
}

void fn_80192094()
{
    long long* dst = (long long*)(lbl_80389600 + lbl_803BF370);
    long long* end = (long long*)(lbl_80389600 + lbl_803BF370 + lbl_803BF378);
    const long long* src = (const long long*)lbl_803BF354 + lbl_803BF36C;
    while (dst < end) {
        *dst++ = *src;
        src += lbl_803BF364;
    }
}
