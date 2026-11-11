/* newlib 1.8.2 libc/stdlib/strdup.c. Samurai Jack: SN's strdup allocates through the
 * _register_malloc hook (sn/sn_malloc.c) in _strdup_r (declared in ProDG's string.h), and stops
 * with OSPanic when no allocator is registered. */
#include <reent.h>
#include <stdlib.h>
#include <string.h>

extern void *(*_register_malloc)(size_t);
extern void OSPanic(const char *file, int line, const char *msg, ...);

char *
_DEFUN (strdup, (str), _CONST char *str)
{
  return _strdup_r (_REENT, str);
}

char *
_DEFUN (_strdup_r, (ptr, str),
	struct _reent *ptr _AND
	_CONST char *str)
{
  size_t len = strlen (str) + 1;
  char *copy;

  if (!_register_malloc)
    OSPanic (0, 0, "\n*** Library error ***\nThe function 'strdup' has attempted to allocate heap memory\nwithout a definition of _register_malloc\nsee ProDG manual.\n");
  copy = (*_register_malloc) (len);
  if (copy)
    memcpy (copy, str, len);
  return copy;
}
