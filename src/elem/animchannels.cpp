#line 2 "c:/ad/jack/src/elem/animchannels.cpp"
// The file name is made up (the original's isn't known).
// Skeletal animation channels: a joint's twelve channels (rotation, scale, translation) sampled
// from the animation's curves at a time, or the rest values when there's no animation; the
// joint's local matrix from them; name lookups in a skeleton and in a mesh; and the
// reflection vectors for environment mapping (hand-written assembly). The function names are made
// up; the animation structs keep their address names.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stl/_algobase.h>
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"
#include "sn/asm_regs.h"

ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

void scaleBasisColumns(Mat& m, const Vec& s);
void scaleRows(Mat& m, const Vec& s);
struct ChannelCurve;
void sampleCurve(float t, float scale, const ChannelCurve* c, unsigned short* hint, float* out);

extern "C" {
// the reflection vectors (hand-written assembly at the end of the file)
void reflectPacked(const float* eye, const void* in, void* out, int count, const float* matrix);
void reflectFloat(const float* eye, const void* in, void* out, int count, const float* matrix);
void reflectIndexed(const float* eye, const void* indices, const void* positions, const void* normals, void* out,
                    int count, const float* matrix, int stride);
}

int isAligned(unsigned long address, int align);

// The reflection vectors, hand-written (no compiler idiom in the bytes): for each vertex the eye
// direction reflected about the normal and taken to texture coordinates by the matrix; from
// packed positions and normals, from float ones, and indexed.
asm("\t.text\n");

