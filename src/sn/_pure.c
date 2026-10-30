/* libgcc: gcc 2.95.3 libgcc2.c section L_pure.
 * __pure_virtual: where pure virtual calls land. SN built this copy with inhibit_libc, so it just
 * calls __terminate (no "pure virtual method called" message, which the DOL does not contain). */
#define L_pure
#define inhibit_libc
#include "libgcc2/libgcc2.c"
