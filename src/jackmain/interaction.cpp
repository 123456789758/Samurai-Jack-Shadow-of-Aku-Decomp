#line 2 "c:/ad/jack/src/jackmain/interaction.cpp"
// The file name is made up (the original's isn't known).
// The player's interaction task: when the button is pressed it picks the closest object in front of
// the player (within 30 degrees, 1.5 units) whose flags allow it, and then sends it button (type 0)
// or stick (type 1) messages through the object's contact function while the player holds on. The
// names are made up, and the unmatched functions keep their address names.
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
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);

static inline const AABox& fn_800034C0_inline(const Thing* o)  // its bounds
{
    return *(const AABox*)o;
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

int PlayerInteraction::fn_80003578(const AABox& box, float* out)
{
    // NON-MATCHING: the original keeps a 16-byte slot at 0x18, above `pos`, alive (the quaternion is
    // at 0x28, the axes at 0x38-0x58) and saves three more GPRs
    Thing* player = mPlayer;
    Vec pos = player->mPosition;
    float d = fastSqrt(((box.mMin + box.mMax) * 0.5f - pos).lengthSquared()) - fastSqrt((box.mMax - box.mMin).lengthSquared()) * 0.5f;
    if (d > 1.5f) {
        return 0;
    }
    Quat q = player->getRotation();
    Vec x = q.getYAxis();
    Vec y = q.getZAxis();
    Vec z = q.getXAxis();
    float s = sinf(0.5235988f);
    float co = cosf(0.5235988f);
    Vec n = x * s - z * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, (z * 0.33f) + pos)), box) < 0.0f) {
        return 0;
    }
    n = x * s + z * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos - z * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s - y * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos + y * 0.33f)), box) < 0.0f) {
        return 0;
    }
    n = x * s + y * co;
    if (boxPlaneSide(Vec4(n, -fn_vecops_inline(n, pos - y * 0.33f)), box) < 0.0f) {
        return 0;
    }
    if (out) {
        if (d < 0.0f) {
            *out = 0.0f;
        } else {
            *out = d;
        }
    }
    return 1;
}

int PlayerInteraction::fn_80003B8C()
{
    // NON-MATCHING: 36 of 172 instructions differ (ours has 1 more), starting before the call to
    // getYAxis.
    Vec pos = mPlayer->mPosition;
    Vec fwd = mPlayer->getRotation().getYAxis();
    BoxTreeLeafVector found(0);
    fn_8014949C((BoxTree*)mSim->things, pos + fwd * 1.5f, 1.5f, found);
    mTarget = 0;
    float best = 3.4028235e38f;
    for (BoxTreeLeaf** it = found.begin(); it != found.begin() + found.size(); it++) {
        Thing* o = (Thing*)*it;
        float d;
        if (o != mPlayer && (o->mFlags2 & 3) && fn_80003578(fn_800034C0_inline(o), &d) && d < best) {
            mTarget = o;
            best = d;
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
void PlayerInteraction::fn_80004BC4()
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
void PlayerInteraction::sendStick(float x, float y, int count)
{
    StickMessage msg(mPlayer, x, y, count);
    mTarget.get()->handleMessage(&msg);
}

// 0x80004CCC
void PlayerInteraction::fn_80004CCC(const Vec* pos)
{
    if (pos) {
        static Struct_802CABC0 lbl_802CABC0;
        lbl_802CABC0.unk0 = *pos;
        lbl_802CABC0.unkC = 0;
        mSim->requests->unk14 = (int)&lbl_802CABC0;
    } else {
        mSim->requests->unk14 = 0;
    }
}

void PlayerInteraction::update()
{
    // NON-MATCHING: register allocation, and which copies of the target's unlink GCC merged (each
    // failure path is written out with its own `mTarget = 0` and `break`, as in the original)
    if (mEnabled) {
        PadState* pad = getPad(g_playerPad);
        int down = 0.0f < pad->mButtons[PAD_A];  // materialized in the original
        float button = down && !pad->mLocked[PAD_A];
        float y = pad->mAxes[PAD_CONTROL_STICK].mY;
        float x = pad->mAxes[PAD_CONTROL_STICK].mX;
        if (mSim->requests->unk0) {
            y = button = x = 0.0f;
        }
        bool picked = false;
        Thing* t;
        switch (mState) {
        case 0:
            if (button != 0.0f) {
                if (!fn_80003B8C()) {
                    mState = 1;
                    break;
                }
                picked = true;
                t = mTarget.get();
                if (t->mFlags2 & 2) {
                    const AABox& b = fn_800034C0_inline(t);
                    Vec c = (b.mMin + b.mMax) * 0.5f;
                    sendStick(x, y, 1);
                    fn_80004CCC(&c);
                    mState = 3;
                } else if (t->mFlags2 & 1) {
                    sendButton(button);
                    mState = 2;
                    static Struct_802CABC0 lbl_802CABD0;
                    const AABox& b = fn_800034C0_inline(mTarget.get());
                    lbl_802CABD0.unk0 = (b.mMin + b.mMax) * 0.5f;
                    lbl_802CABD0.unkC = 1;
                    mSim->requests->unk14 = (int)&lbl_802CABD0;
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
            t = mTarget.get();
            if (!(t->mFlags2 & 1)) {
                mTarget = 0;
                mState = 1;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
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
            t = mTarget.get();
            if (!(t->mFlags2 & 2)) {
                fn_80004CCC(0);
                mTarget = 0;
                mState = 1;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
                sendStick(0.0f, 0.0f, 0);
                fn_80004CCC(0);
                mTarget = 0;
                mState = 1;
                break;
            }
            if (mLastStick != x || unk38 != y) {
                sendStick(x, y, 1);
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
            t = mTarget.get();
            if (!(t->mFlags2 & 2)) {
                fn_80004CCC(0);
                mTarget = 0;
                mState = 0;
                break;
            }
            if (!fn_80003578(fn_800034C0_inline(t), 0)) {
                sendStick(0.0f, 0.0f, 0);
                fn_80004CCC(0);
                mTarget = 0;
                mState = 0;
                break;
            }
            if (mLastStick != x || unk38 != y) {
                sendStick(x, y, 1);
            }
            break;
        case 5:
            if (button == 0.0f) {
                fn_80004CCC(0);
                mState = 0;
            }
            break;
        }
        if (picked && mLastButton == 0.0f && button != 0.0f) {
            pad->mLocked[PAD_A] = 0.0f < pad->mButtons[PAD_A];
        }
        mLastButton = button;
        mLastStick = x;
        unk38 = y;
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

#include "elem/unk_static88.h"
