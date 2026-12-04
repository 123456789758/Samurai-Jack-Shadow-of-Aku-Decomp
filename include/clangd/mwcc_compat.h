/* Only for clangd (the editor's code analysis): tools/project.py force-includes this header in the
 * compile_commands.json entries of the MWCC (CodeWarrior) units, the Dolphin SDK. The build never
 * sees it. It declares CodeWarrior's PowerPC intrinsics, which clang doesn't have. (CodeWarrior's
 * whole-function asm blocks can't be parsed by clang at all.) */
#ifndef CLANGD_MWCC_COMPAT_H
#define CLANGD_MWCC_COMPAT_H

int __cntlzw(unsigned int value);
unsigned int __rlwimi(unsigned int dst, unsigned int src, int shift, int maskBegin, int maskEnd);
void __sync(void);
double __frsqrte(double value);
float __fabsf(float value);
double __fabs(double value);

#endif