// 0x8016C46C
asm("\t.globl reflectPacked\n"
    "\t.type reflectPacked,@function\n"
    "reflectPacked:\n"
    "\tstwu r1, -0x80(r1)\n"
    "\tstfd f14, 0x8(r1)\n"
    "\tstfd f15, 0x10(r1)\n"
    "\tstfd f16, 0x18(r1)\n"
    "\tstfd f17, 0x20(r1)\n"
    "\tstfd f18, 0x28(r1)\n"
    "\tstfd f19, 0x30(r1)\n"
    "\tstfd f20, 0x38(r1)\n"
    "\tstfd f21, 0x40(r1)\n"
    "\tstw r14, 0x48(r1)\n"
    "\tmtctr r6\n"
    "\tli r14, 0x20\n"
    "\tsubi r4, r4, 0x18\n"
    "\tsubi r5, r5, 0x8\n"
    "\tpsq_l f8, 0x0(r3), 0, qr0\n"
    "\tpsq_l f9, 0x8(r3), 1, qr0\n"
    "\tps_merge11 f21, f9, f9\n"
    "\tps_add f21, f21, f21\n"
    "\tps_merge00 f9, f9, f9\n"
    "\tpsq_l f18, 0x0(r7), 0, qr0\n"
    "\tpsq_l f19, 0x10(r7), 0, qr0\n"
    "\tpsq_l f20, 0x20(r7), 0, qr0\n"
    "\tpsq_lu f0, 0x18(r4), 0, qr7\n"
    "\tpsq_l f1, 0x4(r4), 1, qr7\n"
    "\tpsq_l f3, 0x6(r4), 0, qr7\n"
    "\tpsq_l f4, 0xa(r4), 1, qr7\n"
    "\tpsq_l f2, 0xc(r4), 0, qr7\n"
    "\tpsq_l f6, 0x10(r4), 1, qr7\n"
    "\tpsq_l f5, 0x12(r4), 0, qr7\n"
    "\tpsq_l f7, 0x16(r4), 1, qr7\n"
    "\tps_merge00 f1, f1, f6\n"
    "\tps_merge00 f4, f4, f7\n"
    "\tb .L_8016C4F8\n"
    ".L_8016C4F0:\n"
    "\tpsq_stu f16, 0x8(r5), 0, qr0\n"
    "\tpsq_stu f17, 0x8(r5), 0, qr0\n"
    ".L_8016C4F8:\n"
    "\tps_sub f0, f0, f8\n"
    "\tps_sub f2, f2, f8\n"
    "\tps_sub f1, f1, f9\n"
    "\tdcbt r14, r4\n"
    "\tps_mul f10, f0, f0\n"
    "\tps_mul f12, f2, f2\n"
    "\tps_mul f11, f1, f1\n"
    "\tps_mul f13, f3, f3\n"
    "\tps_mul f15, f5, f5\n"
    "\tps_mul f14, f4, f4\n"
    "\tps_sum0 f6, f10, f6, f10\n"
    "\tps_sum1 f6, f12, f6, f12\n"
    "\tps_add f6, f6, f11\n"
    "\tps_sum0 f7, f13, f7, f13\n"
    "\tps_sum1 f7, f15, f7, f15\n"
    "\tps_add f7, f7, f14\n"
    "\tps_rsqrte f6, f6\n"
    "\tps_rsqrte f7, f7\n"
    "\tps_muls0 f0, f0, f6\n"
    "\tps_mul f1, f1, f6\n"
    "\tps_muls0 f2, f2, f6\n"
    "\tps_muls1 f3, f3, f7\n"
    "\tps_mul f4, f4, f7\n"
    "\tps_muls1 f5, f5, f7\n"
    "\tps_mul f10, f0, f3\n"
    "\tps_mul f12, f1, f4\n"
    "\tps_mul f11, f2, f5\n"
    "\tps_sum0 f6, f10, f6, f10\n"
    "\tps_sum1 f6, f11, f6, f11\n"
    "\tps_add f6, f6, f12\n"
    "\tps_muls0 f13, f21, f6\n"
    "\tps_muls1 f15, f21, f6\n"
    "\tps_mul f14, f21, f6\n"
    "\tps_nmsub f3, f3, f13, f0\n"
    "\tps_nmsub f5, f5, f15, f2\n"
    "\tps_nmsub f4, f4, f14, f1\n"
    "\tps_muls0 f16, f18, f3\n"
    "\tps_muls0 f17, f18, f5\n"
    "\tps_madds1 f16, f19, f3, f16\n"
    "\tps_madds1 f17, f19, f5, f17\n"
    "\tps_madds0 f16, f20, f4, f16\n"
    "\tps_madds1 f17, f20, f4, f17\n"
    "\tpsq_lu f0, 0x18(r4), 0, qr7\n"
    "\tpsq_l f1, 0x4(r4), 1, qr7\n"
    "\tpsq_l f3, 0x6(r4), 0, qr7\n"
    "\tpsq_l f4, 0xa(r4), 1, qr7\n"
    "\tpsq_l f2, 0xc(r4), 0, qr7\n"
    "\tpsq_l f6, 0x10(r4), 1, qr7\n"
    "\tpsq_l f5, 0x12(r4), 0, qr7\n"
    "\tpsq_l f7, 0x16(r4), 1, qr7\n"
    "\tps_merge00 f1, f1, f6\n"
    "\tps_merge00 f4, f4, f7\n"
    "\t.long 0x4220FF28\n"  // bdnz+ .L_8016C4F0 (SN's assembler would leave a relocation on it)
    "\tpsq_stu f16, 0x8(r5), 0, qr0\n"
    "\tpsq_stu f17, 0x8(r5), 0, qr0\n"
    "\tlfd f14, 0x8(r1)\n"
    "\tlfd f15, 0x10(r1)\n"
    "\tlfd f16, 0x18(r1)\n"
    "\tlfd f17, 0x20(r1)\n"
    "\tlfd f18, 0x28(r1)\n"
    "\tlfd f19, 0x30(r1)\n"
    "\tlfd f20, 0x38(r1)\n"
    "\tlfd f21, 0x40(r1)\n"
    "\tlwz r14, 0x48(r1)\n"
    "\taddi r1, r1, 0x80\n"
    "\tblr\n"
    "\t.size reflectPacked,.-reflectPacked\n");

