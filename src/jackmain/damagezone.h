#ifndef JACKMAIN_DAMAGEZONE_H
#define JACKMAIN_DAMAGEZONE_H
// The file name is made up (the original's isn't known).
// Damage zones (jackmain/damagezone.cpp): an effect that hits the characters inside it, made with
// DamageZone::fn_8006F780 and started with fn_8006EC50. The names are made up, and the unmatched
// functions keep their address names.
#include "elem/bent/vecmath.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/inplacevector.h"
#include "elem/mud/cellposition.h"

class Critter;

class DamageZone : public EffectHost, public Task {
public:
    DamageZone(const char* fx, const CellPosition* where, const Mat& m, Critter* from, float kind,
                   float amount, int flat, float height, float inner);
    virtual ~DamageZone();
    virtual void update();
    virtual void fn_v02(CellList& out);
    virtual void setControls(const float* v);
    void fn_8006EC50();  // starts it
    void setZonePosition(const CellPosition& where);
    CellPosition* getZonePosition();
    static DamageZone* fn_8006F780(const char* fx, const CellPosition* where, Critter* from,
                                       int flat, const Mat& m, float kind, float amount, float height,
                                       float inner);
    static void deleteZone(DamageZone* z);

    /* 0x20 */ CellPosition unk20;
    /* 0x30 */ Mat unk30;
    /* 0x70 */ Critter* mOwner;  // whose it is
    /* 0x74 */ float mHitKind;
    /* 0x78 */ float mDamage;  // how much it hurts
    /* 0x7C */ int mSlabOnly;    // it only hits within a slab
    /* 0x80 */ float mSlabHalfHeight;
    /* 0x84 */ float mEdgeMargin;  // how far inside the edge it stops hitting
    /* 0x88 */ float mRadius;
    /* 0x8C */ const char* mEffectName;  // its effect
    /* 0x90 */ EffectHandle unk90;
};

#endif
