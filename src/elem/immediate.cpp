#line 2 "c:/ad/jack/src/elem/immediate.cpp"
// The file name is made up (the original's isn't known).
// Immediate drawing: lines, triangles and quads (in 2D at a fixed depth, or in 3D) are added to a
// vertex and an index buffer and drawn together while the primitive type stays the same, with
// one textured material. Also the matrix palette (elem/matrixpalette.cpp sets it). The names are
// made up.
#include "elem/macros.h"
#include <new>
#include "elem/tev.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

#include "elem/mud/material.h"  // TexCoordPair

// A vertex for fn_80166620
struct ImmediateVertex {
    ImmediateVertex() {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Vec unkC;
    /* 0x18 */ unsigned long mColor;  // RGBA
    /* 0x1C */ TexCoordPair mTexCoord;
    /* 0x24 */ char unk24[0x8];
};


void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int a,
                 int type, int c);  // draws (elem/rancid)

RenderMaterial g_immediateMaterial;
ImmediateVertex g_immediateVertices[200];
unsigned short g_immediateIndices[300];
float g_matrixPalette[256][4][3];
int g_immediateType = -1;  // of what was added, or -1
ImmediateVertex* g_nextVertex = g_immediateVertices;
unsigned short* g_nextIndex = g_immediateIndices;
int g_refreshRate = 60;  // probably (jackmain/main.cpp sets it to 60 with the video setup)
int lbl_803BF250 = 0;  // unreferenced (these four: their names are unknown)
int lbl_803BF254 = 0;
int lbl_803BF258 = 0;
int lbl_803BF25C = 0;

// Draws what was added
static inline void flushBatch()
{
    if (g_immediateVertices != g_nextVertex && g_nextIndex != g_immediateIndices && g_immediateType != -1) {
        fn_80166620(g_nextIndex - g_immediateIndices, g_immediateIndices, g_nextVertex - g_immediateVertices, g_immediateVertices, 0,
                    g_immediateType, 1);
    }
    g_nextVertex = g_immediateVertices;
    g_nextIndex = g_immediateIndices;
    g_immediateType = -1;
}

// Makes room for a primitive (drawing what was added if it changes the type)
static inline void reserveBatch(int type, int numVertices, int numIndices)
{
    if (g_nextVertex + numVertices > (ImmediateVertex*)g_immediateIndices ||
        (unsigned short*)g_matrixPalette < g_nextIndex + numIndices || g_immediateType != type) {
        flushBatch();
        g_immediateType = type;
    }
}

// 0x8015DA50
void setImmediateMaterial(const Vec4& color, void* texture, float unkC, int flags, int alpha)
{
    flushBatch();
    g_immediateMaterial.fn_801608F4();
    g_immediateMaterial.setMaterialColor(color);
    g_immediateMaterial.mBlendMode = 4;
    g_immediateMaterial.mAlphaCompare = 7;
    g_immediateMaterial.mAlphaRef = 0.1f;
    g_immediateMaterial.mFlagBits.mLit = 0;
    g_immediateMaterial.mFlagBits.mDepthEqual = 0;
    g_immediateMaterial.mFlagBits.mDepthGreaterEqual = 0;
    g_immediateMaterial.mFlagBits.mDepthLessEqual = 0;
    g_immediateMaterial.mFlagBits.mDepthAlways = 0;
    g_immediateMaterial.mFlagBits.mDepthAlways = 1;
    g_immediateMaterial.mFlagBits.b19 = 0;
    g_immediateMaterial.mFlagBits.mCullBack = 0;
    g_immediateMaterial.mFlagBits.mCullFront = 0;
    g_immediateMaterial.mFlagBits.mCullNone = 0;
    g_immediateMaterial.mFlagBits.mCullNone = 1;
    if (alpha) {
        g_immediateMaterial.mFlagBits.b8 = 1;
    } else {
        g_immediateMaterial.mFlagBits.b8 = 0;
    }
    g_immediateMaterial.mStageCount = 1;
    g_immediateMaterial.setStage(0, texture, 1, flags);
    if (texture) {
        int i = 0;
        g_immediateMaterial.mColorOps[i].mInputA = 3;
        g_immediateMaterial.mColorOps[i].mKind = 1;
        g_immediateMaterial.mColorOps[i].mInputB = 4;
        g_immediateMaterial.mAlphaOps[i].mInputA = 3;
        g_immediateMaterial.mAlphaOps[i].mKind = 1;
        g_immediateMaterial.mAlphaOps[i].mInputB = 4;
    } else {
        int i = 0;
        g_immediateMaterial.mStageCount = i;
        g_immediateMaterial.mColorOps[i].mInputA = 3;
        g_immediateMaterial.mColorOps[i].mKind = 0x17;
        g_immediateMaterial.mColorOps[i].mInputB = 4;
        g_immediateMaterial.mAlphaOps[i].mInputA = 3;
        g_immediateMaterial.mAlphaOps[i].mKind = 0x17;
        g_immediateMaterial.mAlphaOps[i].mInputB = 4;
    }
    g_immediateMaterial.mStages[0].mFrame = unkC;
    g_immediateMaterial.fn_801614FC(0);
}

