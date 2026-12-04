#line 2 "c:/ad/jack/src/jackmain/critter.cpp"
// The file name is made up (the original's isn't known).
// The characters: a simulated object that is drawn and is the parent of its effects, with a species
// (its parameters), an animation player, a controller, guns and sounds. All characters are in a
// table by id. The names are made up, and the unmatched functions keep their address names.
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include <hash_map>
#include <algorithm>
#include <string.h>
#include <math.h>
#include "elem/bent/boxtree.h"
#include "elem/bent/scratch.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/platform.h"
#include "elem/mud/shadow.h"
#include "elem/mud/material.h"
#include "elem/mud/sharedvar.h"
#include "elem/sound.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "elem/sweep.h"
#include "jackmain/vecops.h"
#include "jackmain/screenpoint.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/game.h"
#include "jackmain/spawnManager.h"
#include "jackmain/missiontracker.h"
#include "elem/unk_basicstring.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('t', 'a', 'b', 'l'), 4, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

// A gun: a timer task (game/gun.cpp)
class Gun : public Task {
};

// What checks whether the player can see a character (jackmain/visibility.cpp)
class VisibilityCheck {
public:
    int fn_80065C74();
};

#include "elem/thingset.h"

// The camera, as the simulated object it is
class CameraThing : public Thing {
public:
    virtual float fn_v21();  // its field of view
};

struct Contact;
void setModelMatrix(const Mat& m, int a);
Quat rotationFromDirection(const Vec& dir, float roll);
void scaleRows(Mat& m, float s);  // scales it
void transformPoint(const Mat& m, const Vec& p, Vec& out);
float getHeading(const Vec& v);
CellId getThingCell(Thing* o);  // its cell
void moveThing(Thing* o, const Vec& to);  // moves it
void placeThing(Thing* o, const Vec& pos, LevelCell* cell);
unsigned long fn_8014949C(BoxTree* tree, const Vec& p, float r, BoxTreeLeafVector& out);
int fn_80188E88(float r0, float r1, const Vec& a0, const Vec& a1, const Vec& b0, const Vec& b1,
                Contact* out);
TaskManager* getGameScheduler();
TaskManager* getMainScheduler();
const SoundData* fn_800D2588(const Species* p, int anim);  // an animation's sound
int animContinues(int a, int b);  // whether the second animation continues the first
int getSpeciesHealth(Species* p);  // its health
Gun* makeGun(const void* desc, Critter* c);  // makes a gun
CritterController* newCritterAI();  // a new controller
extern "C" void PSMTX44Identity(float m[4][4]);
extern Mat g_identity;
extern const Vec g_blackF;
extern Vec4 g_whiteF;
extern float g_fps;
extern float g_farPlane;
extern int g_hidePlayer;
extern int g_godMode;
extern int g_crittersSetUp;
extern SettingHandle g_movieMode;
extern SettingHandle g_renderHitzones;
extern SharedVarHandle g_sakaiMode;

int g_nextCritterId = 0;  // the next id
int lbl_803BE5EC = 0;
int lbl_803BE5F0 = 0;
int lbl_803BE5F4 = 0;
int lbl_803BE5F8 = 0;
Vec4 lbl_802CB544(0.25f, 0.25f, 0.25f, 1.0f);
// Not in the original as such: something before the end of the file constructed and destroyed
// such a map, so its hashtable constructor and destructor were instantiated early and call
// _M_next_size and clear() (non-inline templates, deferred to the end); instantiated only by the
// static initialization at the end, both get inlined. See jackmain/game.cpp's fn_80083F48_inline.
inline std::hash_map<int, Critter*>* fn_8006A2E0_inline(std::hash_map<int, Critter*>* p)
{
    delete p;
    return new std::hash_map<int, Critter*>(100);
}

std::hash_map<int, Critter*> g_critters(100);  // the characters, by id

// Links a task into the bucket of the frame in delay frames (Task::schedule)
static inline void fn_80065CA8_inline(Task* t, unsigned long delay)
{
    TaskManager* mgr = t->mManager;
    int frame = mgr->mFrame + delay;
    t->mFrame = frame;
    if (delay == 0) {
        if (0 > mgr->mRunningPriority) {
            t->linkBefore(mgr->mFrameLists + (frame & 63));
        } else {
            t->linkBefore(mgr->mPriorityLists + t->mPriority);
        }
    } else if (delay < 64) {
        t->linkBefore((frame & 63) + mgr->mFrameLists);
    } else {
        t->linkBefore(&mgr->mLaterList);
    }
}

struct Struct_80065CA8_Draw {
    /* 0x00 */ Renderable* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
};

void Critter::fn_80133924(int what, void* arg)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 24 of 79 instructions differ
    // (ours has 1 fewer), starting before the call to Critter::getTransform.
    if (!mAnimPlayer) {
        return;
    }
    Mat m;
    getTransform(m);
    setModelMatrix(m, 0);
    if (what == 0x800) {
        mAnimPlayer->fn_800F2F94(this, 1, 1, mOpacity, 1.0f);
        for (unsigned long i = 0; i < mAttached.size(); i++) {
            Struct_80065CA8_Draw d;
            d.unk8 = 1.0f;
            d.unk0 = mAttached[i];
            unsigned long f = d.unk0->mRenderFlags;
            if (strcmp(mSpecies->mName, "jack3") == 0 && (f & 0x808)) {
                d.unk0->mLightCount = 0;
                d.unk0->fn_801338EC(0x800, &d);
            }
        }
    } else if (what == 8) {
        floor(mTargetDetail);
    }
}

struct Struct_80065DE4_View {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ float mDistance;  // how far it is
    /* 0x0C */ float unkC;
};

void Critter::fn_801338EC(int what, const void* arg)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); ours turns a branch into fsel; the original's stack frame is 0x10 bytes larger;
    // 65 of 259 instructions differ (ours has 8 fewer), starting before the call to
    // CameraStack::topIsUsable.
    const Struct_80065DE4_View* v = (const Struct_80065DE4_View*)arg;
    if (mHealth < 0) {
        return;
    }
    mCameraDistance = v->unkC;
    if (v->mDistance > mSpecies->mFarClip) {
        return;
    }
    if (v->mDistance > (g_farPlane - 15.0f)) {
        return;
    }
    float alpha = mOpacity;
    if (g_sim->cameraStack->topIsUsable()) {
        if (g_sim->playerCritter == this && g_hidePlayer) {
            alpha = 0.0f;
        }
        float far = mSpecies->mFarClip;
        if (v->mDistance > (far - 5.0f)) {
            alpha *= (far - v->mDistance) / 5.0f;
        }
        for (unsigned long i = 0; i < mAttached.size(); i++) {
            mAttached[i]->fn_80133864(alpha);
        }
        float s = alpha;
        if (30.0f < v->mDistance) {
            if (35.0f > v->mDistance) {
                s = alpha * (1.0f - (v->mDistance - 30.0f) / 5.0f);
            } else {
                s = 0.0f;
            }
        }
        if (mShadow) {
            ((Shadow*)mShadow)->mOpacity = s;
        }
    }
    if (alpha <= 0.0f) {
        return;
    }
    if (mAnimPlayer) {
        AttachPointState* b = mAnimPlayer->fn_800F4A60(lbl_80065CA8_3);
        if (b && (alpha *= b->mPose.unk0[10]) <= 0.0f) {
            return;
        }
        if (mAnimPlayer && (what & 1)) {
            int n = mAnimPlayer->getLodCount() - 1;
            if (n > 4) {
                n = 4;
            }
            int i = 0;
            if (n > 0) {
                for (;;) {
                    if (v->mDistance <= mSpecies->mLodThresholds[i] || ++i >= n) {
                        break;
                    }
                }
            }
            static SettingHandle s_lodOn("LOD on", 1, 0, 2, 0);
            float lod = 0.0f;
            if (s_lodOn.getValue()) {
                lod = (float)i;
            }
            mTargetDetail = lod;
            float cur = mDetail;
            float to = mTargetDetail;
            if (to != cur) {
                float fps = g_fps;
                if (fps < 1.0f) {
                    fps = 1.0f;
                }
                float step = 1.0f / (fps * 0.5f);
                if (to > cur) {
                    cur += step;
                    float lo = to - 1.0f;
                    if (lo < cur) {
                        mDetail = !(cur < to) ? to : cur;
                    } else {
                        mDetail = lo;
                    }
                } else {
                    cur -= step;
                    float hi = to + 1.0f;
                    mDetail = cur > to ? cur < hi ? cur : hi : to;
                }
            }
        }
    }
    mFarTime = 0.0f;
    Mat m;
    getTransform(m);
    setModelMatrix(m, 0);
    if (what & 1) {
        if (mAnimPlayer) {
            mAnimPlayer->fn_800F2F94(this, 0, 0, alpha, mDetail);
        }
        if (mController) {
            mController->fn_8006A800();
        }
    }
    if (mAnimPlayer && (what & 4)) {
        mAnimPlayer->fn_800F2F94(this, 1, 0, alpha, mDetail);
    }
}