// 0x8016C600
asm("\t.globl reflectFloat\n"
    "\t.type reflectFloat,@function\n"
    "reflectFloat:\n"
    "\tstwu r1, -0x80(r1)\n"
    "\tstfd f14, 0x8(r1)\n"
    "\tstfd f15, 0x10(r1)\n"
    "\tstfd f16, 0x18(r1)\n"
    "\tstfd f17, 0x20(r1)\n"
    "\tstfd f18, 0x28(r1)\n"
    "\tstfd f19, 0x30(r1)\n"
    "\tstfd f20, 0x38(r1)\n"
    "\tstfd f21, 0x40(r1)\n"
    "\tstw r14, 0x48(r1)\n"
    "\tmtctr r6\n"
    "\tli r14, 0x20\n"
    "\tsubi r4, r4, 0x30\n"
    "\tsubi r5, r5, 0x8\n"
    "\tpsq_l f8, 0x0(r3), 0, qr0\n"
    "\tpsq_l f9, 0x8(r3), 1, qr0\n"
    "\tps_merge11 f21, f9, f9\n"
    "\tps_add f21, f21, f21\n"
    "\tps_merge00 f9, f9, f9\n"
    "\tpsq_l f18, 0x0(r7), 0, qr0\n"
    "\tpsq_l f19, 0x10(r7), 0, qr0\n"
    "\tpsq_l f20, 0x20(r7), 0, qr0\n"
    "\tpsq_lu f0, 0x30(r4), 0, qr0\n"
    "\tpsq_l f1, 0x8(r4), 1, qr0\n"
    "\tpsq_l f3, 0xc(r4), 0, qr0\n"
    "\tpsq_l f4, 0x14(r4), 1, qr0\n"
    "\tpsq_l f2, 0x18(r4), 0, qr0\n"
    "\tpsq_l f6, 0x20(r4), 1, qr0\n"
    "\tpsq_l f5, 0x24(r4), 0, qr0\n"
    "\tpsq_l f7, 0x2c(r4), 1, qr0\n"
    "\tps_merge00 f1, f1, f6\n"
    "\tps_merge00 f4, f4, f7\n"
    "\tb .L_8016C68C\n"
    ".L_8016C684:\n"
    "\tpsq_stu f16, 0x8(r5), 0, qr0\n"
    "\tpsq_stu f17, 0x8(r5), 0, qr0\n"
    ".L_8016C68C:\n"
    "\tps_sub f0, f0, f8\n"
    "\tps_sub f2, f2, f8\n"
    "\tps_sub f1, f1, f9\n"
    "\tdcbt r14, r4\n"
    "\tps_mul f10, f0, f0\n"
    "\tps_mul f12, f2, f2\n"
    "\tps_mul f11, f1, f1\n"
    "\tps_sum0 f6, f10, f6, f10\n"
    "\tps_sum1 f6, f12, f6, f12\n"
    "\tps_add f6, f6, f11\n"
    "\tps_rsqrte f6, f6\n"
    "\tps_muls0 f0, f0, f6\n"
    "\tps_mul f1, f1, f6\n"
    "\tps_muls0 f2, f2, f6\n"
    "\tps_mul f10, f0, f3\n"
    "\tps_mul f12, f1, f4\n"
    "\tps_mul f11, f2, f5\n"
    "\tps_sum0 f6, f10, f6, f10\n"
    "\tps_sum1 f6, f11, f6, f11\n"
    "\tps_add f6, f6, f12\n"
    "\tps_muls0 f13, f21, f6\n"
    "\tps_muls1 f15, f21, f6\n"
    "\tps_mul f14, f21, f6\n"
    "\tps_nmsub f3, f3, f13, f0\n"
    "\tps_nmsub f5, f5, f15, f2\n"
    "\tps_nmsub f4, f4, f14, f1\n"
    "\tps_muls0 f16, f18, f3\n"
    "\tps_muls0 f17, f18, f5\n"
    "\tps_madds1 f16, f19, f3, f16\n"
    "\tps_madds1 f17, f19, f5, f17\n"
    "\tps_madds0 f16, f20, f4, f16\n"
    "\tps_madds1 f17, f20, f4, f17\n"
    "\tpsq_lu f0, 0x30(r4), 0, qr0\n"
    "\tpsq_l f1, 0x8(r4), 1, qr0\n"
    "\tpsq_l f3, 0xc(r4), 0, qr0\n"
    "\tpsq_l f4, 0x14(r4), 1, qr0\n"
    "\tpsq_l f2, 0x18(r4), 0, qr0\n"
    "\tpsq_l f6, 0x20(r4), 1, qr0\n"
    "\tpsq_l f5, 0x24(r4), 0, qr0\n"
    "\tpsq_l f7, 0x2c(r4), 1, qr0\n"
    "\tps_merge00 f1, f1, f6\n"
    "\tps_merge00 f4, f4, f7\n"
    "\t.long 0x4220FF50\n"  // bdnz+ .L_8016C684 (SN's assembler would leave a relocation on it)
    "\tpsq_stu f16, 0x8(r5), 0, qr0\n"
    "\tpsq_stu f17, 0x8(r5), 0, qr0\n"
    "\tlfd f14, 0x8(r1)\n"
    "\tlfd f15, 0x10(r1)\n"
    "\tlfd f16, 0x18(r1)\n"
    "\tlfd f17, 0x20(r1)\n"
    "\tlfd f18, 0x28(r1)\n"
    "\tlfd f19, 0x30(r1)\n"
    "\tlfd f20, 0x38(r1)\n"
    "\tlfd f21, 0x40(r1)\n"
    "\tlwz r14, 0x48(r1)\n"
    "\taddi r1, r1, 0x80\n"
    "\tblr\n"
    "\t.size reflectFloat,.-reflectFloat\n");

