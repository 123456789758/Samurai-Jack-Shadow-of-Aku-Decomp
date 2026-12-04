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
    void drawBatch(const MeshBatch* batch, int pass);  // draws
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
    virtual void drawBasic(int what, const void* arg);  // draws it

    void trim();  // trims it
    void addPoint(const Vec& first, const Vec& second, float time);  // adds a point
    void addFramePoints();  // adds this frame's points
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

// 0x80129D5C
PolyTrail::PolyTrail()
    : mMatrix(g_identity), mInverse(g_identity), mFollowedMatrix(g_identity),
      mPoints(g_sim->mEffectAllocator ? (VAllocator*)g_sim->mEffectAllocator : 0), mHalfWidth(0.5f), mMaxLength(0.0f), mMaxAge(1.0f),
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

// 0x8012A0A8
PolyTrail::~PolyTrail()
{
    // NON-MATCHING: 10 of 95 instructions differ (ours has 1 fewer), starting before the call to
    // CellPortalGraph::removeRenderable.
    SimRenderer* renderer = g_sim->renderer;
    for (const CellId* it = mCells.mData; it != mCells.mEnd; it++) {
        CellId cell = *it;
        ((CellPortalGraph*)renderer->cellGraph)->removeRenderable(this, &cell);
    }
}

// 0x8012A224
void PolyTrail::trim()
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
static inline float pointDistance(const Vec& left, const Vec& right)
{
    float deltaX = left.mX - right.mX;
    float deltaY = left.mY - right.mY;
    float deltaZ = left.mZ - right.mZ;
    return fastSqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
}

// 0x8012A388
void PolyTrail::addPoint(const Vec& end0, const Vec& end1, float time)
{
    // NON-MATCHING: 13 of 289 instructions differ, starting before the call to nextPowerOfTwo.
    TrailPoint point;
    point.mEnds[0] = end0;
    point.mEnds[1] = end1;
    point.mTime = time;
    point.mLength = 0.0f;
    if (mPoints.size()) {
        const TrailPoint& first = mPoints.front();
        float step = (pointDistance(point.mEnds[0], first.mEnds[0]) + pointDistance(point.mEnds[1], first.mEnds[1])) * 0.5f;
        if (step < mMinStep) {
            return;
        }
        point.mLength = first.mLength - step;
    }
    if (mPoints.size() > 119) {
        mPoints.popBack();
    }
    mPoints.pushFront(point);
}

