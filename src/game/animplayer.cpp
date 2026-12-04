#line 2 "c:/ad/jack/src/game/animplayer.cpp"
// The file name is made up (the original's isn't known).
// The animation player (game/animplayer.h): a model's joints and attachment points posed by up to
// four blended animation channels (each maps its tracks to joints by name), its detail levels'
// meshes drawn with a material each, its bounds and swept test. The names are made up, and the
// unmatched functions keep their address names.
// NON-MATCHING: 20 of 57 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <math.h>
#include <string.h>
#include "elem/bent/taskmanager.h"
#include "elem/bent/box.h"
#include "elem/bent/scratch.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/gameshader.h"
#include "elem/mud/renderable.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "game/animplayer.h"

ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
const SkeletonJoint* findSkeletonJoint(const Skeleton* m, const char* name);  // a joint by name
const AttachPoint* findMeshPart(const char* m, const char* name);  // an attachment point by name
void fn_8016CA48(const AttachPoint* p, const AnimationData* a, float t, float* out, unsigned int lo,
                 unsigned int hi);  // samples a point's tracks
void fn_8016CC7C(const SkeletonJoint* j, const Pose* pose, const Vec& parentScale, Mat& m);
void fn_80171F9C(float t, float scale, const ChannelCurve* track, unsigned short* hint, float* out);
void fn_8015EB6C(int n);  // starts a skinned mesh's matrices
void setPaletteProductMirrored(int i, const float (*bind)[4], const float (*m)[4]);  // a matrix, mirrored
void setPaletteProduct(int i, const float (*bind)[4], const float (*m)[4]);  // a matrix
void fn_8015EBE8();
Quat fn_8018DF30(const Quat& a, const Quat& b, int axis, float t);  // slerp
Quat fn_8018E558(const Quat& a, const Quat& b, float t);            // nlerp
void transformPoint(const Mat& m, const Vec& in, Vec& out);
void rotateVector(const Mat& m, const Vec& in, Vec& out);  // rotates a vector
extern SettingHandle g_renderCritters;
extern const float g_channelScales[12];  // the tracks' scales (elem/animchannels.cpp)
extern const float g_frameRate;      // frames per second

static int s_lastJointFound = 0;  // the last joint found by name
static int s_lastPointFound = 0;  // the last attachment point found by name

// A self-relative offset (1 is none)
static inline const void* fn_800F0768_rel(const int* p)
{
    return (const char*)p + *p;
}

static inline const void* fn_800F0768_inline(const int* p)
{
    return *p == 1 ? 0 : fn_800F0768_rel(p);
}

static inline const SkeletonJoint* fn_800F0768_inline2(const Skeleton* m, int i)  // a joint
{
    return (const SkeletonJoint*)(m->mJoints.fn_8016C984_inline() + i * sizeof(SkeletonJoint));
}

static inline const AttachPoint* fn_800F0768_inline3(const Skeleton* m, int i)  // an attachment point
{
    return (const AttachPoint*)(m->mPoints.fn_8016C984_inline() + i * sizeof(AttachPoint));
}

// A self-relative list of offsets: the number, then where they are
struct OffsetList {
    const int* fn_800F1768_inline() const { return (const int*)((const char*)&unk4 + unk4); }
    const int& operator[](int i) const { return fn_800F1768_inline()[i]; }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

static inline const ModelLod* fn_800F0768_inline4(const Skeleton* m, int i)  // a detail level
{
    return (const ModelLod*)fn_800F0768_inline(&(*(const OffsetList*)&m->mLods)[i]);
}

// The larger and the smaller of two values (fn_800F13A0's clamps)
static inline float fn_800F13A0_inline(float a, float b)
{
    if (b <= a) {
        return a;
    }
    return b;
}

static inline float fn_800F13A0_inline2(float a, float b)
{
    if (a <= b) {
        return a;
    }
    return b;
}

// A value clamped to a range
static inline float fn_800F0768_inline5(float v, float lo, float hi)
{
    float r = lo;
    if (v > lo) {
        r = hi;
        if (v < hi) {
            r = v;
        }
    }
    return r;
}

// The same clamp with the lower bound in an else (fn_800F4DA4 compiles to that, fn_800F4CA0 not)
static inline float fn_800F0768_inline6(float v, float lo, float hi)
{
    float r;
    if (v > lo) {
        r = hi;
        if (v < hi) {
            r = v;
        }
    } else {
        r = lo;
    }
    return r;
}

// A scratch block of n Ts
template <class T>
class Class_800F0768_Buf : public ScratchBlock {
public:
    Class_800F0768_Buf(unsigned long n) : ScratchBlock(n * sizeof(T))
    {
        T* first = (T*)mStart;
        unsigned long cap = (mEnd - mStart) / sizeof(T);
        unsigned long m = n;
        if (m > cap) {
            m = cap;
        }
        unkC = m;
        for (T* p = first; p != first + m; p++) {
            new (p) T();
        }
    }
    ~Class_800F0768_Buf()
    {
        for (T* p = (T*)mStart + unkC; p != (T*)mStart;) {
            --p;
            p->~T();
        }
    }
    T& operator[](int i) { return ((T*)mStart)[i]; }

    /* 0x0C */ unsigned long unkC;
};

// A channel's sample of a joint (cleared when made)
struct JointSample {
    JointSample() { memset(this, 0, sizeof(*this)); }

    /* 0x00 */ float unk0[12];
};

// A joint's sample and what the channels add up to
struct JointBlend {
    JointBlend() {}