Critter::Critter(const CritterDesc* desc)
    : mSpecies(0), mAnimPlayer(0), mController(0), mCameraDistance(0.0f), mRotation(0.0f, 0.0f, 0.0f, 1.0f),
      mModelPosition(0.0f, 0.0f, 0.0f), mOwner(static_cast<CritterOwner*>(desc->mOwner)), mOwnerIndex(desc->mOwnerIndex), mCritterId(g_nextCritterId++),
      mAnim(-1), mResource(0), mAnimSound(0), unk1AC(0), unk1B8(0), mHitPoint(0.0f, 0.0f, 0.0f),
      mHitDirection(0.0f, 1.0f, 0.0f), unk208(0), mFarTime(0.0f), mDetail(0.0f), mTargetDetail(0.0f), mOpacity(0.0f),
      mHonor(0.0f), unk238(0), unk240(0), mKeys(0), unk248(0.0f), mFlashState(3), unk250(0), mFlashTime(0),
      unk258(0), unk264(10.0f), mLoopSound(0), mWeaponTracker(0)
{
    // NON-MATCHING: the shadow's constructor is inline in the original; 55 of 359 instructions
    // differ (ours has 4 fewer).
    unk28C = desc->unk48;
    g_critters[mCritterId] = this;
    mScale = desc->mSpecies->mDefaultScale;
    unk258 = desc->unk44;
    unk25C = desc->unk40;
    Renderable::mRenderFlags = 1;
    mPriority = 6;
    const Species* p = desc->mSpecies;
    Renderable::mRenderFlags |= 4;
    for (int i = 4; i >= 0; i--) {
        mFadingSounds[i] = 0;
    }
    mSpecies = desc->mSpecies;
    fn_8006678C(desc);
    g_sim->thingsToDelete->addThing(this);
    if (0.0f < p->mShadowSize) {
        Shadow* s = new Shadow;
        if (!p->mShadowTexture) {
            s->mTextureSize = 0x40;
            s->setup(this, p->mShadowTexture, 35.0f, p->mShadowSize * mScale, p->mClipPlaneOffset);
            mShadow = (int)s;
            Renderable::mRenderFlags |= 0x20000000;
        }
    }
    fn_800684C4(desc->mPosition, desc->mRotation, (LevelCell*)desc->mCell);
    mOpacity = 1.0f;
    if (desc->mController) {
        mController = desc->mController;
    } else {
        mController = newCritterAI();
    }
    mController->setCritter(this, desc);
    for (int i = 0; i < 5; i++) {
        setGun(makeGun(mSpecies->mWeapons[i], this), i);
    }
    start();
    mHealth = p->mHitPoints;
    if (g_pMissionTracker && strcmp(g_gameArgs.mPlayerSpecies, p->mName)) {
        int h;
        if (g_pMissionTracker->mMission != 0) {
            if (g_pMissionTracker->mMission != 1) {
            h = p->mHitPointsHard;
        } else {
            h = p->mHitPointsNormal;
        }
        } else {
            h = p->mHitPointsEasy;
        }
        mHealth = h;
    }
    mHonor = 0.0f;
    unk264 = p->mDeflectionMultiplier;
}

void Critter::fn_8006678C(const CritterDesc* desc)
{
    // NON-MATCHING: 12 of 151 instructions differ (ours has 1 more), starting before the call to
    // getMainScheduler.
    mSpecies = desc->mSpecies;
    for (int i = 1; i >= 0; i--) {
        unk1B0[i] = 0;
    }
    if (mSpecies->mResourceName[0] && mSpecies->mModel) {
        TaskManager* mgr = getMainScheduler();
        if (mSpecies->mUseJackScheduler) {
            setManager(getGameScheduler());
            mgr = getGameScheduler();
        }
        mAnimPlayer = new AnimPlayer(mSpecies->mModel, mgr);
    }
    if (desc->mStartAnim && mSpecies->mAnims[0]) {
        playAnim(0, 2);
    } else {
        if (mSpecies->mAnims[2]) {
            playAnim(2, 2);
        } else {
            playAnim(1, 2);
        }
    }
    setFlags(mSpecies->mShowFeatures);
    if (mAnimPlayer) {
        mAnimPlayer->fn_800F1F80(0.0f, g_identity);
    }
    fn_v21();
    if (strlen(mSpecies->mAugEffect)) {
        EffectHandle fx;
        const char* name = mSpecies->mAugEffect;
        CellList cells(getThingCell(this));
        fx.fn_800FE22C(name, &cells, 4, this, 0, Task::mManager, 8);
    }
}

// 0x800669E4
Critter::~Critter()
{
    g_critters.erase(mCritterId);
    setZone(0);
    for (int i = 0; i < 5; i++) {
        setGun(0, i);
    }
    if (mShadow) {
        delete (Shadow*)mShadow;
    }
    if (mController) {
        delete mController;
    }
    if (mAnimPlayer) {
        delete mAnimPlayer;
    }
    if (mLoopSound) {
        mLoopSound->stop();
        mLoopSound->releaseWhenDone();
        mLoopSound = 0;
    }
    for (int i = 0; i < 5; i++) {
        if (mFadingSounds[i]) {
            mFadingSounds[i]->stop();
            mFadingSounds[i]->releaseWhenDone();
            mFadingSounds[i] = 0;
        }
    }
    unk1AC = 0;
    if (mAnimSound) {
        if (mAnimSound->isLooped() || mAnimSound->isPlaying()) {
            mAnimSound->stop();
        }
        mAnimSound->releaseWhenDone();
        mAnimSound = 0;
    }
    if (mWeaponTracker) {
        delete mWeaponTracker;
    }
    g_sim->thingsToDelete->removeThing(this);
}

// 0x80066D6C
void Critter::fn_v22(int arg)
{
    g_spawnManager->critterGone(this);
    if (!(mFlags & 4)) {
        setFlags(mFlags | 4);
        if (mOwner.get() && !arg) {
            mOwner->fn_v02(mOwnerIndex);
        }
        mOwner = 0;
    }
    if (0 < g_crittersSetUp) {
        g_crittersSetUp--;
    }
    Thing::fn_80149D58();
}

// 0x80066E68
void Critter::remove()
{
    g_spawnManager->critterGone(this);
    if (!(mFlags & 4)) {
        setFlags(mFlags | 4);
        if (mOwner.get()) {
            mOwner->fn_v03(mOwnerIndex);
        }
        mOwner = 0;
    }
    if (0 < g_crittersSetUp) {
        g_crittersSetUp--;
    }
    Thing::fn_80149D58();
}

