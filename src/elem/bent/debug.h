#ifndef ELEM_BENT_DEBUG_H
#define ELEM_BENT_DEBUG_H

// Assertions. The handler is in elem/bent/gamecube/debug.cpp; it returns 1 to stop.
extern "C" int fn_801967E8(const char* expr, const char* msg, const char* file, int line);
extern "C" void OSPanic(const char* file, int line, const char* msg, ...);

#define ELEM_ASSERT(cond)                                                                    \
    do {                                                                                     \
        if (!(cond) && fn_801967E8(#cond, 0, __FILE__, __LINE__) == 1)                       \
            OSPanic(__FILE__, __LINE__, "");                                                 \
    } while (0)

#endif