    /* 0x00 */ Pose unk0;
    /* 0x30 */ Pose mWeights;  // the weights' sum at 0x4C
};

AttachPointState* AnimPlayer::fn_800F4A60(const char* bone)
{
    for (int i = 0; i < mSkeleton->mPoints.mCount; i++) {
        const AttachPoint* p = fn_800F0768_inline3(mSkeleton, i);
        if (!strcmp((const char*)p + p->unk0, bone)) {
            return &mPoints[i];
        }
    }
    return 0;
}

JointState* AnimPlayer::fn_800F4AFC(const char* bone)
{
    for (int i = 0; i < mSkeleton->mJoints.mCount; i++) {
        const SkeletonJoint* j = fn_800F0768_inline2(mSkeleton, i);
        if (!strcmp((const char*)j + j->mName, bone)) {
            return &mJoints[i];
        }
    }
    return 0;
}

// 0x800F4B9C
JointState::JointState()
{
    mLocal = g_identity;
    unkB0 = 0;
    mParent = 0;
    mValid = 0;
    mUsed = 1;
    mUsedByName = 0;
    mScaleChanged = 1;
    mSetOutside = 0;
    std::fill_n(mPose.unk0, 12, 0.0f);
}

// 0x800F4C64
AttachPointState::AttachPointState()
{
    unk0 = 0;
    std::fill_n(mPose.unk0, 12, 0.0f);
}

void AnimPlayer::fn_800F4CA0(float t, const char* name, int anim, float* out, unsigned long lo, unsigned long hi)
{
    // NON-MATCHING: 12 of 65 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    const AnimationData* a = (const AnimationData*)anim;
    float c = fn_800F0768_inline5(t, 0.0f, a->mLength);
    fn_8016CA48(findMeshPart((const char*)mSkeleton, name), a, c, out, lo, hi);
    if ((int)unk1B0 < 0) {
        if (lo < 9 && hi > 8) {
            out[8 - lo] = -out[8 - lo];
        }
        if (lo < 2 && hi > 1) {
            out[1 - lo] = -out[1 - lo];
        }
        if (lo < 3 && hi > 2) {
            out[2 - lo] = -out[2 - lo];
        }
    }
}

void AnimPlayer::fn_800F4DA4(float t, const AttachPointState* p, int anim, float* out, unsigned long lo,
                                 unsigned long hi)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235D9C@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xcc@l(r9)`; the original has `lfs f13, 0x10(r5)` where ours has `lfs f1, 0x10(r5)`
    // near the call to fn_8016CA48.
    const AnimationData* a = (const AnimationData*)anim;
    float c = fn_800F0768_inline6(t, 0.0f, a->mLength);
    fn_8016CA48(p->unk0, a, c, out, lo, hi);
    if ((int)unk1B0 < 0) {
        if (lo < 9 && hi > 8) {
            out[8 - lo] = -out[8 - lo];
        }
        if (lo < 2 && hi > 1) {
            out[1 - lo] = -out[1 - lo];
        }
        if (lo < 3 && hi > 2) {
            out[2 - lo] = -out[2 - lo];
        }
    }
}

// 0x800F4E98
void AnimPlayer::setSpeed(float speed)
{
    unk84[mChannel].mSpeed = speed;
    for (unsigned int i = 0; i < 4; i++) {
        unk84[i].mSpeed = speed;
    }
}

// 0x800F4EC4
float AnimPlayer::getSpeed()
{
    return unk84[mChannel].mSpeed;
}

// 0x800F4ED8
void AnimPlayer::fn_800F4ED8(float time, int arg)
{
    if (arg) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].unk0 == (const AnimationData*)arg) {
                unk84[i].mTargetWeight = time;
                unk84[i].mWeight = time;
            }
        }
        return;
    }
    unk84[mChannel].mTargetWeight = time;
}

// 0x800F4F2C
unsigned long AnimPlayer::getFlags()
{
    return unk84[mChannel].mFlags;
}

// 0x800F4F40
void AnimPlayer::setTime(float time)
{
    unk84[mChannel].mTime = time;
}

// 0x800F4F54
float AnimPlayer::getTime()
{
    return unk84[mChannel].mTime;
}

// 0x800F4F68
float AnimPlayer::getMovedBack()
{
    return unk84[mChannel].mMovedBack;
}

// 0x800F4F7C
void AnimPlayer::setMarker(float time)
{
    unk84[mChannel].mMarker = time;
    unk84[mChannel].mFlags |= 0x20;
    unk84[mChannel].mFlags &= ~0x40;
}

// 0x800F4FBC
float AnimPlayer::getProgress()
{
    AnimPlayerChannel* animPlayerChannel = &unk84[mChannel];
    if (!animPlayerChannel->unk0) {
        return 0.0f;
    }
    return animPlayerChannel->mTime / animPlayerChannel->unk0->mLength;
}

// 0x800F4FF4
float AnimPlayer::getLength()
{
    const AnimPlayerChannel& animPlayerChannel = unk84[mChannel];
    if (!animPlayerChannel.unk0) {
        return 0.0f;
    }
    return animPlayerChannel.unk0->mLength;
}

// 0x800F5020
int AnimPlayer::findJoint(const char* name)
{
    if (s_lastJointFound < mSkeleton->mJoints.mCount) {
        const SkeletonJoint* j = fn_800F0768_inline2(mSkeleton, s_lastJointFound);
        if (!strcmp((const char*)j + j->mName, name)) {
            return s_lastJointFound;
        }
    }
    const Skeleton* skeleton = mSkeleton;
    const SkeletonJoint* j = findSkeletonJoint(skeleton, name);
    int i;
    if (j) {
        i = j - fn_800F0768_inline2(skeleton, 0);
    } else {
        i = -1;
    }
    if (i != -1) {
        s_lastJointFound = i;
    }
    return i;
}

// 0x800F50DC
int AnimPlayer::findPoint(const char* name)
{
    __typeof__(mSkeleton->mPoints)& r_unk10 = mSkeleton->mPoints;
    if (s_lastPointFound < r_unk10.mCount) {
        const AttachPoint* attachPoint = fn_800F0768_inline3(mSkeleton, s_lastPointFound);
        if (!strcmp((const char*)attachPoint + attachPoint->unk0, name)) {
            return s_lastPointFound;
        }
    }
    const Skeleton* skeleton = mSkeleton;
    int i;
    const AttachPoint* attachPoint = findMeshPart((const char*)skeleton, name);
    if (attachPoint) {
        i = attachPoint - fn_800F0768_inline3(skeleton, 0);
    } else {
        i = -1;
    }
    if (i != -1) {
        s_lastPointFound = i;
    }
    return i;
}

// 0x800F51A0
void AnimPlayer::scaleJoint(float scale, int joint)
{
    SkeletonJoint* j = const_cast<SkeletonJoint*>(mJoints[joint].unkB0);
    j->mRestPose.unk0[4] = scale;
    j->mRestPose.unk0[5] = scale;
    j->mRestPose.unk0[6] = scale;
}

// 0x800F51C0
void AnimPlayer::hideJoint(const char* name, int on)
{
    int i = findJoint(name);
    float scale;
    if (on) {
        scale = 0.01f;
    } else {
        scale = 1.0f;
    }
    SkeletonJoint* j = const_cast<SkeletonJoint*>(mJoints[i].unkB0);
    j->mRestPose.unk0[4] = scale;
    j->mRestPose.unk0[5] = scale;
    j->mRestPose.unk0[6] = scale;
}

// 0x800F52B8
Vec AnimPlayer::fn_800F52B8(const char* bone)
{
    int count = mSkeleton->mPoints.mCount;
    for (int i = 0; i < count; i++) {
        const AttachPoint* attachPoint = mPoints[i].unk0;
        if (!strcmp((const char*)attachPoint + attachPoint->unk0, bone)) {
            return getPointPosition(&mPoints[i]);
        }
    }
    return Vec(0.0f, 0.0f, 0.0f);
}

// 0x800F5360
int AnimPlayer::getJointCount()
{
    return mSkeleton->mJoints.mCount;
}

// 0x800F536C
int AnimPlayer::getPointCount()
{
    return mSkeleton->mPoints.mCount;
}

// 0x800F5378
int AnimPlayer::getLodCount()
{
    return mSkeleton->mLods.mCount;
}

// 0x800F5384
void AnimPlayer::fn_800F5384()
{
    for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
}

// 0x800F53CC
void AnimPlayer::setMaterial(int i, void* arg)
{
    mMaterials[i] = (MaterialDef*)arg;
}

// 0x800F53DC
void AnimPlayer::deleteMaterials()
{
    for (int i = 0; i < (int)mMaterials.size(); i++) {
        if (mMaterials[i]) {
            delete mMaterials[i];
        }
        mMaterials[i] = 0;
    }
}

// 0x800F5468
void* AnimPlayer::getMaterialInUse(int i)
{
    return mShaders[i].mDef;
}

int AnimPlayer::fn_800F0768(const char* name)
{
    // NON-MATCHING: 31 of 91 instructions differ (ours has 2 fewer), starting before the call to
    // strcmp.
    int n = mSkeleton->mPoints.mCount;
    for (int i = 0; i < n; i++) {
        const AttachPoint* p = fn_800F0768_inline3(mSkeleton, i);
        if (!strcmp((const char*)p + p->unk0, name)) {
            return i | 0x8000;
        }
    }
    for (int i = 0; i < mSkeleton->mJoints.mCount; i++) {
        const SkeletonJoint* j = fn_800F0768_inline2(mSkeleton, i);
        if (!strcmp((const char*)j + j->mName, name)) {
            int r = i | 0x4000;
            for (int k = i; k >= 0 && !mJoints[k].mUsedByName; k = mJoints[k].unkB0->mParent) {
                mJoints[k].mUsed = 1;
                mJoints[k].mUsedByName = 1;
            }
            return r;
        }
    }
    return 0;
}

void AttachPointState::fn_800F08D4(AABox& box, Mat& m) const
{
    Vec e = Vec(*(const Vec*)&mPose.unk0[4]) * mPose.unk0[11];
    box.mMin = -e;
    box.mMax = e;
    Quat q(*(const Quat*)&mPose.unk0[0]);
    q.toMatrix(m);
    *(Vec*)m.mValues[3] += Vec(*(const Vec*)&mPose.unk0[8]);
}

AnimPlayer::AnimPlayer(void* model, TaskManager* mgr)
    : mSkeleton((Skeleton*)model), mScheduler(mgr), mChannel(0), mBlendTime(0.25f), mDetail(0),
      mColors(0.0f, 0.0f, 0.0f, 0.0f), unk6C(0.0f, 0.0f, 0.0f, 0.0f), mPoseFrame(0), mPointPoseFrame(0)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 54 of 329 instructions differ,
    // starting before the call to PSMTX44Identity.
    Skeleton* m = (Skeleton*)model;
    unk1B0 &= 0x3FFFFFFF;
    PSMTX44Identity(mMatrix.mValues);
    int n = m->mJoints.mCount;
    mJoints = new JointState[n];
    for (int i = 0; i < n; i++) {
        const SkeletonJoint* j = fn_800F0768_inline2(m, i);
        int p = j->mParent;
        mJoints[i].unkB0 = j;
        mJoints[i].mParent = p >= 0 ? &mJoints[p] : 0;
    }
    n = m->mPoints.mCount;
    mPoints = new AttachPointState[n];
    for (int i = 0; i < n; i++) {
        mPoints[i].unk0 = fn_800F0768_inline3(m, i);
    }
    for (int i = 0; i < 4; i++) {
        unk84[i].mFrame = 0;
        unk84[i].mFlags = 0;
        unk84[i].mWeight = 0.0f;
    }
    int meshes = 0;
    const int* l = (const int*)m->mLods.fn_8016C984_inline();
    for (int i = 0; i < m->mLods.mCount; i++) {
        const ModelLod* d = (const ModelLod*)((const char*)&l[i] + l[i]);
        if (meshes < d->mMeshCount) {
            meshes = d->mMeshCount;
        }
    }
    mShaders = new GameShader[meshes];
    mMaterials.clear();
    for (int i = 0; i < meshes; i++) {
        mMaterials.push_back(0);
    }
    mMirrored = 0;
    unk1AC = 0;
}

Vec AnimPlayer::fn_800F0F28(float t, const char* bone, int anim)
{
    // NON-MATCHING: 13 of 49 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    Vec v;
    fn_800F4CA0(t, bone, anim, &v.mX, 8, 11);
    return v;
}

Vec AnimPlayer::fn_800F0FEC(float t, const AttachPointState* p, int anim)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235CE0@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xe8@l(r9)`; the original has `lfs f13, 0x10(r6)` where ours has `lfs f1, 0x10(r6)`
    // near the call to fn_8016CA48.
    Vec v;
    fn_800F4DA4(t, p, anim, &v.mX, 8, 11);
    return v;
}

