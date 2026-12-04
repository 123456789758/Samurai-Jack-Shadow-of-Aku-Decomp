#ifndef ELEM_LIGHT_H
#define ELEM_LIGHT_H
// The file name is made up (the original's isn't known).
// Lights (elem/light.cpp): ambient, point and directional ones with a color, an attenuation
// and the radius they reach. The names are made up.
#include "elem/bent/vecmath.h"

class Quat;

class Light {
public:
    Light();

    /* 0x00 */ int mType;  // 0 ambient, 1 point, 2 directional
    /* 0x04 */ Vec4 mColor;
    /* 0x14 */ Vec mPosition;  // or the direction
    /* 0x20 */ Vec mAttenuation;  // constant, linear, quadratic
    /* 0x2C */ unsigned long mFlags;  // 1 on, 2 a hardware light, 0x10 negative, 0x20 changed
    /* 0x30 */ int mAttenuationKind;
    /* 0x34 */ int mId;
    /* 0x38 */ Vec4 mBounds;  // the position, and the radius it reaches
};

Light* newLight(int id, int hw);  // hw: it uses a hardware light (and gets an id)
void setLightRadius(float radius, Light* light);  // sets the radius
void setLightColor(Light* light, const Vec4& color);  // sets the color
void deleteLight(Light* light);
void setLightRotation(Light* light, const Quat& rotation);  // the direction
float getLightIntensity(Light* light, const Vec& point);
float getLightIntensityAt(float distance, Light* light);
void setLightOn(Light* light, int on);
void setLightPosition(Light* light, const Vec& pos);
void setLightDirection(Light* light, const Vec& direction);
void setLightAttenuationKind(Light* light, int kind);
Light* findLight(int id);
Light* getHardwareLight(int index);
int countLights();
int countHardwareLights();

#endif
