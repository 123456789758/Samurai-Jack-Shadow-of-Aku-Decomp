#pragma implementation
#line 2 "c:/ad/jack/src/elem/mud/renderable.cpp"
// The file name is made up (the original's isn't known).
// The renderables' base: the shadows that fall on them and the lights that reach them
// (elem/mud/renderable.h).
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <algorithm>
#include "elem/mud/renderable.h"
#include "elem/mud/shadow.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/settings.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);


extern SettingHandle g_singleShadow;  // "render/shadows/single shadow" (elem/mud/cellportalgraph.cpp)

// Takes the renderable out of all the shadows on it
static inline void fn_80132524_inline(Renderable* r)
{
    InPlaceVector<Shadow*, 10> cells(r->mShadows);
    r->mShadows.erase(r->mShadows.mData, r->mShadows.mEnd);
    for (Shadow** p = cells.mData; p != cells.mEnd; p++) {
        Shadow* c = *p;
        std::vector<Renderable*>::iterator it = std::find(c->mReceivers.begin(), c->mReceivers.end(), r);
        if (it != c->mReceivers.end()) {
            r->leaveShadow(c);
            c->mReceivers.erase(it);
        }
    }
}

Renderable::~Renderable()
{
    // NON-MATCHING: 19 of 144 instructions differ, starting before the call to memmove.
    fn_80132524_inline(this);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, b.mZ + a.mZ);
}

static inline Vec operator*(float s, const Vec& v)
{
    return Vec(v.mX * s, v.mY * s, v.mZ * s);
}

void Renderable::fn_80132764(Light* l)
{
    // NON-MATCHING: 36 of 108 instructions differ (ours has 1 fewer), starting before the call to
    // find.
    if (!l || 0 == (l->mFlags & 1)) {
        return;
    }
    if (isReflection() ? l->mFlags & 8 : l->mFlags & 4) {
        return;
    }
    __typeof__(mAddedLights)& v = mAddedLights;
    Light** p = std::find(v.mData, v.mEnd, l);
    if (p == v.mEnd) {
        return;
    }
    unsigned long max = 5;
    if (v.size() < max) {
        v.pushBackAtSize(l);
    } else {
        Vec c = 0.5f * (mCachedBounds.mMin + mCachedBounds.mMax);
        float d = getLightIntensity(l, c);
        float m = 3.4028235e38f;
        for (p = v.mData; p != v.mEnd; p++) {
            if (getLightIntensity(*p, c) < m) {
                m = getLightIntensity(*p, c);
            }
        }
        if (m < d) {
            *p = l;
        }
    }
}

void Renderable::fn_80132914(LevelCell** zones)
{
    // NON-MATCHING: an if/else is laid out the other way round; 119 of 264 instructions differ
    // (ours has 5 fewer), starting before the call to memmove.
    if (isReflection()) {
        return;
    }
    int n = getZones(zones);
    if (n < 2) {
        n = 1;
    }
    if (mShadows.size() != 0) {
        fn_80132524_inline(this);
    }
    if (!receivesShadows()) {
        return;
    }
    for (unsigned int i = 0; i < n; i++) {
        LevelCell* z = zones[i];
        for (Shadow** p = z->mShadows.begin(); p != z->mShadows.end(); p++) {
            Shadow* c = *p;
            if (c->mBounds.overlaps(*fn_v19())) {
                if (g_singleShadow.getValue()) {
                    break;
                }
                if (c->mRenderQuad == 0) {
                    Renderable* o = c->mCaster;
                    Renderable* self = this;
                    if (!o || (this != o && !o->fn_80133868(this))) {
                        self->enterShadow(c);
                        c->mReceivers.push_back(self);
                    }
                }
            }
        }
    }
}

// 0x80132D34
void Renderable::leaveShadow(Shadow* shadow)
{
    InPlaceVector<Shadow*, 10>& shadows = mShadows;
    Shadow** it = std::find(shadows.mData, shadows.mEnd, shadow);
    if (it != shadows.mEnd) {
        shadows.erase(it, it + 1);
        mRenderFlags |= 2;
    }
}