static inline Vec fn_800F0768_inline7(const Quat& q, const Vec& v)  // rotates v
{
    Vec r;
    q.rotate(v, r);
    return r;
}

void AnimPlayer::fn_800F109C(float dt, Vec* move, Quat* turn, int anim)
{
    // NON-MATCHING: 103 of 193 instructions differ, starting before the call to
    // AnimPlayer::fn_800F1B94.
    int k = mChannel;
    if (anim) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].mFlags && unk84[i].unk0 == (const AnimationData*)anim) {
                k = i;
            }
        }
    }
    AnimPlayerChannel* c = &unk84[k];
    const AnimationData* a = c->unk0;
    if (!a) {
        move->mX = 0.0f;
        move->mY = 0.0f;
        move->mZ = 0.0f;
        turn->mW = 1.0f;
        turn->mX = 0.0f;
        turn->mY = 0.0f;
        turn->mZ = 0.0f;
        return;
    }
    fn_800F1B94(c);
    float now = c->mTime;
    float was = fn_800F0768_inline5(now - dt * c->mSpeed, 0.0f, a->mLength);
    const AttachPoint* root = (const AttachPoint*)fn_800F0768_inline(&mSkeleton->mRoot);
    Pose p0;
    Pose p1;
    fn_8016CA48(root, a, was, p0.unk0, 0, 11);
    fn_8016CA48(root, a, now, p1.unk0, 0, 11);
    if ((int)unk1B0 < 0) {
        p0.unk0[8] = -p0.unk0[8];
        p0.unk0[1] = -p0.unk0[1];
        p0.unk0[2] = -p0.unk0[2];
        p1.unk0[8] = -p1.unk0[8];
        p1.unk0[1] = -p1.unk0[1];
        p1.unk0[2] = -p1.unk0[2];
    }
    Vec v0(p0.unk0[8], p0.unk0[9], p0.unk0[10]);
    Vec v1(p1.unk0[8], p1.unk0[9], p1.unk0[10]);
    Quat q0(*(const Quat*)p0.unk0);
    Quat q1(p1.unk0[0], p1.unk0[1], p1.unk0[2], p1.unk0[3]);
    Quat inv = q0.inverse();
    *move = fn_800F0768_inline7(inv, Vec(v1.mX - v0.mX, v1.mY - v0.mY, v1.mZ - v0.mZ));
    *turn = inv * q1;
}

