/* A wrapper that passes its arguments on to strtod (sn/strtod2.c); atof calls it. In SN's libc
   between strtod2.c and strtoul.c. The file and function names are unknown. */
#include <stdlib.h>

double fn_801B916C(const char *s, char **end)
{
    return strtod(s, end);
}
