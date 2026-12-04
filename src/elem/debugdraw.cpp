#line 2 "c:/ad/jack/src/elem/debugdraw.cpp"
// The file name is made up (the original's isn't known).
// Debug drawing: lines, boxes, crosses and ellipsoids drawn at once or queued (lines for a number
// of frames, ellipsoids for one) and drawn with an unlit material, and 3D labels. The names are
// made up.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <math.h>
#include "elem/tev.h"
#include "elem/bent/labels.h"
#include "elem/bent/box.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

// A vertex for drawPrimitives
struct DebugVertex {
    DebugVertex() : mNormal(0.0f, 0.0f, 1.0f) {}
    DebugVertex(const Vec& pos) : mPosition(pos), mNormal(0.0f, 0.0f, 1.0f) {}
    DebugVertex(const Vec& pos, const Vec& normal) : mPosition(pos), mNormal(normal) {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ char unk18[0x14];
};

static inline Vec transformedPoint(const Mat& matrix, const Vec& point)
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

void drawPrimitives(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int kind,
                    int type, int direct);  // draws lines (elem/rancid)
void transformPoint(const Mat& matrix, const Vec& point, Vec& out);
void setModelMatrix(const Mat& matrix, int unused);
std::vector<Label>& getLabels();
extern Vec4 g_blueF;  // white
extern Mat g_labelTransform;

// A queued line
struct QueuedLine {
    QueuedLine(const Vec& from, const Vec& to, const Vec4& color, int frames)
        : mFrom(from), mTo(to), mColor(color), mFramesLeft(frames)
    {
    }

    /* 0x00 */ Vec mFrom;
    /* 0x0C */ Vec mTo;
    /* 0x18 */ Vec4 mColor;
    /* 0x28 */ int mFramesLeft;
};

// A queued ellipsoid
struct QueuedEllipsoid {
    QueuedEllipsoid(const Vec& center, const Vec& radii, const Vec4& color) : mCenter(center), mRadii(radii), mColor(color) {}