void AnimPlayer::fn_800F13A0(int anim, int mode)
{
    // NON-MATCHING: an if/else is laid out the other way round; 46 of 245 instructions differ (ours
    // has 3 more), starting before the call to AnimPlayer::fn_800F1768.
    const AnimationData* a = (const AnimationData*)anim;
    unsigned long flags = mode;
    mPointPoseFrame = 0;
    mBlendTime = 0.25f;
    mPoseFrame = 0;
    if (!(flags & 8)) {
        for (int i = 0; i < 4; i++) {
            if (unk84[i].mFlags) {
                (unk84[i]).mFlags = (unk84[i].mFlags & ~0x2000) | 0x4000;
            }
        }
    }
    AnimPlayerChannel* cur = &unk84[mChannel];
    float start;
    if (cur->mFlags && !(flags & 0x80)) {
        start = cur->mMovedBack;
    } else {
        start = 0.0f;
    }
    int keep;
    if ((flags & 5) == 4) {
        keep = 0;
    } else {
        keep = 1;
    }
    float frac;
    if (cur->unk0) {
        frac = cur->mTime / cur->unk0->mLength;
    } else {
        frac = 0.0f;
    }
    AnimPlayerChannel* c = 0;
    float best = 1000.0f;
    for (int i = 0; i < 4; i++) {
        if (unk84[i].unk0 == a && keep) {
            mChannel = i;
            c = &unk84[i];
            break;
        }
        unsigned long f = (unk84[i]).mFlags;
        if (!f) {
            best = 0.0f;
            c = &unk84[i];
            mChannel = i;
        } else {
            float w = unk84[i].mWeight;
            if (f & 0x2000) {
                w += 100.0f;
            }
            if (w < best) {
                mChannel = i;
                c = &unk84[i];
                best = unk84[i].mWeight;
            }
        }
    }
    if (a) {
        int same = 0;
        if (c->mFlags) {
            same = c->unk0 == a;
        }
        c->mFlags = (flags & ~0x4000) | 0x3000;
        c->mSpeed = 1.0f;
        if (same) {
            c->mWeight = fn_800F13A0_inline(c->mWeight, 0.01f);
            if (flags & 4) {
                start = fn_800F13A0_inline2(start, a->mLength);
                c->mTargetWeight = 1.0f;
                c->mTime = start;
                c->mMovedBack = 0.0f;
            }
        } else {
            c->unk0 = a;
            c->mFrame = mScheduler->mFrame;
            if (flags & 0x100) {
                start = frac * a->mLength;
            } else {
                start = fn_800F13A0_inline2(start, a->mLength);
            }
            c->mWeight = 0.01f;
            c->mMovedBack = 0.0f;
            c->mTime = start;
            c->mJointTracks.clear();
            c->mPointTracks.clear();
            c->mTargetWeight = 1.0f;
            c->mMarker = a->mLength;
            fn_800F1768(c);
        }
    } else {
        c->unk0 = 0;
        c->mFlags = 0;
        c->mJointTracks.clear();
        c->mPointTracks.clear();
    }
    if (flags & 1) {
        for (AnimPlayerChannel* p = unk84; p != (unk84 + 4); p++) {
            if (p->mFlags & 0x2000) {
                p->mWeight = p->mTargetWeight;
            } else {
                p->mFlags = 0;
                p->mWeight = 0.0f;
            }
        }
    }
}

void AnimPlayer::fn_800F1768(AnimPlayerChannel* c)
{
    // NON-MATCHING: register allocation differs near the call to strcmp.
    if (!c->mFlags) {
        return;
    }
    const AnimationData* a = c->unk0;
    unsigned long n = a->mJointTrackCount;
    c->mJointTracks.resize(n);
    for (int i = 0; i < (int)n; i++) {
        const int& o = (*(const OffsetList*)&c->unk0->mJointTrackCount)[i];
        const ChannelCurve* t = (const ChannelCurve*)((const char*)&o + o);
        c->mJointTracks[i].unk0 = findJoint((const char*)t + t->mName);
    }
    n = c->unk0->mPointTrackCount;
    c->mPointTracks.resize(n);
    for (int i = 0; i < (int)n; i++) {
        const int& o = (*(const OffsetList*)&c->unk0->mPointTrackCount)[i];
        const ChannelCurve* t = (const ChannelCurve*)((const char*)&o + o);
        c->mPointTracks[i].unk0 = findPoint((const char*)t + t->mName);
    }
}

static inline Vec fn_800F1A54_inline(const Mat& m, const Vec& v)  // transformed
{
    Vec r;
    transformPoint(m, v, r);
    return r;
}

// 0x800F1A54
Vec AnimPlayer::getPointPosition(const AttachPointState* attachPointState)
{
    Vec pos(0.0f, 0.0f, 0.0f);
    pos = Vec(*(const Vec*)&attachPointState->mPose.unk0[8]);
    if ((int)unk1B0 < 0) {
        pos.mX = -pos.mX;
        pos = fn_800F1A54_inline(mMatrix, pos);
        pos.mX = -pos.mX;
    } else {
        pos = fn_800F1A54_inline(mMatrix, pos);
    }
    return pos;
}