// 0x8016C76C
asm("\t.globl reflectIndexed\n"
    "\t.type reflectIndexed,@function\n"
    "reflectIndexed:\n"
    "\tstwu r1, -0x80(r1)\n"
    "\tstfd f14, 0x8(r1)\n"
    "\tstfd f15, 0x10(r1)\n"
    "\tstfd f16, 0x18(r1)\n"
    "\tstfd f17, 0x20(r1)\n"
    "\tstfd f18, 0x28(r1)\n"
    "\tstfd f19, 0x30(r1)\n"
    "\tstfd f19, 0x38(r1)\n"
    "\tstfd f20, 0x40(r1)\n"
    "\tstfd f21, 0x48(r1)\n"
    "\tstfd f22, 0x50(r1)\n"
    "\tstfd f23, 0x58(r1)\n"
    "\tstfd f24, 0x60(r1)\n"
    "\tstw r14, 0x68(r1)\n"
    "\tstw r15, 0x6c(r1)\n"
    "\tstw r16, 0x70(r1)\n"
    "\tstw r17, 0x74(r1)\n"
    "\tmtctr r8\n"
    "\tsubi r4, r4, 0xa\n"
    "\tsubi r7, r7, 0x8\n"
    "\tpsq_l f11, 0x0(r3), 0, qr0\n"
    "\tpsq_l f12, 0x8(r3), 1, qr0\n"
    "\tps_merge11 f6, f12, f12\n"
    "\tps_add f6, f6, f6\n"
    "\tps_merge00 f12, f12, f12\n"
    "\tpsq_l f19, 0x0(r9), 0, qr0\n"
    "\tpsq_l f22, 0x8(r9), 0, qr0\n"
    "\tpsq_l f20, 0x10(r9), 0, qr0\n"
    "\tpsq_l f23, 0x18(r9), 0, qr0\n"
    "\tpsq_l f21, 0x20(r9), 0, qr0\n"
    "\tpsq_l f24, 0x28(r9), 0, qr0\n"
    "\tli r8, 0x20\n"
    "\tadd r3, r5, r10\n"
    "\tadd r3, r3, r10\n"
    "\taddi r8, r6, 0x2\n"
    "\tmulli r10, r10, 0x3\n"
    "\tlhzu r15, 0xa(r4)\n"
    "\tlhz r14, 0x2(r4)\n"
    "\tmullw r15, r15, r10\n"
    "\tlhzu r17, 0xa(r4)\n"
    "\tmulli r14, r14, 0x3\n"
    "\tlhz r16, 0x2(r4)\n"
    "\tmullw r17, r17, r10\n"
    "\tmulli r16, r16, 0x3\n"
    "\tpsq_lx f0, r5, r15, 0, qr6\n"
    "\tpsq_lx f1, r3, r15, 1, qr6\n"
    "\tpsq_lx f17, r3, r17, 1, qr6\n"
    "\tpsq_lx f2, r5, r17, 0, qr6\n"
    "\tps_merge00 f1, f1, f17\n"
    "\tpsq_lx f3, r6, r14, 0, qr7\n"
    "\tpsq_lx f4, r8, r14, 1, qr7\n"
    "\tpsq_lx f18, r8, r16, 1, qr7\n"
    "\tpsq_lx f5, r6, r16, 0, qr7\n"
    "\tps_merge00 f4, f4, f18\n"
    "\tb .L_8016C850\n"
    ".L_8016C848:\n"
    "\tpsq_stu f8, 0x8(r7), 0, qr0\n"
    "\tpsq_stu f9, 0x8(r7), 0, qr0\n"
    ".L_8016C850:\n"
    "\tlhzu r15, 0xa(r4)\n"
    "\tps_sub f0, f0, f11\n"
    "\tlhz r14, 0x2(r4)\n"
    "\tps_sub f2, f2, f11\n"
    "\tlhzu r17, 0xa(r4)\n"
    "\tps_sub f1, f1, f12\n"
    "\tlhz r16, 0x2(r4)\n"
    "\tmullw r15, r15, r10\n"
    "\tdcbt r8, r4\n"
    "\tps_mul f13, f0, f3\n"
    "\tps_mul f15, f2, f5\n"
    "\tps_mul f14, f1, f4\n"
    "\tmulli r14, r14, 0x3\n"
    "\tps_sum0 f13, f13, f13, f13\n"
    "\tps_sum1 f13, f15, f13, f15\n"
    "\tps_add f14, f14, f13\n"
    "\tmullw r17, r17, r10\n"
    "\tps_muls0 f13, f6, f14\n"
    "\tps_muls1 f15, f6, f14\n"
    "\tps_mul f14, f6, f14\n"
    "\tmulli r16, r16, 0x3\n"
    "\tps_nmsub f3, f3, f13, f0\n"
    "\tps_nmsub f5, f5, f15, f2\n"
    "\tps_nmsub f4, f4, f14, f1\n"
    "\tps_muls0 f8, f19, f3\n"
    "\tps_muls0 f17, f22, f3\n"
    "\tps_muls0 f9, f19, f5\n"
    "\tps_muls0 f18, f22, f5\n"
    "\tps_madds1 f8, f20, f3, f8\n"
    "\tps_madds1 f17, f23, f3, f17\n"
    "\tps_madds1 f9, f20, f5, f9\n"
    "\tps_madds1 f18, f23, f5, f18\n"
    "\tps_madds0 f8, f21, f4, f8\n"
    "\tps_madds0 f17, f24, f4, f17\n"
    "\tps_madds1 f9, f21, f4, f9\n"
    "\tps_madds1 f18, f24, f4, f18\n"
    "\tps_merge00 f10, f17, f18\n"
    "\tps_mul f13, f8, f8\n"
    "\tps_mul f15, f9, f9\n"
    "\tps_mul f14, f10, f10\n"
    "\tps_sum0 f13, f13, f13, f13\n"
    "\tps_sum1 f13, f15, f13, f15\n"
    "\tpsq_lx f0, r5, r15, 0, qr6\n"
    "\tpsq_lx f1, r3, r15, 1, qr6\n"
    "\tps_add f13, f13, f14\n"
    "\tpsq_lx f17, r3, r17, 1, qr6\n"
    "\tpsq_lx f2, r5, r17, 0, qr6\n"
    "\tpsq_lx f3, r6, r14, 0, qr7\n"
    "\tps_rsqrte f13, f13\n"
    "\tpsq_lx f4, r8, r14, 1, qr7\n"
    "\tps_merge00 f1, f1, f17\n"
    "\tpsq_lx f18, r8, r16, 1, qr7\n"
    "\tpsq_lx f5, r6, r16, 0, qr7\n"
    "\tps_muls0 f8, f8, f13\n"
    "\tps_muls1 f9, f9, f13\n"
    "\tps_merge00 f4, f4, f18\n"
    "\t.long 0x4220FF18\n"  // bdnz+ .L_8016C848 (SN's assembler would leave a relocation on it)
    "\tpsq_stu f8, 0x8(r7), 0, qr0\n"
    "\tpsq_stu f9, 0x8(r7), 0, qr0\n"
    "\tlfd f14, 0x8(r1)\n"
    "\tlfd f15, 0x10(r1)\n"
    "\tlfd f16, 0x18(r1)\n"
    "\tlfd f17, 0x20(r1)\n"
    "\tlfd f18, 0x28(r1)\n"
    "\tlfd f19, 0x30(r1)\n"
    "\tlfd f19, 0x38(r1)\n"
    "\tlfd f20, 0x40(r1)\n"
    "\tlfd f21, 0x48(r1)\n"
    "\tlfd f22, 0x50(r1)\n"
    "\tlfd f23, 0x58(r1)\n"
    "\tlfd f24, 0x60(r1)\n"
    "\tlwz r14, 0x68(r1)\n"
    "\tlwz r15, 0x6c(r1)\n"
    "\tlwz r16, 0x70(r1)\n"
    "\tlwz r17, 0x74(r1)\n"
    "\taddi r1, r1, 0x80\n"
    "\tblr\n"
    "\t.size reflectIndexed,.-reflectIndexed\n");

