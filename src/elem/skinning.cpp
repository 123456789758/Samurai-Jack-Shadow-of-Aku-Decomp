#line 2 "c:/ad/jack/src/elem/skinning.cpp"
// The file name is made up (the original's isn't known).
// Skinning through the locked cache: the matrix palette is applied to a skin's vertex groups
// (one, two or three matrices per vertex) by paired-single routines, with the next group's input
// loaded into one half of the locked cache while the other half is transformed and written back;
// the GQR setters; and the reset of the GX state cache. The names are made up.
#include <new>
#include "sn/asm_regs.h"

extern "C" {
unsigned long PPCMfhid2();
void DCInvalidateRange(void* p, unsigned long n);
void DCZeroRange(void* p, unsigned long n);
void DCStoreRange(void* p, unsigned long n);
void LCEnable();
void LCLoadData(void* dst, void* src, unsigned long n);
void LCStoreData(void* dst, void* src, unsigned long n);
void LCLoadBlocks(void* dst, void* src, unsigned long n);
void LCStoreBlocks(void* dst, void* src, unsigned long n);
unsigned long LCQueueWait(unsigned long n);

// the paired-single transforms (hand-written assembly at the end of the file)
void skinTwoMatrices(void* matrix, void* matrix2, void* weights, void* src, void* dst, int count);
void skinTwoMatricesLerp(void* matrix, void* matrix2, void* weights, void* src, void* dst, int count, const float* k);
void skinOneMatrix(void* matrix, void* src, void* dst, int count);
void skinOneMatrixLerp(void* matrix, void* src, void* dst, int count, const float* k);
void skinIndexed(void* palette, int count, void* src, void* indices, void* weights, void* weights2);
void skinIndexedLerp(void* palette, int count, void* src, void* indices, void* weights, void* weights2, const float* k);
}

// The GX state cache (elem/immediate.cpp and others)
struct GXTevStageState {
    /* 0x00 */ unsigned long mColorOp;
    /* 0x04 */ char unk4[0x10];
    /* 0x14 */ unsigned long mColorInput0;
    /* 0x18 */ char unk18[0xC];
    /* 0x24 */ unsigned long mAlphaOp;
    /* 0x28 */ char unk28[0x10];
    /* 0x38 */ unsigned long mAlphaInput0;
    /* 0x3C */ char unk3C[0xC];
    /* 0x48 */ unsigned long mOrder;
    /* 0x4C */ char unk4C[0x8];
};
struct GXTexGenState {
    /* 0x00 */ unsigned long mFunction;
    /* 0x04 */ char unk4[0x10];
};
struct GXTevColorState {
    /* 0x00 */ unsigned short mColor0;
    /* 0x02 */ char unk2[0x6];
};
struct GXChannelState {
    /* 0x00 */ char unk0[0x4];
    /* 0x04 */ unsigned char mAmbientStale;
    /* 0x05 */ unsigned char mMaterialStale;
    /* 0x06 */ char unk6[0x4];
    /* 0x0A */ unsigned char mEnabled;
    /* 0x0B */ char unkB[0x15];
};
struct LoadedMatrix {
    /* 0x00 */ unsigned long unk0;
    /* 0x04 */ char unk4[0xC];
};
struct VertexFormatCache {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ unsigned char unk8;
    /* 0x09 */ char unk9[0x3];
};

extern unsigned long g_vertexDesc;
extern unsigned long g_blendType;
extern unsigned char g_tevStageCount;
extern unsigned long g_currentMatrix;
extern unsigned long g_clipMode;
extern unsigned long g_cullMode;
extern unsigned char g_zCompLoc;
extern unsigned char g_zCompare;
extern unsigned char g_texGenCount;
extern unsigned char g_channelCount;
extern GXTevStageState g_tevStageStates[16];
extern GXTexGenState g_texGenStates[8];
extern GXTevColorState g_tevColorStates[4];
extern GXChannelState g_channelStates[9];
extern unsigned long g_loadedLights[256][16];
extern LoadedMatrix g_loadedPosMatrices[30];
extern LoadedMatrix g_loadedNrmMatrices[30];
extern VertexFormatCache g_vertexFormatStates[8][26];

// 0x8016AD5C
void resetGXCache()
{
    // NON-MATCHING: 16 of 105 instructions differ (ours has 1 fewer).
    int i;
    int word;
    g_vertexDesc = 0;
    g_currentMatrix = 0xFFFFFFFF;
    g_clipMode = 0xFFFFFFFF;
    g_cullMode = 0xFFFFFFFF;
    g_blendType = 0xFFFFFFFF;
    g_zCompLoc = 0xFF;
    g_zCompare = 0xFF;
    g_tevStageCount = 0xFF;
    for (i = 0; i < 16; i++) {
        g_tevStageStates[i].mColorOp = 0xFFFFFFFF;
        g_tevStageStates[i].mColorInput0 = 0xFFFFFFFF;
        g_tevStageStates[i].mAlphaOp = 0xFFFFFFFF;
        g_tevStageStates[i].mAlphaInput0 = 0xFFFFFFFF;
        g_tevStageStates[i].mOrder = 0xFFFFFFFF;
    }
    g_texGenCount = 0xFF;
    for (i = 0; i < 8; i++) {
        g_texGenStates[i].mFunction = 0xFFFFFFFF;
    }
    for (i = 0; i < 4; i++) {
        g_tevColorStates[i].mColor0 = 0xFFFF;
    }
    g_channelCount = 0xFF;
    for (i = 0; i < 9; i++) {
        GXChannelState* channel = &g_channelStates[i];
        channel->mAmbientStale = 1;
        channel->mMaterialStale = 1;
        channel->mEnabled = 0xFF;
    }
    for (i = 0; i < 256; i++) {
        unsigned long* light = g_loadedLights[i];
        for (word = 0; word < 16; word++) {
            light[word] = 0xFFFFFFFF;
        }
    }
    for (i = 0; i < 30; i++) {
        g_loadedPosMatrices[i].unk0 = 0xFFFFFFFF;
    }
    for (i = 0; i < 30; i++) {
        g_loadedNrmMatrices[i].unk0 = 0xFFFFFFFF;
    }
    for (i = 0; i < 8; i++) {
        VertexFormatCache* format = g_vertexFormatStates[i];
        for (word = 0; word < 26; word++) {
            format[word].unk8 = 0xFF;
        }
    }
}

