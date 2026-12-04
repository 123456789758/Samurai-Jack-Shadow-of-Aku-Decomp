#line 2 "c:/ad/jack/src/jackmain/interaction.cpp"
// The file name is made up (the original's isn't known).
// The player's interaction task: when the button is pressed it picks the closest object in front of
// the player (within 30 degrees, 1.5 units) whose flags allow it, and then sends it button (type 0)
// or stick (type 1) messages through the object's contact function while the player holds on. The
// names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/thing.h"
#include "elem/weakref.h"
#include "elem/bent/boxtree.h"
#include "elem/mud/sim.h"
#include "elem/twig/restype.h"
#include "elem/unk_nodealloc.h"
#include "jackmain/vecops.h"
#include "jackmain/interaction.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);

extern int g_playerPad;
float boxPlaneSide(const Vec4& plane, const AABox& box);  // which side of the plane the box is on
unsigned long findThingsInSphere(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);

static inline const AABox& boundsOf(const Thing* thing)  // its bounds
{
    return *(const AABox*)thing;
}


// 0x800034C0
PlayerInteraction::PlayerInteraction(Sim* sim)
    : Task(sim->scheduler, 1), mState(0), mEnabled(1), mSim(sim), mPlayer(0), mTarget(0)
{
    mLastButton = 0.0f;
    mLastStick = 0.0f;
    unk38 = 0.0f;
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80003578
int PlayerInteraction::targetInFront(const AABox& box, float* out)
{
    // NON-MATCHING: the original keeps a 16-byte slot at 0x18, above `pos`, alive (the quaternion is
    // at 0x28, the axes at 0x38-0x58) and saves three more GPRs
    Thing* player = mPlayer;
    Vec pos = player->mPosition;
    float dist = fastSqrt(((box.mMin + box.mMax) * 0.5f - pos).lengthSquared()) - fastSqrt((box.mMax - box.mMin).lengthSquared()) * 0.5f;
    if (dist > 1.5f) {
        return 0;
    }
    Quat rot = player->getRotation();
    Vec forward = rot.getYAxis();
    Vec up = rot.getZAxis();
    Vec side = rot.getXAxis();
    float sine = sinf(0.5235988f);
    float cosine = cosf(0.5235988f);
    Vec normal = forward * sine - side * cosine;
    if (boxPlaneSide(Vec4(normal, -dotProduct(normal, (side * 0.33f) + pos)), box) < 0.0f) {
        return 0;
    }
    normal = forward * sine + side * cosine;
    if (boxPlaneSide(Vec4(normal, -dotProduct(normal, pos - side * 0.33f)), box) < 0.0f) {
        return 0;
    }
    normal = forward * sine - up * cosine;
    if (boxPlaneSide(Vec4(normal, -dotProduct(normal, pos + up * 0.33f)), box) < 0.0f) {
        return 0;
    }
    normal = forward * sine + up * cosine;
    if (boxPlaneSide(Vec4(normal, -dotProduct(normal, pos - up * 0.33f)), box) < 0.0f) {
        return 0;
    }
    if (out) {
        if (dist < 0.0f) {
            *out = 0.0f;
        } else {
            *out = dist;
        }
    }
    return 1;
}

// 0x80003B8C
int PlayerInteraction::pickTarget()
{
    // NON-MATCHING: 36 of 172 instructions differ (ours has 1 more), starting before the call to
    // getYAxis.
    Vec pos = mPlayer->mPosition;
    Vec fwd = mPlayer->getRotation().getYAxis();
    BoxTreeLeafVector found(0);
    findThingsInSphere((BoxTree*)mSim->things, pos + fwd * 1.5f, 1.5f, found);
    mTarget = 0;
    float best = 3.4028235e38f;
    for (BoxTreeLeaf** it = found.begin(); it != found.begin() + found.size(); it++) {
        Thing* thing = (Thing*)*it;
        float dist;
        if (thing != mPlayer && (thing->mFlags2 & 3) && targetInFront(boundsOf(thing), &dist) && dist < best) {
            mTarget = thing;
            best = dist;
        }
    }
    return mTarget.get() != 0;
}

// 0x80004BB4
void PlayerInteraction::setPlayer(Thing* player)
{
    mPlayer = player;
}

// 0x80004BBC
void PlayerInteraction::setEnabled(int on)
{
    mEnabled = on;
}

// 0x80004BC4
void PlayerInteraction::activate()
{
    mState = 1;
}

// 0x80004BD0
void PlayerInteraction::sendButton(float button)
{
    ButtonMessage msg(mPlayer, button, (mLastButton != 0.0f) != (button != 0.0f));
    mTarget.get()->handleMessage(&msg);
}

// 0x80004C60
void PlayerInteraction::sendStick(float stickX, float stickY, int count)
{
    StickMessage msg(mPlayer, stickX, stickY, count);
    mTarget.get()->handleMessage(&msg);
}

// 0x80004CCC
void PlayerInteraction::setTargetPos(const Vec* pos)
{
    if (pos) {
        static WalkTarget lbl_802CABC0;
        lbl_802CABC0.mPosition = *pos;
        lbl_802CABC0.mDone = 0;
        mSim->requests->mWalkTarget = &lbl_802CABC0;
    } else {
        mSim->requests->mWalkTarget = 0;
    }
}

// 0x80003E38
void PlayerInteraction::update()
{
    // NON-MATCHING: register allocation, and which copies of the target's unlink GCC merged (each
    // failure path is written out with its own `mTarget = 0` and `break`, as in the original)
    if (mEnabled) {
        PadState* pad = getPad(g_playerPad);
        int down = 0.0f < pad->mButtons[PAD_A];  // materialized in the original
        float button = down && !pad->mLocked[PAD_A];
        float stickY = pad->mAxes[PAD_CONTROL_STICK].mY;
        float stickX = pad->mAxes[PAD_CONTROL_STICK].mX;
        if (mSim->requests->unk0) {
            stickY = button = stickX = 0.0f;
        }
        bool picked = false;
        Thing* target;
        switch (mState) {
        case 0:
            if (button != 0.0f) {
                if (!pickTarget()) {
                    mState = 1;
                    break;
                }
                picked = true;
                target = mTarget.get();
                if (target->mFlags2 & 2) {
                    const AABox& bounds = boundsOf(target);
                    Vec center = (bounds.mMin + bounds.mMax) * 0.5f;
                    sendStick(stickX, stickY, 1);
                    setTargetPos(&center);
                    mState = 3;
                } else if (target->mFlags2 & 1) {
                    sendButton(button);
                    mState = 2;
                    static WalkTarget lbl_802CABD0;
                    const AABox& bounds = boundsOf(mTarget.get());
                    lbl_802CABD0.mPosition = (bounds.mMin + bounds.mMax) * 0.5f;
                    lbl_802CABD0.mDone = 1;
                    mSim->requests->mWalkTarget = &lbl_802CABD0;
                } else {
                    mState = 1;
                    mTarget = 0;
                }
            }
            break;
        case 1:
            if (button == 0.0f) {
                mState = 0;
            }
            break;
        case 2:
            if (button == 0.0f) {
                if (mTarget.get()) {
                    sendButton(0.0f);
                }
                mTarget = 0;
                mState = 0;
                break;
            }
            target = mTarget.get();
            if (!(target->mFlags2 & 1)) {
                mTarget = 0;
                mState = 1;
                break;
            }
            if (!targetInFront(boundsOf(target), 0)) {
                sendButton(0.0f);
                mTarget = 0;
                mState = 1;
                break;
            }
            if (mLastButton != button) {
                sendButton(button);
            }
            break;
        case 3:
            target = mTarget.get();
            if (!(target->mFlags2 & 2)) {
                setTargetPos(0);
                mTarget = 0;
                mState = 1;
                break;
            }
            if (!targetInFront(boundsOf(target), 0)) {
                sendStick(0.0f, 0.0f, 0);
                setTargetPos(0);
                mTarget = 0;
                mState = 1;
                break;
            }
            if (mLastStick != stickX || unk38 != stickY) {
                sendStick(stickX, stickY, 1);
            }
            if (button == 0.0) {
                mState = 4;
            }
            break;
        case 4:
            if (button != 0.0f) {
                sendStick(0.0f, 0.0f, 0);
                mTarget = 0;
                mState = 5;
                break;
            }
            target = mTarget.get();
            if (!(target->mFlags2 & 2)) {
                setTargetPos(0);
                mTarget = 0;
                mState = 0;
                break;
            }
            if (!targetInFront(boundsOf(target), 0)) {
                sendStick(0.0f, 0.0f, 0);
                setTargetPos(0);
                mTarget = 0;
                mState = 0;
                break;
            }
            if (mLastStick != stickX || unk38 != stickY) {
                sendStick(stickX, stickY, 1);
            }
            break;
        case 5:
            if (button == 0.0f) {
                setTargetPos(0);
                mState = 0;
            }
            break;
        }
        if (picked && mLastButton == 0.0f && button != 0.0f) {
            pad->mLocked[PAD_A] = 0.0f < pad->mButtons[PAD_A];
        }
        mLastButton = button;
        mLastStick = stickX;
        unk38 = stickY;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

#include "elem/unk_static88.h"
