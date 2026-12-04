#line 2 "c:/ad/jack/src/elem/mud/polytrail.cpp"
// The file name is made up (the original's isn't known).
// Poly trails: a ribbon between two points that move (a sword's edge), kept as a ring of point
// pairs that are trimmed by length and age, subdivided between frames, and drawn as a strip that
// can face the camera. Made by the "polyTrail" node (elem/mud/nodes.cpp); the
// settings' names are real.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <string.h>
#include "elem/thing.h"
#include "elem/mud/renderable.h"
#include "elem/renderthing.h"
#include "elem/mud/sector.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/bent/vallocator.h"
#include "elem/bent/boxtree.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

extern "C" void PSMTX44Concat(const float first[4][4], const float second[4][4], float product[4][4]);
extern Mat g_identity;
extern Vec g_eye;  // the camera's position
extern float g_floatHalf;  // 0.5f
extern float g_floatThree;  // 3.0f

void invertMatrix(const Mat& matrix, Mat& inverse);
void setModelMatrix(const Mat& matrix, int unused);  // loads the model matrix
unsigned long nextPowerOfTwo(unsigned long value);  // above the highest set bit
void removeRenderable(void* graph, Renderable* renderable, const unsigned short* cell);  // takes it out of a cell
void addRenderable(void* graph, Renderable* renderable, const unsigned short* cell);  // puts it in a cell

// Two planes' line (elem/bent/plane.cpp; the plane is in elem/mud/cell.h)
class PlaneVec;  // that file's vector class (the same as Vec)
int intersectPlanes(const Plane& first, const Plane& second, PlaneVec& point, PlaneVec& dir);

// A shader (elem/mud/gameshader.cpp)
class GameShader {
public:
    GameShader();
    ~GameShader() {}
    void fn_80103ECC(const MeshBatch* batch, int pass);  // draws
    void setDef(const void* shader, Renderable* renderable);  // sets it up

    /* 0x000 */ char unk0[0x100];
    /* 0x100 */ int* mDef;
    /* 0x104 */ char unk104[0x8];
    /* 0x10C */ int mSetUp;
    /* 0x110 */ char unk110[0x8];
    /* 0x118 */ InPlaceVector<void*, 10> mShadows;
};

// A point of the trail: both ends
struct TrailPoint {
    /* 0x00 */ Vec mEnds[2];
    /* 0x18 */ float mLength;  // of the trail up to here (from the newest)
    /* 0x1C */ float mTime;  // when it was added
};

// A vertex of the strip
struct TrailVertex {
    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ unsigned long mColor;  // RGBA
    /* 0x1C */ float mU0;  // two sets of texture coordinates
    /* 0x20 */ float mV0;
    /* 0x24 */ float mU1;
    /* 0x28 */ float mV1;
};

// A ring of T whose size is a power of two, from an allocator
template <class T>
class TrailRing {
public:
    TrailRing(VAllocator* allocator)
    {
        mData = 0;
        mFirst = 0;
        mCount = 0;
        mSize = 0;
        mAllocator = allocator;
    }
    ~TrailRing()
    {
        for (unsigned long i = 0; i < mCount; i++) {
            at(i).~T();
        }
        mAllocator->deallocate(mData);
    }
    T& at(unsigned long i) const { return mData[(mFirst + i) & (mSize - 1)]; }
    unsigned long size() const { return mCount; }
    T& back() const { return mData[(mFirst + mCount - 1) & (mSize - 1)]; }  // the last one
    void popBack() { mCount--; }  // drops the last one
    T& front() const { return mData[mFirst]; }  // the first one
    // Makes room for count, keeping the order; 0 if it can't
    int reserve(unsigned long count)
    {
        if (count <= mSize) {
            return 1;
        }
        {
            unsigned long newSize = nextPowerOfTwo(mCount);
            T* data = (T*)mAllocator->allocate(newSize * sizeof(T));
            if (!data) {
                return 0;
            }
            unsigned long end = mFirst + mCount;
            if (end <= mSize) {
                std::uninitialized_copy(mData + mFirst, mData + end, data);
            } else {
                std::uninitialized_copy(mData + mFirst, mData + mSize, data);
                std::uninitialized_copy(mData, mData + (mFirst + mCount - mSize), data + (mSize - mFirst));
            }
            for (unsigned long i = 0; i < mCount; i++) {
                at(i).~T();
            }
            mAllocator->deallocate(mData);
            mData = data;
            mSize = newSize;
            mFirst = 0;
        }
        return 1;
    }
    // Adds one at the front, dropping the last one if there's no room
    void pushFront(const T& value)
    {
        if (!reserve(mCount + 1)) {
            if (!mCount) {
                return;
            }
            mCount--;
        }
        mFirst = (mFirst - 1) & (mSize - 1);
        new (&mData[mFirst]) T(value);
        mCount++;
    }
    /* 0x00 */ T* mData;
    /* 0x04 */ unsigned long mFirst;
    /* 0x08 */ unsigned long mCount;
    /* 0x0C */ unsigned long mSize;
    /* 0x10 */ VAllocator* mAllocator;
};

