#ifndef JACKMAIN_DAMAGEZONE_H
#define JACKMAIN_DAMAGEZONE_H
// The file name is made up (the original's isn't known).
// Damage zones (jackmain/damagezone.cpp): an effect that hits the characters inside it, made with
// DamageZone::make and started with activate. The names are made up.
#include "elem/bent/vecmath.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/inplacevector.h"
#include "elem/mud/cellposition.h"

class Critter;

class DamageZone : public EffectHost, public Task {
public:
    DamageZone(const char* effectName, const CellPosition* where, const Mat& matrix, Critter* from, float kind,
               float amount, int flat, float height, float inner);
    virtual ~DamageZone();
    virtual void update();
    virtual void fn_v02(CellList& out);
    virtual void setControls(const float* values);
    void activate();  // starts it
    void setZonePosition(const CellPosition& where);
    CellPosition* getZonePosition();
    static DamageZone* make(const char* effectName, const CellPosition* where, Critter* from, int flat,
                            const Mat& matrix, float kind, float amount, float height, float inner);
    static void deleteZone(DamageZone* zone);

    /* 0x20 */ CellPosition mAt;
    /* 0x30 */ Mat mMatrix;
    /* 0x70 */ Critter* mOwner;  // whose it is
    /* 0x74 */ float mHitKind;
    /* 0x78 */ float mDamage;  // how much it hurts
    /* 0x7C */ int mSlabOnly;    // it only hits within a slab
    /* 0x80 */ float mSlabHalfHeight;
    /* 0x84 */ float mEdgeMargin;  // how far inside the edge it stops hitting
    /* 0x88 */ float mRadius;
    /* 0x8C */ const char* mEffectName;  // its effect
    /* 0x90 */ EffectHandle mEffect;
};

#endif