// 0x8015DC24
void addLine(const Vec& p0, const TexCoordPair& t0, const Vec& p1, const TexCoordPair& t1)
{
    reserveBatch(2, 2, 2);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = p0;
    vertex[0].mTexCoord = t0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = p1;
    vertex[1].mTexCoord = t1;
    vertex[1].mColor = 0xFFFFFFFF;
    g_nextVertex += 2;
    g_nextIndex[0] = first;
    g_nextIndex[1] = first + 1;
    g_nextIndex += 2;
}

// 0x8015DDB4
void addTriangle(const Vec& p0, const TexCoordPair& t0, const Vec& p1, const TexCoordPair& t1,
                 const Vec& p2, const TexCoordPair& t2)
{
    reserveBatch(4, 3, 3);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = p0;
    vertex[0].mTexCoord = t0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = p1;
    vertex[1].mTexCoord = t1;
    vertex[1].mColor = 0xFFFFFFFF;
    vertex[2].mPosition = p2;
    vertex[2].mTexCoord = t2;
    vertex[2].mColor = 0xFFFFFFFF;
    g_nextVertex += 3;
    g_nextIndex[0] = first;
    g_nextIndex[1] = first + 1;
    g_nextIndex[2] = first + 2;
    g_nextIndex += 3;
}

// 0x8015DF84
void addQuad(const Vec& p0, const TexCoordPair& t0, const Vec& p1, const TexCoordPair& t1,
                 const Vec& p2, const TexCoordPair& t2, const Vec& p3, const TexCoordPair& t3)
{
    reserveBatch(4, 4, 6);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = p0;
    vertex[0].mTexCoord = t0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = p1;
    vertex[1].mTexCoord = t1;
    vertex[1].mColor = 0xFFFFFFFF;
    vertex[2].mPosition = p2;
    vertex[2].mTexCoord = t2;
    vertex[2].mColor = 0xFFFFFFFF;
    vertex[3].mPosition = p3;
    vertex[3].mTexCoord = t3;
    vertex[3].mColor = 0xFFFFFFFF;
    g_nextVertex += 4;
    g_nextIndex[0] = first;
    g_nextIndex[1] = first + 1;
    g_nextIndex[2] = first + 2;
    g_nextIndex[3] = first + 2;
    g_nextIndex[4] = first + 3;
    g_nextIndex[5] = first;
    g_nextIndex += 6;
}

// 0x8015E3B8
void flushImmediate()
{
    flushBatch();
}

