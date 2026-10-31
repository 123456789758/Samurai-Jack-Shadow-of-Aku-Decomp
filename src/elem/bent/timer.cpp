#line 2 "c:/ad/jack/src/elem/bent/timer.cpp"
// Hierarchical profiling timers: a tree of named timers ("a.b.c" paths under a "root"), each
// keeping the ticks of the last 10 frames plus min/max/total, for itself and with its children.
// All names are placeholders (see CLAUDE.md).
#include <new>
#include <string.h>
#include <stdlib.h>
#include "elem/bent/debug.h"

typedef long long s64;
typedef unsigned long long u64;
typedef unsigned long u32;

extern "C" s64 OSGetTime(void);

// Dolphin OS globals at 0x80000000 (only the bus clock is used here)
struct Struct_80000000 {
    char unk0[0xF8];
    u32 unkF8;
};
#define OS_TIMER_CLOCK (((Struct_80000000*)0x80000000)->unkF8 / 4)

class Class_801936E8 {
public:
    Class_801936E8(const char* name, Class_801936E8* parent);
    ~Class_801936E8();
    void fn_80193098();
    void fn_80193278(int indent);

    char unk0[64];
    Class_801936E8* unk40;
    Class_801936E8* unk44;
    Class_801936E8* unk48;
    s64 unk50[10];
    s64 unkA0;
    s64 unkA8;
    s64 unkB0;
    s64 unkB8[10];
    s64 unk108;
    s64 unk110;
    s64 unk118;
};

class Class_80193504 {
public:
    float fn_80193504();
    void fn_80193694();

    s64 unk0;
};

float fn_801935D8(u64 ticks);
void fn_801936C8();
void fn_801937B8(Class_801936E8* timer);
void fn_80193824(Class_801936E8* timer);
void fn_801938B8(Class_801936E8* timer);
void fn_80193930(Class_801936E8* timer);
void fn_80193990();
void fn_80193A60();
void fn_80193A90();

float lbl_803C03F8 = 1000.0f / OS_TIMER_CLOCK;
Class_801936E8* lbl_803C03FC;
static s64 lbl_803C0400;
static int lbl_803BF394 = 0;
static int lbl_803BF398 = 0;
static Class_801936E8* lbl_8038A640[20];

Class_801936E8* fn_80192F24(const char* path)
{
    static int lbl_803C03F0;  // unused
    static int lbl_803C03F4;

    if (lbl_803C03FC == 0) {
        if (lbl_803C03F4 == 0) {
            lbl_803C03F4 = 1;
            atexit(fn_801936C8);
        }
        lbl_803C03FC = new Class_801936E8("root", 0);
        lbl_8038A640[0] = lbl_803C03FC;
    }

    Class_801936E8* node = lbl_803C03FC;
    const char* p = path;
    char buf[64];
    char* dst = buf;
    for (;;) {
        char c = *p;
        if (c == '.' || c == '\0') {
// The original assert is on line 184
#line 184
            ELEM_ASSERT(dst - buf < (signed)sizeof(buf));
            *dst = '\0';

            Class_801936E8** link = &node->unk44;
            Class_801936E8* child;
            while ((child = *link) != 0) {
                int cmp = strcmp(child->unk0, buf);
                if (cmp == 0) {
                    goto found;
                }
                if (cmp > 0) {
                    break;
                }
                link = &child->unk48;
            }
            child = new Class_801936E8(buf, node);
            child->unk48 = *link;
            *link = child;
        found:
            node = child;
            if (*p == '\0') {
                break;
            }
            p++;
            dst = buf;
        } else {
            *dst = *p;
            p++;
            dst++;
        }
    }
    return node;
}

