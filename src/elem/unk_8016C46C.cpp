#line 2 "c:/ad/jack/src/elem/unk_8016C46C.cpp"
// Skeletal animation channels: a joint's twelve channels (rotation, scale, translation) sampled
// from the animation's curves at a time, or the rest values when there's no animation; the
// joint's local matrix from them; name lookups in a skeleton and in a mesh; and the
// reflection vectors for environment mapping (hand-written assembly). All names are placeholders
// (see CLAUDE.md).
#include <new>
#include <string.h>
#include <stl/_algobase.h>
#include "elem/bent/unk_8018D6C8.h"
#include "elem/twig/restype.h"
#include "sn/asm_regs.h"

ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

void fn_801955C4(Mat& m, const Vec& s);
void fn_80195368(Mat& m, const Vec& s);
struct Struct_80171F9C;
void fn_80171F9C(float t, float scale, const Struct_80171F9C* c, unsigned short* hint, float* out);

extern "C" {
// the reflection vectors (hand-written assembly at the end of the file)
void fn_8016C46C(const float* eye, const void* in, void* out, int n, const float* m);
void fn_8016C600(const float* eye, const void* in, void* out, int n, const float* m);
void fn_8016C76C(const float* eye, const void* idx, const void* pos, const void* nrm, void* out, int n,
                 const float* m, int stride);
}

int fn_8016CE8C(unsigned long p, int align);

