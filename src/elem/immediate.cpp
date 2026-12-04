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

// A vertex for drawPrimitives
struct ImmediateVertex {
    ImmediateVertex() {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Vec unkC;
    /* 0x18 */ unsigned long mColor;  // RGBA
    /* 0x1C */ TexCoordPair mTexCoord;
    /* 0x24 */ char unk24[0x8];
};


void drawPrimitives(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int kind,
                    int type, int direct);  // draws (elem/rancid)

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
        drawPrimitives(g_nextIndex - g_immediateIndices, g_immediateIndices, g_nextVertex - g_immediateVertices, g_immediateVertices, 0,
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
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha)
{
    flushBatch();
    g_immediateMaterial.setUpPlain();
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
    g_immediateMaterial.mStages[0].mFrame = frame;
    g_immediateMaterial.apply(0);
}

// 0x8015DC24
void addLine(const Vec& point0, const TexCoordPair& uv0, const Vec& point1, const TexCoordPair& uv1)
{
    reserveBatch(2, 2, 2);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = point0;
    vertex[0].mTexCoord = uv0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = point1;
    vertex[1].mTexCoord = uv1;
    vertex[1].mColor = 0xFFFFFFFF;
    g_nextVertex += 2;
    g_nextIndex[0] = first;
    g_nextIndex[1] = first + 1;
    g_nextIndex += 2;
}

// 0x8015DDB4
void addTriangle(const Vec& point0, const TexCoordPair& uv0, const Vec& point1, const TexCoordPair& uv1,
                 const Vec& point2, const TexCoordPair& uv2)
{
    reserveBatch(4, 3, 3);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = point0;
    vertex[0].mTexCoord = uv0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = point1;
    vertex[1].mTexCoord = uv1;
    vertex[1].mColor = 0xFFFFFFFF;
    vertex[2].mPosition = point2;
    vertex[2].mTexCoord = uv2;
    vertex[2].mColor = 0xFFFFFFFF;
    g_nextVertex += 3;
    g_nextIndex[0] = first;
    g_nextIndex[1] = first + 1;
    g_nextIndex[2] = first + 2;
    g_nextIndex += 3;
}

// 0x8015DF84
void addQuad(const Vec& point0, const TexCoordPair& uv0, const Vec& point1, const TexCoordPair& uv1,
                 const Vec& point2, const TexCoordPair& uv2, const Vec& point3, const TexCoordPair& uv3)
{
    reserveBatch(4, 4, 6);
    ImmediateVertex* vertex = g_nextVertex;
    int first = vertex - g_immediateVertices;
    vertex[0].mPosition = point0;
    vertex[0].mTexCoord = uv0;
    vertex[0].mColor = 0xFFFFFFFF;
    vertex[1].mPosition = point1;
    vertex[1].mTexCoord = uv1;
    vertex[1].mColor = 0xFFFFFFFF;
    vertex[2].mPosition = point2;
    vertex[2].mTexCoord = uv2;
    vertex[2].mColor = 0xFFFFFFFF;
    vertex[3].mPosition = point3;
    vertex[3].mTexCoord = uv3;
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
void addLine2D(const float* point0, const TexCoordPair& uv0, const float* point1, const TexCoordPair& uv1)
{
    addLine(Vec(point0[0], point0[1], 0.0f), uv0, Vec(point1[0], point1[1], 0.0f), uv1);
}

// 0x8015E4B4
void addLine2D(const float* point0, const float* point1)
{
    addLine2D(point0, TexCoordPair(0.0f, 0.0f), point1, TexCoordPair(1.0f, 0.0f));
}

// 0x8015E53C
void addLine(const Vec& point0, const Vec& point1)
{
    addLine(point0, TexCoordPair(0.0f, 0.0f), point1, TexCoordPair(1.0f, 0.0f));
}

// 0x8015E58C
void addTriangle2D(const float* point0, const TexCoordPair& uv0, const float* point1, const TexCoordPair& uv1,
                 const float* point2, const TexCoordPair& uv2)
{
    addTriangle(Vec(point0[0], point0[1], 0.0f), uv0, Vec(point1[0], point1[1], 0.0f), uv1, Vec(point2[0], point2[1], 0.0f), uv2);
}

// 0x8015E614
void addTriangle2D(const float* point0, const float* point1, const float* point2)
{
    addTriangle2D(point0, TexCoordPair(0.0f, 0.0f), point1, TexCoordPair(1.0f, 0.0f), point2,
                TexCoordPair(1.0f, 1.0f));
}

// 0x8015E6CC
void addTriangle(const Vec& point0, const Vec& point1, const Vec& point2)
{
    addTriangle(point0, TexCoordPair(0.0f, 0.0f), point1, TexCoordPair(1.0f, 0.0f), point2,
                TexCoordPair(1.0f, 1.0f));
}

// 0x8015E730
void addQuad2D(const float* point0, const TexCoordPair& uv0, const float* point1, const TexCoordPair& uv1,
                 const float* point2, const TexCoordPair& uv2, const float* point3, const TexCoordPair& uv3)
{
    addQuad(Vec(point0[0], point0[1], 0.9f), uv0, Vec(point1[0], point1[1], 0.9f), uv1, Vec(point2[0], point2[1], 0.9f), uv2,
                Vec(point3[0], point3[1], 0.9f), uv3);
}

// 0x8015E7D8
void addQuad(const Vec& point0, const Vec& point1, const Vec& point2, const Vec& point3)
{
    addQuad(point0, TexCoordPair(0.0f, 0.0f), point1, TexCoordPair(1.0f, 0.0f), point2,
                TexCoordPair(1.0f, 1.0f), point3, TexCoordPair(0.0f, 1.0f));
}

// Defined after addQuad, which it inlines (both are emitted in the original's order: the
// functions from flushImmediate on are deferred)
// 0x8015E19C
void addQuad2D(const float* point0, const float* point1, const float* point2, const float* point3)
{
    addQuad(Vec(point0[0], point0[1], 0.9f), Vec(point1[0], point1[1], 0.9f), Vec(point2[0], point2[1], 0.9f),
                Vec(point3[0], point3[1], 0.9f));
}

// 0x8015E284
// A textured rectangle
void addRect(float left, float top, float width, float height)
{
    addQuad(Vec(left, top, 0.9f), TexCoordPair(0.0f, 0.0f), Vec(left + width, top, 0.9f),
                TexCoordPair(1.0f, 0.0f), Vec(left + width, top + height, 0.9f), TexCoordPair(1.0f, 1.0f),
                Vec(left, top + height, 0.9f), TexCoordPair(0.0f, 1.0f));
}

// 0x8015E858
void addRect(float left, float top, float width, float height, float uMin, float uMax, float vMin, float vMax)
{
    addQuad(Vec(left, top, 0.9f), TexCoordPair(uMin, vMin), Vec(left + width, top, 0.9f), TexCoordPair(uMax, vMin),
                Vec(left + width, top + height, 0.9f), TexCoordPair(uMax, vMax), Vec(left, top + height, 0.9f),
                TexCoordPair(uMin, vMax));
}
