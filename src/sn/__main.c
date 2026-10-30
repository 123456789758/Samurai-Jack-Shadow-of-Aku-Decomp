/* SN ProDG crt: gcc 2.95.3 libgcc2.c L__main; built as part of the crt with -G 0, so `initialized'
 * and `p' are plain .bss / .data addressed with lis/lwz. Samurai Jack's runtime keeps
 * __do_global_dtors (RE4's dead-stripped it). */
#include "tconfig.h"
#include "gbl-ctors.h"

/* Run all the global destructors on exit from the program.  */

void __do_global_dtors()
{
    static func_ptr *p = __DTOR_LIST__ + 1;
    while (*p) {
        p++;
        (*(p - 1))();
    }
}

/* Run all the global constructors on entry to the program.  */

void __do_global_ctors()
{
    DO_GLOBAL_CTORS_BODY;
}

/* Subroutine called automatically by `main'.
   Compiling a global function named `main'
   produces an automatic call to this function at the beginning.  */

void __main()
{
    /* Support recursive calls to `main': run initializers just once.  */
    static int initialized;
    if (!initialized) {
        initialized = 1;
        __do_global_ctors();
    }
}
