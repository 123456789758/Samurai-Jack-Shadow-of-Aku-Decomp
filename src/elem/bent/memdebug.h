#ifndef ELEM_BENT_MEMDEBUG_H
#define ELEM_BENT_MEMDEBUG_H
// Heap entry points; their bodies are inline in elem/bent/unk_8018BA3C.h. All names are
// placeholders (see CLAUDE.md).

// The callers get this header's __FILE__/__LINE__ as default arguments
#line 68 "c:/ad/jack/src/elem/bent/memdebug.h"
void* fn_8018BA3C(unsigned long size, const char* file = __FILE__, int line = __LINE__);
void fn_8018BA5C(void* p);
#line 78
void* fn_8018BA84(unsigned long align, unsigned long size, const char* file = __FILE__, int line = __LINE__);
void fn_8018BAD8(void* p);
void* fn_8018BB0C(void* p, unsigned long size);
unsigned long fn_8018BB2C(void* p);

#endif