// 0x80066F58
void Critter::respawn()
{
    unk1BC.release();
    mEffect.release();
    CritterDesc desc;
    desc.mOwner = mOwner.get();
    desc.mOwnerIndex = mOwnerIndex;
    desc.mSpecies = mSpecies;
    desc.mCell = mZone;
    desc.mPosition = mPosition;
    desc.mRotation = mRotation;
    desc.mGround = mController ? mController->getGround() : 0;
    ((CritterRespawner*)g_sim->unkFC)->fn_v00(&desc);
    Thing::fn_80149D58();
}

// 0x80067064
Critter* Critter::findById(int id)
{
    std::hash_map<int, Critter*>::iterator it = g_critters.find(id);
    if (it != g_critters.end()) {
        return (*it).second;
    }
    return 0;
}

// 0x80067120
Critter* Critter::findByOwner(const char* owner, int i)
{
    std::hash_map<int, Critter*>::iterator it;
    for (it = g_critters.begin(); it != g_critters.end();
         ++it) {
        Critter* critter = (*it).second;
        CritterOwner* critterOwner = critter->mOwner.get();
        if ((i == -1 || i == critter->mOwnerIndex) && critterOwner && strcmp(critterOwner->fn_v06(), owner) == 0) {
            return critter;
        }
    }
    return 0;
}

static inline void fn_v21_inline(AABox& b, const Vec& e)  // grows it by e on each side
{
    b.mMin -= e;
    b.mMax += e;
}

void Critter::fn_v21()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 111 of 239 instructions differ
    // (ours has 6 fewer), starting before the call to AABox::makeEmpty.
    if (mSpecies->mUseSkeletonCollision && mAnimPlayer) {
        AABox b;
        mAnimPlayer->getBounds(mScale, b);
        if (!(b.mMin.mX > b.mMax.mX)) {
            Mat m;
            mRotation.toMatrix(m);
            m.setTranslation(mPosition);
            scaleRows(m, mScale);
            b.fn_8017EBC0(m, b);
        } else {
            float r = getRadius();
            float h = r * mSpecies->mCollisionAspectRatio;
            b.fn_8017EA60(mPosition);
            fn_v21_inline(b, Vec(r, r, h));
        }
        ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(b);
        float g = mSpecies->mBoundRadius - getRadius();
        if (0.0f < g) {
            fn_v21_inline(b, Vec(g, g, g));
        }
        mBounds = b;
    } else {
        Vec p = mPosition;
        float r = getRadius();
        Vec e(r, r, r * mSpecies->mCollisionAspectRatio);
        ((BoxTreeLeaf*)(ThingLeaf*)this)->setBounds(AABox(p - e, p + e));
        Vec ge(mSpecies->mBoundRadius, mSpecies->mBoundRadius, mSpecies->mBoundRadius);
        mBounds.mMin = p - ge;
        mBounds.mMax = p + ge;
    }
    Renderable::mRenderFlags |= 0x10000;
}

static inline Vec fn_8014A8A4_inline(const Vec& v, float k)  // its height scaled
{
    return Vec(v.mX, v.mY, v.mZ * k);
}

static inline Vec fn_8014A8A4_inline2(const Vec& a, const Vec& b)  // the product of each component
{
    return Vec(a.mX * b.mX, a.mY * b.mY, a.mZ * b.mZ);
}

int Critter::testSweep(const void* s, void* h)
{
    // NON-MATCHING: the original fills `a` (at the frame base) through an address register
    // after its first field; ours folds every offset
    const Sweep* seg = (const Sweep*)s;
    SweepHit* hit = (SweepHit*)h;
    if (unk28C || (seg->mMask & 0x2000) || !(seg->mMask & 0x8010)) {
        return 0;
    }
    float r = getRadius();
    if (r == 0.0f) {
        return 0;
    }
    float k = (r + seg->mRadius) / (r * mSpecies->mCollisionAspectRatio + seg->mHeight);
    Vec a = fn_8014A8A4_inline(seg->mFrom, k);
    Vec b = fn_8014A8A4_inline(seg->mTo, k);
    Vec q = fn_8014A8A4_inline2(getCenter(), Vec(1.0f, 1.0f, k));
    if (!fn_80188E88(seg->mRadius, r, a, b, q, q, (Contact*)hit)) {
        return 0;
    }
    hit->mSurface = SurfaceInfo(0x8011);
    hit->mPoint.mZ *= 1.0f / k;
    hit->mPointVelocity.mZ *= 1.0f / k;
    hit->mNormal.mZ *= k;
    float l = hit->mNormal.lengthSquared();
    if (l != 0.0f) {
        hit->mNormal *= fastRsqrt(l);
    }
    return 1;
}

static inline Vec fn_8014A8AC_inline(const Mat& m, const Vec& v)  // transforms a point
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

int Critter::testBox(void* a, const Mat* m, unsigned long mask, void* out)
{
    // NON-MATCHING: an if/else is laid out the other way round; 64 of 247 instructions differ (ours
    // has 1 fewer), starting before the call to Critter::getTransform.
    const AABox* box = (const AABox*)a;
    SweepHit* hit = (SweepHit*)out;
    if (mSpecies->mUseSkeletonCollision) {
        if (mAnimPlayer) {
            Mat t;
            getTransform(t);
            if (mAnimPlayer->fn_800F3BB4(t, mScale, box, m, out)) {
                hit->mSurface = SurfaceInfo(0x8011);
                return 1;
            }
        }
    } else {
        Vec lc = fn_8014A8AC_inline(m[1], mPosition);
        float r = getRadius();
        Vec pt;
        if (!box->fn_8017E950(lc, r, &pt)) {
            if (mSpecies->mCollisionAspectRatio <= 1.0f) {
                return 0;
            }
            Vec off = Vec(m[1].mValues[2][0], m[1].mValues[2][1], m[1].mValues[2][2]) * ((mSpecies->mCollisionAspectRatio - 1.0f) * r);
            if (!box->fn_8017E950(lc + off, r, &pt) && !box->fn_8017E950(lc - off, r, &pt)) {
                return 0;
            }
        }
        Vec dir = ((box->mMin + box->mMax) * 0.5f - mPosition).normalized();
        hit->mPoint = fn_8014A8AC_inline(m[0], pt);
        hit->mNormal = dir;
        hit->mTime = 0.0f;
        hit->mDepth = 0.0f;
        hit->mSurface = SurfaceInfo(0x8011);
        return 1;
    }
    return 0;
}

// 0x80067C7C
void Critter::getState(ThingState* out)
{
    Thing::getState(out);
    Vec hitPos = mAnimPlayer->fn_800F52B8(lbl_80065CA8_1);
    if (g_movieMode.getValue()) {
        hitPos = hitPos + Vec(0.0f, 0.0f, -0.5f);
    }
    Mat matrix;
    getTransform(matrix);
    *(Vec*)out = fn_8014A8AC_inline(matrix, hitPos);
    if (mController) {
        mController->canPause(out);
    }
}

// Into its frame, without the scale
static inline Vec fn_8014A8BC_inline(const Critter* c, const Vec& v)
{
    Quat q = c->mRotation.inverse();
    Vec r;
    q.rotate(v, r);
    return r;
}

// 0x80067DB4
Vec Critter::worldToLocal(const Vec& pos) const
{
    Vec delta = pos - mModelPosition;
    return fn_8014A8BC_inline(this, delta) * (1.0f / mScale);
}

// 0x80067EC0
void Critter::playAnimSound(const SoundData* sound, int arg)
{
    int i = 0;
    if (unk1AC != 4) {
        i = unk1AC + 1;
    }
    unk1AC = i;
    if (mFadingSounds[i]) {
        mFadingSounds[i]->stop();
        mFadingSounds[unk1AC]->releaseWhenDone();
    }
    mFadingSounds[unk1AC] = mAnimSound;
    mAnimSound = 0;
    if (sound) {
        Thing* thing =
            (Thing*)((Thing*)g_sim->cameraStack->top())->getTarget();
        int other = this != thing;
        unsigned long flags = 0;
        if (arg) {
            flags = 0x10;
        }
        if (other) {
            flags |= 0x20;
        }
        mAnimSound = createSound(sound, flags, 0);
        if (mAnimSound) {
            if (other) {
                mAnimSound->setFalloffStart(mSpecies->mSoundMinDist);
                mAnimSound->setFalloffEnd(mSpecies->mSoundMaxDist);
                mAnimSound->setPosition(mPosition);
            }
            mAnimSound->play();
        }
    }
}

