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

// A vertex for fn_80166620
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

void fn_80166620(int nIndices, const unsigned short* indices, int nVertices, const void* vertices, int a, int b,
                 int c);  // draws lines (elem/rancid)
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

void fn_8015AE30();

// Sets the material up at startup (no storage: its only member is a zero-length array)
struct DebugMaterialInit {
    DebugMaterialInit() { fn_8015AE30(); }
    /* 0x00 */ char unk0[0];
};
static DebugMaterialInit s_debugMaterialInit;

void fn_8015AE30()
{
    // NON-MATCHING: the same instructions are scheduled in another order near the call to
    // RenderMaterial::setStage.
    g_debugMaterial.fn_801608F4();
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
    g_debugMaterial.fn_801614FC(0);
    fn_80166620(2, indices, 2, vertices, 0, 2, 1);
}

void fn_8015AFBC(const AABox& b, const Vec4& c, const Mat& m)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 198 of 275 instructions differ
    // (ours has 15 fewer), starting before the call to RenderMaterial::setMaterialColor.
    const Vec& lo = b.getMin();
    const Vec& hi = b.getMax();
    if (!b.isEmpty()) {
        g_debugMaterial.setMaterialColor(c);
        DebugVertex v[8] = {
            DebugVertex(transformedPoint(m, Vec(lo.mX, lo.mY, lo.mZ))),
            DebugVertex(transformedPoint(m, Vec(lo.mX, hi.mY, lo.mZ))),
            DebugVertex(transformedPoint(m, Vec(hi.mX, hi.mY, lo.mZ))),
            DebugVertex(transformedPoint(m, Vec(hi.mX, lo.mY, lo.mZ))),
            DebugVertex(transformedPoint(m, Vec(lo.mX, lo.mY, hi.mZ))),
            DebugVertex(transformedPoint(m, Vec(lo.mX, hi.mY, hi.mZ))),
            DebugVertex(transformedPoint(m, Vec(hi.mX, hi.mY, hi.mZ))),
            DebugVertex(transformedPoint(m, Vec(hi.mX, lo.mY, hi.mZ))),
        };
        unsigned short idx[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
        g_debugMaterial.fn_801614FC(0);
        fn_80166620(0x18, idx, 8, v, 0, 2, 1);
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

void fn_8015B408(const Vec& c, const Vec& r, const Vec4& color)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 123 of 407 instructions differ
    // (ours has 4 fewer), starting before the call to sinf.
    DebugVertex v[3][16];
    unsigned short idx[3][32];
    for (int i = 0; i < 16; i++) {
        float a = 6.2831855f * ((float)i) * 0.0625f;
        float s = sinf(a);
        float co = cosf(a);
        v[0][i] = DebugVertex((r * Vec(co, s, 0.0f)) + c, (Vec(co, s, 0.0f) / r).normalized());
        v[1][i] = DebugVertex(c + Vec(0.0f, co, s) * r, (Vec(0.0f, co, s) / r).normalized());
        v[2][i] = DebugVertex(c + Vec(s, 0.0f, co) * r, (Vec(s, 0.0f, co) / r).normalized());
        int j = (i + 1) % 16;
        idx[0][i * 2] = i;
        (*(idx + 0))[i * 2 + 1] = j;
        idx[1][i * 2] = i + 16;
        (*(idx + 1))[i * 2 + 1] = j + 16;
        idx[2][i * 2] = i + 32;
        (*(idx + 2))[i * 2 + 1] = j + 32;
    }
    g_debugMaterial.setMaterialColor(color);
    g_debugMaterial.fn_801614FC(0);
    fn_80166620(0x60, idx[0], 0x30, v[0], 0, 2, 1);
}

void fn_8015BA64(const Vec& p, const Vec4& c)
{
    // NON-MATCHING: the original's stack frame is 0x18 bytes larger; 124 of 132 instructions differ
    // (ours has 11 fewer), starting before the call to RenderMaterial::setMaterialColor.
    g_debugMaterial.setMaterialColor(c);
    DebugVertex v[6] = {
        Vec(p.mX - 0.05f, p.mY, p.mZ), Vec(p.mX + 0.05f, p.mY, p.mZ),
        Vec(p.mX, p.mY - 0.05f, p.mZ), Vec(p.mX, p.mY + 0.05f, p.mZ),
        Vec(p.mX, p.mY, p.mZ - 0.05f), Vec(p.mX, p.mY, p.mZ + 0.05f),
    };
    unsigned short idx[6] = {0, 1, 2, 3, 4, 5};
    g_debugMaterial.fn_801614FC(0);
    fn_80166620(6, idx, 6, v, 0, 2, 0);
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

void fn_8015C718(const AABox& b, const Vec4& c, const Mat& m, int frames)
{
    // NON-MATCHING: 160 of 474 instructions differ, starting before the call to transformPoint.
    if (b.mMin.mX > b.mMax.mX) {
        return;
    }
    Vec lo(b.mMin);
    Vec hi(b.mMax);
    queueLine(transformedPoint(m, Vec(lo.mX, lo.mY, lo.mZ)), transformedPoint(m, Vec(lo.mX, lo.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, lo.mY, lo.mZ)), transformedPoint(m, Vec(lo.mX, hi.mY, lo.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, lo.mY, lo.mZ)), transformedPoint(m, Vec(hi.mX, lo.mY, lo.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, lo.mY, hi.mZ)), transformedPoint(m, Vec(lo.mX, hi.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, lo.mY, hi.mZ)), transformedPoint(m, Vec(hi.mX, lo.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, hi.mY, lo.mZ)), transformedPoint(m, Vec(lo.mX, hi.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, hi.mY, lo.mZ)), transformedPoint(m, Vec(hi.mX, hi.mY, lo.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(hi.mX, lo.mY, lo.mZ)), transformedPoint(m, Vec(hi.mX, lo.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(hi.mX, lo.mY, lo.mZ)), transformedPoint(m, Vec(hi.mX, hi.mY, lo.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(lo.mX, hi.mY, hi.mZ)), transformedPoint(m, Vec(hi.mX, hi.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(hi.mX, lo.mY, hi.mZ)), transformedPoint(m, Vec(hi.mX, hi.mY, hi.mZ)), c, frames);
    queueLine(transformedPoint(m, Vec(hi.mX, hi.mY, lo.mZ)), transformedPoint(m, Vec(hi.mX, hi.mY, hi.mZ)), c, frames);
}

// 0x8015CE80
void queueCross(const Vec& pos, const Vec4& color, int frames)
{
    queueLine(pos - Vec(0.05f, 0.0f, 0.0f), pos + Vec(0.05f, 0.0f, 0.0f), color, frames);
    queueLine(pos - Vec(0.0f, 0.05f, 0.0f), pos + Vec(0.0f, 0.05f, 0.0f), color, frames);
    queueLine(pos - Vec(0.0f, 0.0f, 0.05f), pos + Vec(0.0f, 0.0f, 0.05f), color, frames);
}

void fn_8015D060()
{
    // NON-MATCHING: 16 of 67 instructions differ.
    QueuedLine* out = g_queuedLines.begin();
    for (QueuedLine* p = g_queuedLines.begin(); p != g_queuedLines.end(); p++) {
        if (--p->mFramesLeft > 0) {
            *out = *p;
            out++;
        }
    }
    g_queuedLines.erase(out, g_queuedLines.end());
    g_queuedEllipsoids.erase(g_queuedEllipsoids.begin(), g_queuedEllipsoids.end());
}

// 0x8015D4E4
void drawSphere(float radius, const Vec& center, const Vec4& color)
{
    fn_8015B408(center, Vec(radius, radius, radius), color);
}

// 0x8015D51C
void drawLabel(const Vec& pos, const LabelColor& color, const char* text)
{
    addLabel(getLabels(), pos, text, color, g_labelTransform);
}

void fn_8015D568()
{
    // NON-MATCHING: largely different code; the original calls drawLine where ours inlines it;
    // ours calls RenderMaterial::fn_801614FC, RenderMaterial::setMaterialColor, fn_80166620 where the
    // original inlines it; the original's stack frame is 0xa0 bytes smaller; 77 of 96 instructions
    // differ (ours has 48 more), starting before the call to setModelMatrix.
    g_debugMaterial.mFlagBits.mLit = 0;
    setModelMatrix(g_identity, 0);
    for (QueuedLine* l = g_queuedLines.begin(); l != g_queuedLines.end(); l++) {
        drawLine(l->mFrom, l->mTo, l->mColor);
    }
    for (QueuedEllipsoid* s = g_queuedEllipsoids.begin(); s != g_queuedEllipsoids.end(); s++) {
        fn_8015B408(s->mCenter, s->mRadii, s->mColor);
    }
}

#include "elem/unk_static88.h"
