#ifndef ELEM_BENT_DEBUG_H
#define ELEM_BENT_DEBUG_H
// Assertions, debug output and fatal errors; implemented in elem/bent/gamecube/debug.cpp.
// All names are placeholders (see CLAUDE.md).
#include <stdarg.h>

// Assertion handler; it returns 1 to stop.
extern "C" int fn_801967E8(const char* expr, const char* msg, const char* file, int line);
extern "C" void OSPanic(const char* file, int line, const char* msg, ...);

#define ELEM_ASSERT(cond)                                                                    \
    do {                                                                                     \
        if (!(cond) && fn_801967E8(#cond, 0, __FILE__, __LINE__) == 1)                       \
            OSPanic(__FILE__, __LINE__, "");                                                 \
    } while (0)

// With a message for the handler
#define ELEM_ASSERT_MSG(cond, msg)                                                           \
    do {                                                                                     \
        if (!(cond) && fn_801967E8(#cond, msg, __FILE__, __LINE__) == 1)                     \
            OSPanic(__FILE__, __LINE__, "");                                                 \
    } while (0)

typedef int (*Func_803BF3AC)(const char* expr, const char* msg, const char* file, int line);
typedef void (*Func_803BF3B0)(const char* msg);

void fn_8019695C(const char* fmt, ...);
void fn_801969F4(const char* fmt, ...) __attribute__((noreturn));  // a fatal error
void fn_80196A7C(const char* fmt, ...);
void fn_80196BA4();
void fn_80196BA8(Func_803BF3AC func);
void fn_80196BB0(Func_803BF3B0 func);
void fn_80196C6C(const char* fmt, va_list args);
void fn_80196CC4(const char* fmt, va_list args) __attribute__((noreturn));
void fn_80196D7C();

#endif