static inline float fn_80068070_inline(float x)  // the time of one of x frames a second
{
    return 1.0f / x;
}

// 0x80068070
void Critter::updateSounds()
{
    for (int i = 0; i < 5; i++) {
        if (mFadingSounds[i]) {
            static float s_fadeStep = fn_80068070_inline(90.0f);
            float value = mFadingSounds[i]->getVolume() - s_fadeStep;
            if (value <= 0.0f || !mFadingSounds[i]->isPlaying()) {
                mFadingSounds[i]->stop();
                mFadingSounds[i]->releaseWhenDone();
                mFadingSounds[i] = 0;
            } else {
                if (mFadingSounds[i]->is3D()) {
                    mFadingSounds[i]->setPosition(getCenter());
                    mFadingSounds[i]->setVelocity(getVelocity());
                }
                mFadingSounds[i]->setVolume(value);
            }
        }
    }
    if (mAnimSound) {
        if (g_sakaiMode.get() != 0.0f) {
            mAnimSound->setPitch(-0.8f);
        }
        if (!mAnimSound->isPlaying() && !mAnimSound->isLooped()) {
            mAnimSound->stop();
            mAnimSound->releaseWhenDone();
            mAnimSound = 0;
        } else if (mAnimSound->is3D()) {
            mAnimSound->setPosition(getCenter());
            mAnimSound->setVelocity(getVelocity());
        }
    }
}

static inline Vec fn_800683D4_inline()  // the offset of its centre (none)
{
    return Vec(0.0f, 0.0f, 0.0f);
}

static inline void fn_800683D4_inline2(Vec& d, Vec v) { d = v; }  // sets a vector (passed by value)

void Critter::fn_800683D4(float t, const Vec& pos, const Quat& rot)
{
    // NON-MATCHING: register allocation differs near the call to moveThing.
    Vec p(pos.mX, pos.mY, pos.mZ + mSpecies->mAnchorZ * mScale);
    moveThing(this, pos);
    mRotation = rot;
    Vec o = fn_800683D4_inline();
    fn_800683D4_inline2(mModelPosition, p - o);
    fn_v21();
}

void Critter::fn_800684C4(const Vec& pos, const Quat& rot, LevelCell* cell)
{
    // NON-MATCHING: register allocation differs near the call to placeThing.
    Vec p(pos.mX, pos.mY, pos.mZ + mSpecies->mAnchorZ * mScale);
    placeThing(this, pos, cell);
    mRotation = rot;
    Vec o = fn_800683D4_inline();
    fn_800683D4_inline2(mModelPosition, p - o);
    fn_v21();
}

// 0x800685B8
float Critter::adjustDamage(float valueA, int valueB)
{
    char scaled = mSpecies->mVulnerable;
    char resist = mSpecies->mImmune;
    if (valueB >= 0x20) {
        if (resist & 0x20) {
            valueA *= 0.25f;
        }
        valueB -= 0x20;
    }
    switch (valueB) {
    case 1:
        if (resist & 1) {
            valueA *= 0.25f;
        }
        break;
    case 2:
        if (resist & 2) {
            valueA *= 0.25f;
        }
        break;
    case 3:
        if (resist & 4) {
            valueA *= 0.25f;
        }
        break;
    case 4:
        if (resist & 8) {
            valueA *= 0.25f;
        }
        break;
    case 0:
        if (resist & 0x10) {
            valueA *= 0.25f;
        }
        break;
    }
    switch (valueB) {
    case 1:
        if (scaled & 1) {
            return valueA * g_pMissionTracker->getFlamePower();
        }
        break;
    case 2:
        if (scaled & 2) {
            return valueA * g_pMissionTracker->getCrystalPower();
        }
        break;
    case 3:
        if (scaled & 4) {
            return valueA * g_pMissionTracker->getIcePower();
        }
        break;
    case 4:
        if (scaled & 8) {
            return valueA * g_pMissionTracker->getElecPower();
        }
        break;
    case 0:
        if (scaled & 0x10) {
            return valueA;
        }
        break;
    case 0x20:
        if (scaled & 0x20) {
            return valueA;
        }
        break;
    }
    return valueA;
}

void Critter::fn_80068728(const char* fx)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 35 of 67 instructions differ
    // (ours has 3 fewer), starting before the call to PSMTX44Identity.
    Mat m;
    PSMTX44Identity(m.mValues);
    CellList cells(getThingCell(this));
    mEffect.fn_800FE22C(fx, &cells, 1, this, &m, getMainScheduler(), 7);
}

// 0x80068834
int Critter::broadcast(float radius, const Vec& pos, const void* msg, int arg)
{
    BoxTreeLeafVector found(0);
    int count = fn_8014949C((BoxTree*)g_sim->things, pos, radius, found);
    for (int i = 0; i < count; i++) {
        Thing* thing = (Thing*)(ThingLeaf*)found[i];
        if (!arg) {
            thing->handleMessage(msg);
        } else if (thing->asCritter()) {
            thing->handleMessage(msg);
        }
    }
    return count != 0;
}

static inline float fn_80068980_inline(const Vec& a, const Vec& b)  // the squared distance
{
    float x = a.mX - b.mX;
    float y = a.mY - b.mY;
    float z = a.mZ - b.mZ;
    return (y * y) + (x * x) + z * z;
}

void Critter::fn_80068980()
{
    // NON-MATCHING: 20 of 136 instructions differ, starting before the call to getHeading.
    float a = 1.0f;
    Vec c = ((Thing*)g_sim->cameraStack->top())->getCenter();
    Vec p = ((Thing*)g_sim->playerCritter)->getCenter();
    Vec m = getCenter();
    float l = (m - c).lengthSquared();
    if (l < fn_80068980_inline(p, c)) {
        float h0 = getHeading(p - c);
        float h1 = getHeading(m - c);
        float t = wrapValue(h1 - h0, -3.1415927f, 3.1415927f);
        float ang = fabs(t);
        float fov = ((CameraThing*)g_sim->cameraStack->top())->fn_v21();
        a = ang * fov * 0.017453292f * 0.5f + 0.5f;
    }
    if (1.0f > a) {
        mAnimPlayer->unk1B0 |= 0x40000000;
    } else {
        mAnimPlayer->unk1B0 &= ~0x40000000;
    }
    mOpacity = a;
}

void Critter::update()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 52 of 291 instructions differ (ours has 1 more), starting before the call to
    // Critter::updateSounds.
    if (!mBeingBorn && mSpecies->mCameraLOSFade) {
        fn_80068980();
    }
    if (g_renderHitzones.getValue() && mWeaponTracker) {
        mWeaponTracker->drawBone(-1);
    }
    switch (getPriority()) {
    case 6:
    default: {
        if (mHealth < 99999999) {
            fn_80069340();
        }
        if (mLoopSound) {
            mLoopSound->setPosition(getCenter());
            mLoopSound->setVelocity(getVelocity());
        } else if (mSpecies->mLoopSound) {
            mLoopSound = createSound(mSpecies->mLoopSound, 0x30, 0);
            float d = mSpecies->mAmbientCutoffDistance;
            if (5.0f < d) {
                d = 5.0f;
            }
            mLoopSound->setFalloffStart(d);
            mLoopSound->setFalloffEnd(mSpecies->mAmbientCutoffDistance);
            mLoopSound->setPosition(getCenter());
            mLoopSound->setVelocity(getVelocity());
            mLoopSound->setFadeInTime(0.5f);
            mLoopSound->setFadeOutTime(0.5f);
            mLoopSound->play();
        }
        updateSounds();
        Vec c = ((Thing*)g_sim->cameraStack->top())->getCenter();
        Vec m = getCenter();
        float r = mSpecies->mAwakeDistance;
        if (r == 0.0f || ((c.mX - m.mX) * (c.mX - m.mX)) + ((c.mZ - m.mZ) * (c.mZ - m.mZ)) +
                                  (c.mY - m.mY) * (c.mY - m.mY) <
                              r * r) {
            mFarTime = 0.0f;
        } else {
            mFarTime += 1.0f / 60.0f;
            if (2.0f <= mFarTime && mEffect.isEmpty() && mController && mController->canRespawn()) {
                respawn();
                return;
            }
        }
        mPriority = 8;
        fn_80065CA8_inline(this, 0);
        break;
    }
    case 8:
        if (mAnimPlayer) {
            mAnimPlayer->fn_800F1F80(0.0f, g_identity);
            mAnimPlayer->fn_800F2A58();
            if (mSpecies->mUseSkeletonCollision) {
                fn_v21();
            }
        }
        mPriority = 6;
        fn_80065CA8_inline(this, 1);
        break;
    }
}

