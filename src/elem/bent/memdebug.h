#ifndef ELEM_BENT_MEMDEBUG_H
#define ELEM_BENT_MEMDEBUG_H
// Heap entry points; their bodies are inline in elem/bent/unk_8018BA3C.h.

// The callers get this header's file and line as default arguments
#define ELEM_MEMDEBUG_FILE "c:/ad/jack/src/elem/bent/memdebug.h"
void* memAlloc(unsigned long size, const char* file = ELEM_MEMDEBUG_FILE, int line = 68);
void memFree(void* ptr);
void* memAllocAligned(unsigned long align, unsigned long size, const char* file = ELEM_MEMDEBUG_FILE, int line = 78);
void memFreeAligned(void* ptr);
void* memRealloc(void* ptr, unsigned long size);
unsigned long memBlockSize(void* ptr);  // usable size of a block

#endif
