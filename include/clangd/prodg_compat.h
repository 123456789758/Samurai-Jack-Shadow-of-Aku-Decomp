/* Only for clangd (the editor's code analysis): tools/project.py force-includes this header in the
 * compile_commands.json entries of the ProDG units. The build never sees it.
 *
 * ProDG is GCC 2.95, and the headers and sources rely on that:
 * - STLport and ProDG's headers pick their configuration from __GNUC__/__GNUC_MINOR__ (the
 *   command line redefines them as 2.95; clang says 4.2);
 * - GCC 2.95 puts the std namespace's names in the global namespace;
 * - ProDG's stdarg.h implements va_start with __builtin_next_arg, which clang doesn't have. */
#ifndef CLANGD_PRODG_COMPAT_H
#define CLANGD_PRODG_COMPAT_H

#ifdef __cplusplus
namespace std {}
using namespace std;
#endif

/* clang's own variable arguments, in place of ProDG's stdarg.h */
#define _STDARG_H
#define _ANSI_STDARG_H_
#define __GNUC_VA_LIST
typedef __builtin_va_list __gnuc_va_list;
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(dst, src) __builtin_va_copy(dst, src)
#define __va_copy(dst, src) __builtin_va_copy(dst, src)

/* elem/fixedstring.h's template calls it before any header declares it (GCC 2.95 looks names up
   when a template is instantiated) */
#ifdef __cplusplus
extern "C"
#endif
int vsnprintf(char* buf, __SIZE_TYPE__ size, const char* format, __builtin_va_list args);

#endif