// This file's vector arithmetic (jackmain/vecops.h has the game's copies)
static inline Vec operator+(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

static inline Vec operator-(const Vec& left, const Vec& right)
{
    return Vec(left.mX - right.mX, left.mY - right.mY, left.mZ - right.mZ);
}

static inline float dotOf(const Vec& left, const Vec& right)
{
    return left.mZ * right.mZ + left.mX * right.mX + left.mY * right.mY;
}

static inline Vec crossOf(const Vec& left, const Vec& right)
{
    return Vec(left.mY * right.mZ - left.mZ * right.mY, left.mZ * right.mX - left.mX * right.mZ, left.mX * right.mY - left.mY * right.mX);
}

static inline Vec normalizedOf(const Vec& vec)  // normalized
{
    float lengthSq = dotOf(vec, vec);
    if (0.0f == lengthSq) {
        return vec;
    }
    float scale = fastRsqrt(lengthSq);
    return Vec(vec.mX * scale, vec.mY * scale, vec.mZ * scale);
}

static inline Vec lerpVec(const Vec& from, const Vec& to, float frac)  // from a to b
{
    return from + (to - from) * frac;
}

static inline Vec withoutAlong(const Vec& vec, const Vec& normal)  // v without its part along n
{
    float scale = dotOf(vec, normal) / dotOf(normal, normal);
    return Vec(vec.mX - normal.mX * scale, vec.mY - normal.mY * scale, vec.mZ - normal.mZ * scale);
}

static inline Vec offsetWithoutAlong(const Vec& point, const Vec& center, const Vec& normal)  // p - c without its part along n
{
    float scale = (((point.mY - center.mY) * normal.mY) + ((point.mX - center.mX) * normal.mX) + (point.mZ - center.mZ) * normal.mZ) / dotOf(normal, normal);
    return Vec(point.mX - center.mX - scale * normal.mX, point.mY - center.mY - scale * normal.mY, point.mZ - center.mZ - normal.mZ * scale);
}

// The plane halfway between two points, facing from y to x
static inline void halfwayPlane(Plane& plane, const Vec& from, const Vec& to)
{
    Vec mid = (from + to) * 0.5f;
    Vec nrm = (from - to).normalized();
    plane.mNormal.mX = nrm.mX;
    plane.mNormal.mY = nrm.mY;
    plane.mNormal.mZ = nrm.mZ;
    plane.mDistance = -dotOf(nrm, mid);
}

static inline Vec scaledMinus(const Vec& dir, float len, const Vec& sub)  // u * len - r
{
    return Vec(dir.mX * len - sub.mX, dir.mY * len - sub.mY, dir.mZ * len - sub.mZ);
}

// 0x8012A80C
// A point between two: the ends turn around the axis the segments turn around
static void midPoint(float frac, const Vec* first, const Vec* second, Vec* out)
{
    // NON-MATCHING: scheduling, and the second end's locals sit 0x10 lower than the original's
    Vec firstEdge = first[1] - first[0];
    Vec secondEdge = second[1] - second[0];
    Vec normal = crossOf(firstEdge, secondEdge);
    if (dotOf(normal, normal) < 0.01f) {
        out[0] = lerpVec(first[0], second[0], frac);
        out[1] = lerpVec(first[1], second[1], frac);
        return;
    }
    // the segments' ends in the plane through the origin across n
    Vec firstFlat[2];
    Vec secondFlat[2];
    firstFlat[0] = withoutAlong(first[0], normal);
    firstFlat[1] = withoutAlong(first[1], normal);
    secondFlat[0] = withoutAlong(second[0], normal);
    secondFlat[1] = withoutAlong(second[1], normal);
    Plane plane0;
    halfwayPlane(plane0, firstFlat[0], secondFlat[0]);
    Plane plane1;
    halfwayPlane(plane1, firstFlat[1], secondFlat[1]);
    Vec axisPoint;
    Vec axisDir;
    if (!intersectPlanes(plane0, plane1, *(PlaneVec*)&axisPoint, *(PlaneVec*)&axisDir)) {
        // moves the second ends sideways and tries again, with the same planes
        secondFlat[1] += crossOf(normal, secondFlat[1] - secondFlat[0]);
        firstFlat[1] += crossOf(normal, firstFlat[1] - firstFlat[0]);
        if (!intersectPlanes(plane0, plane1, *(PlaneVec*)&axisPoint, *(PlaneVec*)&axisDir)) {
            out[0] = lerpVec(first[0], second[0], frac);
            out[1] = lerpVec(first[1], second[1], frac);
            return;
        }
    }
    Vec firstRad0 = offsetWithoutAlong(first[0], axisPoint, normal);
    Vec secondRad0 = offsetWithoutAlong(second[0], axisPoint, normal);
    Vec radial0 = lerpVec(firstRad0, secondRad0, frac);
    Vec shift0 = scaledMinus(radial0.normalized(), fastSqrt(dotOf(firstRad0, firstRad0)), radial0);
    const Vec lin0 = lerpVec(first[0], second[0], frac);
    out[0] = lin0 + shift0;
    Vec firstRad1 = offsetWithoutAlong(first[1], axisPoint, normal);
    Vec secondRad1 = offsetWithoutAlong(second[1], axisPoint, normal);
    Vec radial1 = lerpVec(firstRad1, secondRad1, frac);
    Vec shift1 = scaledMinus(radial1.normalized(), fastSqrt(dotOf(firstRad1, firstRad1)), radial1);
    Vec lin1 = lerpVec(first[1], second[1], frac);
    out[1] = lin1 + shift1;
}

// A point transformed by m
static inline Vec transformedPoint(const Mat& matrix, const Vec& vec)
{
    Vec result;
    transformPoint(matrix, vec, result);
    return result;
}

// n, at most hi and at least 0
static inline int clampCount(int count, int high)
{
    int result;
    if (count > 0) {
        result = high;
        if (result > count) {
            result = count;
        }
    } else {
        result = 0;
    }
    return result;
}

// 0x8012B4C8
void PolyTrail::addFramePoints()
{
    // NON-MATCHING: 29 of 258 instructions differ (ours has 2 fewer), starting before the call to
    // midPoint.
    Vec cur[2] = {transformedPoint(mFollowedMatrix, Vec(0.0f, 0.0f, -mHalfWidth)), transformedPoint(mFollowedMatrix, Vec(0.0f, 0.0f, mHalfWidth))};
    float now = (float)(getManager()->mFrame - mStartFrame) * getManager()->mScaledFrameTime;
    AABox box(*(AABox*)this);
    int count = (int)floor(mSubdivisions * getManager()->mScaledFrameTime * 60.0f + 0.5);
    count = clampCount(count, mSubdivisions);
    if (mPoints.size() && count > 0) {
        float lastTime = mPoints.front().mTime;
        Vec last[2] = {mPoints.front().mEnds[0], mPoints.front().mEnds[1]};
        Vec mid[2];
        for (int i = 0; count > i;) {
            i++;
            float frac = (float)i / ((float)count + 1.0f);
            midPoint(frac, last, cur, mid);
            addPoint(mid[0], mid[1], frac * (now - lastTime) + lastTime);
            box.addPoint(transformedPoint(mMatrix, mid[0]));
            box.addPoint(transformedPoint(mMatrix, mid[1]));
        }
    }
    addPoint(cur[0], cur[1], now);
    box.addPoint(transformedPoint(mMatrix, cur[0]));
    box.addPoint(transformedPoint(mMatrix, cur[1]));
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
static inline unsigned long colorComp(float value)
{
    int i = (int)floor(value * 256.0f);
    int result;
    if (i > 0) {
        result = 0xFF;  // compared from a register in the original
        if (result > i) {
            result = i;
        }
    } else {
        result = 0;
    }
    return result;
}

// A color as a vector and an alpha
static inline Vec4 Vec4Of(const Vec& color, float alpha)
{
    return Vec4(color.mX, color.mY, color.mZ, alpha);
}

// Packs a color into RGBA8
static inline unsigned long packRGBA8(const Vec4& color)
{
    return colorComp(color.mX) << 24 | colorComp(color.mY) << 16 | colorComp(color.mZ) << 8 |
           colorComp(color.mW);
}


// Whether a shader's description moves
static inline int shaderMoves(const GameShader& shader)
{
    return shader.mDef && *shader.mDef;
}

// 0x8012B9B8
void PolyTrail::drawBasic(int what, const void* arg)
{
    // NON-MATCHING: 322 of 536 instructions differ (ours has 5 fewer), starting before the call to
    // PolyTrail::trim.
    trim();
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
    float start = ((float*)&mPoints.front())[axis];
    float scale = ((float*)&mPoints.back())[axis] - start;
    if (scale != 0.0f) {
        scale = 1.0f / scale;
    } else {
        scale = 1.0f;
    }
    unsigned int last = count - 1;
    int vertex = (count << 1) - 2;
    for (int i = last; i >= 0; i--, vertex -= 2) {
        const TrailPoint& point = mPoints.at(i);
        float texU = (((const float*)&point)[axis] - start) * scale;
        unsigned long rgba;
        {
            Vec col = mStartColor + (mEndColor - mStartColor) * texU;
            rgba = packRGBA8(Vec4(col, 1.0f));
        }
        int nextIndex = i + 1;
        if (nextIndex > last) {
            nextIndex = last;
        }
        int prevIndex = i - 1;
        if (prevIndex < 0) {
            prevIndex = 0;
        }
        const TrailPoint& next = mPoints.at(nextIndex);
        const TrailPoint& prev = mPoints.at(prevIndex);
        Vec nextSum = next.mEnds[0] + next.mEnds[1];
        Vec prevSum = prev.mEnds[0] + prev.mEnds[1];
        Vec along = nextSum - prevSum;
        Vec across = point.mEnds[1] - point.mEnds[0];
        TrailVertex* verts = &s_vertices[vertex];
        if (mFacesCamera) {
            Vec mid = (point.mEnds[0] + point.mEnds[1]) * 0.5f;
            Vec eye = mid - g_eye;
            float half = fastSqrt(across.lengthSquared()) * 0.5f;
            across = crossOf(eye, along);
            float acrossSq = across.lengthSquared();
            if (acrossSq != 0.0f) {
                across *= half * fastRsqrt(acrossSq);
            }
            verts[0].mPosition = mid - across;
            verts[1].mPosition = mid + across;
        } else {
            verts[0].mPosition = point.mEnds[0];
            verts[1].mPosition = point.mEnds[1];
        }
        Vec nrm = crossOf(across, along);
        float normalSq = nrm.lengthSquared();
        if (normalSq != 0.0f) {
            nrm *= fastRsqrt(normalSq);
        }
        verts[0].mNormal = nrm;
        verts[0].mColor = rgba;
        verts[0].mU0 = texU;
        verts[0].mV0 = 0.0f;
        verts[0].mU1 = texU;
        verts[0].mV1 = 0.0f;
        verts[1].mNormal = nrm;
        verts[1].mColor = rgba;
        verts[1].mU0 = texU;
        verts[1].mV0 = 1.0f;
        verts[1].mU1 = texU;
        verts[1].mV1 = 1.0f;
    }
    setModelMatrix(mMatrix, 0);
    MeshBatch batch;
    batch.mFlags = 4;
    batch.mVertexCount = count * 2;
    batch.mVertexFormat = 0;
    batch.mPrimitive = 5;
    batch.mIndices = &s_indices[0];
    batch.mVertices = &s_vertices[0];
    batch.mIndexCount = count * 2;
    if (shaderMoves(mShader)) {
        mShader.mSetUp = 0;
    }
    mShader.drawBatch(&batch, needsClipping());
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
        box.addPoint(mPoints.at(i).mEnds[0]);
        box.addPoint(mPoints.at(i).mEnds[1]);
    }
    box.transformBy(mMatrix, box);
    ((BoxTreeLeaf*)this)->setBounds(box);
}

// 0x8012C218
// Every frame: trims it, makes the lengths relative to the newest point, and moves the time
// base forward every 0xF00 frames
void PolyTrail::update()
{
    scheduleNextFrame(this);
    trim();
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
