#line 2 "c:/ad/jack/src/elem/bent/rumble.cpp"
// The file name is made up (the original's isn't known).
// Rumble sources (elem/bent/rumble.h): the active ones are kept in a set, and the strongest
// contribution of each value at a point is gathered from them.
#include <new>
#include <set>

#include "elem/bent/vecmath.h"
#include "elem/bent/rumble.h"

static inline float squareRoot(float value)
{
    float estimate;
    asm("frsqrte %0,%1" : "=f"(estimate) : "f"(value));
    float estimateSq = estimate * estimate;
    float half = estimate * g_floatHalf;
    estimate = -(estimateSq * value - g_floatThree) * half;
    float result = value * estimate;
    asm("fsel %0,%0,%0,%1" : "+f"(result) : "f"(value));
    return result;
}

static inline float maxOf(float first, float second)
{
    return first < second ? second : first;
}

class RumbleManager {
public:
    RumbleManager() : mRumble0(0.0f), mRumble1(0.0f), mShakeX(0.0f), mShakeY(0.0f), mRumbleOn(1), mShakeOn(1) {}

    /* 0x00 */ std::set<RumbleSource*> mSources;
    /* 0x10 */ float mRumble0;  // the values gathered at the camera
    /* 0x14 */ float mRumble1;
    /* 0x18 */ float mShakeX;
    /* 0x1C */ float mShakeY;
    /* 0x20 */ int mRumbleOn;
    /* 0x24 */ int mShakeOn;
};

// 0x8018F84C
static RumbleManager* getRumbleManager()
{
    static RumbleManager manager;
    return &manager;
}

// 0x8018F8F4
RumbleSource::~RumbleSource()
{
    if (mActive) {
        getRumbleManager()->mSources.erase(this);
    }
}

// 0x8018FAE4
void RumbleSource::updateActive()
{
    int active = 0;
    if (mRumble0 > 0.0f || mRumble1 > 0.0f || mShakeX > 0.0f || mShakeY > 0.0f) {
        active = 1;
    }
    if (mActive != active) {
        if (active) {
            getRumbleManager()->mSources.insert(this);
        } else {
            getRumbleManager()->mSources.erase(this);
        }
        mActive = active;
    }
}

// 0x8018FD38
void setListenerPos(const Vec& pos)
{
    // NON-MATCHING: the original's maximum is a compare (cror/bso) that keeps the current value in
    // its register and moves the new one over it; every form of maxOf tried gives a
    // plain bge, an fsel or the two-move form (`if (a >= b) return a; a = b; return a;` gives the
    // right branch in a test file but not here). The square root's registers differ too.
    RumbleManager* manager = getRumbleManager();
    manager->mShakeY = manager->mRumble0 = manager->mRumble1 = manager->mShakeX = 0.0f;
    if (manager->mRumbleOn == 0 && manager->mShakeOn == 0) {
        return;
    }
    for (std::set<RumbleSource*>::iterator it = manager->mSources.begin(); it != manager->mSources.end(); ++it) {
        if (0.0f <= (*it)->mInnerRadius) {
            Vec& sourcePos = (*it)->mPosition;
            float deltaX = pos.mX - sourcePos.mX;
            float deltaY = pos.mY - sourcePos.mY;
            const float deltaZ = pos.mZ - sourcePos.mZ;
            float dist = squareRoot(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
            if (dist <= (*it)->mInnerRadius) {
                manager->mRumble0 = maxOf(manager->mRumble0, (*it)->mRumble0);
                manager->mRumble1 = maxOf(manager->mRumble1, (*it)->mRumble1);
                manager->mShakeX = maxOf(manager->mShakeX, (*it)->mShakeX);
                manager->mShakeY = maxOf(manager->mShakeY, (*it)->mShakeY);
            } else if (dist < (*it)->mOuterRadius) {
                float frac = (dist - (*it)->mOuterRadius) / ((*it)->mInnerRadius - (*it)->mOuterRadius);
                manager->mRumble0 = maxOf(manager->mRumble0, frac * (*it)->mRumble0);
                manager->mRumble1 = maxOf(manager->mRumble1, (*it)->mRumble1 * frac);
                manager->mShakeX = maxOf(manager->mShakeX, (*it)->mShakeX * frac);
                manager->mShakeY = maxOf(manager->mShakeY, (*it)->mShakeY * frac);
            }
        } else {
            manager->mRumble0 = maxOf(manager->mRumble0, (*it)->mRumble0);
            manager->mRumble1 = maxOf(manager->mRumble1, (*it)->mRumble1);
            manager->mShakeX = maxOf(manager->mShakeX, (*it)->mShakeX);
            manager->mShakeY = maxOf(manager->mShakeY, (*it)->mShakeY);
        }
    }
}

// 0x80190C40
RumbleSource::RumbleSource()
    : mRumble0(0.0f), mRumble1(0.0f), mShakeX(0.0f), mShakeY(0.0f), mPosition(0.0f, 0.0f, 0.0f), mInnerRadius(-1.0f), mOuterRadius(-1.0f), mActive(0)
{
}

// 0x80190C88
void RumbleSource::setRumble(float rumble0, float rumble1)
{
    mRumble0 = rumble0;
    mRumble1 = rumble1;
    updateActive();
}

// 0x80190CB4
void RumbleSource::setShake(float shakeX, float shakeY)
{
    mShakeX = shakeX;
    mShakeY = shakeY;
    updateActive();
}

// 0x80190CE0
void RumbleSource::place(const Vec& pos, float inner, float outer)
{
    // NON-MATCHING: the maximums (see setListenerPos)
    mPosition = pos;
    inner = maxOf(inner, 0.0f);
    mInnerRadius = inner;
    mOuterRadius = maxOf(inner, outer);
}

// 0x80190D34
// Felt everywhere
void RumbleSource::makeGlobal()
{
    mInnerRadius = -1.0f;
}

// 0x80190D44
void enableRumble(int rumble, int shake)
{
    RumbleManager* manager = getRumbleManager();
    manager->mRumbleOn = rumble;
    manager->mShakeOn = shake;
}

// 0x80190D7C
void getRumble(float* rumble0, float* rumble1)
{
    RumbleManager* manager = getRumbleManager();
    if (rumble0) {
        *rumble0 = manager->mRumbleOn ? manager->mRumble0 : 0.0f;
    }
    if (rumble1) {
        *rumble1 = manager->mRumbleOn ? manager->mRumble1 : 0.0f;
    }
}

// 0x80190DFC
void getShake(float* shakeX, float* shakeY)
{
    RumbleManager* manager = getRumbleManager();
    if (shakeX) {
        *shakeX = manager->mShakeOn ? manager->mShakeX : 0.0f;
    }
    if (shakeY) {
        *shakeY = manager->mShakeOn ? manager->mShakeY : 0.0f;
    }
}

#include "elem/unk_static88.h"