// a self-relative pointer, 1 for none
static inline const char* relPtr(const int* offset)
{
    return (const char*)offset + *offset;
}

static inline const char* relPtrOrNull(const int* offset)
{
    return *offset == 1 ? 0 : relPtr(offset);
}

// A self-relative array: its number of elements and where they are (a skeleton's joints, 0x28
// bytes each; a mesh's parts)
struct Skeleton {
    const char* elements() const { return (const char*)&mElements + mElements; }  // the elements
    const char* elementsOrNull() const { return relPtrOrNull(&mElements); }  // or null for none

    /* 0x00 */ int mCount;  // number
    /* 0x04 */ int mElements;  // self-relative
};

// A joint's record (its two tables must be 4- and 16-byte aligned)
struct JointRecord {
    /* 0x00 */ char unk0[0xC];
    /* 0x0C */ Skeleton unkC;
    /* 0x14 */ Skeleton unk14;
    /* 0x1C */ char unk1C[0xC];
};

// 0x8016C984
int checkAlignment(const Skeleton* skeleton)
{
    // NON-MATCHING: 16 of 50 instructions differ (ours has 1 more), starting before the call to
    // isAligned.
    int count = skeleton->mCount;
    for (int i = 0; i < count; i++) {
        if (!isAligned((unsigned long)((const JointRecord*)skeleton->elements())[i].unkC.elements(), 4)) {
            return 0;
        }
        if (!isAligned((unsigned long)((const JointRecord*)skeleton->elements())[i].unk14.elementsOrNull(), 0x10)) {
            return 0;
        }
    }
    return 1;
}