static std::vector<unsigned short> s_indices;  // the strip's (0 to 0xEF)
static std::vector<TrailVertex> s_vertices;  // the strip's
static SettingHandle s_showPolytrails("show polytrails", 1, 0, 2, 0);
static SettingHandle s_maxSubdivision("max polytrail subdivision", 2, 0, 4, 0);
static SettingHandle s_maxLength("max polytrail length", 100, 0, 2000, 0);

class PolyTrail : public RenderableThing {
public:
    PolyTrail();
    virtual ~PolyTrail();
    virtual void update();
    virtual void fn_80133920(int what, const void* arg);  // draws it

    void fn_8012A224();  // trims it
    void fn_8012A388(const Vec& first, const Vec& second, float time);  // adds a point
    void fn_8012B4C8();  // adds this frame's points
    void setCells(const CellList& cells);
    // 0x8012D294
    void setWidth(float width) { mHalfWidth = width * 0.5f; }
    // 0x8012D2A8
    void setMaxLength(float length) { mMaxLength = length; }
    // 0x8012D2B0
    void setMaxAge(float age) { mMaxAge = age; }
    // 0x8012D2B8
    void setStartColor(const Vec& color) { mStartColor = color; }
    // 0x8012D2D8
    void setEndColor(const Vec& color) { mEndColor = color; }
    // 0x8012D2F8
    void setMinStep(float step) { mMinStep = step; }
    // 0x8012D300
    void setSubdivisions(unsigned char count) { mSubdivisions = count; }
    // 0x8012D308
    void setFacesCamera(unsigned char faces) { mFacesCamera = faces; }
    void setShader(const void* shader);
    void setFollowedMatrix(const Mat& matrix);
    void setMatrix(const Mat& matrix);
    void setTextureAxis(int axis);
    void updateBounds();

    // (0x000 Thing; 0x090 Renderable)
    /* 0x128 */ Mat mMatrix;
    /* 0x168 */ Mat mInverse;
    /* 0x1A8 */ Mat mFollowedMatrix;  // relative to mMatrix
    /* 0x1E8 */ TrailRing<TrailPoint> mPoints;  // the newest first
    /* 0x1FC */ float mHalfWidth;
    /* 0x200 */ float mMaxLength;  // the longest it gets (0: no limit)
    /* 0x204 */ float mMaxAge;  // the oldest a point gets (0: no limit)
    /* 0x208 */ Vec mStartColor;
    /* 0x214 */ Vec mEndColor;
    /* 0x220 */ float mMinStep;  // the shortest distance between points
    /* 0x224 */ char unk224[0x4];
    /* 0x228 */ CellList mCells;  // the cells it is in
    /* 0x234 */ char unk234[0x4];
    /* 0x238 */ unsigned char mTextureAxis;  // what the texture runs along: 6 length, 7 time
    /* 0x239 */ unsigned char mSubdivisions;
    /* 0x23A */ unsigned char mFacesCamera;
    /* 0x23C */ unsigned long mStartFrame;  // the frame the points' times start at
    /* 0x240 */ GameShader mShader;
};

PolyTrail::PolyTrail()
    : mMatrix(g_identity), mInverse(g_identity), mFollowedMatrix(g_identity),
      mPoints(g_sim->unkBC ? (VAllocator*)g_sim->unkBC : 0), mHalfWidth(0.5f), mMaxLength(0.0f), mMaxAge(1.0f),
      mStartColor(1.0f, 1.0f, 1.0f), mEndColor(1.0f, 1.0f, 1.0f), mMinStep(0.001f), mTextureAxis(6), mSubdivisions(0), mFacesCamera(0), mStartFrame(0)
{
    // NON-MATCHING: 72 of 211 instructions differ, starting before the call to __14Class_801049C8.
    scheduleNextFrame(this);
    Renderable::mRenderFlags = 4;
    if (s_indices.empty()) {
        s_indices.resize(0xF0);
        for (int i = 0; i < 0xF0; i++) {
            s_indices[i] = i;
        }
        s_vertices.resize(0xF0);
    }
}

