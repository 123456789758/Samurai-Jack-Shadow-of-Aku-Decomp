#line 2 "c:/ad/jack/src/elem/curves.cpp"
// The file name is made up (the original's isn't known).
// Animation curves: keys (time, value, tangents) interpolated as Hermite curves (an infinite
// out-tangent makes a step), with what happens before the first key and after the last one
// (constant, linear, cycle, cycle with offset, oscillate); and the index of a resource file. The
// names are made up; the unmatched samplers and their helpers keep their address names.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('i', 'n', 'd', 'x'), 4, 8);

struct CurveKey {
    /* 0x00 */ float mTime;
    /* 0x04 */ float mValue;
    /* 0x08 */ float mInTangent;
    /* 0x0C */ float mOutTangent;  // infinite: a step
};

// The keys of a curve: their number and where they are (self-relative)
struct CurveKeys {
    CurveKey* begin() const { return (CurveKey*)((char*)&mOffset + mOffset); }
    const CurveKey& operator[](int i) const { return begin()[i]; }

    union {
        /* 0x0 */ int mCount;
        /* 0x0 */ float mValue;  // a static curve's value
    };
    /* 0x4 */ int mOffset;
};

struct Curve {
    ~Curve();

    // before the first key: 0 constant, 1 linear, 2 cycle, 3 cycle with offset, 4 oscillate
    /* 0x0 */ unsigned char mPreInfinity;
    /* 0x1 */ unsigned char mPostInfinity;  // after the last key
    /* 0x2 */ unsigned char mStatic;  // mKeys.mValue is the value
    /* 0x3 */ unsigned char unk3;
    /* 0x4 */ CurveKeys mKeys;
};

static inline int fn_8016EB18_inline2(float f)  // finite
{
    if ((int)((*(unsigned long*)&f & 0x7F800000) + 0x80800000) >= 0) {
        return 0;
    }
    return 1;
}

// a Hermite curve between two keys
static inline float fn_8016EB18_inline3(const CurveKeys& k, int i, float t)
{
    if (k[i].mOutTangent > 3.4028235e38f) {
        return k[i].mValue;
    }
    float dt = k[i + 1].mTime - k[i].mTime;
    const float m0 = dt * k[i].mOutTangent;
    float m1 = k[i + 1].mInTangent * dt;
    float s = (t - k[i].mTime) / dt;
    float d = k[i].mValue - k[i + 1].mValue;
    float m = m0;
    if (fn_8016EB18_inline2(m1)) {
        m = m0 + m1;
    }
    return (((d + d + m) * s + ((d * -3.0f - m) - m0)) * s + m0) * s + k[i].mValue;
}

