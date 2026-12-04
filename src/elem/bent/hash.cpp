#line 2 "c:/ad/jack/src/elem/bent/hash.cpp"
// The file name is made up (the original's isn't known).
// Bob Jenkins' lookup2 hash, and a word copy.
#include <new>

typedef unsigned char u8;
typedef unsigned long u32;

#define LOOKUP2_MIX(wordA, wordB, wordC) \
    {                            \
        wordA -= wordB;                  \
        wordA -= wordC;                  \
        wordA ^= (wordC >> 13);          \
        wordB -= wordC;                  \
        wordB -= wordA;                  \
        wordB ^= (wordA << 8);           \
        wordC -= wordA;                  \
        wordC -= wordB;                  \
        wordC ^= (wordB >> 13);          \
        wordA -= wordB;                  \
        wordA -= wordC;                  \
        wordA ^= (wordC >> 12);          \
        wordB -= wordC;                  \
        wordB -= wordA;                  \
        wordB ^= (wordA << 16);          \
        wordC -= wordA;                  \
        wordC -= wordB;                  \
        wordC ^= (wordB >> 5);           \
        wordA -= wordB;                  \
        wordA -= wordC;                  \
        wordA ^= (wordC >> 3);           \
        wordB -= wordC;                  \
        wordB -= wordA;                  \
        wordB ^= (wordA << 10);          \
        wordC -= wordA;                  \
        wordC -= wordB;                  \
        wordC ^= (wordB >> 15);          \
    }

// 0x80193B24
u32 hashLookup2(const u8* key, u32 length, u32 initval)
{
    u32 wordA, wordB, wordC, left;
    left = length;
    wordA = wordB = 0x9e3779b9;
    wordC = initval;
    while (left >= 12) {
        wordA += key[0] + ((u32)key[1] << 8) + ((u32)key[2] << 16) + ((u32)key[3] << 24);
        wordB += key[4] + ((u32)key[5] << 8) + ((u32)key[6] << 16) + ((u32)key[7] << 24);
        wordC += key[8] + ((u32)key[9] << 8) + ((u32)key[10] << 16) + ((u32)key[11] << 24);
        LOOKUP2_MIX(wordA, wordB, wordC);
        key += 12;
        left -= 12;
    }
    wordC += length;
    switch (left) {
    case 11:
        wordC += (u32)key[10] << 24;
    case 10:
        wordC += (u32)key[9] << 16;
    case 9:
        wordC += (u32)key[8] << 8;
    case 8:
        wordB += (u32)key[7] << 24;
    case 7:
        wordB += (u32)key[6] << 16;
    case 6:
        wordB += (u32)key[5] << 8;
    case 5:
        wordB += key[4];
    case 4:
        wordA += (u32)key[3] << 24;
    case 3:
        wordA += (u32)key[2] << 16;
    case 2:
        wordA += (u32)key[1] << 8;
    case 1:
        wordA += key[0];
    }
    LOOKUP2_MIX(wordA, wordB, wordC);
    return wordC;
}

// 0x80193E0C
// Copies size bytes (a multiple of 4) a word at a time
void copyWords(u32* dst, const u32* src, int size)
{
    switch (size) {
    case 0:
        return;
    case 4:
        dst[0] = src[0];
        return;
    case 8:
        dst[0] = src[0];
        dst[1] = src[1];
        return;
    case 12:
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        return;
    case 16:
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        return;
    }
    if (((u32)src & 0xF) == ((u32)dst & 0xF)) {
        const u32* in = src;
        u32* out = dst;
        switch ((u32)src & 0xF) {
        case 4:
            out[0] = in[0];
            out[1] = in[1];
            out[2] = in[2];
            in += 3;
            out += 3;
            size -= 12;
            break;
        case 8:
            out[0] = in[0];
            out[1] = in[1];
            in += 2;
            out += 2;
            size -= 8;
            break;
        case 12:
            out[0] = in[0];
            in += 1;
            out += 1;
            size -= 4;
            break;
        }
        while (size > 15) {
            out[0] = in[0];
            out[1] = in[1];
            out[2] = in[2];
            out[3] = in[3];
            size -= 16;
            in += 4;
            out += 4;
        }
        switch (size) {
        case 4:
            out[0] = in[0];
            return;
        case 8:
            out[0] = in[0];
            out[1] = in[1];
            return;
        case 12:
            out[0] = in[0];
            out[1] = in[1];
            out[2] = in[2];
            return;
        }
    } else {
        while (size > 16) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
            size -= 16;
            src += 4;
            dst += 4;
        }
        switch (size) {
        case 4:
            dst[0] = src[0];
            return;
        case 8:
            dst[0] = src[0];
            dst[1] = src[1];
            return;
        case 12:
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            return;
        case 16:
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
            return;
        }
    }
}
