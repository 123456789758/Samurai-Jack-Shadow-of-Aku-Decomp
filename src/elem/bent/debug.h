#ifndef ELEM_BENT_DEBUG_H
#define ELEM_BENT_DEBUG_H
// The file name is made up (the original's isn't known).
// Assertions, debug output and fatal errors; implemented in elem/bent/gamecube/debug.cpp.
// The assert macros take the original's line number (the binary has it as a constant).
#include <stdarg.h>

// Assertion handler (unmatched, so still named by address); it returns 1 to stop.
extern "C" int assertFailed(const char* expr, const char* msg, const char* file, int line);
extern "C" void OSPanic(const char* file, int line, const char* msg, ...);

#define ELEM_ASSERT(line, cond)                                                                \
    do {                                                                                     \
        if (!(cond) && assertFailed(#cond, 0, __FILE__, line) == 1)                       \
            OSPanic(__FILE__, line, "");                                                 \
    } while (0)

// With a message for the handler
#define ELEM_ASSERT_MSG(line, cond, msg)                                                       \
    do {                                                                                     \
        if (!(cond) && assertFailed(#cond, msg, __FILE__, line) == 1)                     \
            OSPanic(__FILE__, line, "");                                                 \
    } while (0)

typedef int (*AssertHandler)(const char* expr, const char* msg, const char* file, int line);
typedef void (*FatalErrorHandler)(const char* msg);

void debugPrintf(const char* fmt, ...);
void fatalError(const char* fmt, ...) __attribute__((noreturn));
void fatalError2(const char* fmt, ...);
void fn_80196BA4();  // empty
void setAssertHandler(AssertHandler func);
void setFatalErrorHandler(FatalErrorHandler func);
void debugVPrintf(const char* fmt, va_list args);
void fatalErrorV(const char* fmt, va_list args) __attribute__((noreturn));
void debugPanic();  // OSPanic with no message

#endif