// The reflection vectors, hand-written (no compiler idiom in the bytes): for each vertex the eye
// direction reflected about the normal and taken to texture coordinates by the matrix; from
// packed positions and normals, from float ones, and indexed.
asm("	.text
");

asm("	.globl fn_8016C46C\n"
    "	.type fn_8016C46C,@function\n"
    "fn_8016C46C:\n"
    "	stwu r1, -0x80(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	stfd f20, 0x38(r1)\n"
    "	stfd f21, 0x40(r1)\n"
    "	stw r14, 0x48(r1)\n"
    "	mtctr r6\n"
    "	li r14, 0x20\n"
    "	subi r4, r4, 0x18\n"
    "	subi r5, r5, 0x8\n"
    "	psq_l f8, 0x0(r3), 0, qr0\n"
    "	psq_l f9, 0x8(r3), 1, qr0\n"
    "	ps_merge11 f21, f9, f9\n"
    "	ps_add f21, f21, f21\n"
    "	ps_merge00 f9, f9, f9\n"
    "	psq_l f18, 0x0(r7), 0, qr0\n"
    "	psq_l f19, 0x10(r7), 0, qr0\n"
    "	psq_l f20, 0x20(r7), 0, qr0\n"
    "	psq_lu f0, 0x18(r4), 0, qr7\n"
    "	psq_l f1, 0x4(r4), 1, qr7\n"
    "	psq_l f3, 0x6(r4), 0, qr7\n"
    "	psq_l f4, 0xa(r4), 1, qr7\n"
    "	psq_l f2, 0xc(r4), 0, qr7\n"
    "	psq_l f6, 0x10(r4), 1, qr7\n"
    "	psq_l f5, 0x12(r4), 0, qr7\n"
    "	psq_l f7, 0x16(r4), 1, qr7\n"
    "	ps_merge00 f1, f1, f6\n"
    "	ps_merge00 f4, f4, f7\n"
    "	b .L_8016C4F8\n"
    ".L_8016C4F0:\n"
    "	psq_stu f16, 0x8(r5), 0, qr0\n"
    "	psq_stu f17, 0x8(r5), 0, qr0\n"
    ".L_8016C4F8:\n"
    "	ps_sub f0, f0, f8\n"
    "	ps_sub f2, f2, f8\n"
    "	ps_sub f1, f1, f9\n"
    "	dcbt r14, r4\n"
    "	ps_mul f10, f0, f0\n"
    "	ps_mul f12, f2, f2\n"
    "	ps_mul f11, f1, f1\n"
    "	ps_mul f13, f3, f3\n"
    "	ps_mul f15, f5, f5\n"
    "	ps_mul f14, f4, f4\n"
    "	ps_sum0 f6, f10, f6, f10\n"
    "	ps_sum1 f6, f12, f6, f12\n"
    "	ps_add f6, f6, f11\n"
    "	ps_sum0 f7, f13, f7, f13\n"
    "	ps_sum1 f7, f15, f7, f15\n"
    "	ps_add f7, f7, f14\n"
    "	ps_rsqrte f6, f6\n"
    "	ps_rsqrte f7, f7\n"
    "	ps_muls0 f0, f0, f6\n"
    "	ps_mul f1, f1, f6\n"
    "	ps_muls0 f2, f2, f6\n"
    "	ps_muls1 f3, f3, f7\n"
    "	ps_mul f4, f4, f7\n"
    "	ps_muls1 f5, f5, f7\n"
    "	ps_mul f10, f0, f3\n"
    "	ps_mul f12, f1, f4\n"
    "	ps_mul f11, f2, f5\n"
    "	ps_sum0 f6, f10, f6, f10\n"
    "	ps_sum1 f6, f11, f6, f11\n"
    "	ps_add f6, f6, f12\n"
    "	ps_muls0 f13, f21, f6\n"
    "	ps_muls1 f15, f21, f6\n"
    "	ps_mul f14, f21, f6\n"
    "	ps_nmsub f3, f3, f13, f0\n"
    "	ps_nmsub f5, f5, f15, f2\n"
    "	ps_nmsub f4, f4, f14, f1\n"
    "	ps_muls0 f16, f18, f3\n"
    "	ps_muls0 f17, f18, f5\n"
    "	ps_madds1 f16, f19, f3, f16\n"
    "	ps_madds1 f17, f19, f5, f17\n"
    "	ps_madds0 f16, f20, f4, f16\n"
    "	ps_madds1 f17, f20, f4, f17\n"
    "	psq_lu f0, 0x18(r4), 0, qr7\n"
    "	psq_l f1, 0x4(r4), 1, qr7\n"
    "	psq_l f3, 0x6(r4), 0, qr7\n"
    "	psq_l f4, 0xa(r4), 1, qr7\n"
    "	psq_l f2, 0xc(r4), 0, qr7\n"
    "	psq_l f6, 0x10(r4), 1, qr7\n"
    "	psq_l f5, 0x12(r4), 0, qr7\n"
    "	psq_l f7, 0x16(r4), 1, qr7\n"
    "	ps_merge00 f1, f1, f6\n"
    "	ps_merge00 f4, f4, f7\n"
    "	.long 0x4220FF28\n"  // bdnz+ .L_8016C4F0 (SN's assembler would leave a relocation on it)
    "	psq_stu f16, 0x8(r5), 0, qr0\n"
    "	psq_stu f17, 0x8(r5), 0, qr0\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lwz r14, 0x48(r1)\n"
    "	addi r1, r1, 0x80\n"
    "	blr\n"
    "	.size fn_8016C46C,.-fn_8016C46C\n");

asm("	.globl fn_8016C600\n"
    "	.type fn_8016C600,@function\n"
    "fn_8016C600:\n"
    "	stwu r1, -0x80(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	stfd f20, 0x38(r1)\n"
    "	stfd f21, 0x40(r1)\n"
    "	stw r14, 0x48(r1)\n"
    "	mtctr r6\n"
    "	li r14, 0x20\n"
    "	subi r4, r4, 0x30\n"
    "	subi r5, r5, 0x8\n"
    "	psq_l f8, 0x0(r3), 0, qr0\n"
    "	psq_l f9, 0x8(r3), 1, qr0\n"
    "	ps_merge11 f21, f9, f9\n"
    "	ps_add f21, f21, f21\n"
    "	ps_merge00 f9, f9, f9\n"
    "	psq_l f18, 0x0(r7), 0, qr0\n"
    "	psq_l f19, 0x10(r7), 0, qr0\n"
    "	psq_l f20, 0x20(r7), 0, qr0\n"
    "	psq_lu f0, 0x30(r4), 0, qr0\n"
    "	psq_l f1, 0x8(r4), 1, qr0\n"
    "	psq_l f3, 0xc(r4), 0, qr0\n"
    "	psq_l f4, 0x14(r4), 1, qr0\n"
    "	psq_l f2, 0x18(r4), 0, qr0\n"
    "	psq_l f6, 0x20(r4), 1, qr0\n"
    "	psq_l f5, 0x24(r4), 0, qr0\n"
    "	psq_l f7, 0x2c(r4), 1, qr0\n"
    "	ps_merge00 f1, f1, f6\n"
    "	ps_merge00 f4, f4, f7\n"
    "	b .L_8016C68C\n"
    ".L_8016C684:\n"
    "	psq_stu f16, 0x8(r5), 0, qr0\n"
    "	psq_stu f17, 0x8(r5), 0, qr0\n"
    ".L_8016C68C:\n"
    "	ps_sub f0, f0, f8\n"
    "	ps_sub f2, f2, f8\n"
    "	ps_sub f1, f1, f9\n"
    "	dcbt r14, r4\n"
    "	ps_mul f10, f0, f0\n"
    "	ps_mul f12, f2, f2\n"
    "	ps_mul f11, f1, f1\n"
    "	ps_sum0 f6, f10, f6, f10\n"
    "	ps_sum1 f6, f12, f6, f12\n"
    "	ps_add f6, f6, f11\n"
    "	ps_rsqrte f6, f6\n"
    "	ps_muls0 f0, f0, f6\n"
    "	ps_mul f1, f1, f6\n"
    "	ps_muls0 f2, f2, f6\n"
    "	ps_mul f10, f0, f3\n"
    "	ps_mul f12, f1, f4\n"
    "	ps_mul f11, f2, f5\n"
    "	ps_sum0 f6, f10, f6, f10\n"
    "	ps_sum1 f6, f11, f6, f11\n"
    "	ps_add f6, f6, f12\n"
    "	ps_muls0 f13, f21, f6\n"
    "	ps_muls1 f15, f21, f6\n"
    "	ps_mul f14, f21, f6\n"
    "	ps_nmsub f3, f3, f13, f0\n"
    "	ps_nmsub f5, f5, f15, f2\n"
    "	ps_nmsub f4, f4, f14, f1\n"
    "	ps_muls0 f16, f18, f3\n"
    "	ps_muls0 f17, f18, f5\n"
    "	ps_madds1 f16, f19, f3, f16\n"
    "	ps_madds1 f17, f19, f5, f17\n"
    "	ps_madds0 f16, f20, f4, f16\n"
    "	ps_madds1 f17, f20, f4, f17\n"
    "	psq_lu f0, 0x30(r4), 0, qr0\n"
    "	psq_l f1, 0x8(r4), 1, qr0\n"
    "	psq_l f3, 0xc(r4), 0, qr0\n"
    "	psq_l f4, 0x14(r4), 1, qr0\n"
    "	psq_l f2, 0x18(r4), 0, qr0\n"
    "	psq_l f6, 0x20(r4), 1, qr0\n"
    "	psq_l f5, 0x24(r4), 0, qr0\n"
    "	psq_l f7, 0x2c(r4), 1, qr0\n"
    "	ps_merge00 f1, f1, f6\n"
    "	ps_merge00 f4, f4, f7\n"
    "	.long 0x4220FF50\n"  // bdnz+ .L_8016C684 (SN's assembler would leave a relocation on it)
    "	psq_stu f16, 0x8(r5), 0, qr0\n"
    "	psq_stu f17, 0x8(r5), 0, qr0\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lwz r14, 0x48(r1)\n"
    "	addi r1, r1, 0x80\n"
    "	blr\n"
    "	.size fn_8016C600,.-fn_8016C600\n");

asm("	.globl fn_8016C76C\n"
    "	.type fn_8016C76C,@function\n"
    "fn_8016C76C:\n"
    "	stwu r1, -0x80(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	stfd f19, 0x38(r1)\n"
    "	stfd f20, 0x40(r1)\n"
    "	stfd f21, 0x48(r1)\n"
    "	stfd f22, 0x50(r1)\n"
    "	stfd f23, 0x58(r1)\n"
    "	stfd f24, 0x60(r1)\n"
    "	stw r14, 0x68(r1)\n"
    "	stw r15, 0x6c(r1)\n"
    "	stw r16, 0x70(r1)\n"
    "	stw r17, 0x74(r1)\n"
    "	mtctr r8\n"
    "	subi r4, r4, 0xa\n"
    "	subi r7, r7, 0x8\n"
    "	psq_l f11, 0x0(r3), 0, qr0\n"
    "	psq_l f12, 0x8(r3), 1, qr0\n"
    "	ps_merge11 f6, f12, f12\n"
    "	ps_add f6, f6, f6\n"
    "	ps_merge00 f12, f12, f12\n"
    "	psq_l f19, 0x0(r9), 0, qr0\n"
    "	psq_l f22, 0x8(r9), 0, qr0\n"
    "	psq_l f20, 0x10(r9), 0, qr0\n"
    "	psq_l f23, 0x18(r9), 0, qr0\n"
    "	psq_l f21, 0x20(r9), 0, qr0\n"
    "	psq_l f24, 0x28(r9), 0, qr0\n"
    "	li r8, 0x20\n"
    "	add r3, r5, r10\n"
    "	add r3, r3, r10\n"
    "	addi r8, r6, 0x2\n"
    "	mulli r10, r10, 0x3\n"
    "	lhzu r15, 0xa(r4)\n"
    "	lhz r14, 0x2(r4)\n"
    "	mullw r15, r15, r10\n"
    "	lhzu r17, 0xa(r4)\n"
    "	mulli r14, r14, 0x3\n"
    "	lhz r16, 0x2(r4)\n"
    "	mullw r17, r17, r10\n"
    "	mulli r16, r16, 0x3\n"
    "	psq_lx f0, r5, r15, 0, qr6\n"
    "	psq_lx f1, r3, r15, 1, qr6\n"
    "	psq_lx f17, r3, r17, 1, qr6\n"
    "	psq_lx f2, r5, r17, 0, qr6\n"
    "	ps_merge00 f1, f1, f17\n"
    "	psq_lx f3, r6, r14, 0, qr7\n"
    "	psq_lx f4, r8, r14, 1, qr7\n"
    "	psq_lx f18, r8, r16, 1, qr7\n"
    "	psq_lx f5, r6, r16, 0, qr7\n"
    "	ps_merge00 f4, f4, f18\n"
    "	b .L_8016C850\n"
    ".L_8016C848:\n"
    "	psq_stu f8, 0x8(r7), 0, qr0\n"
    "	psq_stu f9, 0x8(r7), 0, qr0\n"
    ".L_8016C850:\n"
    "	lhzu r15, 0xa(r4)\n"
    "	ps_sub f0, f0, f11\n"
    "	lhz r14, 0x2(r4)\n"
    "	ps_sub f2, f2, f11\n"
    "	lhzu r17, 0xa(r4)\n"
    "	ps_sub f1, f1, f12\n"
    "	lhz r16, 0x2(r4)\n"
    "	mullw r15, r15, r10\n"
    "	dcbt r8, r4\n"
    "	ps_mul f13, f0, f3\n"
    "	ps_mul f15, f2, f5\n"
    "	ps_mul f14, f1, f4\n"
    "	mulli r14, r14, 0x3\n"
    "	ps_sum0 f13, f13, f13, f13\n"
    "	ps_sum1 f13, f15, f13, f15\n"
    "	ps_add f14, f14, f13\n"
    "	mullw r17, r17, r10\n"
    "	ps_muls0 f13, f6, f14\n"
    "	ps_muls1 f15, f6, f14\n"
    "	ps_mul f14, f6, f14\n"
    "	mulli r16, r16, 0x3\n"
    "	ps_nmsub f3, f3, f13, f0\n"
    "	ps_nmsub f5, f5, f15, f2\n"
    "	ps_nmsub f4, f4, f14, f1\n"
    "	ps_muls0 f8, f19, f3\n"
    "	ps_muls0 f17, f22, f3\n"
    "	ps_muls0 f9, f19, f5\n"
    "	ps_muls0 f18, f22, f5\n"
    "	ps_madds1 f8, f20, f3, f8\n"
    "	ps_madds1 f17, f23, f3, f17\n"
    "	ps_madds1 f9, f20, f5, f9\n"
    "	ps_madds1 f18, f23, f5, f18\n"
    "	ps_madds0 f8, f21, f4, f8\n"
    "	ps_madds0 f17, f24, f4, f17\n"
    "	ps_madds1 f9, f21, f4, f9\n"
    "	ps_madds1 f18, f24, f4, f18\n"
    "	ps_merge00 f10, f17, f18\n"
    "	ps_mul f13, f8, f8\n"
    "	ps_mul f15, f9, f9\n"
    "	ps_mul f14, f10, f10\n"
    "	ps_sum0 f13, f13, f13, f13\n"
    "	ps_sum1 f13, f15, f13, f15\n"
    "	psq_lx f0, r5, r15, 0, qr6\n"
    "	psq_lx f1, r3, r15, 1, qr6\n"
    "	ps_add f13, f13, f14\n"
    "	psq_lx f17, r3, r17, 1, qr6\n"
    "	psq_lx f2, r5, r17, 0, qr6\n"
    "	psq_lx f3, r6, r14, 0, qr7\n"
    "	ps_rsqrte f13, f13\n"
    "	psq_lx f4, r8, r14, 1, qr7\n"
    "	ps_merge00 f1, f1, f17\n"
    "	psq_lx f18, r8, r16, 1, qr7\n"
    "	psq_lx f5, r6, r16, 0, qr7\n"
    "	ps_muls0 f8, f8, f13\n"
    "	ps_muls1 f9, f9, f13\n"
    "	ps_merge00 f4, f4, f18\n"
    "	.long 0x4220FF18\n"  // bdnz+ .L_8016C848 (SN's assembler would leave a relocation on it)
    "	psq_stu f8, 0x8(r7), 0, qr0\n"
    "	psq_stu f9, 0x8(r7), 0, qr0\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f19, 0x38(r1)\n"
    "	lfd f20, 0x40(r1)\n"
    "	lfd f21, 0x48(r1)\n"
    "	lfd f22, 0x50(r1)\n"
    "	lfd f23, 0x58(r1)\n"
    "	lfd f24, 0x60(r1)\n"
    "	lwz r14, 0x68(r1)\n"
    "	lwz r15, 0x6c(r1)\n"
    "	lwz r16, 0x70(r1)\n"
    "	lwz r17, 0x74(r1)\n"
    "	addi r1, r1, 0x80\n"
    "	blr\n"
    "	.size fn_8016C76C,.-fn_8016C76C\n");

// a self-relative pointer, 1 for none
static inline const char* fn_8016C984_rel(const int* p)
{
    return (const char*)p + *p;
}

static inline const char* fn_8016C984_inline(const int* p)
{
    return *p == 1 ? 0 : fn_8016C984_rel(p);
}

// A self-relative array: its number of elements and where they are (a skeleton's joints, 0x28
// bytes each; a mesh's parts)
struct Struct_8016C984 {
    const char* fn_8016C984_inline2() const { return (const char*)&unk4 + unk4; }  // the elements
    const char* fn_8016C984_inline3() const { return fn_8016C984_inline(&unk4); }  // or null for none

    int unk0;  // number
    int unk4;  // the elements (self-relative)
};

// A joint
struct Struct_8016C984_Joint {
    char unk0[0xC];
    Struct_8016C984 unkC;
    Struct_8016C984 unk14;
    char unk1C[0xC];
};

int fn_8016C984(const Struct_8016C984* s)
{
    // NON-MATCHING: 16 of 50 instructions differ (ours has 1 more), starting before the call to
    // fn_8016CE8C.
    int n = s->unk0;
    for (int i = 0; i < n; i++) {
        if (!fn_8016CE8C((unsigned long)((const Struct_8016C984_Joint*)s->fn_8016C984_inline2())[i].unkC.fn_8016C984_inline2(), 4)) {
            return 0;
        }
        if (!fn_8016CE8C((unsigned long)((const Struct_8016C984_Joint*)s->fn_8016C984_inline2())[i].unk14.fn_8016C984_inline3(), 0x10)) {
            return 0;
        }
    }
    return 1;
}

// The rest values of the channels: rotation (0, 0, 0, 1), scale 1, translation 0
signed char lbl_802B14C4[0x8C] = {0, 0, 0, 1, 1, 1, 1};

// the precision of each channel's keys
static const float lbl_8023E9E4[12] = {
    1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 256.0f, 1.0f / 256.0f,
    1.0f / 256.0f,   1.0f / 1024.0f,  1.0f / 1024.0f,  1.0f / 1024.0f,  1.0f / 1024.0f, 1.0f / 1024.0f,
};

// An animation's curve for a joint
struct Struct_8016CA48_Curve {
    int unk0;  // the joint's name (self-relative)
    unsigned short unk4;
    unsigned short unk6;  // first channel << 12 | counts of three kinds << 8, << 4
};

// An animation
struct Struct_8016CA48_Anim {
    char unk0[0x8];
    Struct_8016C984 unk8;  // the curves (self-relative offsets)
};

// A joint's rest values
struct Struct_8016CA48 {
    int unk0;  // name (self-relative)
    float unk4[12];
};

void fn_8016CA48(const Struct_8016CA48* rest, const Struct_8016CA48_Anim* a, float t, float* out, unsigned int lo,
                 unsigned int hi)
{
    // NON-MATCHING: 32 of 113 instructions differ (ours has 1 fewer), starting before the call to
    // memmove.
    if (rest) {
        float v[12];
        std::copy(rest->unk4 + lo, rest->unk4 + hi, v + lo);
        int n = a->unk8.unk0;
        const char* name = (const char*)rest + rest->unk0;
        for (int i = 0; i < n; i++) {
            const Struct_8016CA48_Curve* c = (const Struct_8016CA48_Curve*)fn_8016C984_inline(&((const int*)a->unk8.fn_8016C984_inline2())[i]);
            if (!strcmp((const char*)c + c->unk0, name)) {
                unsigned int first = c->unk6 >> 12;
                if (((c->unk6 >> 8) & 0xF) + (first + ((c->unk6 >> 4) & 0xF)) > lo && first < hi) {
                    unsigned short hint = 0;
                    fn_80171F9C(t * 60.0f, lbl_8023E9E4[first], (const Struct_80171F9C*)c, &hint, &v[first]);
                }
            }
        }
        std::copy(v + lo, v + hi, out);
    } else {
        const signed char* p = lbl_802B14C4 + lo;
        for (unsigned int n = hi - lo; n > 0; n--) {
            *out++ = *p++;
        }
    }
}

struct Struct_8016CC7C_Joint {
    char unk0[0xB];
    unsigned char unkB;  // compensates the parent's scale
    char unkC[0x4];
    Quat unk10;  // joint orientation
    Quat unk20;  // rotation axis
};

// the channels
struct Struct_8016CC7C {
    Quat unk0;
    Vec unk10;  // scale
    float unk1C;
    Vec unk20;  // translation
};

void fn_8016CC7C(const Struct_8016CC7C_Joint* j, const Struct_8016CC7C* k, const Vec& parentScale, Mat& m)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 25 of 53 instructions differ
    // (ours has 1 fewer), starting before the call to __ml.
    Quat q = j->unk20 * k->unk0 * j->unk10;
    q.fn_8018EDFC(k->unk20, m);
    if (j->unkB) {
        Vec one(1.0f, 1.0f, 1.0f);
        fn_801955C4(m, Vec(one.unk0 / parentScale.unk0, one.unk4 / parentScale.unk4, one.unk8 / parentScale.unk8));
    }
    fn_80195368(m, k->unk10);
}

// A skeleton's joint by name
const int* fn_8016CD50(const Struct_8016C984* s, const char* name)
{
    for (const int* p = (const int*)s->fn_8016C984_inline2(); p != (const int*)s->fn_8016C984_inline2() + s->unk0 * 0x28; p += 0x28) {
        if (!strcmp((const char*)p + *p, name)) {
            return p;
        }
    }
    return 0;
}

// A mesh's part by name
const int* fn_8016CDE4(const char* mesh, const char* name)
{
    for (const int* p = (const int*)((const Struct_8016C984*)(mesh + 0x10))->fn_8016C984_inline2();
         p != (const int*)((const Struct_8016C984*)(mesh + 0x10))->fn_8016C984_inline2() +
                  ((const Struct_8016C984*)(mesh + 0x10))->unk0 * 0xD;
         p += 0xD) {
        if (!strcmp((const char*)p + *p, name)) {
            return p;
        }
    }
    return 0;
}

signed char* fn_8016CE80()
{
    return lbl_802B14C4;
}

int fn_8016CE8C(unsigned long p, int align)
{
    return (p & (align - 1)) == 0;
}

#include "elem/unk_static48.h"