// The rest values of the channels: rotation (0, 0, 0, 1), scale 1, translation 0
signed char g_restValues[0x8C] = {0, 0, 0, 1, 1, 1, 1};

// the precision of each channel's keys
static const float g_channelScales[12] = {
    1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 32000.0f, 1.0f / 256.0f, 1.0f / 256.0f,
    1.0f / 256.0f,   1.0f / 1024.0f,  1.0f / 1024.0f,  1.0f / 1024.0f,  1.0f / 1024.0f, 1.0f / 1024.0f,
};

// An animation's curve for a joint
struct JointCurve {
    /* 0x00 */ int mJointName;  // self-relative
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short mChannels;  // first channel << 12 | counts of three kinds << 8, << 4
};

// An animation
struct AnimationData {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ Skeleton mCurves;  // self-relative offsets
};

// A joint's rest values
struct AttachPoint {
    /* 0x00 */ int mName;  // self-relative
    /* 0x04 */ float unk4[12];
};

// 0x8016CA48
void samplePointTracks(const AttachPoint* rest, const AnimationData* anim, float time, float* out, unsigned int firstTrack,
                 unsigned int lastTrack)
{
    // NON-MATCHING: 32 of 113 instructions differ (ours has 1 fewer), starting before the call to
    // memmove.
    if (rest) {
        float values[12];
        std::copy(rest->unk4 + firstTrack, rest->unk4 + lastTrack, values + firstTrack);
        int count = anim->mCurves.mCount;
        const char* name = (const char*)rest + rest->mName;
        for (int i = 0; i < count; i++) {
            const JointCurve* curve = (const JointCurve*)relPtrOrNull(&((const int*)anim->mCurves.elements())[i]);
            if (!strcmp((const char*)curve + curve->mJointName, name)) {
                unsigned int first = curve->mChannels >> 12;
                if (((curve->mChannels >> 8) & 0xF) + (first + ((curve->mChannels >> 4) & 0xF)) > firstTrack && first < lastTrack) {
                    unsigned short hint = 0;
                    sampleCurve(time * 60.0f, g_channelScales[first], (const ChannelCurve*)curve, &hint, &values[first]);
                }
            }
        }
        std::copy(values + firstTrack, values + lastTrack, out);
    } else {
        const signed char* restValue = g_restValues + firstTrack;
        for (unsigned int count = lastTrack - firstTrack; count > 0; count--) {
            *out++ = *restValue++;
        }
    }
}

