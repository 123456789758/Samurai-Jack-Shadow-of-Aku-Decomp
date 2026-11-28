#ifndef ELEM_UNK_8008D2AC_H
#define ELEM_UNK_8008D2AC_H
// A fixed-size string that is formatted with printf. Every file that uses it has its own copy of
// the format function; calls go to the first one (jackmain). All names are placeholders (see
// CLAUDE.md).
#include <stdarg.h>

unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
unsigned long fn_80191B14(char* dst, const char* src, unsigned long size);  // strlcat

template <int N>
class Class_8008D2AC {
public:
    Class_8008D2AC() { unk0[0] = 0; }
    Class_8008D2AC(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, N);
        } else {
            unk0[0] = 0;
        }
    }
    Class_8008D2AC& operator=(const char* s)
    {
        if (s) {
            fn_80191BC0(unk0, s, N);
        } else {
            unk0[0] = 0;
        }
        return *this;
    }
    Class_8008D2AC& operator+=(const char* s)
    {
        if (s) {
            fn_80191B14(unk0, s, N);
        }
        return *this;
    }
    void fn_8008D2AC(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        vsnprintf(unk0, N, fmt, args);
        unk0[N - 1] = 0;
    }

    char unk0[N];
};

#endif
