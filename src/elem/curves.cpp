#line 2 "c:/ad/jack/src/elem/curves.cpp"
// The file name is made up (the original's isn't known).
// Animation curves: keys (time, value, tangents) interpolated as Hermite curves (an infinite
// out-tangent makes a step), with what happens before the first key and after the last one
// (constant, linear, cycle, cycle with offset, oscillate); and the index of a resource file. The
// names are made up.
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

static inline int isFinite(float value)  // finite
{
    if ((int)((*(unsigned long*)&value & 0x7F800000) + 0x80800000) >= 0) {
        return 0;
    }
    return 1;
}

// a Hermite curve between two keys
static inline float hermite(const CurveKeys& keys, int i, float time)
{
    if (keys[i].mOutTangent > 3.4028235e38f) {
        return keys[i].mValue;
    }
    float span = keys[i + 1].mTime - keys[i].mTime;
    const float outSlope = span * keys[i].mOutTangent;
    float inSlope = keys[i + 1].mInTangent * span;
    float frac = (time - keys[i].mTime) / span;
    float rise = keys[i].mValue - keys[i + 1].mValue;
    float slopes = outSlope;
    if (isFinite(inSlope)) {
        slopes = outSlope + inSlope;
    }
    return (((rise + rise + slopes) * frac + ((rise * -3.0f - slopes) - outSlope)) * frac + outSlope) * frac + keys[i].mValue;
}

// the key before t
static inline int keyBefore(const CurveKeys& keys, int count, float time)
{
    int low = 0;
    int high = count - 2;
    for (; low < high; ) {
        int mid = (low + high + 1) >> 1;
        if (time >= keys[mid].mTime) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    return low;
}

// 0x8016EB18
float sampleHermite(float time, const Curve* curve, int* hint)
{
    // NON-MATCHING: 130 of 316 instructions differ (ours has 1 more), starting before the call to
    // fmodf.
    if (curve->mStatic) {
        return curve->mKeys.mValue;
    }
    int count = curve->mKeys.mCount;
    float start = curve->mKeys[0].mTime;
    float end = curve->mKeys[count - 1].mTime;
    float offset = 0.0f;
    if (time <= start) {
        switch (curve->mPreInfinity) {
        case 0:
            return curve->mKeys[0].mValue;
        case 1:
            return (time - start) * curve->mKeys[0].mInTangent + curve->mKeys[0].mValue;
        case 2: {
            float span = end - start;
            float phase = fmodf(time - start, span);
            if (phase < 0.0f) {
                phase += span;
            }
            time = phase + start;
            break;
        }
        case 3: {
            float span = end - start;
            float phase = fmodf(time - start, span);
            if (0.0f > phase) {
                phase += span;
            }
            float wrapped = phase + start;
            offset = ((time - wrapped) / span) * (curve->mKeys[count - 1].mValue - curve->mKeys[0].mValue);
            time = wrapped;
            break;
        }
        case 4: {
            float span = end - start;
            float span2 = span + span;
            float phase = fmodf(time - start, span2);
            if (phase < 0.0f) {
                phase += span2;
            }
            if (phase == span) {
                return curve->mKeys[count - 1].mValue;
            }
            if (phase < span) {
                time = start + phase;
            } else {
                time = start + span2 - phase;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    if (time >= end) {
        switch (curve->mPostInfinity) {
        case 0:
            return curve->mKeys[count - 1].mValue;
        case 1: {
            float slope = curve->mKeys[count - 1].mOutTangent;
            if (!isFinite(slope)) {
                slope = 0.0f;
            }
            return (time - end) * slope + curve->mKeys[count - 1].mValue;
        }
        case 2: {
            float span = end - start;
            float phase = fmodf(time - start, span);
            if (phase < 0.0f) {
                phase += span;
            }
            time = phase + start;
            break;
        }
        case 3: {
            float span = end - start;
            float phase = fmodf(time - start, span);
            if (phase < 0.0f) {
                phase += span;
            }
            float wrapped = phase + start;
            offset = (time - wrapped) / span * (curve->mKeys[count - 1].mValue - curve->mKeys[0].mValue);
            time = wrapped;
            break;
        }
        case 4: {
            float span = end - start;
            float span2 = span + span;
            float phase = fmodf(time - start, span2);
            if (phase < 0.0f) {
                phase += span2;
            }
            if (span == phase) {
                return curve->mKeys[count - 1].mValue;
            }
            if (span > phase) {
                time = start + phase;
            } else {
                time = start + span2 - phase;
            }
            break;
        }
        default:
            return 0.0f;
        }
    }
    int i = *hint;
    if (i < 0 || i + 1 >= count || time < curve->mKeys[i].mTime || time >= curve->mKeys[i + 1].mTime) {
        if (i + 2 >= count || time < curve->mKeys[i + 1].mTime || time >= curve->mKeys[i + 2].mTime) {
            i = keyBefore(curve->mKeys, count, time);
        } else {
            i++;
        }
        *hint = i;
    }
    return hermite(curve->mKeys, i, time) + offset;
}

// 0x8016F004
float sampleLinear(float time, const Curve* curve, int* hint)
{
    // NON-MATCHING: 38 of 106 instructions differ (ours has 1 more).
    int count = curve->mKeys.mCount;
    if (time == curve->mKeys[count - 1].mTime) {
        return curve->mKeys[count - 1].mValue;
    }
    int i = *hint;
    if (time >= curve->mKeys[i + 1].mTime || time < curve->mKeys[i].mTime) {
        if ((i + 2) == count || time < curve->mKeys[i + 1].mTime || time >= curve->mKeys[i + 2].mTime) {
            i = keyBefore(curve->mKeys, count, time);
        } else {
            i++;
        }
        *hint = i;
    }
    return hermite(curve->mKeys, i, time);
}

// 0x8016F1A8
float sampleCurve2(float time, const Curve* curve)
{
    // NON-MATCHING: 34 of 81 instructions differ.
    if (curve->mStatic) {
        return curve->mKeys.mValue;
    }
    int count = curve->mKeys.mCount;
    if (time == curve->mKeys[count - 1].mTime) {
        return curve->mKeys[count - 1].mValue;
    }
    int i = keyBefore(curve->mKeys, count, time);
    return hermite(curve->mKeys, i, time);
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
    int low = 0;
    int high = index->mCount;
    while (low < high) {
        int mid = (low + high) >> 1;
        int order = strcmp(name, (*index)[mid].getName());
        if (order == 0) {
            return (void*)&(*index)[mid];
        }
        if (order > 0) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return 0;
}
