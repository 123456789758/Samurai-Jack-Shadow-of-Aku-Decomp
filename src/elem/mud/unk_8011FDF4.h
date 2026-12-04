#ifndef ELEM_MUD_UNK_8011FDF4_H
#define ELEM_MUD_UNK_8011FDF4_H
// The base of the particle system's components (elem/mud/unk_8011FDF4.cpp). The names are made up.
#include "elem/bent/unk_80194800.h"
#include "elem/bent/unk_8018D6C8.h"

class ParticleTransform {
public:
    ParticleTransform();
    virtual ~ParticleTransform() {}  // its only virtual (first copy at 0x8011E6BC)

    void setPosition(const Vec& pos);
    const Vec& getPosition();
    void setMatrix(const Mat& matrix);
    const Mat& getMatrix();
    const Mat& getInverse();  // the inverse
    void translate(const Vec& offset);
    void translateLocal(const Vec& offset);
    void rotateLocal(const Quat& rotation);
    void rotate(const Quat& rotation);

    /* 0x00 */ Mat mMatrix;
    /* 0x40 */ Mat mInverse;  // the inverse
    /* 0x80 */ Vec mPosition;  // position
    /* 0x8C */ int mInverseDirty;
    /* 0x90 vtable */  // the inverse is out of date
};

// A component (the base of the others); the point component draws a small cross
class ParticleComponent : public ParticleTransform {
public:
    // 0x801201F0
    ParticleComponent() : mEnabled(1) {}  // inline: elem/mud/pcomponents.cpp inlines it
    // 0x801201BC
    virtual ~ParticleComponent() {}
    virtual void debugDraw(const void* color);      // debug draw
    virtual void affect(void* range, void* system);    // acts on the particles (h: ParticleRange)
    virtual void emit(void* range, void* system);    // emits (psys: ParticleSystem)
    virtual void kill(void* range, void* system);    // kills
    virtual int affects();  // acts on the particles
    virtual int emits();  // emits
    virtual int kills();  // kills
    virtual int getPriority();  // priority
    void setEnabled(int on);
    int isEnabled();

    /* 0x94 */ int mEnabled;  // enabled
};

#endif
