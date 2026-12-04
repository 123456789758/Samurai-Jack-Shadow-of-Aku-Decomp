#line 2 "c:/ad/jack/src/elem/bent/filepath.cpp"
// The file name is made up (the original's isn't known).
// File paths, converted to 8.3 names when that is switched on.
#include <new>
#include "elem/bent/scratch.h"

extern int g_useDosPaths;  // elem/bent/quat.cpp
void toDosPath(const char* src, char* dst, char sep);

static inline void convertPath(char* buf, const char* path)
{
    if (path) {
        strlcpy(buf, path, 260);
    } else {
        buf[0] = 0;
    }
    if (g_useDosPaths) {
        toDosPath(buf, buf, '/');
    }
}

// 0x8018C784
char* fn_8018C784(char* dst, const char* path)
{
    // NON-MATCHING: the original tests path before it computes the buffer address (in
    // callWithPath that order comes from GCSE re-creating the address after the test, but here the
    // buffer is at the frame base, so the inlined helper doesn't fold its address and the
    // normalization call keeps the register)
    char buf[260];
    char* out = buf;
    if (path) {
        strlcpy(out, path, 260);
    } else {
        buf[0] = 0;
    }
    if (g_useDosPaths) {
        toDosPath(buf, buf, '/');
    }
    strlcpy(dst, out, 260);
    return dst;
}

// 0x8018C7FC
// Calls callback with the converted path
void callWithPath(const char* path, void (*callback)(const char*, void*), void* arg)
{
    char name[260];
    {
        char buf[260];
        convertPath(buf, path);
        strlcpy(name, buf, 260);
    }
    callback(name, arg);
}

#include "elem/unk_static88.h"
