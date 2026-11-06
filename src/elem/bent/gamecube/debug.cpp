#line 2 "c:/ad/jack/src/elem/bent/gamecube/debug.cpp"
// Assertion handler, debug output and fatal errors (shown with OSFatal). Both the assertion and
// the fatal error handler can be replaced by callbacks. All names are placeholders (see CLAUDE.md).
// Built without automatic inlining (cflags_game_O2): the functions are in source order.
#include <new>
#include "elem/bent/debug.h"
#include "elem/bent/unk_80191A1C.h"

typedef unsigned char u8;

struct GXColor {
    GXColor(u8 r_, u8 g_, u8 b_, u8 a_) { r = r_; g = g_; b = b_; a = a_; }
    u8 r, g, b, a;
};

extern "C" void OSFatal(GXColor fg, GXColor bg, const char* msg);
extern "C" void OSReport(const char* fmt, ...);
extern "C" int fn_801B8818(char* buf, unsigned long size, const char* fmt, va_list args);

static Func_803BF3AC lbl_803BF3AC = 0;
static Func_803BF3B0 lbl_803BF3B0 = 0;

static void fn_80196BB8(char* buf, const char* fmt, ...);

// White on black. The title isn't shown.
static inline void fn_80196CC4_inline(const char* title, const char* msg)
{
    // NON-MATCHING: the original stores every byte from one register holding 0xFF (as GCC does
    // for stores through a u8 pointer); here the store to fg.r gets its own -1 and the order
    // differs. This breaks fn_801967E8, fn_80196A7C and fn_80196CC4.
    GXColor fg(255, 255, 255, 255);
    GXColor bg(0, 0, 0, 255);
    OSFatal(fg, bg, msg);
}

static inline void fn_80196C6C_inline(char* buf, const char* fmt, va_list args)
{
    buf[0] = '\0';
    fn_801B8818(buf, 1000, fmt, args);
}

// Shared by fn_80196A7C and fn_80196CC4
static inline void fn_80196CC4_inline2(const char* fmt, va_list args)
{
    char buf[1000];
    fn_80196C6C_inline(buf, fmt, args);
    if (lbl_803BF3B0 != 0) {
        lbl_803BF3B0(buf);
    }
    fn_80196CC4_inline("Fatal Error", buf);
    for (;;) {
#line 133
        OSPanic(__FILE__, __LINE__, "");
    }
}

extern "C" int fn_801967E8(const char* expr, const char* msg, const char* file, int line)
{
    // NON-MATCHING: besides the colors, the original keeps both buffer addresses in registers
    // (two copies each, r24/r25 and r27/r29), as if they went through inline helpers.
    if (lbl_803BF3AC != 0) {
        return lbl_803BF3AC(expr, msg, file, line);
    }
    char text[1000];
    char tmp[1000];
    text[0] = '\0';
    tmp[0] = '\0';
    if (msg != 0) {
        fn_80196BB8(tmp, "%s\n\n", msg);
        fn_80191B14(text, tmp, sizeof(text));
    }
    if (expr != 0) {
        fn_80196BB8(tmp, "Failed expression: %s\n", expr);
        fn_80191B14(text, tmp, sizeof(text));
    }
    if (file != 0) {
        fn_80196BB8(tmp, "File: %s\n", file);
        fn_80191B14(text, tmp, sizeof(text));
    }
    if (line != 0) {
        fn_80196BB8(tmp, "Line: %d\n", line);
        fn_80191B14(text, tmp, sizeof(text));
    }
    fn_80196CC4_inline("Debug Assertion Failed", text);
    return 1;
}

void fn_8019695C(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_80196C6C(fmt, args);
}

void fn_801969F4(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_80196CC4(fmt, args);
}

void fn_80196A7C(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_80196CC4_inline2(fmt, args);
}

void fn_80196BA4()
{
}

void fn_80196BA8(Func_803BF3AC func)
{
    lbl_803BF3AC = func;
}

void fn_80196BB0(Func_803BF3B0 func)
{
    lbl_803BF3B0 = func;
}

// sprintf into a 1000-byte buffer
static void fn_80196BB8(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fn_801B8818(buf, 1000, fmt, args);
    buf[999] = '\0';
}

void fn_80196C6C(const char* fmt, va_list args)
{
    char buf[1000];
    fn_80196C6C_inline(buf, fmt, args);
    OSReport("%s", buf);
}

void fn_80196CC4(const char* fmt, va_list args)
{
    fn_80196CC4_inline2(fmt, args);
}

void fn_80196D7C()
{
#line 148
    OSPanic(__FILE__, __LINE__, "");
}