void Critter::getBone(int bone, BoneInfo* out)
{
    // NON-MATCHING: 33 of 112 instructions differ (ours has 1 fewer), starting before the call to
    // AnimPlayer::getBone.
    switch (bone) {
    default:
        mAnimPlayer->getBone(bone, out);
        break;
    case 0x10001: {
        Vec d;
        Vec* p = new (&out->mPosition) Vec;
        if (p) *p = mHitPoint;
        d = mHitDirection;
        out->mRotation = rotationFromDirection(d, 0.0f);
        out->mScale.set(1.0f, 1.0f, 1.0f);
        out->mValid = 1;
        out->mHasMatrix = 0;
        break;
    }
    case 0x10002:
        out->mPosition = mAnimPlayer->fn_800F52B8(lbl_80065CA8_0);
        out->mPosition.mZ += mWaterHeight;
        out->mRotation = Quat(0.0f, 0.0f, 0.0f, 1.0f);
        out->mScale.set(1.0f, 1.0f, 1.0f);
        out->mValid = 1;
        out->mHasMatrix = 0;
        break;
    case 0:
        out->mValid = 0;
        out->mHasMatrix = 0;
        break;
    }
}

// 0x800691E8
void Critter::attachRenderable(Renderable* renderable)
{
    mAttached.push_back(renderable);
}

// A self-relative pointer to what it points to
static inline const char* fn_80069340_inline(const void* p)
{
    return (const char*)p + *(const int*)p;
}

void Critter::fn_80069340()
{
    // NON-MATCHING: 142 of 220 instructions differ (ours has 1 fewer), starting before the call to
    // AnimPlayer::getMaterialInUse.
    if (--mFlashTime < 0) {
        mFlashTime = 0;
    }
    if (mFlashState == 0) {
        if (mFlashTime) {
            mFlashState = 1;
        }
    } else if (mFlashState == 1) {
        unsigned int n = *(const int*)fn_80069340_inline(fn_80069340_inline((const char*)mAnimPlayer->mSkeleton + 0xC));
        for (int i = 0; i < n; i++) {
            MaterialDef* sh = (MaterialDef*)mAnimPlayer->getMaterialInUse(i);
            if (!sh) {
                return;
            }
            static MaterialDef s_flashMaterial;
            s_flashMaterial.mMoves = 1;
            s_flashMaterial.mType = 3;
            s_flashMaterial.mColors.mSecond = Vec(g_whiteF.mX, g_whiteF.mY, g_whiteF.mZ);
            s_flashMaterial.mColors.mFirst = s_flashMaterial.mColors.unk18 = s_flashMaterial.mColors.mThird = Vec(g_blackF);
            s_flashMaterial.mColors.unk30 = 0.0f;
            s_flashMaterial.mColors.mSecond.mX = 1.0f;
            s_flashMaterial.mColors.mSecond.mY = 1.0f;
            s_flashMaterial.mColors.mSecond.mZ = 1.0f;
            s_flashMaterial.mFlags = 0;
            s_flashMaterial.mAlpha = 1.0f;
            s_flashMaterial.unk44 = 0;
            s_flashMaterial.unk48 = 0.5f;
            s_flashMaterial.mOpaqueMode = 0;
            s_flashMaterial.mBlendMode = 500;
            s_flashMaterial.mLayerCount = 2;
            s_flashMaterial.mLayers[0] = sh->mLayers[0];
            s_flashMaterial.mLayers[0].mCoordMode = 0;
            s_flashMaterial.mLayers[0].mFrame = 0.0f;
            (*(s_flashMaterial.mLayers + 0)).mFrameSpeed = 30.0f;
            s_flashMaterial.mLayers[0].mByName = 0;
            s_flashMaterial.mLayers[0].mTexture = sh->mLayers[0].mTexture;
            s_flashMaterial.mLayers[1].resetTransform();
            (*(s_flashMaterial.mLayers + 1)).mCoordMode = 0;
            s_flashMaterial.mLayers[1].mFrame = 0.0f;
            s_flashMaterial.mLayers[1].mFrameSpeed = 30.0f;
            s_flashMaterial.mLayers[1].mByName = 1;
            s_flashMaterial.mLayers[1].mTexture = RelativePtr("fx_textures/flash_0000.tif");
            MaterialDef* n = new MaterialDef(s_flashMaterial);
            mAnimPlayer->setMaterial(i, n);
        }
        mFlashState++;
    } else if (!mFlashTime) {
        mAnimPlayer->deleteMaterials();
        mFlashState = 0;
    }
}

// 0x800696B0
void Critter::fn_800696B0()
{
    if (mHitEffect.isEmpty() && mSpecies && strlen(mSpecies->mTrailEffect)) {
        const char* name = mSpecies->mTrailEffect;
        CellList cells(getThingCell(this));
        mHitEffect.fn_800FE22C(name, &cells, 0, this, 0, Task::mManager, 8);
    }
}

// 0x8006A7F8
void CritterController::setCritter(Critter* critter, const CritterDesc* desc)
{
}

// 0x8006A7FC
void CritterController::fn_8006A7FC(const int* msg)
{
}

// 0x8006A800
void CritterController::fn_8006A800()
{
}

// 0x8006A804
void CritterController::canPause(ThingState* state)
{
}

// 0x8006A808
int CritterController::canRespawn()
{
    return 1;
}

// 0x8006A810
void CritterController::fn_8006A810()
{
}

// 0x8006A814
void CritterController::setVelocity(const Vec& vel)
{
    mVelocity = vel;
}

// 0x8006A830
Thing* CritterController::getGround()
{
    return 0;
}

// 0x8006A838
int Critter::getCritterId()
{
    return mCritterId;
}

// 0x8006A840
float Critter::fn_8006A840()
{
    return unk264;
}

// 0x8006A848
const AABox* Critter::fn_v19()
{
    return &mBounds;
}

// 0x8006A850
Species* Critter::getSpecies()
{
    return mSpecies;
}

// 0x8006A858
Quat Critter::getRotation() const
{
    return mRotation;
}

// 0x8006A884
AnimPlayer* Critter::getAnimPlayer()
{
    return mAnimPlayer;
}

// 0x8006A88C
AnimPlayer* Critter::fn_8006A88C()
{
    return mAnimPlayer;
}

// 0x8006A894
int Critter::getAnim()
{
    return mAnim;
}

// 0x8006A89C
int Critter::fn_8006A89C()
{
    return mResource;
}

