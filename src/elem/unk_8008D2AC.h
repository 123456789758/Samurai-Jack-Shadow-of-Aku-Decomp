#ifndef ELEM_UNK_8008D2AC_H
#define ELEM_UNK_8008D2AC_H
// A fixed-size string that is formatted with printf. Every file that uses it has its own copy of
// the format function; calls go to the first one (jackmain). All names are placeholders (see
// CLAUDE.md).
#include <stdarg.h>


template <int N>
class Class_8008D2AC {
public:
    Class_8008D2AC() { unk0[0] = 0; }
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
