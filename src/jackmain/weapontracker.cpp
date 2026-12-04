#line 2 "c:/ad/jack/src/jackmain/weapontracker.cpp"
// The file name is made up (the original's isn't known).
// A weapon's hit detection (WeaponTracker, jackmain/critter.h): spheres around named bones of
// the character, swept from their last positions each frame. The names are made up.
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include "elem/bent/vecmath.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"

extern "C" void PSMTX44Concat(const Mat* a, const Mat* b, Mat* ab);
void queueSphere(float r, const Vec& p, const Vec4& c);  // draws a sphere (elem/debugdraw.cpp)
extern const Vec4 g_redF;  // red (elem/bent/color.cpp)

// 0x80086B44
WeaponTracker::WeaponTracker(Critter* critter, void (*hit)(Critter* critter, int i, SweepHit* hit2))
    : mCritter(critter)
{
    mHitCallback = hit;
    mCritter->mWeaponTracker = this;
    forget(-1);
}

// 0x80086C38
WeaponTracker::~WeaponTracker()
{
    forget(-1);
}

// 0x80086D70
int WeaponTracker::sweepBone(int i, int again)
{
    // NON-MATCHING: 29 of 275 instructions differ (ours has 2 more), starting before the call to
    // sweepTree.
    if (i == -1) {
        int hitAny = 0;
        for (int bone = 0; bone < ARRAY_SIZE(mHits); bone++) {
            if (sweepBone(bone, again)) {
                hitAny = 1;
            }
        }
        return hitAny;
    }
    WeaponBone weapon = getWeaponBone(i);
    if (weapon.mRadius == 0.0f) {
        return 0;
    }
    Vec last = mLastPositions[i];
    Vec cur = weapon.mPosition;
    if (mStale[i]) {
        last = cur;
        mStale[i] = 0;
    }
    bool moved = false;
    if (last.mX != cur.mX || last.mY != cur.mY || last.mZ != cur.mZ) {
        moved = true;
    }
    if (moved) {
        SweepHit hit;
        Vec from = last;
        Vec to = cur;
        if (sweepTree((BoxTree*)g_sim->things, mCritter.operator->(), from, to, 0.0f, weapon.mRadius, weapon.mRadius, 0x10, &hit)
            && (again || !hasHit(i, hit.mThing))) {
            if (mHitCallback) {
                mHitCallback(mCritter.operator->(), i, &hit);
            }
            mHits[i].push_back(hit.mThing);
            return 1;
        }
    }
    mLastPositions[i] = cur;
    return 0;
}

// 0x800871B4
void WeaponTracker::forget(int i)
{
    if (i == -1) {
        for (int bone = 0; bone < ARRAY_SIZE(mHits); bone++) {
            forget(bone);
        }
    } else {
        mHits[i].clear();
        mStale[i] = 1;
    }
}

// 0x80087250
WeaponBone WeaponTracker::getWeaponBone(int i) NAMED_RETURN(result)
{
    NAMED_RETURN_DECL(WeaponBone, result)
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger and it copies the position
    // field by field where ours copies words (ours has 8 fewer instructions).
    if (mBoneNames[i].empty()) {
        result.mPosition.mZ = 0.0f;
        result.mRadius = 0.0f;
        result.mPosition.mX = 0.0f;
        result.mPosition.mY = 0.0f;
    } else {
        int bone = mCritter->findBone(mBoneNames[i].c_str());
        BoneInfo info;
        mCritter->getBone(bone, &info);
        Mat matrix;
        mCritter->getMatrix(matrix);
        PSMTX44Concat(&info.mMatrix, &matrix, &matrix);
        Vec origin(0.0f, 0.0f, 0.0f);
        Vec pos;
        transformPoint(matrix, origin, pos);
        result.mPosition = pos;
        result.mRadius = info.mRadius;
    }
    NAMED_RETURN_END(result)
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// 0x800876C0
int WeaponTracker::isBoneUsed(int i)
{
    return getBoneRadius(i) != 0.0f;
}

// 0x800876F8
float WeaponTracker::getBoneRadius(int i)
{
    //! @bug: reads one float past the end of the 0x10-byte result: it returns whatever is on
    //! the stack there, not the bone's weight
    return (&getWeaponBone(i).mPosition.mX)[4];
}

// 0x8008773C
Vec WeaponTracker::getBonePosition(int i)
{
    return getWeaponBone(i).mPosition;
}

// 0x800877A0
inline void WeaponTracker::setBone(int i, const char* name)
{
    mBoneNames[i] = name;
}

// 0x800879DC
int WeaponTracker::isBone(int i)
{
    return i >= 0 && i < 21;
}

// 0x800879EC
int WeaponTracker::sweepBones(float radius, const Vec& from, const Vec& to, SweepHit* hit, unsigned long mask)
{
    // NON-MATCHING: register allocation differs near the call to sweepTree.
    return sweepTree((BoxTree*)g_sim->things, mCritter.operator->(), from, to, 0.0f, radius, radius, mask, hit);
}

// 0x80087A4C
int WeaponTracker::hasHit(int i, Thing* target)
{
    int bone;
    if (i == -1) {
        for (bone = 0; bone < ARRAY_SIZE(mHits); bone++) {
            if (hasHit(bone, target)) {
                return 1;
            }
        }
    } else {
        for (bone = 0; bone < mHits[i].size(); bone++) {
            if (mHits[i][bone].mThing == target) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x80087B0C
void WeaponTracker::drawBone(int i)
{
    if (i == -1) {
        for (int bone = 0; bone < ARRAY_SIZE(mHits); bone++) {
            drawBone(bone);
        }
    } else {
        WeaponBone weaponBone = getWeaponBone(i);
        if (weaponBone.mRadius > 0.0f) {
            queueSphere(weaponBone.mRadius, weaponBone.mPosition, g_redF);
        }
    }
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE7EC = 0;
int lbl_803BE7F0 = 0;
int lbl_803BE7F4 = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
