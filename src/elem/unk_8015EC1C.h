#ifndef ELEM_UNK_8015EC1C_H
#define ELEM_UNK_8015EC1C_H
// Lights (elem/unk_8015EC1C.cpp): ambient, point and directional ones with a color, an attenuation
// and the radius they reach. The names are made up.
#include "elem/bent/unk_80194800.h"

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
void fn_8015ECBC(float radius, Light* light);  // sets the radius
void fn_8015EE88(Light* light, const Vec4& color);  // sets the color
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