void AnimPlayer::fn_800F1B94(AnimPlayerChannel* c)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); an if/else is laid out the other way round; 23 of 121 instructions differ (ours
    // has 7 fewer), starting before the call to fmodf.
    unsigned long f = c->mFlags;
    if (!f) {
        return;
    }
    int frame = mScheduler->mFrame;
    unsigned int frames = frame - c->mFrame;
    if (!frames) {
        return;
    }
    float dt = (float)frames * mScheduler->mScaledFrameTime;
    float len = c->unk0->mLength;
    float fade = dt / mBlendTime;
    if (f & 0x2000) {
        float w = c->mWeight + fade;
        float t = c->mTargetWeight;
        if (c->mTargetWeight > w) {
            t = w;
        }
        c->mWeight = t;
    } else if (f & 0x4000) {
        float w = c->mWeight - fade;
        float t = 0.0f;
        if (w > 0.0f) {
            t = w;
        }
        c->mWeight = t;
        if (t == 0.0f) {
            c->mFlags = 0;
            return;
        }
    }
    float was = c->mTime;
    float t = dt * c->mSpeed + was;
    c->mFrame = frame;
    c->mTime = t;
    c->mMovedBack = 0.0f;
    if (!(!(c->mFlags & 2))) {
        float r = fmodf(t, len);
        if (r != c->mTime) {
            c->mTime = r;
            c->mFlags |= 0x10;
        }
    } else {
        float r = fn_800F0768_inline5(t, 0.0f, len);
        if (r != c->mTime) {
            c->mMovedBack = c->mTime - r;
            c->mTime = r;
            c->mFlags |= 0x10;
        }
    }
    if (c->mFlags & 0x20) {
        int before = was < c->mMarker;
        int after = c->mTime < c->mMarker;
        if (c->mTime >= was ? before != after : before == after) {
            c->mFlags |= 0x40;
        }
    }
}

// 0x800F1D78
void AnimPlayer::getLodJoints()
{
    int count2 = mSkeleton->mJoints.mCount;
    int i;
    for (i = 0; i < count2; i++) {
        mJoints[i].mUsed = mJoints[i].mUsedByName;
    }
    const ModelLod* modelLod = fn_800F0768_inline4(mSkeleton, mDetail);
    for (i = 0; i < modelLod->mMeshCount; i++) {
        const LodMesh& lodMesh = (*modelLod)[i];
        int count = lodMesh.mJointCount;
        for (int j = 0; j < count; j++) {
            int index = (*(const OffsetList*)&lodMesh.mJointCount)[j];
            while (index >= 0 && !mJoints[index].mUsed) {
                mJoints[index].mUsed = 1;
                index = mJoints[index].unkB0->mParent;
            }
        }
    }
}

// 0x800F1EB0
void AnimPlayer::restPose()
{
    // Matches, but at 69 RTL insns it is inlinable (the limit is 72), so fn_800F1F80 and
    // fn_800F2A58 inline it where the original calls it
    int count = getJointCount();
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < 12; j++) {
            mJoints[i].mPose.unk0[j] = mJoints[i].unkB0->mRestPose.unk0[j];
        }
    }
    int mode = getPointCount();
    for (int i = 0; i < mode; i++) {
        for (int j = 0; j < 12; j++) {
            mPoints[i].mPose.unk0[j] = mPoints[i].unk0->mRestPose.unk0[j];
        }
    }
    fn_800F28D4();
}

static inline Vec4 operator+(const Vec4& a, const Vec4& b)
{
    return Vec4(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ, a.mW + b.mW);
}

static inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return Vec4(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ, a.mW - b.mW);
}

static inline Vec4 operator*(const Vec4& a, float s)
{
    return Vec4(a.mX * s, a.mY * s, a.mZ * s, a.mW * s);
}

static inline Vec operator+(const Vec& a, const Vec& b)
{
    return Vec(a.mX + b.mX, a.mY + b.mY, a.mZ + b.mZ);
}

static inline Vec operator-(const Vec& a, const Vec& b)
{
    return Vec(a.mX - b.mX, a.mY - b.mY, a.mZ - b.mZ);
}

void AnimPlayer::fn_800F1F80(float dt, const Mat& m)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; an if/else is laid out the other
    // way round; 308 of 597 instructions differ (ours has 28 fewer), starting before the call to
    // AnimPlayer::fn_800F2A58.
    if (!mPoseFrame || dt < 0.0f || mPoseFrame + (int)(dt * 60.0f) < (unsigned long)mScheduler->mFrame) {
        fn_800F2A58();
        mMatrix = m;
        if ((int)unk1B0 < 0) {
        mMatrix.mValues[0][1] = -mMatrix.mValues[0][1];
        mMatrix.mValues[1][0] = -mMatrix.mValues[1][0];
        mMatrix.mValues[0][2] = -mMatrix.mValues[0][2];
        mMatrix.mValues[2][0] = -mMatrix.mValues[2][0];
        mMatrix.mValues[3][0] = -mMatrix.mValues[3][0];
    }
        mPoseFrame = mScheduler->mFrame;
        for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
        float total = 0.0f;
        for (int i = 0; i < 4; i++) {
        if (unk84[i].mFlags) {
            total += unk84[i].mWeight;
        }
    }
        if (total == 0.0f) {
        restPose();
        return;
    }
        int n = mSkeleton->mJoints.mCount;
        Class_800F0768_Buf<JointBlend> buf(n);
        for (int i = 0; i < n; i++) {
        for (int j = 0; j < 12; j++) {
            buf[i].mWeights.unk0[j] = 0.0f;
        }
    }
        for (int k = 0; k < 4; k++) {
        AnimPlayerChannel* c = &unk84[k];
        if (!c->mFlags) {
            continue;
        }
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < 12; j++) {
                buf[i].unk0.unk0[j] = mJoints[i].unkB0->mRestPose.unk0[j];
            }
        }
        int count = c->unk0->mJointTrackCount;
        for (int i = 0; i < count; i++) {
            int b = c->mJointTracks[i].unk0;
            if (b != -1 && mJoints[b].mUsed) {
                const ChannelCurve* t = (const ChannelCurve*)fn_800F0768_inline(
                    (const int*)((const char*)&c->unk0->mJointTracks + c->unk0->mJointTracks) + i);
                int f = (t->mChannels >> 12) & 15;
                fn_80171F9C(c->mTime * g_frameRate, g_channelScales[f], t, &c->mJointTracks[i].unk2, &buf[b].unk0.unk0[f]);
            }
        }
        float w = c->mWeight / total;
        for (int i = 0; i < n; i++) {
            if (!mJoints[i].mUsed) {
                continue;
            }
            float* s = buf[i].unk0.unk0;
            float* acc = buf[i].mWeights.unk0;
            float wi = w * s[7];
            if (wi < 0.0f) {
                wi = 0.0f;
            }
            acc[7] += wi;
            float f = wi / acc[7];
            Vec4 p(*(const Vec4*)&s[8]);
            Vec sc(*(const Vec*)&s[4]);
            Quat q(*(const Quat*)&s[0]);
            float r = fastRsqrt(q.lengthSquared());
            if (q.mW < 0.0f) {
                r = -r;
            }
            q.mX *= r;
            q.mZ *= r;
            q.mY *= r;
            q.mW *= r;
            Vec4& ap = *(Vec4*)&acc[8];
            Vec& asc = *(Vec*)&acc[4];
            Quat& aq = *(Quat*)&acc[0];
            if (acc[7] != wi) {
                if (mJoints[i].unkB0->mUnblended) {
                    if (k == mChannel) {
                        p = ap;
                        sc = asc;
                        q = aq;
                    }
                } else {
                    p = ap + (p - ap) * f;
                    sc = asc + (sc - asc) * f;
                    q = fn_8018DF30(aq, q, 0, f);
                }
            }
            ap = p;
            asc = sc;
            aq = q;
        }
    }
        for (int i = 0; i < n; i++) {
        unsigned long* a = (unsigned long*)buf[i].mWeights.unk0;
        unsigned long* b = (unsigned long*)mJoints[i].mPose.unk0;
        unsigned long ds = (b[5] ^ a[5]) | (b[4] ^ a[4]) | (b[6] ^ a[6]);
        if (!((b[10] ^ a[10]) | ((b[9] ^ a[9]) | ((b[1] ^ a[1]) | (b[0] ^ a[0]) | (b[2] ^ a[2]) | (b[3] ^ a[3]) | ds | (b[8] ^ a[8]))) | (b[11] ^ a[11]))) {
            mJoints[i].mScaleChanged = 0;
        } else {
            for (int j = 0; j < 12; j++) {
                if (j != 7) {
                    b[j] = a[j];
                }
            }
            mJoints[i].mValid = 0;
            mJoints[i].mScaleChanged = ds != 0;
        }
    }
        fn_800F28D4();
    }
}