PolyTrail::~PolyTrail()
{
    // NON-MATCHING: 10 of 95 instructions differ (ours has 1 fewer), starting before the call to
    // CellPortalGraph::removeRenderable.
    SimRenderer* r = g_sim->renderer;
    for (const CellId* p = mCells.mData; p != mCells.mEnd; p++) {
        CellId c = *p;
        ((CellPortalGraph*)r->cellGraph)->removeRenderable(this, &c);
    }
}

void PolyTrail::fn_8012A224()
{
    // NON-MATCHING: 36 of 89 instructions differ (ours has 1 fewer).
    if (mMaxLength > 0.0f && mPoints.size() &&
        mPoints.back().mLength - mPoints.front().mLength > mMaxLength) {
        do {
            mPoints.mCount--;
        } while (mPoints.back().mLength - mPoints.front().mLength > mMaxLength);
    }
    if (mMaxAge > 0.0f) {
        float now = (float)(getManager()->mFrame - mStartFrame) * (float)(getManager()->mScaledFrameTime);
        float oldest = now - mMaxAge;
        while (mPoints.size() && mPoints.back().mTime < oldest) {
            mPoints.popBack();
        }
    }
}

// The distance between two points
static inline float pointDistance(const Vec& a, const Vec& b)
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return fastSqrt(x * x + y * y + z * z);
}

void PolyTrail::fn_8012A388(const Vec& a, const Vec& b, float t)
{
    // NON-MATCHING: 13 of 289 instructions differ, starting before the call to nextPowerOfTwo.
    TrailPoint p;
    p.mEnds[0] = a;
    p.mEnds[1] = b;
    p.mTime = t;
    p.mLength = 0.0f;
    if (mPoints.size()) {
        const TrailPoint& f = mPoints.front();
        float d = (pointDistance(p.mEnds[0], f.mEnds[0]) + pointDistance(p.mEnds[1], f.mEnds[1])) * 0.5f;
        if (d < mMinStep) {
            return;
        }
        p.mLength = f.mLength - d;
    }
    if (mPoints.size() > 119) {
        mPoints.popBack();
    }
    mPoints.pushFront(p);
}

// This file's vector arithmetic (jackmain/vecops.h has the game's copies)
static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

static inline float fn_8012A80C_inline(const Vec& a, const Vec& b)
{
    return a.mZ * b.mZ + a.mX * b.mX + a.mY * b.mY;
}

static inline Vec fn_8012A80C_inline2(const Vec& a, const Vec& b)
{
    return Vec(a.mY * b.mZ - a.mZ * b.mY, a.mZ * b.mX - a.mX * b.mZ, a.mX * b.mY - a.mY * b.mX);
}

static inline Vec fn_8012A80C_inline3(const Vec& v)  // normalized
{
    float l = fn_8012A80C_inline(v, v);
    if (0.0f == l) {
        return v;
    }
    float k = fastRsqrt(l);
    return Vec(v.mX * k, v.mY * k, v.mZ * k);
}

static inline Vec fn_8012A80C_inline4(const Vec& a, const Vec& b, float t)  // from a to b
{
    return a + (b - a) * t;
}

static inline Vec fn_8012A80C_inline5(const Vec& v, const Vec& n)  // v without its part along n
{
    float k = fn_8012A80C_inline(v, n) / fn_8012A80C_inline(n, n);
    return Vec(v.mX - n.mX * k, v.mY - n.mY * k, v.mZ - n.mZ * k);
}

static inline Vec fn_8012A80C_inline6(const Vec& p, const Vec& c, const Vec& n)  // p - c without its part along n
{
    float k = (((p.mY - c.mY) * n.mY) + ((p.mX - c.mX) * n.mX) + (p.mZ - c.mZ) * n.mZ) / fn_8012A80C_inline(n, n);
    return Vec(p.mX - c.mX - k * n.mX, p.mY - c.mY - k * n.mY, p.mZ - c.mZ - n.mZ * k);
}

