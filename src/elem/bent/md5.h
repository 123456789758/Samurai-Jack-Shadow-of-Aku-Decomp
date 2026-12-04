#ifndef ELEM_BENT_MD5_H
#define ELEM_BENT_MD5_H
// The file name is made up (the original's isn't known).
// MD5 (elem/bent/md5.cpp): Colin Plumb's public-domain implementation, changed to count
// bytes. The functions still named by address are MD5Update, MD5Final and MD5Transform.

struct MD5Context {
    /* 0x00 */ unsigned long mState[4];
    /* 0x10 */ unsigned long mBytes[2];  // the length so far
    /* 0x18 */ unsigned char mBlock[64];
};

void fn_8018AC40(MD5Context* context, const void* data, unsigned long size);
void fn_8018AE10(MD5Context* context, unsigned char* digest);
void fn_8018AFC4(unsigned long* state, const unsigned long* block);
int digestsEqual(const void* first, const void* second);
int digestLess(const void* first, const void* second);
void byteReverse(unsigned char* buf, unsigned long words);
void md5Init(MD5Context* context);
void md5Digest(const void* data, unsigned long size, unsigned char* digest);

#endif