// 0x8015E450
void addLine2D(const float* p0, const TexCoordPair& t0, const float* p1, const TexCoordPair& t1)
{
    addLine(Vec(p0[0], p0[1], 0.0f), t0, Vec(p1[0], p1[1], 0.0f), t1);
}

// 0x8015E4B4
void addLine2D(const float* p0, const float* p1)
{
    addLine2D(p0, TexCoordPair(0.0f, 0.0f), p1, TexCoordPair(1.0f, 0.0f));
}

// 0x8015E53C
void addLine(const Vec& p0, const Vec& p1)
{
    addLine(p0, TexCoordPair(0.0f, 0.0f), p1, TexCoordPair(1.0f, 0.0f));
}

// 0x8015E58C
void addTriangle2D(const float* p0, const TexCoordPair& t0, const float* p1, const TexCoordPair& t1,
                 const float* p2, const TexCoordPair& t2)
{
    addTriangle(Vec(p0[0], p0[1], 0.0f), t0, Vec(p1[0], p1[1], 0.0f), t1, Vec(p2[0], p2[1], 0.0f), t2);
}

// 0x8015E614
void addTriangle2D(const float* p0, const float* p1, const float* p2)
{
    addTriangle2D(p0, TexCoordPair(0.0f, 0.0f), p1, TexCoordPair(1.0f, 0.0f), p2,
                TexCoordPair(1.0f, 1.0f));
}

// 0x8015E6CC
void addTriangle(const Vec& p0, const Vec& p1, const Vec& p2)
{
    addTriangle(p0, TexCoordPair(0.0f, 0.0f), p1, TexCoordPair(1.0f, 0.0f), p2,
                TexCoordPair(1.0f, 1.0f));
}

// 0x8015E730
void addQuad2D(const float* p0, const TexCoordPair& t0, const float* p1, const TexCoordPair& t1,
                 const float* p2, const TexCoordPair& t2, const float* p3, const TexCoordPair& t3)
{
    addQuad(Vec(p0[0], p0[1], 0.9f), t0, Vec(p1[0], p1[1], 0.9f), t1, Vec(p2[0], p2[1], 0.9f), t2,
                Vec(p3[0], p3[1], 0.9f), t3);
}

// 0x8015E7D8
void addQuad(const Vec& p0, const Vec& p1, const Vec& p2, const Vec& p3)
{
    addQuad(p0, TexCoordPair(0.0f, 0.0f), p1, TexCoordPair(1.0f, 0.0f), p2,
                TexCoordPair(1.0f, 1.0f), p3, TexCoordPair(0.0f, 1.0f));
}

// Defined after addQuad, which it inlines (both are emitted in the original's order: the
// functions from flushImmediate on are deferred)
// 0x8015E19C
void addQuad2D(const float* p0, const float* p1, const float* p2, const float* p3)
{
    addQuad(Vec(p0[0], p0[1], 0.9f), Vec(p1[0], p1[1], 0.9f), Vec(p2[0], p2[1], 0.9f),
                Vec(p3[0], p3[1], 0.9f));
}

// 0x8015E284
// A textured rectangle
void addRect(float x, float y, float width, float height)
{
    addQuad(Vec(x, y, 0.9f), TexCoordPair(0.0f, 0.0f), Vec(x + width, y, 0.9f),
                TexCoordPair(1.0f, 0.0f), Vec(x + width, y + height, 0.9f), TexCoordPair(1.0f, 1.0f),
                Vec(x, y + height, 0.9f), TexCoordPair(0.0f, 1.0f));
}

// 0x8015E858
void addRect(float x, float y, float width, float height, float u0, float u1, float v0, float v1)
{
    addQuad(Vec(x, y, 0.9f), TexCoordPair(u0, v0), Vec(x + width, y, 0.9f), TexCoordPair(u1, v0),
                Vec(x + width, y + height, 0.9f), TexCoordPair(u1, v1), Vec(x, y + height, 0.9f),
                TexCoordPair(u0, v1));
}
