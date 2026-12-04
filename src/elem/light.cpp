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

// 0x8015ECBC
void setLightRadius(float radius, Light* light)
{
    // NON-MATCHING: 29 of 115 instructions differ, starting before the call to powf.
    if (radius < 0.0f) {
        radius = -radius;
        light->mFlags |= 0x10;
    } else {
        light->mFlags &= ~0x10;
    }
    const float falloff = 3.0f;
    light->mAttenuation = Vec(0.0f, 0.0f, 0.0f);
    float dist = 0.0f;
    if (!(radius < 0.001f)) {
        switch (light->mAttenuationKind) {
        case 0:
            light->mAttenuation.mX = 1.0f;
            dist = fastSqrt(3.4028235e38f);
            break;
        case 1:
            radius *= 0.01f;
            light->mAttenuation.mY = 1.0f / radius;
            dist = radius * falloff;
            break;
        case 2:
            radius = powf(radius, 0.6666667f);
        case 3:
            radius *= 0.0001f;
            light->mAttenuation.mZ = 1.0f / radius;
            dist = fastSqrt(radius) * falloff;
            break;
        }
    }
    light->mBounds.mW = dist;
    setLightOn(light, 0.0f < light->mAttenuation.mX + light->mAttenuation.mY + light->mAttenuation.mZ);
    light->mFlags |= 0x20;
}

static inline int sameColor(const Vec4& first, const Vec4& second)
{
    return first.mX == second.mX && first.mY == second.mY && first.mZ == second.mZ && first.mW == second.mW;
}

// 0x8015EE88
void setLightColor(Light* light, const Vec4& color)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 22 of 69 instructions differ
    // (ours has 5 fewer).
    if (sameColor(color, Vec4(0.0f, 0.0f, 0.0f, 0.0f))) {
        light->mFlags &= ~1;
    }
    if (light->mFlags & 0x10) {
        light->mColor = Vec4(-color.mX, -color.mY, -color.mZ, -color.mW);
    } else {
        light->mColor = color;
    }
}

// 0x8015EF9C
Light* newLight(int id, int hardware)
{
    if (hardware) {
        id = g_lights.size() + 1;
        g_hardwareLightIds.push_back(id);
    }
    Light* light = new Light;
    if (light) {
        light->mId = id;
        if (hardware) {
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
    float deltaX = center.mX - point.mX;
    float deltaY = center.mY - point.mY;
    float deltaZ = center.mZ - point.mZ;
    return getLightIntensityAt(fastSqrt(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ), light);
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