void AnimPlayer::fn_800F28D4()
{
    // NON-MATCHING: 23 of 97 instructions differ (ours has 4 fewer), starting before the call to
    // fn_8016CC7C.
    int n = mSkeleton->mJoints.mCount;
    for (int i = 0; n> i; i++) {
        JointState* b = &mJoints[i];
        if (!b->mUsed) {
            continue;
        }
        const SkeletonJoint* j = b->unkB0;
        if (j->mParent < 0) {
            static Vec one(1.0f, 1.0f, 1.0f);
            if (!b->mValid || (b->mParent && b->mParent->mScaleChanged && j->mScalesWithParent)) {
                b->mValid = 1;
                if (!b->mSetOutside) {
                    fn_8016CC7C(j, &b->mPose, one, b->mLocal);
                }
            }
            PSMTX44Concat(b->mLocal.mValues, mMatrix.mValues, b->mWorld.mValues);
        } else {
            JointState* p = &mJoints[j->mParent];
            if (!b->mValid || (b->mParent && b->mParent->mScaleChanged && j->mScalesWithParent)) {
                b->mValid = 1;
                if (!b->mSetOutside) {
                    fn_8016CC7C(j, &b->mPose, *(const Vec*)&p->mPose.unk0[4], b->mLocal);
                }
            }
            PSMTX44Concat(b->mLocal.mValues, p->mWorld.mValues, b->mWorld.mValues);
        }
    }
}

void AnimPlayer::fn_800F2A58()
{
    // NON-MATCHING: 92 of 335 instructions differ, starting before the call to memset.
    if (mPointPoseFrame == (unsigned long)mScheduler->mFrame) {
        return;
    }
    mPointPoseFrame = mScheduler->mFrame;
    for (int i = 0; i < 4; i++) {
        fn_800F1B94(&unk84[i]);
    }
    float total = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (unk84[i].mFlags) {
            total += unk84[i].mWeight;
        }
    }
    if (total == 0.0f) {
        restPose();
        return;
    }
    int n = mSkeleton->mPoints.mCount;
    Class_800F0768_Buf<JointSample> buf(n);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < 12; j++) {
            mPoints[i].mPose.unk0[j] = 0.0f;
        }
    }
    float sum = 0.0f;
    for (int k = 0; k < 4; k++) {
        AnimPlayerChannel* c = &unk84[k];
        if (!c->mFlags) {
            continue;
        }
        float w = 0.0f;
        if (total != 0.0f) {
            w = c->mWeight / total;
        }
        float next = sum + w;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < 12; j++) {
                buf[i].unk0[j] = mPoints[i].unk0->mRestPose.unk0[j];
            }
        }
        int count = c->unk0->mPointTrackCount;
        for (int i = 0; i < count; i++) {
            int b = c->mPointTracks[i].unk0;
            if (b != -1) {
                const ChannelCurve* t = (const ChannelCurve*)fn_800F0768_inline(
                    (const int*)((const char*)&c->unk0->mPointTracks + c->unk0->mPointTracks) + i);
                int f = (t->mChannels >> 12) & 15;
                fn_80171F9C(c->mTime * g_frameRate, g_channelScales[f], t, &c->mPointTracks[i].unk2, &buf[b].unk0[f]);
            }
        }
        sum = next;
        for (int i = 0; i < n; i++) {
            float* s = buf[i].unk0;
            float* p = mPoints[i].mPose.unk0;
            p[8] += s[8] * w;
            p[9] += s[9] * w;
            p[10] += s[10] * w;
            p[4] += s[4] * w;
            p[5] += s[5] * w;
            p[6] += s[6] * w;
            p[11] += s[11] * w;
            p[7] += s[7] * w;
            Quat q(s[0], s[1], s[2], s[3]);
            float r = fastRsqrt(q.lengthSquared());
            if (q.mW < 0.0f) {
                r = -r;
            }
            q.mW *= r;
            q.mX *= r;
            q.mY *= r;
            q.mZ *= r;
            if (sum > w) {
                q = fn_8018E558(Quat(p[0], p[1], p[2], p[3]), q, w / sum);
            }
            p[0] = q.mX;
            p[1] = q.mY;
            p[2] = q.mZ;
            p[3] = q.mW;
        }
    }
    if ((int)unk1B0 < 0) {
        for (int i = 0; i < n; i++) {
            mPoints[i].mPose.unk0[8] = -mPoints[i].mPose.unk0[8];
            mPoints[i].mPose.unk0[1] = -mPoints[i].mPose.unk0[1];
            mPoints[i].mPose.unk0[2] = -mPoints[i].mPose.unk0[2];
        }
    }
}

