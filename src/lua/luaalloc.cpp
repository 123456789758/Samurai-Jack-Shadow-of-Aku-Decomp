// The file name is made up (the original's isn't known).
// The game's Lua allocator (l_realloc/l_free, see luauser.h). A C++ file of the game's, linked into
// the Lua library between lzio.c and lcode.c.
#include <string.h>

extern "C" void fn_801ACA54(void* block, unsigned long oldsize);

extern "C" void* fn_801AC9E4(void* block, unsigned long oldsize, unsigned long size) {
    void* newblock = new char[size];
    unsigned long n = size;
    if (n > oldsize) {
        n = oldsize;
    }
    if (n != 0) {
        memcpy(newblock, block, n);
    }
    fn_801ACA54(block, oldsize);
    return newblock;
}

extern "C" void fn_801ACA54(void* block, unsigned long oldsize) {
    delete[] (char*)block;
}
