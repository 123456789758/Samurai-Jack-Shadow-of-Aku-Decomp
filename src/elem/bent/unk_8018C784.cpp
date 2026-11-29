#line 2 "c:/ad/jack/src/elem/bent/unk_8018C784.cpp"
// File paths, converted to 8.3 names when that is switched on. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/bent/unk_80191A1C.h"

extern int lbl_803BF340;  // use 8.3 names (elem/bent/unk_8018D6C8.cpp)
void fn_8018D1C4(const char* src, char* dst, char sep);

static inline void fn_8018C784_inline(char* buf, const char* path)
{
    if (path) {
        fn_80191BC0(buf, path, 260);
    } else {
        buf[0] = 0;
    }
    if (lbl_803BF340) {
        fn_8018D1C4(buf, buf, '/');
    }
}

char* fn_8018C784(char* dst, const char* path)
{
    // NON-MATCHING: the original tests path before it computes the buffer address (in
    // fn_8018C7FC that order comes from GCSE re-creating the address after the test, but here the
    // buffer is at the frame base, so the inlined helper doesn't fold its address and the
    // normalization call keeps the register)
    char buf[260];
    char* p = buf;
    if (path) {
        fn_80191BC0(p, path, 260);
    } else {
        buf[0] = 0;
    }
    if (lbl_803BF340) {
        fn_8018D1C4(buf, buf, '/');
    }
    fn_80191BC0(dst, p, 260);
    return dst;
}

// Calls func with the converted path
void fn_8018C7FC(const char* path, void (*func)(const char*, void*), void* arg)
{
    char name[260];
    {
        char buf[260];
        fn_8018C784_inline(buf, path);
        fn_80191BC0(name, buf, 260);
    }
    func(name, arg);
}

#include "elem/unk_static88.h"