void AnimPlayer::fn_800F2F94(Renderable* r, int pass, int keep, float alpha, float lod)
{
    // NON-MATCHING: the original calls AnimPlayer::fn_800F32A0 where ours inlines it; a float
    // test the original has in the bso form (cror + bso; unsolved, see CLAUDE.md); 55 of 195
    // instructions differ (ours has 7 fewer), starting before the call to floor.
    if (!g_renderCritters.getValue() || (alpha < 1.0f && !pass)) {
        return;
    }
    float last = mSkeleton->mLods.mCount - 1;
    if (lod > last) {
        lod = last;
    }
    int l = (int)floor(lod);
    int cur = mDetail;
    int use = l;
    float frac = lod - l;
    if (l < cur) {
        use = cur;
        frac = 0.0f;
    }
    if (l != cur && !keep) {
        mDetail = l;
        getLodJoints();
    }
    if (frac <= 0.0f) {
        fn_800F32A0(alpha, r, fn_800F0768_inline4(mSkeleton, use), pass, keep);
    } else {
        if (frac < 0.5f) {
            fn_800F32A0(alpha, r, fn_800F0768_inline4(mSkeleton, use), pass, keep);
            fn_800F32A0((frac + frac) * (alpha - 0.0f) + 0.0f, r, fn_800F0768_inline4(mSkeleton, use + 1), pass, keep);
        } else {
            fn_800F32A0(alpha, r, fn_800F0768_inline4(mSkeleton, use + 1), pass, keep);
            fn_800F32A0(((frac - 0.5f) + (frac - 0.5f)) * (0.0f - alpha) + alpha, r, fn_800F0768_inline4(mSkeleton, use),
                        pass, keep);
        }
    }
}

// Sets a mesh's joint matrices
static inline void fn_800F32A0_inline(AnimPlayer* p, const LodMesh* m)
{
    int n = m->mJointCount;
    fn_8015EB6C(n);
    const int* joints = (const int*)((const char*)&m->mJoints + m->mJoints);
    if ((int)p->unk1B0 < 0 && p->mMirrored != 0 && p->unk1AC == p->mSkeleton->mJoints.mCount) {
        for (int j = 0; j < n; j++) {
            JointState* b = &p->mJoints[p->mMirrored[joints[j]]];
            setPaletteProductMirrored(j, b->unkB0->mInverseBind, (const float(*)[4])b->mWorld.mValues);
        }
    } else {
        for (int j = 0; j < n; j++) {
            JointState* const b = &p->mJoints[joints[j]];
            setPaletteProduct(j, b->unkB0->mInverseBind, (const float(*)[4])b->mWorld.mValues);
        }
    }
    fn_8015EBE8();
}

