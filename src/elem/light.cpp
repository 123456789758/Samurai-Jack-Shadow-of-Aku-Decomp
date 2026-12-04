#line 2 "c:/ad/jack/src/elem/light.cpp"
// The file name is made up (the original's isn't known).
// Lights: ambient, point and directional ones with a color, an attenuation (constant, linear,
// quadratic or a mix, from a radius) and the radius they reach. Lights that use a hardware light
// get an id; ids are renumbered when one goes away. The names are made up.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include <math.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"
#include "elem/twig/restype.h"
#include "elem/light.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);


// 0x8015EC1C
Light::Light()
    : mType(0), mColor(1.0f, 1.0f, 1.0f, 1.0f), mPosition(0.0f, 0.0f, 0.0f), mAttenuation(1.0f, 0.0f, 0.0f), mFlags(0),
      mAttenuationKind(0), mId(0), mBounds(0.0f, 0.0f, 0.0f, fastSqrt(3.4028235e38f))
{
}

std::vector<Light*> g_lights;
std::vector<int> g_hardwareLightIds;
int g_lightCount;

void fn_8015ECBC(float r, Light* l)
{
    // NON-MATCHING: 29 of 115 instructions differ, starting before the call to powf.
    if (r < 0.0f) {
        r = -r;
        l->mFlags |= 0x10;
    } else {
        l->mFlags &= ~0x10;
    }
    const float k = 3.0f;
    l->mAttenuation = Vec(0.0f, 0.0f, 0.0f);
    float d = 0.0f;
    if (!(r < 0.001f)) {
        switch (l->mAttenuationKind) {
        case 0:
            l->mAttenuation.mX = 1.0f;
            d = fastSqrt(3.4028235e38f);
            break;
        case 1:
            r *= 0.01f;
            l->mAttenuation.mY = 1.0f / r;
            d = r * k;
            break;
        case 2:
            r = powf(r, 0.6666667f);
        case 3:
            r *= 0.0001f;
            l->mAttenuation.mZ = 1.0f / r;
            d = fastSqrt(r) * k;
            break;
        }
    }
    l->mBounds.mW = d;
    setLightOn(l, 0.0f < l->mAttenuation.mX + l->mAttenuation.mY + l->mAttenuation.mZ);
    l->mFlags |= 0x20;
}

static inline int sameColor(const Vec4& first, const Vec4& second)
{
    return first.mX == second.mX && first.mY == second.mY && first.mZ == second.mZ && first.mW == second.mW;
}

void fn_8015EE88(Light* l, const Vec4& c)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 22 of 69 instructions differ
    // (ours has 5 fewer).
    if (sameColor(c, Vec4(0.0f, 0.0f, 0.0f, 0.0f))) {
        l->mFlags &= ~1;
    }
    if (l->mFlags & 0x10) {
        l->mColor = Vec4(-c.mX, -c.mY, -c.mZ, -c.mW);
    } else {
        l->mColor = c;
    }
}

// 0x8015EF9C
Light* newLight(int id, int hw)
{
    if (hw) {
        id = g_lights.size() + 1;
        g_hardwareLightIds.push_back(id);
    }
    Light* light = new Light;
    if (light) {
        light->mId = id;
        if (hw) {
            light->mFlags |= 2;
        } else {
            light->mFlags &= ~2;
        }
        g_lightCount++;
        g_lights.push_back(light);
    }
    return light;
}

// 0x8015F2A8
void deleteLight(Light* light)
{
    Light** it = std::find(g_lights.begin(), g_lights.end(), light);
    if (it != g_lights.end()) {
        g_lights.erase(it);
        g_lightCount--;
        if (light->mFlags & 2) {
            int id = light->mId;
            for (int* hwId = g_hardwareLightIds.begin(); hwId != g_hardwareLightIds.end(); hwId++) {
                if (*hwId == light->mId) {
                    g_hardwareLightIds.erase(hwId);
                    break;
                }
            }
            for (int* hwId = g_hardwareLightIds.begin(); hwId != g_hardwareLightIds.end(); hwId++) {
                Light* other = findLight(*hwId);
                if (other->mId >= id) {
                    other->mId--;
                    (*hwId)--;
                }
            }
        }
    }
    delete light;
}

// 0x8015F7D0
void setLightRotation(Light* light, const Quat& rotation)
{
    if (light->mType == 2) {
        light->mPosition = rotation.getZAxis();
        light->mFlags |= 0x20;
    }
}

// 0x8015F838
float getLightIntensity(Light* light, const Vec& point)
{
    const Vec4& center = light->mBounds;
    float dx = center.mX - point.mX;
    float dy = center.mY - point.mY;
    float dz = center.mZ - point.mZ;
    return getLightIntensityAt(fastSqrt(dx * dx + dy * dy + dz * dz), light);
}

// 0x8015F8B4
float getLightIntensityAt(float distance, Light* light)
{
    return 1.0f / ((light->mAttenuation.mY * distance + light->mAttenuation.mX) + ((light->mAttenuation.mZ * distance) * distance));
}

// 0x8015F8DC
void setLightOn(Light* light, int on)
{
    if (on) {
        light->mFlags |= 1;
        return;
    }
    light->mFlags &= ~1;
}

// 0x8015F904
void setLightPosition(Light* light, const Vec& pos)
{
    if (light->mType != 1) {
        return;
    }
    light->mBounds.set(pos, light->mBounds.mW);
    light->mPosition = pos;
    light->mFlags |= 0x20;
}

// 0x8015F960
void setLightDirection(Light* light, const Vec& direction)
{
    if (light->mType != 2) {
        return;
    }
    light->mPosition = direction;
    light->mFlags |= 0x20;
}

// 0x8015F998
void setLightAttenuationKind(Light* light, int kind)
{
    light->mAttenuationKind = kind;
}

// 0x8015F9A0
Light* findLight(int id)
{
    for (unsigned long i = 0; i < (unsigned long)(g_lights.size()); i++) {
        if (g_lights[i]->mId == id) {
            return g_lights[i];
        }
    }
    return 0;
}

// 0x8015F9F8
Light* getHardwareLight(int index)
{
    return findLight(g_hardwareLightIds[index]);
}

// 0x8015FA5C
int countLights()
{
    return g_lightCount;
}

// 0x8015FA64
int countHardwareLights()
{
    return g_hardwareLightIds.size();
}

#include "elem/unk_static88.h"
