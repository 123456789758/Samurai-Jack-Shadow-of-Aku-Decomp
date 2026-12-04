#line 2 "c:/ad/jack/src/elem/bent/gamecube/debug.cpp"
// Assertion handler, debug output and fatal errors (shown with OSFatal). Both the assertion and
// the fatal error handler can be replaced by callbacks.
// Built without automatic inlining (cflags_game_O2): the functions are in source order.
#include <new>
#include "elem/bent/debug.h"
#include "elem/bent/scratch.h"

typedef unsigned char u8;

struct GXColor {
    u8 r, g, b, a;
};

extern "C" void OSFatal(GXColor fg, GXColor bg, const char* msg);
extern "C" void OSReport(const char* fmt, ...);
extern "C" int vsnprintf(char* buf, size_t size, const char* fmt, va_list args);

static AssertHandler s_assertHandler = 0;
static FatalErrorHandler s_fatalErrorHandler = 0;

static void formatInto(char* buf, const char* fmt, ...);

// White on black. The title isn't shown.
static inline void showFatal(const char* title, const char* msg)
{
    // Chained assignments: the stores come out a, b, g, r, which is the original's order, and
    // the u8 literals stay 255 in a register (a constructor's converted parameters fold to -1)
    GXColor foreground;
    foreground.r = foreground.g = foreground.b = foreground.a = 255;
    GXColor background;
    background.r = background.g = background.b = 0;
    background.a = 255;
    OSFatal(foreground, background, msg);
}

static inline void formatMessage(char* buf, const char* fmt, va_list args)
{
    buf[0] = '\0';
    vsnprintf(buf, 1000, fmt, args);
}

// Shared by fatalError2 and fatalErrorV; the handler sees the message first
static inline void fatalErrorBody(const char* fmt, va_list args)
{
    char buf[1000];
    formatMessage(buf, fmt, args);
    if (s_fatalErrorHandler != 0) {
        s_fatalErrorHandler(buf);
    }
    showFatal("Fatal Error", buf);
    for (;;) {
        OSPanic(__FILE__, 133, "");
    }
}

// 0x801967E8
extern "C" int assertFailed(const char* expr, const char* msg, const char* file, int line)
{
    // NON-MATCHING: the original keeps two registers for each buffer address (r24 and a copy
    // r25 for text, r27 and a copy r29 for tmp; the line case and the message use the first
    // ones). Pointer locals give one register each; an append inline is worse.
    if (s_assertHandler != 0) {
        return s_assertHandler(expr, msg, file, line);
    }
    char text[1000];
    char tmp[1000];
    char* p = text;
    char* q = tmp;
    p[0] = '\0';
    q[0] = '\0';
    if (msg != 0) {
        formatInto(q, "%s\n\n", msg);
        strlcat(p, q, sizeof(text));
    }
    if (expr != 0) {
        formatInto(q, "Failed expression: %s\n", expr);
        strlcat(p, q, sizeof(text));
    }
    if (file != 0) {
        formatInto(q, "File: %s\n", file);
        strlcat(p, q, sizeof(text));
    }
    if (line != 0) {
        formatInto(tmp, "Line: %d\n", line);
        strlcat(p, tmp, sizeof(text));
    }
    showFatal("Debug Assertion Failed", text);
    return 1;
}

// 0x8019695C
void debugPrintf(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    debugVPrintf(fmt, args);
}

// 0x801969F4
void fatalError(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fatalErrorV(fmt, args);
}

// 0x80196A7C
// fatalError with the shared body inlined
void fatalError2(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fatalErrorBody(fmt, args);
}

// 0x80196BA4
void fn_80196BA4()
{
}

// 0x80196BA8
void setAssertHandler(AssertHandler func)
{
    s_assertHandler = func;
}

// 0x80196BB0
void setFatalErrorHandler(FatalErrorHandler func)
{
    s_fatalErrorHandler = func;
}

// 0x80196BB8
// sprintf into a 1000-byte buffer
static void formatInto(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 1000, fmt, args);
    buf[999] = '\0';
}

// 0x80196C6C
void debugVPrintf(const char* fmt, va_list args)
{
    char buf[1000];
    formatMessage(buf, fmt, args);
    OSReport("%s", buf);
}

// 0x80196CC4
void fatalErrorV(const char* fmt, va_list args)
{
    fatalErrorBody(fmt, args);
}

// 0x80196D7C
void debugPanic()
{
    OSPanic(__FILE__, 148, "");
}
