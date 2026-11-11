/* SN ProDG libc: heap stubs that stop the program with the caller's address. A program that
 * wants a C heap registers an allocator in _register_malloc (strdup uses it).
 * The file name comes from the RE4 decomp (adonis-singh/re4, src/game/sn_malloc.c); in Samurai
 * Jack's build the stubs call OSPanic, and their names are unknown (the game has its own
 * malloc, dlmalloc). */
#include <stddef.h>

extern void OSPanic(const char *file, int line, const char *msg, ...);

/* the caller: the link register, read directly */
#define CALLER(lr) asm volatile ("mflr %0" : "=r" (lr))

void *(*_register_malloc)(size_t) = 0;
int lbl_803BF3D4 = 0;

void fn_801B8C9C(void)
{
    char *lr;

    CALLER(lr);
    OSPanic(0, 0, "\n*** Library error ***\nAn external call has been made to 'malloc'\nCalling function address: 0x%X\nPlease See the ProDG manual\n",
            lr - 4);
}

void fn_801B8CD8(void)
{
    char *lr;

    CALLER(lr);
    OSPanic(0, 0, "\n*** Library error ***\nAn external call has been made to 'free'\nCalling function address: 0x%X\nPlease See the ProDG manual\n",
            lr - 4);
}

void fn_801B8D14(void)
{
    char *lr;

    CALLER(lr);
    OSPanic(0, 0, "\n*** Library error ***\nAn external call has been made to 'realloc'\nCalling function address: 0x%X\nPlease See the ProDG manual\n",
            lr - 4);
}

void fn_801B8D50(void)
{
    char *lr;

    CALLER(lr);
    OSPanic(0, 0, "\n*** Library error ***\nAn external call has been made to 'calloc'\nCalling function address: 0x%X\nPlease See the ProDG manual\n",
            lr - 4);
}