// 0x80133938
// Changed, and 0x10000 set
Renderable::Renderable() : mId(-1), mLightCount(0), mShadow(0), mRenderFlags(0x10001)
{
    mLightCount = 0;
}

// 0x801339AC
void Renderable::removeLight(Light* light)
{
    InPlaceVector<Light*, 6>& lights = mAddedLights;
    Light** it = std::find(lights.mData, lights.mEnd, light);
    if (it != lights.mEnd) {
        //! @bug: erases the empty range [it + 1, it + 1), so the light stays in the list
        lights.erase(it + 1, it + 1);
    }
}

// 0x80133A0C
// Up to ten, if it receives shadows
void Renderable::enterShadow(Shadow* shadow)
{
    if (receivesShadows()) {
        __typeof__(mShadows)& shadows = mShadows;
        Shadow** it = std::find(shadows.mData, shadows.mEnd, shadow);
        // the bound is a variable: a literal `< 10` folds to `<= 9`, the original keeps
        // `cmplwi 10` + `bge`
        unsigned long max = 10;
        if (it == shadows.mEnd && shadows.size() < max) {
            shadows.pushBackAtSize(shadow);
            mRenderFlags |= 2;
        }
    }
}

// 0x80133AB8
// Keeps the strongest lights at a point in slots first to max - 1: a new one replaces the weakest
void Renderable::considerLight(Light* light, const Vec& point, int first, int max, float* strengths)
{
    for (int i = first; i < mLightCount; i++) {
        if (mLights[i] == light) {
            return;
        }
    }
    float strength = getLightIntensity(light, point);
    if (mLightCount >= max) {
        int weakest = first;
        for (int i = first + 1; i < max; i++) {
            if (strengths[i] < strengths[weakest]) {
                weakest = i;
            }
        }
        if (strength > strengths[weakest]) {
            strengths[weakest] = strength;
            mLights[weakest] = light;
        }
    } else {
        mLights[mLightCount] = light;
        strengths[mLightCount] = strength;
        mLightCount++;
    }
}

void Renderable::fn_80132DD8(LevelCell** zones)
{
    // NON-MATCHING: 63 of 271 instructions differ (ours has 1 fewer), starting before the call to
    // overlapsSphere.
    int n = getZones(zones);
    if (n < 2) {
        n = 1;
    }
    int old = mLightCount;
    Light* prev[6];
    std::copy(mLights, mLights + old, prev);
    mLightCount = 0;
    AABox box(mCachedBounds);
    Vec c = (box.mMin + box.mMax) * 0.5f;
    int reflection = isReflection();
    float w[6];
    for (int i = 0; i < n; i++) {
        LevelCell* z = zones[i];
        int nl = z->mLights.size();
        for (int j = 0; j < nl; j++) {
            Light* l = z->mLights[j];
            if (l && (l->mFlags & 1) != 0 && !(reflection ? l->mFlags & 8 : l->mFlags & 4)) {
                Vec4 s(l->mBounds);
                if (box.overlapsSphere(*(const Vec*)&s, s.mW)) {
                    considerLight(l, c, 0, 4, w);
                }
            }
        }
    }
    for (int i = 0; i < countHardwareLights(); i++) {
        Light* l = getHardwareLight(i);
        if (l && (l->mFlags & 1) && !(reflection ? l->mFlags & 8 : l->mFlags & 4)) {
            Vec4 s(l->mBounds);
            if (box.overlapsSphere(*(const Vec*)&s, s.mW)) {
                Vec q = box.closestPoint(l->mPosition);
                considerLight(l, q, 4, 5, w);
            }
        }
    }
    if (mLightCount == old && std::equal(mLights, mLights + mLightCount, prev)) {
        return;
    }
    mRenderFlags |= 2;
}

// 0x80133BC4
Quat Renderable::getRotation() const
{
    //! @bug: returns without writing the result (a bare blr), so the caller's Quat is left as it was
}
