#ifndef BINK_POPMAL_H
#define BINK_POPMAL_H

#include "ngcsdk.h"

void pushmalloc(void** ptr, u32 amount);
u32 popmalloctotal(void);
void* popmalloc(u32 extra);

#endif