void AnimPlayer::fn_800F32A0(float alpha, Renderable* r, const ModelLod* lod, int pass, int keep)
{
    // NON-MATCHING: an if/else is laid out the other way round; 167 of 279 instructions differ
    // (ours has 6 fewer), starting before the call to AnimPlayer::fn_800F36FC.
    if (alpha < 1.0f && !pass) {
        return;
    }
    if (alpha < 1.0f && pass && (unk1B0 & 0x40000000) && !keep) {
        fn_800F36FC(r, alpha, lod, pass, keep);
        return;
    }
    if (!lod) {
        return;
    }
    for (int i = 0; lod->mMeshCount > i; i++) {
        const LodMesh* m =
            (const LodMesh*)((const char*)&lod->mMeshes + lod->mMeshes + i * sizeof(LodMesh));
        GameShader* sh = &mShaders[i];
        if (mMaterials[i]) {
            sh->setDef(mMaterials[i], r);
        } else {
            sh->setDef((MaterialDef*)fn_800F0768_inline(&m->mMaterial), r);
        }
        sh->setAlpha(alpha);
        int draw = !keep;
        int t = sh->isTranslucent();
        if (keep || (pass ? t != 0 : t == 0)) {
            fn_800F32A0_inline(this, m);
            Vec4 c0;
            Vec4 c1;
            Vec4 c2;
            if (!draw) {
                sh->fn_80103608(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (unk6C.mW != 0.0f) {
                    c0 = sh->setThirdColor(*(const Vec*)&unk6C);
                }
                if (mColors.mW != 0.0f) {
                    c1 = sh->setSecondColor(*(const Vec*)&mColors);
                    c2 = sh->setFirstColor(*(const Vec*)&mColors);
                }
            }
            MeshBatch dr;
            dr.mVertexCount = m->unk14;
            dr.mIndexCount = m->unkC;
            dr.mFlags = 3;
            dr.mVertexFormat = 1;
            dr.mPrimitive = 5;
            dr.mIndices = (const char*)&m->unk10 + m->unk10;
            dr.mVertices = fn_800F0768_inline(&m->unk18);
            dr.mLevelData = &lod->mData;
            sh->fn_80103ECC(&dr, draw ? r->fn_80133748() : 0);
            if (!draw) {
                sh->mSetUp = 0;
            } else {
                if (unk6C.mW != 0.0f) {
                    sh->setThirdColor(*(const Vec*)&c0);
                }
                if (mColors.mW != 0.0f) {
                    sh->setSecondColor(*(const Vec*)&c1);
                    sh->setFirstColor(*(const Vec*)&c2);
                }
            }
        }
    }
}

void AnimPlayer::fn_800F36FC(Renderable* r, float alpha, const ModelLod* lod, int pass, int keep)
{
    // NON-MATCHING: an if/else is laid out the other way round; 166 of 302 instructions differ
    // (ours has 7 fewer), starting before the call to GameShader::setDef.
    if (!lod) {
        return;
    }
    int n = lod->mMeshCount;
    for (int i = 0; i < n; i++) {
        const LodMesh* m =
            (const LodMesh*)((const char*)&lod->mMeshes + lod->mMeshes + i * sizeof(LodMesh));
        GameShader* sh = &mShaders[i];
        if (mMaterials[i]) {
            sh->setDef(mMaterials[i], r);
        } else {
            sh->setDef((MaterialDef*)fn_800F0768_inline(&m->mMaterial), r);
        }
        sh->setAlpha(alpha);
        int draw = !keep;
        int t = sh->isTranslucent();
        if (keep || (pass ? t != 0 : t == 0)) {
            fn_800F32A0_inline(this, m);
            Vec4 c0;
            Vec4 c1;
            Vec4 c2;
            if (!draw) {
                sh->fn_80103608(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (unk6C.mW != 0.0f) {
                    c0 = sh->setThirdColor(*(const Vec*)&unk6C);
                }
                if (mColors.mW != 0.0f) {
                    c1 = sh->setSecondColor(*(const Vec*)&mColors);
                    c2 = sh->setFirstColor(*(const Vec*)&mColors);
                }
            }
            MeshBatch dr;
            dr.mFlags = 3;
            dr.mIndexCount = m->unkC;
            dr.mVertexCount = m->unk14;
            dr.mVertexFormat = 1;
            dr.mPrimitive = 5;
            dr.mIndices = (const char*)&m->unk10 + m->unk10;
            dr.mVertices = fn_800F0768_inline(&m->unk18);
            int ops = sh->mTev.mAlphaCompare;
            float blend = sh->mTev.mAlphaRef;
            dr.mLevelData = &lod->mData;
            // the depth first, then the color
            sh->setAlpha(0.0f);
            sh->setUp();
            sh->mTev.mAlphaCompare = 0;
            sh->mTev.mAlphaRef = 0.0f;
            sh->mTev.mFlagBits.mDepthUpdate = 1;
            sh->fn_80103ECC(&dr, draw ? r->fn_80133748() : 0);
            sh->mTev.mAlphaRef = blend;
            sh->mTev.mAlphaCompare = ops;
            sh->setAlpha(alpha);
            sh->fn_80103ECC(&dr, draw ? r->fn_80133748() : 0);
            if (!draw) {
                sh->mSetUp = 0;
            } else {
                if (unk6C.mW != 0.0f) {
                    sh->setThirdColor(*(const Vec*)&c0);
                }
                if (mColors.mW != 0.0f) {
                    sh->setSecondColor(*(const Vec*)&c1);
                    sh->setFirstColor(*(const Vec*)&c1);
                }
            }
        }
    }
}

// What a joint sphere hit
struct JointSphereHit {
    /* 0x00 */ Vec mPoint;   // where
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
};

static inline Vec fn_800F3BB4_inline(const Mat& m, const Vec& v)  // rotated
{
    Vec r;
    rotateVector(m, v, r);
    return r;
}

int AnimPlayer::fn_800F3BB4(const Mat& m, float scale, const void* b, const Mat* mats, void* o)
{
    const AABox* box = (const AABox*)b;
    JointSphereHit* out = (JointSphereHit*)o;
    int count = mSkeleton->mJoints.mCount;
    for (int i = 0; i < count; i++) {
        JointState* j = &mJoints[i];
        float r = j->mPose.unk0[11] * scale;
        if (r > 0.0f) {
            Vec w = fn_800F1A54_inline(m, Vec(*(const Vec*)j->mWorld.mValues[3]));
            Vec l = fn_800F1A54_inline(mats[1], w);
            Vec hit;
            if (box->fn_8017E950(l, r, &hit)) {
                out->mPoint = fn_800F1A54_inline(mats[0], hit);
                out->mNormal = fn_800F3BB4_inline(mats[0], (box->mMin + box->mMax) * 0.5f - l);
                float len = out->mNormal.lengthSquared();
                if (len != 0.0f) {
                    out->mNormal *= fastRsqrt(len);
                }
                out->unk18 = 0.0f;
                out->unk1C = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// Its position, by value (filled frame-relative; see elem/mud/platform.cpp)
static inline Vec fn_800F3E54_inline(const Mat& m)
{
    return Vec(m.mValues[3][0], m.mValues[3][1], m.mValues[3][2]);
}

// 0x800F3E54
void AnimPlayer::getBounds(float scale, AABox& out)
{
    out.makeEmpty();
    int count = mSkeleton->mJoints.mCount;
    for (int i = 0; count> i; i++) {
        JointState* j = &mJoints[i];
        float radius = j->mPose.unk0[11] * scale;
        if (radius > 0.0f) {
            const Mat& matrix = j->mWorld;
            Vec center = fn_800F3E54_inline(matrix);
            AABox box(center - Vec(radius, radius, radius), center + Vec(radius, radius, radius));
            out.fn_8017EB0C(out, box);
        }
    }
}

// 0x800F3FA4
AnimPlayer::~AnimPlayer()
{
    if (mJoints) {
        delete[] mJoints;
    }
    if (mPoints) {
        delete[] mPoints;
    }
    if (mShaders) {
        delete[] mShaders;
    }
}

static inline void fn_800F40F0_inline(Vec& d, const Vec& s)  // a vector copied field by field
{
    d.mX = s.mX;
    d.mY = s.mY;
    d.mZ = s.mZ;
}

// 0x800F40F0
void AnimPlayer::getBone(int bone, BoneInfo* out)
{
    int i = bone & 0x3FFF;
    bone &= 0xC000;
    switch (bone) {
    case 0:
    default:
        out->mValid = 0;
        out->mHasMatrix = 0;
        return;
    case 0x4000: {
        JointState* joint = &mJoints[i];
        const float* floats = joint->mPose.unk0;
        out->mRotation = *(const Quat*)&floats[0];
        fn_800F40F0_inline(out->mScale, *(const Vec*)&floats[4]);
        fn_800F40F0_inline(out->mPosition, *(const Vec*)&floats[8]);
        out->mRadius = joint->mPose.unk0[11];
        out->mMatrix = joint->mWorld;
        if ((int)unk1B0 < 0) {
            out->mRotation.mY = -out->mRotation.mY;
            out->mRotation.mZ = -out->mRotation.mZ;
            out->mPosition.mX = -out->mPosition.mX;
            out->mMatrix.mValues[0][1] = -out->mMatrix.mValues[0][1];
            out->mMatrix.mValues[1][0] = -out->mMatrix.mValues[1][0];
            out->mMatrix.mValues[0][2] = -out->mMatrix.mValues[0][2];
            out->mMatrix.mValues[2][0] = -out->mMatrix.mValues[2][0];
            out->mMatrix.mValues[3][0] = -out->mMatrix.mValues[3][0];
        }
        out->mHasMatrix = 1;
        out->mValid = 1;
        break;
    }
    case 0x8000: {
        AttachPointState* attachPointState = &mPoints[i];
        const float* floats = attachPointState->mPose.unk0;
        Quat rot(*(const Quat*)&floats[0]);
        rot.toMatrix(out->mMatrix);
        scaleRows(out->mMatrix, Vec(*(const Vec*)&floats[4]));
        Vec target(*(const Vec*)&floats[8]);
        out->mMatrix.mValues[3][0] += target.mX;
        out->mMatrix.mValues[3][1] += target.mY;
        out->mMatrix.mValues[3][2] += target.mZ;
        out->mRotation = *(const Quat*)&floats[0];
        fn_800F40F0_inline(out->mScale, *(const Vec*)&floats[4]);
        fn_800F40F0_inline(out->mPosition, *(const Vec*)&floats[8]);
        out->mRadius = attachPointState->mPose.unk0[11];
        out->mHasMatrix = 1;
        out->mValid = 1;
        break;
    }
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
