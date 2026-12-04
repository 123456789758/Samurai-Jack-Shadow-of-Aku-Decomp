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
static inline void leaveAllShadows(Renderable* renderable)
{
    InPlaceVector<Shadow*, 10> cells(renderable->mShadows);
    renderable->mShadows.erase(renderable->mShadows.mData, renderable->mShadows.mEnd);
    for (Shadow** shadowIt = cells.mData; shadowIt != cells.mEnd; shadowIt++) {
        Shadow* shadow = *shadowIt;
        std::vector<Renderable*>::iterator it = std::find(shadow->mReceivers.begin(), shadow->mReceivers.end(), renderable);
        if (it != shadow->mReceivers.end()) {
            renderable->leaveShadow(shadow);
            shadow->mReceivers.erase(it);
        }
    }
}

// 0x80132524
Renderable::~Renderable()
{
    // NON-MATCHING: 19 of 144 instructions differ, starting before the call to memmove.
    leaveAllShadows(this);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, b.mZ + a.mZ);
}

static inline Vec operator*(float s, const Vec& v)
{
    return Vec(v.mX * s, v.mY * s, v.mZ * s);
}

// 0x80132764
void Renderable::addLight(Light* light)
{
    // NON-MATCHING: 36 of 108 instructions differ (ours has 1 fewer), starting before the call to
    // find.
    if (!light || 0 == (light->mFlags & 1)) {
        return;
    }
    if (isReflection() ? light->mFlags & 8 : light->mFlags & 4) {
        return;
    }
    __typeof__(mAddedLights)& v = mAddedLights;
    Light** found = std::find(v.mData, v.mEnd, light);
    if (found == v.mEnd) {
        return;
    }
    unsigned long max = 5;
    if (v.size() < max) {
        v.pushBackAtSize(light);
    } else {
        Vec center = 0.5f * (mCachedBounds.mMin + mCachedBounds.mMax);
        float intensity = getLightIntensity(light, center);
        float weakest = 3.4028235e38f;
        for (found = v.mData; found != v.mEnd; found++) {
            if (getLightIntensity(*found, center) < weakest) {
                weakest = getLightIntensity(*found, center);
            }
        }
        if (weakest < intensity) {
            *found = light;
        }
    }
}

// 0x80132914
void Renderable::findShadows(LevelCell** zones)
{
    // NON-MATCHING: an if/else is laid out the other way round; 119 of 264 instructions differ
    // (ours has 5 fewer), starting before the call to memmove.
    if (isReflection()) {
        return;
    }
    int count = getZones(zones);
    if (count < 2) {
        count = 1;
    }
    if (mShadows.size() != 0) {
        leaveAllShadows(this);
    }
    if (!receivesShadows()) {
        return;
    }
    for (unsigned int i = 0; i < count; i++) {
        LevelCell* zone = zones[i];
        for (Shadow** shadowIt = zone->mShadows.begin(); shadowIt != zone->mShadows.end(); shadowIt++) {
            Shadow* shadow = *shadowIt;
            if (shadow->mBounds.overlaps(*getRenderBounds())) {
                if (g_singleShadow.getValue()) {
                    break;
                }
                if (shadow->mRenderQuad == 0) {
                    Renderable* caster = shadow->mCaster;
                    Renderable* self = this;
                    if (!caster || (this != caster && !caster->castsNoShadowOn(this))) {
                        self->enterShadow(shadow);
                        shadow->mReceivers.push_back(self);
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

// 0x80132DD8
void Renderable::findLights(LevelCell** zones)
{
    // NON-MATCHING: 63 of 271 instructions differ (ours has 1 fewer), starting before the call to
    // overlapsSphere.
    int count = getZones(zones);
    if (count < 2) {
        count = 1;
    }
    int old = mLightCount;
    Light* prev[6];
    std::copy(mLights, mLights + old, prev);
    mLightCount = 0;
    AABox box(mCachedBounds);
    Vec center = (box.mMin + box.mMax) * 0.5f;
    int reflection = isReflection();
    float weights[6];
    for (int i = 0; i < count; i++) {
        LevelCell* zone = zones[i];
        int lightCount = zone->mLights.size();
        for (int lightIndex = 0; lightIndex < lightCount; lightIndex++) {
            Light* light = zone->mLights[lightIndex];
            if (light && (light->mFlags & 1) != 0 && !(reflection ? light->mFlags & 8 : light->mFlags & 4)) {
                Vec4 sphere(light->mBounds);
                if (box.overlapsSphere(*(const Vec*)&sphere, sphere.mW)) {
                    considerLight(light, center, 0, 4, weights);
                }
            }
        }
    }
    for (int i = 0; i < countHardwareLights(); i++) {
        Light* light = getHardwareLight(i);
        if (light && (light->mFlags & 1) && !(reflection ? light->mFlags & 8 : light->mFlags & 4)) {
            Vec4 sphere(light->mBounds);
            if (box.overlapsSphere(*(const Vec*)&sphere, sphere.mW)) {
                Vec closest = box.closestPoint(light->mPosition);
                considerLight(light, closest, 4, 5, weights);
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