struct SkeletonJoint {
    /* 0x00 */ char unk0[0xB];
    /* 0x0B */ unsigned char mCompensatesScale;  // compensates the parent's scale
    /* 0x0C */ char unkC[0x4];
    /* 0x10 */ Quat mOrientation;  // joint orientation
    /* 0x20 */ Quat mRotationAxis;
};

// the channels
struct Pose {
    /* 0x00 */ Quat unk0;
    /* 0x10 */ Vec mScale;
    /* 0x1C */ float unk1C;
    /* 0x20 */ Vec mTranslation;
};

// 0x8016CC7C
void computeJointMatrix(const SkeletonJoint* joint, const Pose* pose, const Vec& parentScale, Mat& matrix)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 25 of 53 instructions differ
    // (ours has 1 fewer), starting before the call to __ml.
    Quat rot = joint->mRotationAxis * pose->unk0 * joint->mOrientation;
    rot.toTransform(pose->mTranslation, matrix);
    if (joint->mCompensatesScale) {
        Vec one(1.0f, 1.0f, 1.0f);
        scaleBasisColumns(matrix, Vec(one.mX / parentScale.mX, one.mY / parentScale.mY, one.mZ / parentScale.mZ));
    }
    scaleRows(matrix, pose->mScale);
}

// A skeleton's joint by name
// 0x8016CD50
// A skeleton's joint by name
const int* findSkeletonJoint(const Skeleton* joints, const char* name)
{
    for (const int* joint = (const int*)joints->elements(); joint != (const int*)joints->elements() + joints->mCount * 0x28; joint += 0x28) {
        if (!strcmp((const char*)joint + *joint, name)) {
            return joint;
        }
    }
    return 0;
}

// 0x8016CDE4
// A mesh's part by name
const int* findMeshPart(const char* mesh, const char* name)
{
    for (const int* part = (const int*)((const Skeleton*)(mesh + 0x10))->elements();
         part != (const int*)((const Skeleton*)(mesh + 0x10))->elements() +
                  ((const Skeleton*)(mesh + 0x10))->mCount * 0xD;
         part += 0xD) {
        if (!strcmp((const char*)part + *part, name)) {
            return part;
        }
    }
    return 0;
}

// 0x8016CE80
signed char* getRestValues()
{
    return g_restValues;
}

// 0x8016CE8C
int isAligned(unsigned long address, int align)
{
    return (address & (align - 1)) == 0;
}

#include "elem/unk_static48.h"