// 0x8006A8A4
Vec Critter::getVelocity() const
{
    if (mController) {
        return mController->mVelocity;
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x8006A8E4
Gun* Critter::getGun(int i)
{
    return mGuns[i].get();
}

// 0x8006A8F4
int Critter::getTarget()
{
    return (int)mTarget.get();
}

// 0x8006A90C
void Critter::setTarget(Thing* thing)
{
    mTarget = thing;
}

// 0x8006A980
int Critter::fn_8006A980()
{
    return unk1B8;
}

// 0x8006A988
void Critter::fn_8006A988(int arg)
{
    unk1B8 = arg;
}

// 0x8006A990
int Critter::fn_8006A990()
{
    return unk250;
}

// 0x8006A998
void Critter::fn_8006A998(int arg)
{
    unk250 = arg;
}

// 0x8006A9A0
int Critter::fn_8006A9A0()
{
    return unk258;
}

// 0x8006A9A8
int Critter::fn_8006A9A8()
{
    return unk25C;
}

// 0x8006A9B0
void Critter::setBeingBorn(int arg)
{
    mBeingBorn = arg;
}

// 0x8006A9B8
int Critter::isBeingBorn()
{
    return mBeingBorn;
}

// 0x8006A9C0
float Critter::getScale()
{
    return mScale;
}

// 0x8006A9C8
void Critter::setWaterHeight(float valueA)
{
    mWaterHeight = valueA;
}

// 0x8006A9D0
float Critter::getWaterHeight()
{
    return mWaterHeight;
}

// 0x8006A9D8
int Critter::getAIState()
{
    return mAIState;
}

// 0x8006A9E0
void Critter::setAIState(int arg)
{
    mAIState = arg;
}

// 0x8006A9E8
void Critter::setWeaponTracker(WeaponTracker* weapon)
{
    mWeaponTracker = weapon;
}

// 0x8006A9F0
WeaponTracker* Critter::getWeaponTracker()
{
    return mWeaponTracker;
}

// 0x8006A9F8
float Critter::fn_8006A9F8()
{
    return unk220;
}

// 0x8006AA00
void Critter::fn_8006AA00(float valueA)
{
    unk220 = fabs(valueA);
}

// 0x8006AA0C
int Critter::fn_8006AA0C()
{
    return unk214;
}

// 0x8006AA14
void Critter::setFlashTime(int arg)
{
    mFlashTime = arg;
}

// 0x8006AA1C
int Critter::isFlashing()
{
    if (0 < mFlashTime) {
        return 1;
    }
    return 0;
}

// 0x8006AA34
int Critter::getFlashTime()
{
    return mFlashTime;
}

// 0x8006AA3C
void Critter::fn_8006AA3C()
{
    unk28C = 1;
}

// 0x8006AA48
void Critter::fn_8006AA48()
{
    unk28C = 0;
}

// 0x8006AA54
float Critter::getKnockback()
{
    return mKnockback;
}

// 0x8006AA5C
void Critter::heal(int arg)
{
    takeDamage(-arg);
}

// 0x8006AA80
int Critter::getHealth()
{
    return mHealth;
}

// 0x8006AA88
void Critter::setHonor(float valueA)
{
    mHonor = valueA;
}

// 0x8006AA90
float Critter::getHonor()
{
    return mHonor;
}

// 0x8006AA98
void Critter::useKeys(int count)
{
    addKeys(-count);
}

// 0x8006AABC
int Critter::fn_8006AABC()
{
    return unk240;
}

// 0x8006AAC4
void Critter::fn_8006AAC4()
{
    unk240 = 0;
}

// 0x8006AAD0
int Critter::fn_8006AAD0()
{
    return unk234;
}

// 0x8006AAD8
void Critter::fn_8006AAD8(int arg)
{
    unk234 = arg;
}

// 0x8006AAE0
float Critter::getOpacity()
{
    return mOpacity;
}

// 0x8006AAE8
void Critter::setOpacity(float valueA)
{
    mOpacity = valueA;
}

// 0x8006AAF0
RefList* Critter::getOwner()
{
    return mOwner.mList;
}

// 0x8006AAF8
int Critter::getOwnerIndex()
{
    return mOwnerIndex;
}

// 0x8006AB00
void Critter::fn_8006AB00(int arg)
{
    unk208 = (void*)arg;
}

// 0x8006AB08
int Critter::fn_8006AB08()
{
    return (int)unk208;
}

// 0x8006AB10
int Critter::asCritter()
{
    // An empty function
}

// 0x8006AB14
int Critter::isReflection()
{
    return 1;
}

// 0x8006AB1C
void Critter::fn_v02(CellList& out)
{
    CellId id = getThingCell(this);
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    out = cells;
}

// 0x8006AC28
void Critter::setModel(void* model)
{
    if (!model) {
        return;
    }
    float time = 0.0f;
    int anim = 0;
    unsigned long flags;
    if (mAnimPlayer) {
        anim = mResource;
        flags = mAnimPlayer->getFlags();
        time = mAnimPlayer->getProgress();
        if (mAnimPlayer) {
            delete mAnimPlayer;
        }
    }
    mAnimPlayer = new AnimPlayer(model, Task::mManager);
    if (mAnimPlayer) {
        if (anim) {
            mAnimPlayer->fn_800F13A0(anim, flags);
            AnimPlayer* player = mAnimPlayer;
            player->setTime(time * player->getLength());
        }
        resetPose();
    }
}

// 0x8006ACF8
void Critter::setController(CritterController* controller, int arg)
{
    mController = controller;
    if (arg) {
        CritterDesc desc;
        mController->setCritter(this, &desc);
    }
}

// 0x8006AD64
void Critter::setScale(float valueA)
{
    mScale = valueA;
    fn_v21();
}

// 0x8006AD9C
void Critter::getUnscaledTransform(Mat& matrix)
{
    mRotation.toMatrix(matrix);
    const Vec& pos = mModelPosition;
    matrix.mValues[3][0] = pos.mX;
    matrix.mValues[3][1] = pos.mY;
    matrix.mValues[3][2] = pos.mZ;
}

// 0x8006ADEC
void Critter::getTransform(Mat& matrix)
{
    mRotation.toMatrix(matrix);
    const Vec& pos = mModelPosition;
    matrix.mValues[3][0] = pos.mX;
    matrix.mValues[3][1] = pos.mY;
    matrix.mValues[3][2] = pos.mZ;
    scaleRows(matrix, mScale);
}

// Out of its frame, without the position
static inline Vec fn_8014A8DC_inline(const Critter* c, const Vec& p)
{
    Vec a = p * c->mScale;
    Vec r;
    c->mRotation.rotate(a, r);
    return r;
}

// 0x8006AE48
Vec Critter::localToWorld(const Vec& pos) const
{
    return fn_8014A8DC_inline(this, pos) + mModelPosition;
}

// 0x8006AEFC
void Critter::playAnim(int anim, int mode)
{
    if (!mAnimPlayer) {
        mAnim = anim;
        return;
    }
    bool keep = false;
    float time = 0.0f;
    if (mode & 2) {
        if (mAnim == anim) {
            return;
        }
        if (animContinues(mAnim, anim)) {
            keep = true;
            time = mAnimPlayer->getProgress();
        }
    }
    mAnim = anim;
    int res = mSpecies->mAnims[anim];
    if (res) {
        mResource = res;
        mAnimPlayer->fn_800F13A0(res, mode);
        if (keep) {
            AnimPlayer* player = mAnimPlayer;
            player->setTime(time * player->getLength());
        }
    }
    playAnimSound(fn_800D2588(mSpecies, anim), mode >> 1 & 1);
}

// 0x8006AFF4
void Critter::playAnimWithSound(int anim, int sound, int mode)
{
    if (!mAnimPlayer) {
        mAnim = 0xAB;
        return;
    }
    bool keep = false;
    float time = 0.0f;
    if (mode & 2) {
        if (mResource == anim) {
            return;
        }
        time = mAnimPlayer->getProgress();
        keep = true;
    }
    mAnim = 0xAB;
    if (anim) {
        mResource = anim;
        mAnimPlayer->fn_800F13A0(anim, mode);
        if (keep) {
            AnimPlayer* player = mAnimPlayer;
            player->setTime(time * player->getLength());
        }
    }
    playAnimSound((const SoundData*)sound, mode >> 1 & 1);
}

// The position of a bone of its model
static inline Vec fn_8006B0C8_inline(AnimPlayer* m, const char* bone, int s, float time)
{
    return m->fn_800F0F28(time, bone, s);
}

void Critter::fn_8006B0C8(const Vec& p, const char* bone, const Vec& to, const Quat& rot,
                                 LevelCell* cell)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to AnimPlayer::fn_800F0F28.
    placeThing(this, p, cell);
    mRotation = rot;
    Vec o;
    if (bone && mAnimPlayer && mResource) {
        o = fn_8006B0C8_inline(mAnimPlayer, bone, mResource, mAnimPlayer->getTime());
        mRotation.rotate(o, o);
    } else {
        o.set(0.0f, 0.0f, 0.0f);
    }
    mModelPosition = to - o;
    fn_v21();
}

void Critter::fn_8006B21C(float t, const Vec& a, const char* bone, const Vec& c, const Quat& rot)
{
    // NON-MATCHING: the original has `mr r3, r29` where ours has `addi r3, r1, 0x18` near the call
    // to AnimPlayer::fn_800F0F28.
    moveThing(this, a);
    mRotation = rot;
    Vec o;
    if (bone && mAnimPlayer && mResource) {
        o = fn_8006B0C8_inline(mAnimPlayer, bone, mResource, mAnimPlayer->getTime() + t * mAnimPlayer->getSpeed());
        mRotation.rotate(o, o);
    } else {
        o.set(0.0f, 0.0f, 0.0f);
    }
    mModelPosition = c - o;
    fn_v21();
}

// 0x8006B390
void Critter::move(const Vec& delta)
{
    mModelPosition += delta;
    const Vec& point = mPosition;
    moveThing(this, point + delta);
    fn_v21();
}

// 0x8006B444
void Critter::setKnockback(float damage)
{
    if (damage < 0.0f) {
        mKnockback = 0.0f;
        return;
    }
    mKnockback = damage;
}

// 0x8006B464
void Critter::setHealth(int arg)
{
    if (this != g_sim->playerCritter || !g_godMode) {
        mHealth = arg;
        float factor = 1.0f;
        if (this == g_sim->playerCritter) {
            factor = g_pMissionTracker->fn_80093A94_inline();
        }
        if (arg < 1) {
            mHealth = 0;
        }
        if ((float)mHealth > factor * (float)getSpeciesHealth(mSpecies)) {
            mHealth = (int)(factor * (float)getSpeciesHealth(mSpecies));
        }
    }
}

// 0x8006B58C
int Critter::takeDamage(int arg)
{
    float factor = 1.0f;
    if (this != g_sim->playerCritter ||
        (factor = g_pMissionTracker->fn_80093A94_inline(), !g_godMode)) {
        mHealth -= arg;
        if (mHealth < 1) {
            mHealth = 0;
        }
        if (this == g_sim->playerCritter) {
            float cosine = (float)mHealth;
            float mult = (float)mSpecies->mHitPoints * factor;
            if (cosine > mult) {
                mHealth = (int)mult;
            }
        }
    }
    return mHealth;
}

// 0x8006B668
void Critter::resetHealth()
{
    float factor = 1.0f;
    if (this == g_sim->playerCritter) {
        factor = g_pMissionTracker->fn_80093A94_inline();
    }
    mHealth = (int)((float)mSpecies->mHitPoints * factor);
}

// 0x8006B6E8
float Critter::addHonor(float valueA)
{
    float factor = 1.0f;
    if (this == g_sim->playerCritter) {
        factor = g_pMissionTracker->fn_80093A94_inline2();
    }
    float height = mHonor + valueA;
    mHonor = height;
    if (0.0f > height) {
        mHonor = 0.0f;
    } else {
        float mult = (float)mSpecies->mMaxHonor * factor;
        if (height > mult) {
            mHonor = mult;
        }
    }
    return mHonor;
}

// 0x8006B784
void Critter::resetHonor()
{
    float factor = 1.0f;
    if (this == g_sim->playerCritter) {
        factor = g_pMissionTracker->fn_80093A94_inline2();
    }
    mHonor = (float)mSpecies->mMaxHonor * factor;
}

// 0x8006B7F0
float Critter::getMaxHonor()
{
    float factor = 1.0f;
    if (this == g_sim->playerCritter) {
        factor = g_pMissionTracker->fn_80093A94_inline2();
    }
    return (float)mSpecies->mMaxHonor * factor;
}

// 0x8006B858
void Critter::fn_8006B858(int arg)
{
    unk238 = arg;
}

// 0x8006B860
int Critter::fn_8006B860()
{
    return unk238;
}

// 0x8006B868
int Critter::addKeys(int count)
{
    return mKeys += count;
}

// 0x8006B87C
void Critter::setKeys(int count)
{
    mKeys = count;
}

// 0x8006B884
int Critter::getKeys()
{
    return mKeys;
}

// 0x8006B88C
void Critter::handleMessage(const void* entry)
{
    if (mController) {
        mController->fn_8006A7FC((const int*)entry);
    }
}

// 0x8006B8CC
void Critter::getLastHit(Vec* pos, Vec* delta)
{
    if (pos) {
        *pos = mHitPoint;
    }
    if (!delta) {
        return;
    }
    *delta = mHitDirection;
}

// 0x8006B918
void Critter::setLastHit(const Vec* pos, const Vec* delta)
{
    if (pos) {
        mHitPoint = *pos;
    }
    if (!delta) {
        return;
    }
    mHitDirection = *delta;
}

// 0x8006B964
void Critter::stopEffect()
{
    mEffect.stop(1);
}

// 0x8006B98C
void Critter::resetPose()
{
    if (mAnimPlayer) {
        mAnimPlayer->fn_800F1F80(0.0f, g_identity);
        mAnimPlayer->fn_800F2A58();
        if (mSpecies->mUseSkeletonCollision) {
            fn_v21();
        }
    }
}

// 0x8006BA04
int Critter::findBone(const char* name)
{
    if (strcmp(name, lbl_80065CA8_6) == 0) {
        return 0x10001;
    }
    if (strcmp(name, lbl_80065CA8_7) == 0) {
        return 0x10002;
    }
    if (mAnimPlayer) {
        return mAnimPlayer->fn_800F0768(name);
    }
    return 0;
}

// 0x8006BA8C
void Critter::getMatrix(Mat& matrix)
{
    mRotation.toMatrix(matrix);
    const Vec& pos = mModelPosition;
    matrix.mValues[3][0] = pos.mX;
    matrix.mValues[3][1] = pos.mY;
    matrix.mValues[3][2] = pos.mZ;
    scaleRows(matrix, mScale);
}

// 0x8006BAE8
void Critter::detachRenderable(Renderable* renderable)
{
    std::vector<Renderable*>::iterator it = std::find(mAttached.begin(), mAttached.end(), renderable);
    if (it != mAttached.end()) {
        mAttached.erase(it);
    }
}

// 0x8006BB58
float Critter::getRadius()
{
    return mScale * mSpecies->mBaseCollisionRadius;
}

// 0x8006BB6C
float Critter::getMaxDistance()
{
    return mSpecies->mFarClip;
}

// 0x8006BB78
CritterController::CritterController() : mVelocity(0.0f, 0.0f, 0.0f)
{
}

// 0x8006BBA0
CritterController::~CritterController()
{
}

// 0x8006BBD4
void Critter::setGun(Gun* gun, int i)
{
    mGuns[i].reset(gun);
}

// 0x8006BC38
int Critter::fn_8006BC38(int arg)
{
    unk290 = arg;
    return 0;
}

// 0x8006BC44
void Critter::stopHitEffect()
{
    EffectHandle* fx = &mHitEffect;
    if (!fx->isEmpty()) {
        fx->stop(0);
        fx->release();
    }
}

// 0x8006BC90
int Critter::isVisibleToPlayer()
{
    if (mVisibility) {
        return mVisibility->fn_80065C74();
    }
    return 1;
}

// The animation names, by number, and the animation each one falls back to (-1: none)
// (jackmain/species.cpp looks them up)
struct AnimName {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
};

extern const AnimName g_animNames[];
const AnimName g_animNames[] = {
    {"initial", 0},
    {"idle", 1},
    {"idle_1", 2},
    {"idle_2", 3},
    {"idle_3", 4},
    {"idle_4", 5},
    {"idle_5", 6},
    {"idle_6", 7},
    {"idle_transition", 8},
    {"idle_sword", 9},
    {"idle_damage", 10},
    {"idle_reset_damage", 11},
    {"fidget", 12},
    {"fidget_1", 13},
    {"fidget_2", 14},
    {"fidget_3", 15},
    {"fidget_4", 16},
    {"fidget_5", 17},
    {"fidget_6", 18},
    {"fidget_7", 19},
    {"fidget_8", 20},
    {"fidget_9", 21},
    {"fidget_10", 22},
    {"fidget_11", 23},
    {"fidget_12", 24},
    {"fidget_13", 25},
    {"fidget_14", 26},
    {"fidget_15", 27},
    {"fidget_16", 28},
    {"rare_fidget", 1},
    {"rare_fidget_1", 1},
    {"rare_fidget_2", 1},
    {"rare_fidget_3", 1},
    {"fidget_damage", 1},
    {"fidget_damage_1", 1},
    {"fidget_damage_2", 1},
    {"fidget_damage_3", 1},
    {"walk_sword", 40},
    {"jog_sword", 40},
    {"run_sword", 40},
    {"walk", 40},
    {"jog", 40},
    {"run", 40},
    {"stalk", 40},
    {"jumpland_standing", 44},
    {"jumpland_walk", 45},
    {"jumpland_run", 46},
    {"slide", -1},
    {"walk_backwards", 48},
    {"run_backwards", 48},
    {"tilt_f", 50},
    {"tilt_b", 51},
    {"tilt_l", 52},
    {"tilt_r", 53},
    {"take_off", 54},
    {"stand_up", 55},
    {"birth", 56},
    {"hidden", 57},
    {"burrow", 58},
    {"slash_front_1", 59},
    {"slash_front_2", 60},
    {"slash_front_3", 61},
    {"slash_front_4", 62},
    {"slash_front_03", 63},
    {"slash_front_04", 64},
    {"slash_right_1", 65},
    {"slash_right_2", 66},
    {"slash_left_1", 67},
    {"slash_left_2", 68},
    {"slash_behind_1", 69},
    {"slash_behind_2", 70},
    {"att_djump_begin", 71},
    {"att_djump_idle", 72},
    {"att_djump_end", 73},
    {"att_jump", 74},
    {"att_jump_swipe", 75},
    {"att_jump_chop", 76},
    {"attack_overhead_1", 77},
    {"attack_overhead_2", 78},
    {"attack_overhead_3", 79},
    {"attack_overhead_4", 80},
    {"roll", 81},
    {"guard", 82},
    {"guard_01", 83},
    {"guard_02", 84},
    {"guard_break", 85},
    {"guard_reset", 86},
    {"damage_01", 87},
    {"jump", 88},
    {"jump_standing", 89},
    {"superjump", -1},
    {"fall", 91},
    {"fall_attack", -1},
    {"jump_start", 93},
    {"jump_fall", -1},
    {"jump_fall_idle", 95},
    {"roll", 96},
    {"fall_big", -1},
    {"hover", -1},
    {"death_backward", 99},
    {"death_sudden", 100},
    {"death_ground", 101},
    {"death_fall", 102},
    {"death", 103},
    {"run_begin", -1},
    {"run_end", -1},
    {"sidestep_left", -1},
    {"sidestep_right", -1},
    {"ball", -1},
    {"crash", 109},
    {"crash_idle", 110},
    {"crash_recover", 111},
    {"ouch", 112},
    {"ouch_1", 113},
    {"ouch_2", 114},
    {"ouch_3", 115},
    {"ouch_4", 116},
    {"ouch_5", 117},
    {"ouch_6", 118},
    {"ouch_1r", 119},
    {"ouch_1l", 120},
    {"ouch_1b", -1},
    {"damage_01", 122},
    {"shoot_middle", 123},
    {"shoot_middle_1", 124},
    {"shoot_middle_2", 125},
    {"shoot_middle_3", 126},
    {"shoot_middle_f", 127},
    {"shoot_middle_b", 128},
    {"shoot_middle_l", 129},
    {"shoot_middle_r", 130},
    {"attack_gun_prep", 131},
    {"attack", 132},
    {"attack_1", 133},
    {"attack_2", 134},
    {"attack_3", 135},
    {"attack_4", 136},
    {"attack_5", 137},
    {"attack_6", 138},
    {"attack_7", 139},
    {"attack_8", 140},
    {"attack_9", 141},
    {"attack_10", 142},
    {"attack_11", 143},
    {"attack_12", 144},
    {"attack_idle_1", 145},
    {"attack_idle_2", 146},
    {"attack_idle_3", 147},
    {"attack_recover_1", 148},
    {"attack_recover_2", 149},
    {"attack_recover_3", 150},
    {"attack_prep_1", 151},
    {"attack_prep_2", 152},
    {"attack_prep_3", 153},
    {"open_mouth_idle", 154},
    {"close_mouth", 155},
    {"grow", 156},
    {"shrink", 157},
    {"jump_off", 158},
    {"eject", 159},
    {"float", 160},
    {"fly", 161},
    {"fly_forward", -1},
    {"dive", -1},
    {"use", 164},
    {"celebrate", 165},
    {"celebrate_1", 166},
    {"celebrate_2", 167},
    {"angry", 168},
    {"trance_1", 169},
    {"getup_1", 170},
    {"resource", -1},
    {"recoil", 172},
    {"recoil_l", 173},
    {"recoil_r", 174},
    {"idle_reset", 175},
    {"idle_reset_sword", 176},
    {"sheath", 177},
    {"shuffle", 178},
    {"climb", 179},
    {"climb_mount", 180},
    {"climb_dismount", -1},
    {"climb_idle", -1},
    {"climbdown", 183},
    {"climbdown_mount", -1},
    {"climbdown_dismount", -1},
    {"climbdown_slide", -1},
    {"idle_sh", -1},
    {"idle_sword_sh", -1},
    {"triplejump_begin", -1},
    {"triplejump_idle", -1},
    {"triplejump_end", -1},
    {"bow_idle", -1},
    {"bow_draw", -1},
    {"bow_flex", -1},
    {"bow_aim", -1},
    {"bow_shoot", -1},
    {"bow_putaway", -1},
    {"dodge_back", 198},
    {"dodge_right", -1},
    {"dodge_left", -1},
    {"dodge_forward", -1},
    {"strafe_right", -1},
    {"strafe_left", -1},
    {"strafe_forward", -1},
    {"strafe_back", -1},
    {"strafe_idle", -1},
    {"block", 207},
    {"block_1", -1},
    {"block_2", -1},
    {"block_3", -1},
    {"att_block", 211},
    {"guard_deflect_vert", -1},
    {"guard_deflect_horiz", -1},
    {"guard_deflect_l", -1},
    {"guard_deflect_r", -1},
    {"guard_deflect_lrear", -1},
    {"guard_deflect_rrear", -1},
    {"knockdown", -1},
    {"knockdown_idle", -1},
    {"knockdown_land", -1},
    {"switch", -1},
    {"key", -1},
    {"meditate_begin", -1},
    {"meditate_idle", -1},
    {"meditate_end", -1},
    {"turn", -1},
    {"fidget_hat_begin", -1},
    {"fidget_hat_idle", -1},
    {"fidget_hat_end", -1},
    {"ouch_front", -1},
    {"ouch_front_sword", -1},
    {"ouch_rear", -1},
    {"ouch_rear_sword", -1},
    {"ouch_run", -1},
    {"ouch_run_sword", -1},
    {"charge_up", -1},
    {"charge", -1},
    {"charge_end", -1},
};

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
