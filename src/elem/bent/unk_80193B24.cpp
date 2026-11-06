#line 2 "c:/ad/jack/src/elem/bent/unk_80193B24.cpp"
// Bob Jenkins' lookup2 hash, and a word copy. All names are placeholders (see CLAUDE.md).
#include <new>

typedef unsigned char u8;
typedef unsigned long u32;

#define fn_80193B24_mix(a, b, c) \
    {                            \
        a -= b;                  \
        a -= c;                  \
        a ^= (c >> 13);          \
        b -= c;                  \
        b -= a;                  \
        b ^= (a << 8);           \
        c -= a;                  \
        c -= b;                  \
        c ^= (b >> 13);          \
        a -= b;                  \
        a -= c;                  \
        a ^= (c >> 12);          \
        b -= c;                  \
        b -= a;                  \
        b ^= (a << 16);          \
        c -= a;                  \
        c -= b;                  \
        c ^= (b >> 5);           \
        a -= b;                  \
        a -= c;                  \
        a ^= (c >> 3);           \
        b -= c;                  \
        b -= a;                  \
        b ^= (a << 10);          \
        c -= a;                  \
        c -= b;                  \
        c ^= (b >> 15);          \
    }

u32 fn_80193B24(const u8* k, u32 length, u32 initval)
{
    u32 a, b, c, len;
    len = length;
    a = b = 0x9e3779b9;
    c = initval;
    while (len >= 12) {
        a += k[0] + ((u32)k[1] << 8) + ((u32)k[2] << 16) + ((u32)k[3] << 24);
        b += k[4] + ((u32)k[5] << 8) + ((u32)k[6] << 16) + ((u32)k[7] << 24);
        c += k[8] + ((u32)k[9] << 8) + ((u32)k[10] << 16) + ((u32)k[11] << 24);
        fn_80193B24_mix(a, b, c);
        k += 12;
        len -= 12;
    }
    c += length;
    switch (len) {
    case 11:
        c += (u32)k[10] << 24;
    case 10:
        c += (u32)k[9] << 16;
    case 9:
        c += (u32)k[8] << 8;
    case 8:
        b += (u32)k[7] << 24;
    case 7:
        b += (u32)k[6] << 16;
    case 6:
        b += (u32)k[5] << 8;
    case 5:
        b += k[4];
    case 4:
        a += (u32)k[3] << 24;
    case 3:
        a += (u32)k[2] << 16;
    case 2:
        a += (u32)k[1] << 8;
    case 1:
        a += k[0];
    }
    fn_80193B24_mix(a, b, c);
    return c;
}

// Copies size bytes (a multiple of 4) a word at a time
void fn_80193E0C(u32* dst, const u32* src, int size)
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
        const u32* s = src;
        u32* d = dst;
        switch ((u32)src & 0xF) {
        case 4:
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            s += 3;
            d += 3;
            size -= 12;
            break;
        case 8:
            d[0] = s[0];
            d[1] = s[1];
            s += 2;
            d += 2;
            size -= 8;
            break;
        case 12:
            d[0] = s[0];
            s += 1;
            d += 1;
            size -= 4;
            break;
        }
        while (size > 15) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            d[3] = s[3];
            size -= 16;
            s += 4;
            d += 4;
        }
        switch (size) {
        case 4:
            d[0] = s[0];
            return;
        case 8:
            d[0] = s[0];
            d[1] = s[1];
            return;
        case 12:
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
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