// the key before t
static inline int fn_8016EB18_inline4(const CurveKeys& k, int n, float t)
{
    int lo = 0;
    int hi = n - 2;
    for (; lo < hi; ) {
        int mid = (lo + hi + 1) >> 1;
        if (t >= k[mid].mTime) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    return lo;
}

float fn_8016EB18(float t, const Curve* c, int* hint)
{
    // NON-MATCHING: 130 of 316 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (c->mStatic) {
        return c->mKeys.mValue;
    }
    int n = c->mKeys.mCount;
    float t0 = c->mKeys[0].mTime;
    float t1 = c->mKeys[n - 1].mTime;
    float offset = 0.0f;
    if (t <= t0) {
        switch (c->mPreInfinity) {
        case 0:
            return c->mKeys[0].mValue;
        case 1:
            return (t - t0) * c->mKeys[0].mInTangent + c->mKeys[0].mValue;
        case 2: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            t = f + t0;
            break;
        }
        case 3: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (0.0f > f) {
                f += r;
            }
            float u = f + t0;
            offset = ((t - u) / r) * (c->mKeys[n - 1].mValue - c->mKeys[0].mValue);
            t = u;
            break;
        }
        case 4: {
            float r = t1 - t0;
            float r2 = r + r;
            float f = fmodf(t - t0, r2);
            if (f < 0.0f) {
                f += r2;
            }
            if (f == r) {
                return c->mKeys[n - 1].mValue;
            }
            if (f < r) {
                t = t0 + f;
            } else {
                t = t0 + r2 - f;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    if (t >= t1) {
        switch (c->mPostInfinity) {
        case 0:
            return c->mKeys[n - 1].mValue;
        case 1: {
            float m = c->mKeys[n - 1].mOutTangent;
            if (!fn_8016EB18_inline2(m)) {
                m = 0.0f;
            }
            return (t - t1) * m + c->mKeys[n - 1].mValue;
        }
        case 2: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            t = f + t0;
            break;
        }
        case 3: {
            float r = t1 - t0;
            float f = fmodf(t - t0, r);
            if (f < 0.0f) {
                f += r;
            }
            float u = f + t0;
            offset = (t - u) / r * (c->mKeys[n - 1].mValue - c->mKeys[0].mValue);
            t = u;
            break;
        }
        case 4: {
            float r = t1 - t0;
            float r2 = r + r;
            float f = fmodf(t - t0, r2);
            if (f < 0.0f) {
                f += r2;
            }
            if (r == f) {
                return c->mKeys[n - 1].mValue;
            }
            if (r > f) {
                t = t0 + f;
            } else {
                t = t0 + r2 - f;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    int i = *hint;
    if (i < 0 || i + 1 >= n || t < c->mKeys[i].mTime || t >= c->mKeys[i + 1].mTime) {
        if (i + 2 >= n || t < c->mKeys[i + 1].mTime || t >= c->mKeys[i + 2].mTime) {
            i = fn_8016EB18_inline4(c->mKeys, n, t);
        } else {
            i++;
        }
        *hint = i;
    }
    return fn_8016EB18_inline3(c->mKeys, i, t) + offset;
}

float fn_8016F004(float t, const Curve* c, int* hint)
{
    // NON-MATCHING: 38 of 106 instructions differ (ours has 1 more).
    int n = c->mKeys.mCount;
    if (t == c->mKeys[n - 1].mTime) {
        return c->mKeys[n - 1].mValue;
    }
    int i = *hint;
    if (t >= c->mKeys[i + 1].mTime || t < c->mKeys[i].mTime) {
        if ((i + 2) == n || t < c->mKeys[i + 1].mTime || t >= c->mKeys[i + 2].mTime) {
            i = fn_8016EB18_inline4(c->mKeys, n, t);
        } else {
            i++;
        }
        *hint = i;
    }
    return fn_8016EB18_inline3(c->mKeys, i, t);
}

float fn_8016F1A8(float t, const Curve* c)
{
    // NON-MATCHING: 34 of 81 instructions differ.
    if (c->mStatic) {
        return c->mKeys.mValue;
    }
    int n = c->mKeys.mCount;
    if (t == c->mKeys[n - 1].mTime) {
        return c->mKeys[n - 1].mValue;
    }
    int i = fn_8016EB18_inline4(c->mKeys, n, t);
    return fn_8016EB18_inline3(c->mKeys, i, t);
}

// 0x8016F2EC
Curve* copyCurve(const Curve* src)
{
    Curve* copy = new Curve;
    if (!copy) {
        return 0;
    }
    const CurveKeys* srcKeys = &src->mKeys;
    CurveKey* keys = new CurveKey[srcKeys->mCount];
    if (!keys) {
        delete copy;
        return 0;
    }
    *copy = *src;
    memcpy(keys, srcKeys->begin(), srcKeys->mCount * sizeof(CurveKey));
    __typeof__(copy->mKeys)& copyKeys = copy->mKeys;
    copyKeys.mOffset = (char*)keys - (char*)&copyKeys.mOffset;
    return copy;
}

// 0x8016F3A0
Curve::~Curve()
{
    if (mKeys.begin()) {
        delete[] mKeys.begin();
    }
}

// The index of a resource file: entries sorted by name
// An index entry: its name (self-relative) and what it names
struct IndexEntry {
    const char* getName() const { return (const char*)&mName + mName; }

    /* 0x0 */ int mName;  // self-relative
    /* 0x4 */ char unk4[0x8];  // the type and the data (elem/streamedmusic.cpp)
};

struct ResourceIndex {
    const IndexEntry* begin() const { return (const IndexEntry*)((const char*)&mOffset + mOffset); }
    const IndexEntry& operator[](int i) const { return begin()[i]; }

    /* 0x0 */ int mCount;
    /* 0x4 */ int mOffset;  // self-relative
};

// 0x8016F43C
// A binary search
void* findIndexEntry(const ResourceIndex* index, const char* name)
{
    int lo = 0;
    int hi = index->mCount;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        int order = strcmp(name, (*index)[mid].getName());
        if (order == 0) {
            return (void*)&(*index)[mid];
        }
        if (order > 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return 0;
}
