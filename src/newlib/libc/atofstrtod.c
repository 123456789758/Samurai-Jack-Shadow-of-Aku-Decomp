/* The file name is made up (the original's isn't known). */
/* A wrapper that passes its arguments on to strtod (sn/strtod2.c); atof calls it. In SN's libc
   between strtod2.c and strtoul.c. The function name is unknown. */
#include <stdlib.h>

double fn_801B916C(const char *s, char **end)
{
    return strtod(s, end);
}