    /* 0x00 */ Vec mCenter;
    /* 0x0C */ Vec mRadii;
    /* 0x18 */ Vec4 mColor;
};

RenderMaterial g_debugMaterial;
std::vector<QueuedLine> g_queuedLines;
std::vector<QueuedEllipsoid> g_queuedEllipsoids;

void setUpDebugMaterial();

// Sets the material up at startup (no storage: its only member is a zero-length array)
struct DebugMaterialInit {
    DebugMaterialInit() { setUpDebugMaterial(); }
    /* 0x00 */ char unk0[0];
};
static DebugMaterialInit s_debugMaterialInit;

// 0x8015AE30
void setUpDebugMaterial()
{
    // NON-MATCHING: the same instructions are scheduled in another order near the call to
    // RenderMaterial::setStage.
    g_debugMaterial.setUpPlain();
    g_debugMaterial.setOpCount(1);
    (g_debugMaterial.mAlphaOps[0]).mInputA = 3;
    g_debugMaterial.mAlphaOps[0].mKind = 0x17;
    g_debugMaterial.mAlphaOps[0].mInputB = 4;
    g_debugMaterial.mColorOps[0].mInputA = 3;
    g_debugMaterial.mColorOps[0].mKind = 0x17;
    g_debugMaterial.mColorOps[0].mInputB = 4;
    int stage = 0;
    g_debugMaterial.unk20C[stage] = 0;
    g_debugMaterial.unk22C[stage] = 2;
    g_debugMaterial.setStage(0, 0, 0, 0);
    g_debugMaterial.setMaterialColor(g_blueF);
}

// 0x8015AED4
void drawLine(const Vec& from, const Vec& to, const Vec4& color)
{
    g_debugMaterial.setMaterialColor(color);
    DebugVertex vertices[2] = {from, to};
    unsigned short indices[2] = {0, 1};
    g_debugMaterial.apply(0);
    drawPrimitives(2, indices, 2, vertices, 0, 2, 1);
}

// 0x8015AFBC
void drawDebugBox(const AABox& box, const Vec4& color, const Mat& matrix)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 198 of 275 instructions differ
    // (ours has 15 fewer), starting before the call to RenderMaterial::setMaterialColor.
    const Vec& low = box.getMin();
    const Vec& high = box.getMax();
    if (!box.isEmpty()) {
        g_debugMaterial.setMaterialColor(color);
        DebugVertex verts[8] = {
            DebugVertex(transformedPoint(matrix, Vec(low.mX, low.mY, low.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(low.mX, high.mY, low.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(high.mX, high.mY, low.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(high.mX, low.mY, low.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(low.mX, low.mY, high.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(low.mX, high.mY, high.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(high.mX, high.mY, high.mZ))),
            DebugVertex(transformedPoint(matrix, Vec(high.mX, low.mY, high.mZ))),
        };
        unsigned short idx[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
        g_debugMaterial.apply(0);
        drawPrimitives(0x18, idx, 8, verts, 0, 2, 1);
    }
}

// a direction scaled by the radii, made a unit normal
static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline Vec operator*(const Vec& a, const Vec& b)  // component by component
{
    return Vec(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ);
}

static inline Vec operator/(const Vec& a, const Vec& b)
{
    return Vec(a.mX / b.mX, a.mY / b.mY, a.mZ / b.mZ);
}

// 0x8015B408
void drawEllipsoid(const Vec& center, const Vec& radii, const Vec4& color)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 123 of 407 instructions differ
    // (ours has 4 fewer), starting before the call to sinf.
    DebugVertex verts[3][16];
    unsigned short idx[3][32];
    for (int i = 0; i < 16; i++) {
        float angle = 6.2831855f * ((float)i) * 0.0625f;
        float sine = sinf(angle);
        float cosine = cosf(angle);
        verts[0][i] = DebugVertex((radii * Vec(cosine, sine, 0.0f)) + center, (Vec(cosine, sine, 0.0f) / radii).normalized());
        verts[1][i] = DebugVertex(center + Vec(0.0f, cosine, sine) * radii, (Vec(0.0f, cosine, sine) / radii).normalized());
        verts[2][i] = DebugVertex(center + Vec(sine, 0.0f, cosine) * radii, (Vec(sine, 0.0f, cosine) / radii).normalized());
        int next = (i + 1) % 16;
        idx[0][i * 2] = i;
        (*(idx + 0))[i * 2 + 1] = next;
        idx[1][i * 2] = i + 16;
        (*(idx + 1))[i * 2 + 1] = next + 16;
        idx[2][i * 2] = i + 32;
        (*(idx + 2))[i * 2 + 1] = next + 32;
    }
    g_debugMaterial.setMaterialColor(color);
    g_debugMaterial.apply(0);
    drawPrimitives(0x60, idx[0], 0x30, verts[0], 0, 2, 1);
}

// 0x8015BA64
void drawPoint(const Vec& point, const Vec4& color)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 124 of 132 instructions differ
    // (ours has 11 fewer), starting before the call to RenderMaterial::setMaterialColor.
    g_debugMaterial.setMaterialColor(color);
    DebugVertex verts[6] = {
        Vec(point.mX - 0.05f, point.mY, point.mZ), Vec(point.mX + 0.05f, point.mY, point.mZ),
        Vec(point.mX, point.mY - 0.05f, point.mZ), Vec(point.mX, point.mY + 0.05f, point.mZ),
        Vec(point.mX, point.mY, point.mZ - 0.05f), Vec(point.mX, point.mY, point.mZ + 0.05f),
    };
    unsigned short idx[6] = {0, 1, 2, 3, 4, 5};
    g_debugMaterial.apply(0);
    drawPrimitives(6, idx, 6, verts, 0, 2, 0);
}

// 0x8015BC74
void queueLine(const Vec& from, const Vec& to, const Vec4& color, int frames)
{
    QueuedLine line(from, to, color, frames);
    g_queuedLines.push_back(line);
}

// 0x8015C014
void queueSphere(float radius, const Vec& center, const Vec4& color)
{
    QueuedEllipsoid ellipsoid(center, Vec(radius, radius, radius), color);
    g_queuedEllipsoids.push_back(ellipsoid);
}

// 0x8015C39C
void queueEllipsoid(const Vec& center, const Vec& radii, const Vec4& color)
{
    QueuedEllipsoid ellipsoid(center, radii, color);
    g_queuedEllipsoids.push_back(ellipsoid);
}

// 0x8015C718
void queueBox(const AABox& box, const Vec4& color, const Mat& matrix, int frames)
{
    // NON-MATCHING: 160 of 474 instructions differ, starting before the call to transformPoint.
    if (box.mMin.mX > box.mMax.mX) {
        return;
    }
    Vec low(box.mMin);
    Vec high(box.mMax);
    queueLine(transformedPoint(matrix, Vec(low.mX, low.mY, low.mZ)), transformedPoint(matrix, Vec(low.mX, low.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, low.mY, low.mZ)), transformedPoint(matrix, Vec(low.mX, high.mY, low.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, low.mY, low.mZ)), transformedPoint(matrix, Vec(high.mX, low.mY, low.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, low.mY, high.mZ)), transformedPoint(matrix, Vec(low.mX, high.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, low.mY, high.mZ)), transformedPoint(matrix, Vec(high.mX, low.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, high.mY, low.mZ)), transformedPoint(matrix, Vec(low.mX, high.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, high.mY, low.mZ)), transformedPoint(matrix, Vec(high.mX, high.mY, low.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(high.mX, low.mY, low.mZ)), transformedPoint(matrix, Vec(high.mX, low.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(high.mX, low.mY, low.mZ)), transformedPoint(matrix, Vec(high.mX, high.mY, low.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(low.mX, high.mY, high.mZ)), transformedPoint(matrix, Vec(high.mX, high.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(high.mX, low.mY, high.mZ)), transformedPoint(matrix, Vec(high.mX, high.mY, high.mZ)), color, frames);
    queueLine(transformedPoint(matrix, Vec(high.mX, high.mY, low.mZ)), transformedPoint(matrix, Vec(high.mX, high.mY, high.mZ)), color, frames);
}

// 0x8015CE80
void queueCross(const Vec& pos, const Vec4& color, int frames)
{
    queueLine(pos - Vec(0.05f, 0.0f, 0.0f), pos + Vec(0.05f, 0.0f, 0.0f), color, frames);
    queueLine(pos - Vec(0.0f, 0.05f, 0.0f), pos + Vec(0.0f, 0.05f, 0.0f), color, frames);
    queueLine(pos - Vec(0.0f, 0.0f, 0.05f), pos + Vec(0.0f, 0.0f, 0.05f), color, frames);
}

// 0x8015D060
void ageQueuedLines()
{
    // NON-MATCHING: 16 of 67 instructions differ.
    QueuedLine* out = g_queuedLines.begin();
    for (QueuedLine* line = g_queuedLines.begin(); line != g_queuedLines.end(); line++) {
        if (--line->mFramesLeft > 0) {
            *out = *line;
            out++;
        }
    }
    g_queuedLines.erase(out, g_queuedLines.end());
    g_queuedEllipsoids.erase(g_queuedEllipsoids.begin(), g_queuedEllipsoids.end());
}

// 0x8015D4E4
void drawSphere(float radius, const Vec& center, const Vec4& color)
{
    drawEllipsoid(center, Vec(radius, radius, radius), color);
}

// 0x8015D51C
void drawLabel(const Vec& pos, const LabelColor& color, const char* text)
{
    addLabel(getLabels(), pos, text, color, g_labelTransform);
}

// 0x8015D568
void drawQueuedLines()
{
    // NON-MATCHING: largely different code; the original calls drawLine where ours inlines it;
    // ours calls RenderMaterial::apply, RenderMaterial::setMaterialColor, drawPrimitives where the
    // original inlines it; the original's stack frame is 0xa0 bytes smaller; 77 of 96 instructions
    // differ (ours has 48 more), starting before the call to setModelMatrix.
    g_debugMaterial.mFlagBits.mLit = 0;
    setModelMatrix(g_identity, 0);
    for (QueuedLine* line = g_queuedLines.begin(); line != g_queuedLines.end(); line++) {
        drawLine(line->mFrom, line->mTo, line->mColor);
    }
    for (QueuedEllipsoid* ellipsoid = g_queuedEllipsoids.begin(); ellipsoid != g_queuedEllipsoids.end(); ellipsoid++) {
        drawEllipsoid(ellipsoid->mCenter, ellipsoid->mRadii, ellipsoid->mColor);
    }
}

#include "elem/unk_static88.h"