// The plane halfway between two points, facing from y to x
static inline void fn_8012A80C_inline7(Plane& p, const Vec& x, const Vec& y)
{
    Vec mid = (x + y) * 0.5f;
    Vec nrm = (x - y).normalized();
    p.mNormal.mX = nrm.mX;
    p.mNormal.mY = nrm.mY;
    p.mNormal.mZ = nrm.mZ;
    p.mDistance = -fn_8012A80C_inline(nrm, mid);
}

static inline Vec fn_8012A80C_inline9(const Vec& u, float len, const Vec& r)  // u * len - r
{
    return Vec(u.mX * len - r.mX, u.mY * len - r.mY, u.mZ * len - r.mZ);
}

// A point between two: the ends turn around the axis the segments turn around
static void fn_8012A80C(float t, const Vec* a, const Vec* b, Vec* out)
{
    // NON-MATCHING: scheduling, and the second end's locals sit 0x10 lower than the original's
    Vec ea = a[1] - a[0];
    Vec eb = b[1] - b[0];
    Vec n = fn_8012A80C_inline2(ea, eb);
    if (fn_8012A80C_inline(n, n) < 0.01f) {
        out[0] = fn_8012A80C_inline4(a[0], b[0], t);
        out[1] = fn_8012A80C_inline4(a[1], b[1], t);
        return;
    }
    // the segments' ends in the plane through the origin across n
    Vec pa[2];
    Vec pb[2];
    pa[0] = fn_8012A80C_inline5(a[0], n);
    pa[1] = fn_8012A80C_inline5(a[1], n);
    pb[0] = fn_8012A80C_inline5(b[0], n);
    pb[1] = fn_8012A80C_inline5(b[1], n);
    Plane p0;
    fn_8012A80C_inline7(p0, pa[0], pb[0]);
    Plane p1;
    fn_8012A80C_inline7(p1, pa[1], pb[1]);
    Vec c;
    Vec d;
    if (!intersectPlanes(p0, p1, *(PlaneVec*)&c, *(PlaneVec*)&d)) {
        // moves the second ends sideways and tries again, with the same planes
        pb[1] += fn_8012A80C_inline2(n, pb[1] - pb[0]);
        pa[1] += fn_8012A80C_inline2(n, pa[1] - pa[0]);
        if (!intersectPlanes(p0, p1, *(PlaneVec*)&c, *(PlaneVec*)&d)) {
            out[0] = fn_8012A80C_inline4(a[0], b[0], t);
            out[1] = fn_8012A80C_inline4(a[1], b[1], t);
            return;
        }
    }
    Vec ra0 = fn_8012A80C_inline6(a[0], c, n);
    Vec rb0 = fn_8012A80C_inline6(b[0], c, n);
    Vec r0 = fn_8012A80C_inline4(ra0, rb0, t);
    Vec s0 = fn_8012A80C_inline9(r0.normalized(), fastSqrt(fn_8012A80C_inline(ra0, ra0)), r0);
    const Vec lin0 = fn_8012A80C_inline4(a[0], b[0], t);
    out[0] = lin0 + s0;
    Vec ra1 = fn_8012A80C_inline6(a[1], c, n);
    Vec rb1 = fn_8012A80C_inline6(b[1], c, n);
    Vec r1 = fn_8012A80C_inline4(ra1, rb1, t);
    Vec s1 = fn_8012A80C_inline9(r1.normalized(), fastSqrt(fn_8012A80C_inline(ra1, ra1)), r1);
    Vec lin1 = fn_8012A80C_inline4(a[1], b[1], t);
    out[1] = lin1 + s1;
}

// A point transformed by m
static inline Vec fn_8012B4C8_inline(const Mat& m, const Vec& v)
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

// n, at most hi and at least 0
static inline int fn_8012B4C8_inline2(int n, int hi)
{
    int r;
    if (n > 0) {
        r = hi;
        if (r > n) {
            r = n;
        }
    } else {
        r = 0;
    }
    return r;
}