void Class_801936E8::fn_80193098()
{
    int i;
    for (i = 0; i < 10; i++) {
        unkB8[i] = unk50[i];
    }
    for (Class_801936E8* child = unk44; child != 0; child = child->unk48) {
        child->fn_80193098();
        for (i = 0; i < 10; i++) {
            unkB8[i] += child->unkB8[i];
        }
    }
    unkB0 = unkA8 = unkA0 = unk50[0];
    unk118 = unk110 = unk108 = unkB8[0];
    for (i = 1; i < 10; i++) {
        s64 t = unk50[i];
        if (unkA0 > t) {
            unkA0 = t;
        }
        if (t > unkA8) {
            unkA8 = t;
        }
        unkB0 += t;
        t = unkB8[i];
        if (unk108 > t) {
            unk108 = t;
        }
        if (t > unk110) {
            unk110 = t;
        }
        unk118 += t;
    }
}

// Formats "<indent spaces><label>:" padded to column 40. The line is then printed by a debug
// print that is compiled out of this build, so only the formatting is left.
static inline void fn_80193278_inline(char* buf, int indent, const char* label)
{
    char* p = buf;
    for (int i = 0; i < indent; i++) {
        *p++ = ' ';
    }
    strcpy(p, label);
    p += strlen(label);
    *p++ = ':';
    int width = 40 - indent;
    while (p - buf < width) {
        *p++ = ' ';
    }
    *p = '\0';
}

void Class_801936E8::fn_80193278(int indent)
{
    char buf[128];
    bool hasChildTime = false;

    for (Class_801936E8* child = unk44; child != 0; child = child->unk48) {
        if (child->unk110 != 0) {
            hasChildTime = true;
            break;
        }
    }

    if (hasChildTime) {
        for (Class_801936E8* child = unk44; child != 0; child = child->unk48) {
            child->fn_80193278(indent + 2);
        }
        if (unkB0 != 0) {
            fn_80193278_inline(buf, indent + 2, "other");
        }
        fn_80193278_inline(buf, indent, "total");
    } else if (unkA8 != 0) {
        fn_80193278_inline(buf, indent, unk0);
    }
}

// Same body as fn_801935D8, which is defined later and so can't be inlined here
static inline float fn_801935D8_inline(u64 ticks)
{
    float clock = OS_TIMER_CLOCK;
    return (float)ticks / clock;
}

float Class_80193504::fn_80193504()
{
    return fn_801935D8_inline(OSGetTime() - unk0);
}

float fn_801935D8(u64 ticks)
{
    return fn_801935D8_inline(ticks);
}

void Class_80193504::fn_80193694()
{
    unk0 = OSGetTime();
}

void fn_801936C8()
{
    fn_80193A90();
}

Class_801936E8::Class_801936E8(const char* name, Class_801936E8* parent)
    : unk40(parent), unk44(0), unk48(0)
{
    strncpy(unk0, name, sizeof(unk0) - 1);
    unk0[sizeof(unk0) - 1] = '\0';
    for (int i = 9; i >= 0; i--) {
        unk50[i] = 0;
    }
}

Class_801936E8::~Class_801936E8()
{
    delete unk44;
    delete unk48;
}

void fn_801937B8(Class_801936E8* timer)
{
    s64 now = OSGetTime();
    timer->unk50[lbl_803BF394] += now - lbl_803C0400;
    lbl_803C0400 = now;
}

void fn_80193824(Class_801936E8* timer)
{
    fn_801937B8(lbl_8038A640[lbl_803BF398]);
    lbl_8038A640[++lbl_803BF398] = timer;
}

void fn_801938B8(Class_801936E8* timer)
{
    fn_801937B8(timer);
    lbl_803BF398--;
}

void fn_80193930(Class_801936E8* timer)
{
    timer->unk50[lbl_803BF394] = 0;
    for (Class_801936E8* child = timer->unk44; child != 0; child = child->unk48) {
        fn_80193930(child);
    }
}

void fn_80193990()
{
    fn_801937B8(lbl_803C03FC);
    lbl_803BF394 = (lbl_803BF394 + 1) % 10;
    fn_80193930(lbl_803C03FC);
}

void fn_80193A60()
{
    lbl_803C03FC->fn_80193098();
    lbl_803C03FC->fn_80193278(0);
}

void fn_80193A90()
{
    if (lbl_803C03FC != 0) {
        delete lbl_803C03FC;
    }
    lbl_803BF398 = 0;
}
