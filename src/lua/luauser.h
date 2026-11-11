/* Samurai Jack's Lua configuration (see LUA_USER_H in lua.h) */
#ifndef luauser_h
#define luauser_h

#define LUA_NUMBER float
#define LUA_NUMBER_FMT "%.8g"

/* lopcodes.c has the opcode name table */
#define LUA_OPNAMES

/* The game's allocator (unk_801AC9E4.cpp): operator new[], copy, delete[] */
void *fn_801AC9E4(void *block, unsigned long oldsize, unsigned long size);
void fn_801ACA54(void *block, unsigned long oldsize);
#define l_realloc(b,os,s)	fn_801AC9E4(b,os,s)
#define l_free(b,os)	fn_801ACA54(b,os)

#endif