void PolyTrail::fn_8012B4C8()
{
    // NON-MATCHING: 29 of 258 instructions differ (ours has 2 fewer), starting before the call to
    // fn_8012A80C.
    Vec cur[2] = {fn_8012B4C8_inline(mFollowedMatrix, Vec(0.0f, 0.0f, -mHalfWidth)), fn_8012B4C8_inline(mFollowedMatrix, Vec(0.0f, 0.0f, mHalfWidth))};
    float now = (float)(getManager()->mFrame - mStartFrame) * getManager()->mScaledFrameTime;
    AABox box(*(AABox*)this);
    int n = (int)floor(mSubdivisions * getManager()->mScaledFrameTime * 60.0f + 0.5);
    n = fn_8012B4C8_inline2(n, mSubdivisions);
    if (mPoints.size() && n > 0) {
        float t0 = mPoints.front().mTime;
        Vec last[2] = {mPoints.front().mEnds[0], mPoints.front().mEnds[1]};
        Vec p[2];
        for (int i = 0; n > i;) {
            i++;
            float t = (float)i / ((float)n + 1.0f);
            fn_8012A80C(t, last, cur, p);
            fn_8012A388(p[0], p[1], t * (now - t0) + t0);
            box.fn_8017EA60(fn_8012B4C8_inline(mMatrix, p[0]));
            box.fn_8017EA60(fn_8012B4C8_inline(mMatrix, p[1]));
        }
    }
    fn_8012A388(cur[0], cur[1], now);
    box.fn_8017EA60(fn_8012B4C8_inline(mMatrix, cur[0]));
    box.fn_8017EA60(fn_8012B4C8_inline(mMatrix, cur[1]));
    ((BoxTreeLeaf*)this)->setBounds(box);
}

// 0x8012B8D0
// Moves it to the cells' lists in the cell graph
void PolyTrail::setCells(const CellList& cells)
{
    SimRenderer* renderer = g_sim->renderer;
    const CellId* it;
    CellId cell;
    for (it = mCells.mData; it != mCells.end(); it++) {
        cell = *it;
        ((CellPortalGraph*)renderer->cellGraph)->removeRenderable(this, &cell);
    }
    mCells = cells;
    for (it = mCells.mData; it != mCells.end(); it++) {
        cell = *it;
        ((CellPortalGraph*)renderer->cellGraph)->addRenderable(this, &cell);
    }
}

// A color component
static inline unsigned long fn_8012B9B8_inline(float c)
{
    int i = (int)floor(c * 256.0f);
    int r;
    if (i > 0) {
        r = 0xFF;  // compared from a register in the original
        if (r > i) {
            r = i;
        }
    } else {
        r = 0;
    }
    return r;
}

// A color as a vector and an alpha
static inline Vec4 Vec4Of(const Vec& c, float a)
{
    return Vec4(c.mX, c.mY, c.mZ, a);
}

// Packs a color into RGBA8
static inline unsigned long fn_80133920_inline(const Vec4& c)
{
    return fn_8012B9B8_inline(c.mX) << 24 | fn_8012B9B8_inline(c.mY) << 16 | fn_8012B9B8_inline(c.mZ) << 8 |
           fn_8012B9B8_inline(c.mW);
}


// Whether a shader's description moves
static inline int fn_80133920_inline2(const GameShader& s)
{
    return s.mDef && *s.mDef;
}