// The GQR setters: the load and store halves, each (scale, type), packed as the register wants.
// The asm returns by itself; the compiler's own blr after it has a symbol of its own.
// 0x8016AF00 (the compiler's blr after the asm: 0x8016AF20)
void setGQR0(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR0, %0\n\tblr\n\t.globl fn_8016AF20\n\t.type fn_8016AF20, @function\n\t.size fn_8016AF20, 4\nfn_8016AF20:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AF24 (the compiler's blr after the asm: 0x8016AF44)
void setGQR1(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR1, %0\n\tblr\n\t.globl fn_8016AF44\n\t.type fn_8016AF44, @function\n\t.size fn_8016AF44, 4\nfn_8016AF44:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AF48 (the compiler's blr after the asm: 0x8016AF68)
void setGQR2(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR2, %0\n\tblr\n\t.globl fn_8016AF68\n\t.type fn_8016AF68, @function\n\t.size fn_8016AF68, 4\nfn_8016AF68:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AF6C (the compiler's blr after the asm: 0x8016AF8C)
void setGQR3(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR3, %0\n\tblr\n\t.globl fn_8016AF8C\n\t.type fn_8016AF8C, @function\n\t.size fn_8016AF8C, 4\nfn_8016AF8C:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AF90 (the compiler's blr after the asm: 0x8016AFB0)
void setGQR4(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR4, %0\n\tblr\n\t.globl fn_8016AFB0\n\t.type fn_8016AFB0, @function\n\t.size fn_8016AFB0, 4\nfn_8016AFB0:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AFB4 (the compiler's blr after the asm: 0x8016AFD4)
void setGQR5(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR5, %0\n\tblr\n\t.globl fn_8016AFD4\n\t.type fn_8016AFD4, @function\n\t.size fn_8016AFD4, 4\nfn_8016AFD4:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AFD8 (the compiler's blr after the asm: 0x8016AFF8)
void setGQR6(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR6, %0\n\tblr\n\t.globl fn_8016AFF8\n\t.type fn_8016AFF8, @function\n\t.size fn_8016AFF8, 4\nfn_8016AFF8:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

// 0x8016AFFC (the compiler's blr after the asm: 0x8016B01C)
void setGQR7(int loadScale, int loadType, int storeScale, int storeType)
{
    asm volatile("mtspr GQR7, %0\n\tblr\n\t.globl fn_8016B01C\n\t.type fn_8016B01C, @function\n\t.size fn_8016B01C, 4\nfn_8016B01C:" : : "r"((loadScale * 0x100 + loadType) << 16 | storeScale * 0x100 + storeType));
}

struct Mtx34 {
    /* 0x00 */ float m[3][4];
};

// A group of vertices on one matrix
struct SkinJob1 {
    /* 0x00 */ Mtx34 mTransform;
    /* 0x30 */ void* mIn;  // positions and normals in
    /* 0x34 */ void* mOut;
    /* 0x38 */ unsigned short mMatrix;
    /* 0x3A */ unsigned short mVertexCount;  // number of vertices
    /* 0x3C */ unsigned char mBufferOffset;  // offset in the buffer
};

// on two matrices with weights
struct SkinJob2 {
    /* 0x00 */ Mtx34 mTransform1;
    /* 0x30 */ Mtx34 mTransform2;
    /* 0x60 */ void* mIn;
    /* 0x64 */ void* mWeights;
    /* 0x68 */ void* mOut;
    /* 0x6C */ unsigned short mMatrixIndex1;
    /* 0x6E */ unsigned short mMatrixIndex2;
    /* 0x70 */ unsigned short mVertexCount;
    /* 0x72 */ unsigned char mCacheOffset;
};

// on several matrices, summed into the output by index
struct SkinJobSummed {
    /* 0x00 */ Mtx34 mTransform;
    /* 0x30 */ void* mSource;
    /* 0x34 */ void* mSource2;
    /* 0x38 */ void* mDest;
    /* 0x3C */ void* mSource3;
    /* 0x40 */ unsigned short mMatrixIndex;
    /* 0x42 */ unsigned short mVertexCount;
};

struct SkinState {
    /* 0x00 */ unsigned short mSingleMatrixCount;  // number of single-matrix groups
    /* 0x02 */ unsigned short mGroup2Count;
    /* 0x04 */ unsigned short mSummedCount;
    /* 0x06 */ unsigned char mFixedPointScale;  // the fixed-point scale of the positions
    /* 0x08 */ SkinJob1* mGroup1Jobs;
    /* 0x0C */ SkinJob2* mGroup2Jobs;
    /* 0x10 */ SkinJobSummed* mSummedJobs;
    /* 0x14 */ void* mSummedOutput;
    /* 0x18 */ unsigned long mSummedSize;
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ float mBlendPrevious;  // blends with the previous positions when positive
};

extern char* g_lockedBuffers[4];  // locked cache buffers
extern char* g_transformBuffers[2][3];

void zeroBlocks(void* dst, unsigned long size);

// Transforms a group in the locked cache buffer b and stores it back to dst
static inline void skinGroup1(SkinJob1* job, unsigned char buffer, void* dst, unsigned long size)
{
    skinOneMatrix(job, g_lockedBuffers[buffer] + job->mBufferOffset, g_lockedBuffers[buffer] + job->mBufferOffset, job->mVertexCount);
    LCStoreData(dst, g_lockedBuffers[buffer], size);
}

static inline void skinGroup1Lerp(SkinJob1* job, unsigned char buffer, void* dst, unsigned long size,
                                       const float* blend)
{
    skinOneMatrixLerp(job, g_lockedBuffers[buffer] + job->mBufferOffset, g_lockedBuffers[buffer] + job->mBufferOffset, job->mVertexCount, blend);
    LCStoreData(dst, g_lockedBuffers[buffer], size);
}

static inline void skinGroup2(SkinJob2* job, unsigned char buffer, void* dst, unsigned long size)
{
    skinTwoMatrices(job, &job->mTransform2, g_lockedBuffers[buffer + 1], g_lockedBuffers[buffer] + job->mCacheOffset, g_lockedBuffers[buffer] + job->mCacheOffset,
                job->mVertexCount);
    LCStoreBlocks(dst, g_lockedBuffers[buffer], size);
}

static inline void skinGroup2Lerp(SkinJob2* job, unsigned char buffer, void* dst, unsigned long size,
                                       const float* blend)
{
    skinTwoMatricesLerp(job, &job->mTransform2, g_lockedBuffers[buffer + 1], g_lockedBuffers[buffer] + job->mCacheOffset, g_lockedBuffers[buffer] + job->mCacheOffset,
                job->mVertexCount, blend);
    LCStoreBlocks(dst, g_lockedBuffers[buffer], size);
}

// Loads a group's positions, weights and indices into the locked cache buffers b
static inline void loadGroup(int buffer, void* positions, void* weights, void* indices, unsigned long count)
{
    LCLoadBlocks(g_transformBuffers[buffer][0], positions, (count * 0xC + 0x1F) >> 5);
    LCLoadBlocks(g_transformBuffers[buffer][1], weights, (count + 0xF) >> 4);
    LCLoadBlocks(g_transformBuffers[buffer][2], indices, (count + 0x1F) >> 5);
}

// 0x8016B020
void skinVertices(void* palette, void* skin)
{
    // NON-MATCHING: 193 of 616 instructions differ, starting before the call to setGQR7.
    Mtx34* matrices = (Mtx34*)palette;
    SkinState* state = (SkinState*)skin;
    int blend = 0;
    if (state->mBlendPrevious > 0.0f) {
        blend = 1;
    }
    unsigned short sizes[4];
    setGQR7(state->mFixedPointScale, 7, state->mFixedPointScale, 7);
    if (state->mSingleMatrixCount) {
        unsigned int i = 0;
        SkinJob1* job = state->mGroup1Jobs;
        unsigned long size = job->mBufferOffset + job->mVertexCount * 0xC;
        LCLoadData(g_lockedBuffers[0], job->mIn, size);
        sizes[0] = size;
        for (; i < (unsigned int)(state->mSingleMatrixCount - 1); i++) {
            SkinJob1* next = state->mGroup1Jobs + i + 1;
            size = next->mBufferOffset + next->mVertexCount * 0xC;
            int buffer = ((i + 1) & 1) * 2;
            LCLoadData(g_lockedBuffers[buffer], next->mIn, size);
            sizes[(i + 1) & 1] = size;
            job = &state->mGroup1Jobs[i];
            job->mTransform = matrices[job->mMatrix];
            LCQueueWait(1);
            if (blend) {
                skinGroup1Lerp(job, (i & 1) * 2, job->mOut, sizes[i & 1], &state->mBlendPrevious);
            } else {
                skinGroup1(job, (i & 1) * 2, job->mOut, sizes[i & 1]);
            }
        }
        job = &state->mGroup1Jobs[i];
        job->mTransform = matrices[job->mMatrix];
        if (blend) {
            skinGroup1Lerp(job, (i & 1) * 2, job->mOut, sizes[i & 1], &state->mBlendPrevious);
        } else {
            skinGroup1(job, (i & 1) * 2, job->mOut, sizes[i & 1]);
        }
    }
    if (state->mGroup2Count) {
        unsigned int i = 0;
        SkinJob2* job = state->mGroup2Jobs;
        unsigned long size = (job->mCacheOffset + job->mVertexCount * 0xC + 0x1FU) >> 5;
        LCLoadBlocks(g_lockedBuffers[0], job->mIn, size);
        sizes[0] = size;
        LCLoadBlocks(g_lockedBuffers[1], state->mGroup2Jobs->mWeights, (state->mGroup2Jobs->mVertexCount * 2 + 0x1FU) >> 5);
        for (; (unsigned int)(state->mGroup2Count - 1) > i; i++) {
            int buffer = ((i + 1) & 1) * 2;
            job = &state->mGroup2Jobs[i];
            SkinJob2* next = job + 1;
            size = (next->mCacheOffset + next->mVertexCount * 0xC + 0x1FU) >> 5;
            LCLoadBlocks(g_lockedBuffers[buffer], next->mIn, size);
            sizes[(i + 1) & 1] = size;
            next = state->mGroup2Jobs + i + 1;
            LCLoadBlocks(g_lockedBuffers[buffer + 1], next->mWeights, (next->mVertexCount * 2 + 0x1FU) >> 5);
            job->mTransform1 = matrices[job->mMatrixIndex1];
            job->mTransform2 = matrices[job->mMatrixIndex2];
            LCQueueWait(2);
            if (blend) {
                skinGroup2Lerp(job, (i & 1) * 2, job->mOut, sizes[i & 1], &state->mBlendPrevious);
            } else {
                skinGroup2(job, (i & 1) * 2, job->mOut, sizes[i & 1]);
            }
        }
        job = &state->mGroup2Jobs[i];
        job->mTransform1 = matrices[job->mMatrixIndex1];
        job->mTransform2 = matrices[job->mMatrixIndex2];
        LCQueueWait(0);
        if (blend) {
            skinGroup2Lerp(job, (i & 1) * 2, job->mOut, sizes[i & 1], &state->mBlendPrevious);
        } else {
            skinGroup2(job, (i & 1) * 2, job->mOut, sizes[i & 1]);
        }
    }
    if (state->mSummedCount) {
        if (state->mSummedSize) {
            zeroBlocks(state->mSummedOutput, state->mSummedSize + 0x1F);
        }
        unsigned int i = 0;
        SkinJobSummed* job = state->mSummedJobs;
        unsigned long size = job->mVertexCount;
        loadGroup(0, job->mSource, job->mSource2, job->mSource3, size);
        LCQueueWait(0);
        for (; (unsigned int)(state->mSummedCount - 1) > i; i++) {
            int buffer = (i + 1) & 1;
            SkinJobSummed* next = (state->mSummedJobs + i + 1);
            size = next->mVertexCount;
            loadGroup(buffer, next->mSource, next->mSource2, next->mSource3, size);
            job = &state->mSummedJobs[i];
            job->mTransform = matrices[job->mMatrixIndex];
            LCQueueWait(1);
            if (blend) {
                skinIndexedLerp(job, job->mVertexCount, g_transformBuffers[i & 1][0], job->mDest, g_transformBuffers[i & 1][1],
                            g_transformBuffers[i & 1][2], &state->mBlendPrevious);
            } else {
                skinIndexed(job, job->mVertexCount, g_transformBuffers[i & 1][0], job->mDest, g_transformBuffers[i & 1][1],
                            g_transformBuffers[i & 1][2]);
            }
        }
        job = &state->mSummedJobs[i];
        job->mTransform = matrices[job->mMatrixIndex];
        if (blend) {
            skinIndexedLerp(job, job->mVertexCount, g_transformBuffers[i & 1][0], job->mDest, g_transformBuffers[i & 1][1],
                        g_transformBuffers[i & 1][2], &state->mBlendPrevious);
        } else {
            skinIndexed(job, job->mVertexCount, g_transformBuffers[i & 1][0], job->mDest, g_transformBuffers[i & 1][1],
                        g_transformBuffers[i & 1][2]);
        }
        DCStoreRange(state->mSummedOutput, state->mSummedSize + 0x1F);
    }
}

// 0x8016B9C0
// Locks the cache and splits it into the transform buffers
void initLockedCache()
{
    if (!(PPCMfhid2() & 0x10000000)) {
        DCInvalidateRange((void*)0xE0000000, 0x4000);
        LCEnable();
    }
    char* buffer = (char*)0xE0000000;
    unsigned int i;
    for (i = 0; i < 4; i++) {
        g_lockedBuffers[i] = buffer;
        buffer += 0x1000;
    }
    buffer = (char*)0xE0000000;
    for (i = 0; i < 2; i++) {
        g_transformBuffers[i][0] = buffer;
        buffer += 0x1000;
        g_transformBuffers[i][1] = buffer;
        buffer += 0x800;
        g_transformBuffers[i][2] = buffer;
        buffer += 0x800;
    }
    setGQR6(8, 4, 8, 4);
}

// 0x8016BA64 (the compiler's blr after the asm: 0x8016BA80)
// Clears size bytes (whole cache blocks); like the GQR setters, the asm returns by itself (its loop branch
// is encoded: SN's assembler would leave a relocation on `bdnz+ .L_8016BA70`)
void zeroBlocks(void* dst, unsigned long size)
{
    asm volatile("li r0, 0\n\tsrwi %1, %1, 5\n\tmtctr %1\n.L_8016BA70:\tdcbz r0, %0\n\taddi %0, %0, 0x20\n\t.long 0x4220FFF8\n\tblr\n"
                 "\t.globl fn_8016BA80\n\t.type fn_8016BA80, @function\n\t.size fn_8016BA80, 4\nfn_8016BA80:"
                 :
                 : "b"(dst), "r"(size)
                 : "r0", "ctr");
}

// 0x8016BA84
// Writes zeros to main memory from the locked cache
void zeroWithLockedCache(void* dst, unsigned long size)
{
    unsigned long blocks = (size + 0x1F) >> 5;
    DCZeroRange(g_lockedBuffers[0], 0x1000);
    while (blocks != 0) {
        if (blocks < 0x80) {
            LCStoreBlocks(dst, g_lockedBuffers[0], blocks);
            return;
        }
        LCStoreBlocks(dst, g_lockedBuffers[0], 0);
        dst = (char*)dst + 0x1000;
        blocks -= 0x80;
    }
}

// The transforms, hand-written (no compiler idiom in the bytes): positions and normals by one
// matrix, blended between two matrices by weight, or summed into the output by index; the second
// version of each also lerps with the previous result by k.
// 0x8016BB08
asm("	.globl skinTwoMatrices\n"
    "	.type skinTwoMatrices,@function\n"
    "skinTwoMatrices:\n"
    "	stwu r1, -0xa0(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	stfd f20, 0x38(r1)\n"
    "	stfd f21, 0x40(r1)\n"
    "	stfd f22, 0x48(r1)\n"
    "	stfd f23, 0x50(r1)\n"
    "	stfd f24, 0x58(r1)\n"
    "	stfd f25, 0x60(r1)\n"
    "	stfd f26, 0x68(r1)\n"
    "	stfd f27, 0x70(r1)\n"
    "	stw r25, 0x78(r1)\n"
    "	subi r25, r8, 0x1\n"
    "	mtctr r25\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r6, r6, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	subi r7, r7, 0x2\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	subi r5, r5, 0x2\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	psq_lu f27, 0x2(r5), 0, qr6\n"
    "	ps_madds0 f15, f0, f8, f6\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	ps_madds0 f16, f1, f8, f7\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	ps_muls1 f17, f0, f9\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_muls1 f18, f1, f9\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	ps_madds1 f15, f2, f8, f15\n"
    "	psq_l f19, 0x0(r4), 0, qr0\n"
    "	ps_madds1 f16, f3, f8, f16\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    "	ps_madds0 f17, f2, f10, f17\n"
    "	psq_l f20, 0x8(r4), 1, qr0\n"
    "	ps_madds0 f18, f3, f10, f18\n"
    "	psq_l f21, 0xc(r4), 0, qr0\n"
    "	ps_madds0 f15, f4, f9, f15\n"
    "	psq_l f22, 0x14(r4), 1, qr0\n"
    "	ps_madds0 f16, f5, f9, f16\n"
    "	psq_l f23, 0x18(r4), 0, qr0\n"
    "	ps_madds1 f17, f4, f10, f17\n"
    "	psq_l f24, 0x20(r4), 1, qr0\n"
    "	ps_madds1 f18, f5, f10, f18\n"
    "	psq_l f25, 0x24(r4), 0, qr0\n"
    "	ps_muls0 f15, f15, f27\n"
    "	psq_l f26, 0x2c(r4), 1, qr0\n"
    "	ps_muls0 f16, f16, f27\n"
    "	ps_muls0 f17, f17, f27\n"
    "	ps_muls0 f18, f18, f27\n"
    "	ps_madds0 f11, f19, f8, f25\n"
    "	ps_madds0 f12, f20, f8, f26\n"
    "	ps_muls1 f13, f19, f9\n"
    "	ps_muls1 f14, f20, f9\n"
    "	ps_madds1 f11, f21, f8, f11\n"
    "	ps_madds1 f12, f22, f8, f12\n"
    "	ps_madds0 f13, f21, f10, f13\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	ps_madds0 f14, f22, f10, f14\n"
    "	ps_madds0 f11, f23, f9, f11\n"
    "	ps_madds0 f12, f24, f9, f12\n"
    "	ps_madds1 f13, f23, f10, f13\n"
    "	ps_madds1 f14, f24, f10, f14\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f11, f11, f27, f15\n"
    "	ps_madds1 f12, f12, f27, f16\n"
    "	ps_madds1 f13, f13, f27, f17\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f14, f14, f27, f18\n"
    ".L_8016BC38:\n"
    "	ps_madds0 f15, f0, f8, f6\n"
    "	psq_stu f11, 0x2(r7), 0, qr7\n"
    "	ps_madds0 f16, f1, f8, f7\n"
    "	psq_stu f12, 0x4(r7), 1, qr7\n"
    "	ps_muls1 f17, f0, f9\n"
    "	psq_stu f13, 0x2(r7), 0, qr7\n"
    "	ps_muls1 f18, f1, f9\n"
    "	psq_stu f14, 0x4(r7), 1, qr7\n"
    "	ps_madds1 f15, f2, f8, f15\n"
    "	ps_madds1 f16, f3, f8, f16\n"
    "	ps_madds0 f17, f2, f10, f17\n"
    "	ps_madds0 f18, f3, f10, f18\n"
    "	ps_madds0 f15, f4, f9, f15\n"
    "	ps_madds0 f16, f5, f9, f16\n"
    "	psq_lu f27, 0x2(r5), 0, qr6\n"
    "	ps_madds1 f17, f4, f10, f17\n"
    "	ps_madds1 f18, f5, f10, f18\n"
    "	ps_muls0 f15, f15, f27\n"
    "	ps_muls0 f16, f16, f27\n"
    "	ps_muls0 f17, f17, f27\n"
    "	ps_muls0 f18, f18, f27\n"
    "	ps_madds0 f11, f19, f8, f25\n"
    "	ps_madds0 f12, f20, f8, f26\n"
    "	ps_muls1 f13, f19, f9\n"
    "	ps_muls1 f14, f20, f9\n"
    "	ps_madds1 f11, f21, f8, f11\n"
    "	ps_madds1 f12, f22, f8, f12\n"
    "	ps_madds0 f13, f21, f10, f13\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	ps_madds0 f14, f22, f10, f14\n"
    "	ps_madds0 f11, f23, f9, f11\n"
    "	ps_madds0 f12, f24, f9, f12\n"
    "	ps_madds1 f13, f23, f10, f13\n"
    "	ps_madds1 f14, f24, f10, f14\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f11, f11, f27, f15\n"
    "	ps_madds1 f12, f12, f27, f16\n"
    "	ps_madds1 f13, f13, f27, f17\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f14, f14, f27, f18\n"
    "	.long 0x4220FF60\n"  // bdnz+ .L_8016BC38 (SN's assembler would leave a relocation on it)
    "	psq_stu f11, 0x2(r7), 0, qr7\n"
    "	psq_stu f12, 0x4(r7), 1, qr7\n"
    "	psq_stu f13, 0x2(r7), 0, qr7\n"
    "	psq_stu f14, 0x4(r7), 1, qr7\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lfd f22, 0x48(r1)\n"
    "	lfd f23, 0x50(r1)\n"
    "	lfd f24, 0x58(r1)\n"
    "	lfd f25, 0x60(r1)\n"
    "	lfd f26, 0x68(r1)\n"
    "	lfd f27, 0x70(r1)\n"
    "	lwz r25, 0x78(r1)\n"
    "	addi r1, r1, 0xa0\n"
    "	blr\n"
    "	.size skinTwoMatrices,.-skinTwoMatrices\n");

// 0x8016BD30
asm("	.globl skinTwoMatricesLerp\n"
    "	.type skinTwoMatricesLerp,@function\n"
    "skinTwoMatricesLerp:\n"
    "	stwu r1, -0xa0(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	stfd f20, 0x38(r1)\n"
    "	stfd f21, 0x40(r1)\n"
    "	stfd f22, 0x48(r1)\n"
    "	stfd f23, 0x50(r1)\n"
    "	stfd f24, 0x58(r1)\n"
    "	stfd f25, 0x60(r1)\n"
    "	stfd f26, 0x68(r1)\n"
    "	stfd f27, 0x70(r1)\n"
    "	stw r25, 0x78(r1)\n"
    "	subi r25, r8, 0x1\n"
    "	stfd f28, 0x80(r1)\n"
    "	psq_l f28, 0x0(r9), 1, qr0\n"
    "	mtctr r25\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r6, r6, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	subi r7, r7, 0x2\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	subi r5, r5, 0x2\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	psq_lu f27, 0x2(r5), 0, qr6\n"
    "	ps_madds0 f15, f0, f8, f6\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	ps_madds0 f16, f1, f8, f7\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	ps_muls1 f17, f0, f9\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_muls1 f18, f1, f9\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	ps_madds1 f15, f2, f8, f15\n"
    "	psq_l f19, 0x0(r4), 0, qr0\n"
    "	ps_madds1 f16, f3, f8, f16\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    "	ps_madds0 f17, f2, f10, f17\n"
    "	psq_l f20, 0x8(r4), 1, qr0\n"
    "	ps_madds0 f18, f3, f10, f18\n"
    "	psq_l f21, 0xc(r4), 0, qr0\n"
    "	ps_madds0 f15, f4, f9, f15\n"
    "	psq_l f22, 0x14(r4), 1, qr0\n"
    "	ps_madds0 f16, f5, f9, f16\n"
    "	psq_l f23, 0x18(r4), 0, qr0\n"
    "	ps_madds1 f17, f4, f10, f17\n"
    "	psq_l f24, 0x20(r4), 1, qr0\n"
    "	ps_madds1 f18, f5, f10, f18\n"
    "	psq_l f25, 0x24(r4), 0, qr0\n"
    "	ps_muls0 f15, f15, f27\n"
    "	psq_l f26, 0x2c(r4), 1, qr0\n"
    "	ps_muls0 f16, f16, f27\n"
    "	ps_muls0 f17, f17, f27\n"
    "	ps_muls0 f18, f18, f27\n"
    "	ps_madds0 f11, f19, f8, f25\n"
    "	ps_madds0 f12, f20, f8, f26\n"
    "	ps_muls1 f13, f19, f9\n"
    "	ps_muls1 f14, f20, f9\n"
    "	ps_madds1 f11, f21, f8, f11\n"
    "	ps_madds1 f12, f22, f8, f12\n"
    "	ps_madds0 f13, f21, f10, f13\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	ps_madds0 f14, f22, f10, f14\n"
    "	ps_madds0 f11, f23, f9, f11\n"
    "	ps_madds0 f12, f24, f9, f12\n"
    "	ps_madds1 f13, f23, f10, f13\n"
    "	ps_madds1 f14, f24, f10, f14\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f11, f11, f27, f15\n"
    "	ps_madds1 f12, f12, f27, f16\n"
    "	ps_madds1 f13, f13, f27, f17\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f14, f14, f27, f18\n"
    "	ps_madds0 f11, f13, f28, f11\n"
    "	ps_madds0 f12, f14, f28, f12\n"
    ".L_8016BE70:\n"
    "	ps_madds0 f15, f0, f8, f6\n"
    "	psq_stu f11, 0x2(r7), 0, qr7\n"
    "	ps_madds0 f16, f1, f8, f7\n"
    "	psq_stu f12, 0x4(r7), 1, qr7\n"
    "	ps_muls1 f17, f0, f9\n"
    "	psq_stu f13, 0x2(r7), 0, qr7\n"
    "	ps_muls1 f18, f1, f9\n"
    "	psq_stu f14, 0x4(r7), 1, qr7\n"
    "	ps_madds1 f15, f2, f8, f15\n"
    "	ps_madds1 f16, f3, f8, f16\n"
    "	ps_madds0 f17, f2, f10, f17\n"
    "	ps_madds0 f18, f3, f10, f18\n"
    "	ps_madds0 f15, f4, f9, f15\n"
    "	ps_madds0 f16, f5, f9, f16\n"
    "	psq_lu f27, 0x2(r5), 0, qr6\n"
    "	ps_madds1 f17, f4, f10, f17\n"
    "	ps_madds1 f18, f5, f10, f18\n"
    "	ps_muls0 f15, f15, f27\n"
    "	ps_muls0 f16, f16, f27\n"
    "	ps_muls0 f17, f17, f27\n"
    "	ps_muls0 f18, f18, f27\n"
    "	ps_madds0 f11, f19, f8, f25\n"
    "	ps_madds0 f12, f20, f8, f26\n"
    "	ps_muls1 f13, f19, f9\n"
    "	ps_muls1 f14, f20, f9\n"
    "	ps_madds1 f11, f21, f8, f11\n"
    "	ps_madds1 f12, f22, f8, f12\n"
    "	ps_madds0 f13, f21, f10, f13\n"
    "	psq_lu f8, 0x4(r6), 0, qr7\n"
    "	ps_madds0 f14, f22, f10, f14\n"
    "	ps_madds0 f11, f23, f9, f11\n"
    "	ps_madds0 f12, f24, f9, f12\n"
    "	ps_madds1 f13, f23, f10, f13\n"
    "	ps_madds1 f14, f24, f10, f14\n"
    "	psq_lu f9, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f11, f11, f27, f15\n"
    "	ps_madds1 f12, f12, f27, f16\n"
    "	ps_madds1 f13, f13, f27, f17\n"
    "	psq_lu f10, 0x4(r6), 0, qr7\n"
    "	ps_madds1 f14, f14, f27, f18\n"
    "	ps_madds0 f11, f13, f28, f11\n"
    "	ps_madds0 f12, f14, f28, f12\n"
    "	.long 0x4220FF58\n"  // bdnz+ .L_8016BE70 (SN's assembler would leave a relocation on it)
    "	psq_stu f11, 0x2(r7), 0, qr7\n"
    "	psq_stu f12, 0x4(r7), 1, qr7\n"
    "	psq_stu f13, 0x2(r7), 0, qr7\n"
    "	psq_stu f14, 0x4(r7), 1, qr7\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lfd f22, 0x48(r1)\n"
    "	lfd f23, 0x50(r1)\n"
    "	lfd f24, 0x58(r1)\n"
    "	lfd f25, 0x60(r1)\n"
    "	lfd f26, 0x68(r1)\n"
    "	lfd f27, 0x70(r1)\n"
    "	lwz r25, 0x78(r1)\n"
    "	lfd f28, 0x80(r1)\n"
    "	addi r1, r1, 0xa0\n"
    "	blr\n"
    "	.size skinTwoMatricesLerp,.-skinTwoMatricesLerp\n");

// 0x8016BF74
asm("	.globl skinOneMatrix\n"
    "	.type skinOneMatrix,@function\n"
    "skinOneMatrix:\n"
    "	stwu r1, -0x40(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	subi r6, r6, 0x1\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	mtctr r6\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r4, r4, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	subi r5, r5, 0x2\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    ".L_8016C004:\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_stu f15, 0x2(r5), 0, qr7\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	psq_stu f16, 0x4(r5), 1, qr7\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_stu f17, 0x2(r5), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	psq_stu f18, 0x4(r5), 1, qr7\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    "	.long 0x4220FFB4\n"  // bdnz+ .L_8016C004 (SN's assembler would leave a relocation on it)
    "	psq_stu f15, 0x2(r5), 0, qr7\n"
    "	psq_stu f16, 0x4(r5), 1, qr7\n"
    "	psq_stu f17, 0x2(r5), 0, qr7\n"
    "	psq_stu f18, 0x4(r5), 1, qr7\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	addi r1, r1, 0x40\n"
    "	blr\n"
    "	.size skinOneMatrix,.-skinOneMatrix\n");

// 0x8016C080
asm("	.globl skinOneMatrixLerp\n"
    "	.type skinOneMatrixLerp,@function\n"
    "skinOneMatrixLerp:\n"
    "	stwu r1, -0x40(r1)\n"
    "	stfd f14, 0x8(r1)\n"
    "	stfd f15, 0x10(r1)\n"
    "	subi r6, r6, 0x1\n"
    "	stfd f16, 0x18(r1)\n"
    "	stfd f17, 0x20(r1)\n"
    "	stfd f18, 0x28(r1)\n"
    "	stfd f19, 0x30(r1)\n"
    "	mtctr r6\n"
    "	psq_l f19, 0x0(r7), 1, qr0\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r4, r4, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	subi r5, r5, 0x2\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f15, f17, f19, f15\n"
    "	ps_madds0 f16, f18, f19, f16\n"
    ".L_8016C120:\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_stu f15, 0x2(r5), 0, qr7\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	psq_stu f16, 0x4(r5), 1, qr7\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_stu f17, 0x2(r5), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	psq_stu f18, 0x4(r5), 1, qr7\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_lu f8, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	psq_lu f9, 0x4(r4), 0, qr7\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_lu f10, 0x4(r4), 0, qr7\n"
    "	ps_madds0 f15, f17, f19, f15\n"
    "	ps_madds0 f16, f18, f19, f16\n"
    "	.long 0x4220FFAC\n"  // bdnz+ .L_8016C120 (SN's assembler would leave a relocation on it)
    "	psq_stu f15, 0x2(r5), 0, qr7\n"
    "	psq_stu f16, 0x4(r5), 1, qr7\n"
    "	psq_stu f17, 0x2(r5), 0, qr7\n"
    "	psq_stu f18, 0x4(r5), 1, qr7\n"
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	addi r1, r1, 0x40\n"
    "	blr\n"
    "	.size skinOneMatrixLerp,.-skinOneMatrixLerp\n");

// 0x8016C1A8
asm("	.globl skinIndexed\n"
    "	.type skinIndexed,@function\n"
    "skinIndexed:\n"
    "	stwu r1, -0xa0(r1)\n"
    "	stw r20, 0x58(r1)\n"
    "	stw r21, 0x60(r1)\n"
    "	stw r22, 0x68(r1)\n"
    "	subi r7, r7, 0x2\n"
    "	stfd f14, 0x8(r1)\n"
    "	lhzu r20, 0x2(r7)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	add r22, r20, r20\n"
    "	stfd f17, 0x20(r1)\n"
    "	add r20, r20, r22\n"
    "	stfd f18, 0x28(r1)\n"
    "	add r20, r20, r20\n"
    "	stfd f19, 0x30(r1)\n"
    "	add r20, r20, r20\n"
    "	stfd f20, 0x38(r1)\n"
    "	add r21, r20, r6\n"
    "	stfd f21, 0x40(r1)\n"
    "	subi r8, r8, 0x1\n"
    "	stfd f22, 0x48(r1)\n"
    "	stfd f23, 0x50(r1)\n"
    "	mtctr r4\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r5, r5, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f8, 0x4(r5), 0, qr7\n"
    "	psq_lu f9, 0x4(r5), 0, qr7\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	psq_lu f10, 0x4(r5), 0, qr7\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    ".L_8016C234:\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_lu f23, 0x1(r8), 1, qr6\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_l f19, 0x0(r21), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_l f20, 0x4(r21), 1, qr7\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	psq_l f21, 0x6(r21), 0, qr7\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	lhzu r20, 0x2(r7)\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_l f22, 0xa(r21), 1, qr7\n"
    "	ps_madds0 f19, f15, f23, f19\n"
    "	psq_lu f8, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f20, f16, f23, f20\n"
    "	psq_lu f9, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f21, f17, f23, f21\n"
    "	psq_lu f10, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f22, f18, f23, f22\n"
    "	add r22, r20, r20\n"
    "	psq_st f19, 0x0(r21), 0, qr7\n"
    "	add r20, r20, r22\n"
    "	psq_st f20, 0x4(r21), 1, qr7\n"
    "	add r20, r20, r20\n"
    "	psq_st f21, 0x6(r21), 0, qr7\n"
    "	add r20, r20, r20\n"
    "	psq_st f22, 0xa(r21), 1, qr7\n"
    "	dcbst r0, r21\n"
    "	add r21, r20, r6\n"
    "	.long 0x4220FF74\n"  // bdnz+ .L_8016C234 (SN's assembler would leave a relocation on it)
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lfd f22, 0x48(r1)\n"
    "	lfd f23, 0x50(r1)\n"
    "	lwz r20, 0x58(r1)\n"
    "	lwz r21, 0x60(r1)\n"
    "	lwz r22, 0x68(r1)\n"
    "	addi r1, r1, 0xa0\n"
    "	blr\n"
    "	.size skinIndexed,.-skinIndexed\n");

// 0x8016C300
asm("	.globl skinIndexedLerp\n"
    "	.type skinIndexedLerp,@function\n"
    "skinIndexedLerp:\n"
    "	stwu r1, -0xa0(r1)\n"
    "	stw r20, 0x58(r1)\n"
    "	stw r21, 0x60(r1)\n"
    "	stw r22, 0x68(r1)\n"
    "	subi r7, r7, 0x2\n"
    "	stfd f14, 0x8(r1)\n"
    "	lhzu r20, 0x2(r7)\n"
    "	stfd f15, 0x10(r1)\n"
    "	stfd f16, 0x18(r1)\n"
    "	add r22, r20, r20\n"
    "	stfd f17, 0x20(r1)\n"
    "	add r20, r20, r22\n"
    "	stfd f18, 0x28(r1)\n"
    "	add r20, r20, r20\n"
    "	stfd f19, 0x30(r1)\n"
    "	add r20, r20, r20\n"
    "	stfd f20, 0x38(r1)\n"
    "	add r21, r20, r6\n"
    "	stfd f21, 0x40(r1)\n"
    "	subi r8, r8, 0x1\n"
    "	stfd f22, 0x48(r1)\n"
    "	stfd f23, 0x50(r1)\n"
    "	stfd f24, 0x70(r1)\n"
    "	psq_l f24, 0x0(r9), 1, qr0\n"
    "	mtctr r4\n"
    "	psq_l f0, 0x0(r3), 0, qr0\n"
    "	subi r5, r5, 0x4\n"
    "	psq_l f1, 0x8(r3), 1, qr0\n"
    "	psq_l f6, 0x24(r3), 0, qr0\n"
    "	psq_l f7, 0x2c(r3), 1, qr0\n"
    "	psq_lu f8, 0x4(r5), 0, qr7\n"
    "	psq_lu f9, 0x4(r5), 0, qr7\n"
    "	psq_l f2, 0xc(r3), 0, qr0\n"
    "	psq_l f3, 0x14(r3), 1, qr0\n"
    "	psq_lu f10, 0x4(r5), 0, qr7\n"
    "	psq_l f5, 0x20(r3), 1, qr0\n"
    "	psq_l f4, 0x18(r3), 0, qr0\n"
    ".L_8016C394:\n"
    "	ps_madds0 f11, f0, f8, f6\n"
    "	psq_lu f23, 0x1(r8), 1, qr6\n"
    "	ps_madds0 f12, f1, f8, f7\n"
    "	ps_muls1 f13, f0, f9\n"
    "	psq_l f19, 0x0(r21), 0, qr7\n"
    "	ps_muls1 f14, f1, f9\n"
    "	ps_madds1 f11, f2, f8, f11\n"
    "	ps_madds1 f12, f3, f8, f12\n"
    "	psq_l f20, 0x4(r21), 1, qr7\n"
    "	ps_madds0 f13, f2, f10, f13\n"
    "	ps_madds0 f14, f3, f10, f14\n"
    "	psq_l f21, 0x6(r21), 0, qr7\n"
    "	ps_madds0 f15, f4, f9, f11\n"
    "	ps_madds0 f16, f5, f9, f12\n"
    "	lhzu r20, 0x2(r7)\n"
    "	ps_madds1 f17, f4, f10, f13\n"
    "	ps_madds1 f18, f5, f10, f14\n"
    "	psq_l f22, 0xa(r21), 1, qr7\n"
    "	ps_madds0 f15, f17, f24, f15\n"
    "	ps_madds0 f16, f18, f24, f16\n"
    "	ps_madds0 f19, f15, f23, f19\n"
    "	psq_lu f8, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f20, f16, f23, f20\n"
    "	psq_lu f9, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f21, f17, f23, f21\n"
    "	psq_lu f10, 0x4(r5), 0, qr7\n"
    "	ps_madds0 f22, f18, f23, f22\n"
    "	add r22, r20, r20\n"
    "	psq_st f19, 0x0(r21), 0, qr7\n"
    "	add r20, r20, r22\n"
    "	psq_st f20, 0x4(r21), 1, qr7\n"
    "	add r20, r20, r20\n"
    "	psq_st f21, 0x6(r21), 0, qr7\n"
    "	add r20, r20, r20\n"
    "	psq_st f22, 0xa(r21), 1, qr7\n"
    "	dcbst r0, r21\n"
    "	add r21, r20, r6\n"
    "	.long 0x4220FF6C\n"  // bdnz+ .L_8016C394 (SN's assembler would leave a relocation on it)
    "	lfd f14, 0x8(r1)\n"
    "	lfd f15, 0x10(r1)\n"
    "	lfd f16, 0x18(r1)\n"
    "	lfd f17, 0x20(r1)\n"
    "	lfd f18, 0x28(r1)\n"
    "	lfd f19, 0x30(r1)\n"
    "	lfd f20, 0x38(r1)\n"
    "	lfd f21, 0x40(r1)\n"
    "	lfd f22, 0x48(r1)\n"
    "	lfd f23, 0x50(r1)\n"
    "	lwz r20, 0x58(r1)\n"
    "	lwz r21, 0x60(r1)\n"
    "	lwz r22, 0x68(r1)\n"
    "	lfd f24, 0x70(r1)\n"
    "	addi r1, r1, 0xa0\n"
    "	blr\n"
    "	.size skinIndexedLerp,.-skinIndexedLerp\n");

