#ifndef ELEM_FIXEDSTRING_H
#define ELEM_FIXEDSTRING_H
// The file name is made up (the original's isn't known).
// A fixed-size string that is formatted with printf. Every file that uses it has its own copy of
// the format function; calls go to the first one (0x8008D2AC, jackmain). The names are made up.
#include <stdarg.h>

unsigned long strlcpy(char* dst, const char* src, unsigned long size);
unsigned long strlcat(char* dst, const char* src, unsigned long size);

template <int N>
class FixedString {
public:
    FixedString() { mText[0] = 0; }
    FixedString(const char* text)
    {
        if (text) {
            strlcpy(mText, text, N);
        } else {
            mText[0] = 0;
        }
    }
    FixedString& operator=(const char* text)
    {
        if (text) {
            strlcpy(mText, text, N);
        } else {
            mText[0] = 0;
        }
        return *this;
    }
    FixedString& operator+=(const char* text)
    {
        if (text) {
            strlcat(mText, text, N);
        }
        return *this;
    }
    // 0x8008D2AC (FixedString<64>), 0x800EFDA0 (FixedString<100>), 0x80116A50 (FixedString<32>): the
    // first copies
    void format(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        vsnprintf(mText, N, fmt, args);
        mText[N - 1] = 0;
    }

    /* 0x0 */ char mText[N];
};

#endif