void PolyTrail::fn_80133920(int what, const void* arg)
{
    // NON-MATCHING: 322 of 536 instructions differ (ours has 5 fewer), starting before the call to
    // PolyTrail::fn_8012A224.
    fn_8012A224();
    if (!s_showPolytrails.getValue()) {
        s_vertices.resize(0);
        s_indices.resize(0);
        return;
    }
    unsigned long count = mPoints.size();
    if (count <= 1) {
        return;
    }
    int axis = mTextureAxis;
    float s0 = ((float*)&mPoints.front())[axis];
    float k = ((float*)&mPoints.back())[axis] - s0;
    if (k != 0.0f) {
        k = 1.0f / k;
    } else {
        k = 1.0f;
    }
    unsigned int last = count - 1;
    int j = (count << 1) - 2;
    for (int i = last; i >= 0; i--, j -= 2) {
        const TrailPoint& p = mPoints.at(i);
        float u = (((const float*)&p)[axis] - s0) * k;
        unsigned long rgba;
        {
            Vec col = mStartColor + (mEndColor - mStartColor) * u;
            rgba = fn_80133920_inline(Vec4(col, 1.0f));
        }
        int ni = i + 1;
        if (ni > last) {
            ni = last;
        }
        int pi = i - 1;
        if (pi < 0) {
            pi = 0;
        }
        const TrailPoint& next = mPoints.at(ni);
        const TrailPoint& prev = mPoints.at(pi);
        Vec a = next.mEnds[0] + next.mEnds[1];
        Vec b = prev.mEnds[0] + prev.mEnds[1];
        Vec along = a - b;
        Vec across = p.mEnds[1] - p.mEnds[0];
        TrailVertex* v = &s_vertices[j];
        if (mFacesCamera) {
            Vec mid = (p.mEnds[0] + p.mEnds[1]) * 0.5f;
            Vec eye = mid - g_eye;
            float half = fastSqrt(across.lengthSquared()) * 0.5f;
            across = fn_8012A80C_inline2(eye, along);
            float l = across.lengthSquared();
            if (l != 0.0f) {
                across *= half * fastRsqrt(l);
            }
            v[0].mPosition = mid - across;
            v[1].mPosition = mid + across;
        } else {
            v[0].mPosition = p.mEnds[0];
            v[1].mPosition = p.mEnds[1];
        }
        Vec nrm = fn_8012A80C_inline2(across, along);
        float nl = nrm.lengthSquared();
        if (nl != 0.0f) {
            nrm *= fastRsqrt(nl);
        }
        v[0].mNormal = nrm;
        v[0].mColor = rgba;
        v[0].mU0 = u;
        v[0].mV0 = 0.0f;
        v[0].mU1 = u;
        v[0].mV1 = 0.0f;
        v[1].mNormal = nrm;
        v[1].mColor = rgba;
        v[1].mU0 = u;
        v[1].mV0 = 1.0f;
        v[1].mU1 = u;
        v[1].mV1 = 1.0f;
    }
    setModelMatrix(mMatrix, 0);
    MeshBatch d;
    d.mFlags = 4;
    d.mVertexCount = count * 2;
    d.mVertexFormat = 0;
    d.mPrimitive = 5;
    d.mIndices = &s_indices[0];
    d.mVertices = &s_vertices[0];
    d.mIndexCount = count * 2;
    if (fn_80133920_inline2(mShader)) {
        mShader.mSetUp = 0;
    }
    mShader.fn_80103ECC(&d, fn_80133748());
}

// 0x8012D310
void PolyTrail::setShader(const void* shader)
{
    mShader.setDef(shader, this);
}

// 0x8012D338
void PolyTrail::setFollowedMatrix(const Mat& matrix)
{
    PSMTX44Concat(matrix.mValues, mInverse.mValues, mFollowedMatrix.mValues);
}

// 0x8012D368
// And its inverse
void PolyTrail::setMatrix(const Mat& matrix)
{
    // The matrix and its inverse through one pointer (the original addresses the inverse from it)
    Mat* matrices = &mMatrix;
    matrices[0] = matrix;
    invertMatrix(matrices[0], matrices[1]);
}

// 0x8012D3FC
void PolyTrail::setTextureAxis(int axis)
{
    switch (axis) {
    case 6:
    case 7:
        mTextureAxis = axis;
        break;
    }
}

// 0x8012D414
// Around its points
void PolyTrail::updateBounds()
{
    AABox box;
    int count = mPoints.size();
    for (int i = 0; i < count; i++) {
        box.fn_8017EA60(mPoints.at(i).mEnds[0]);
        box.fn_8017EA60(mPoints.at(i).mEnds[1]);
    }
    box.fn_8017EBC0(mMatrix, box);
    ((BoxTreeLeaf*)this)->setBounds(box);
}

// 0x8012C218
// Every frame: trims it, makes the lengths relative to the newest point, and moves the time
// base forward every 0xF00 frames
void PolyTrail::update()
{
    scheduleNextFrame(this);
    fn_8012A224();
    updateBounds();
    if (mPoints.size()) {
        float start = mPoints.front().mLength;
        int count = mPoints.size();
        for (int i = 0; i < count; i++) {
            mPoints.at(i).mLength -= start;
        }
    }
    unsigned long frame = getManager()->mFrame;
    if (frame - mStartFrame > 0xF00) {
        float shift = (float)(frame - mStartFrame) * (1.0f / 60.0f);
        int count = mPoints.size();
        for (int i = 0; i < count; i++) {
            mPoints.at(i).mTime -= shift;
        }
        mStartFrame = frame;
    }
}

#include "elem/unk_static48.h"
