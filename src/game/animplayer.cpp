#line 2 "c:/ad/jack/src/game/animplayer.cpp"
// The file name is made up (the original's isn't known).
// The animation player (game/animplayer.h): a model's joints and attachment points posed by up to
// four blended animation channels (each maps its tracks to joints by name), its detail levels'
// meshes drawn with a material each, its bounds and swept test. The names are made up.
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

extern "C" void PSMTX44Concat(const float left[4][4], const float right[4][4], float product[4][4]);
const SkeletonJoint* findSkeletonJoint(const Skeleton* skeleton, const char* name);  // a joint by name
const AttachPoint* findMeshPart(const char* mesh, const char* name);  // an attachment point by name
void samplePointTracks(const AttachPoint* point, const AnimationData* anim, float time, float* out, unsigned int first,
                 unsigned int last);  // samples a point's tracks
void computeJointMatrix(const SkeletonJoint* joint, const Pose* pose, const Vec& parentScale, Mat& matrix);
void sampleCurve(float frame, float scale, const ChannelCurve* track, unsigned short* hint, float* out);
void beginPalette(int count);  // starts a skinned mesh's matrices
void setPaletteProductMirrored(int i, const float (*bind)[4], const float (*matrix)[4]);  // a matrix, mirrored
void setPaletteProduct(int i, const float (*bind)[4], const float (*matrix)[4]);  // a matrix
void endPalette();
Quat interpolateSwingTwist(const Quat& from, const Quat& to, int axis, float frac);  // elem/bent/quat.cpp
Quat nlerp(const Quat& from, const Quat& to, float frac);
void transformPoint(const Mat& matrix, const Vec& in, Vec& out);
void rotateVector(const Mat& matrix, const Vec& in, Vec& out);  // rotates a vector
extern SettingHandle g_renderCritters;
extern const float g_channelScales[12];  // the tracks' scales (elem/animchannels.cpp)
extern const float g_frameRate;      // frames per second

static int s_lastJointFound = 0;  // the last joint found by name
static int s_lastPointFound = 0;  // the last attachment point found by name

// A self-relative offset (1 is none)
static inline const void* relPtr(const int* offset)
{
    return (const char*)offset + *offset;
}

static inline const void* relPtrOrNull(const int* offset)
{
    return *offset == 1 ? 0 : relPtr(offset);
}

static inline const SkeletonJoint* jointDef(const Skeleton* skeleton, int i)  // a joint
{
    return (const SkeletonJoint*)(skeleton->mJoints.elements() + i * sizeof(SkeletonJoint));
}

static inline const AttachPoint* pointDef(const Skeleton* skeleton, int i)  // an attachment point
{
    return (const AttachPoint*)(skeleton->mPoints.elements() + i * sizeof(AttachPoint));
}

// A self-relative list of offsets: the number, then where they are
struct OffsetList {
    const int* offsets() const { return (const int*)((const char*)&mOffset + mOffset); }
    const int& operator[](int i) const { return offsets()[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

static inline const ModelLod* lodDef(const Skeleton* skeleton, int i)  // a detail level
{
    return (const ModelLod*)relPtrOrNull(&(*(const OffsetList*)&skeleton->mLods)[i]);
}

// The larger and the smaller of two values (playAnim's clamps)
static inline float maxValue(float first, float second)
{
    if (second <= first) {
        return first;
    }
    return second;
}

static inline float minValue(float first, float second)
{
    if (first <= second) {
        return first;
    }
    return second;
}

// A value clamped to a range
static inline float clampValue(float value, float low, float high)
{
    float result = low;
    if (value > low) {
        result = high;
        if (value < high) {
            result = value;
        }
    }
    return result;
}

// The same clamp with the lower bound in an else (getPointChannels compiles to that, getBoneChannels not)
static inline float clampValueElse(float value, float low, float high)
{
    float result;
    if (value > low) {
        result = high;
        if (value < high) {
            result = value;
        }
    } else {
        result = low;
    }
    return result;
}

// A scratch block of n Ts
template <class T>
class ScratchArray : public ScratchBlock {
public:
    ScratchArray(unsigned long count) : ScratchBlock(count * sizeof(T))
    {
        T* first = (T*)mStart;
        unsigned long cap = (mEnd - mStart) / sizeof(T);
        unsigned long made = count;
        if (made > cap) {
            made = cap;
        }
        mCount = made;
        for (T* elem = first; elem != first + made; elem++) {
            new (elem) T();
        }
    }
    ~ScratchArray()
    {
        for (T* elem = (T*)mStart + mCount; elem != (T*)mStart;) {
            --elem;
            elem->~T();
        }
    }
    T& operator[](int i) { return ((T*)mStart)[i]; }

    /* 0x0C */ unsigned long mCount;
};

// A channel's sample of a joint (cleared when made)
struct JointSample {
    JointSample() { memset(this, 0, sizeof(*this)); }

    /* 0x00 */ float mValues[12];
};

// A joint's sample and what the channels add up to
struct JointBlend {
    JointBlend() {}

    /* 0x00 */ Pose mPose;
    /* 0x30 */ Pose mSum;  // the blend so far (the weights' sum at 0x4C)
};

// 0x800F4A60
AttachPointState* AnimPlayer::findPointState(const char* bone)
{
    for (int i = 0; i < mSkeleton->mPoints.mCount; i++) {
        const AttachPoint* point = pointDef(mSkeleton, i);
        if (!strcmp((const char*)point + point->mName, bone)) {
            return &mPoints[i];
        }
    }
    return 0;
}

// 0x800F4AFC
JointState* AnimPlayer::findJointState(const char* bone)
{
    for (int i = 0; i < mSkeleton->mJoints.mCount; i++) {
        const SkeletonJoint* joint = jointDef(mSkeleton, i);
        if (!strcmp((const char*)joint + joint->mName, bone)) {
            return &mJoints[i];
        }
    }
    return 0;
}

// 0x800F4B9C
JointState::JointState()
{
    mLocal = g_identity;
    mDef = 0;
    mParent = 0;
    mValid = 0;
    mUsed = 1;
    mUsedByName = 0;
    mScaleChanged = 1;
    mSetOutside = 0;
    std::fill_n(mPose.mValues, 12, 0.0f);
}

// 0x800F4C64
AttachPointState::AttachPointState()
{
    mDef = 0;
    std::fill_n(mPose.mValues, 12, 0.0f);
}

// 0x800F4CA0
void AnimPlayer::getBoneChannels(float time, const char* name, int anim, float* out, unsigned long first, unsigned long last)
{
    // NON-MATCHING: 12 of 65 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    const AnimationData* animData = (const AnimationData*)anim;
    float clamped = clampValue(time, 0.0f, animData->mLength);
    samplePointTracks(findMeshPart((const char*)mSkeleton, name), animData, clamped, out, first, last);
    if ((int)mFlags < 0) {
        if (first < 9 && last > 8) {
            out[8 - first] = -out[8 - first];
        }
        if (first < 2 && last > 1) {
            out[1 - first] = -out[1 - first];
        }
        if (first < 3 && last > 2) {
            out[2 - first] = -out[2 - first];
        }
    }
}

// 0x800F4DA4
void AnimPlayer::getPointChannels(float time, const AttachPointState* point, int anim, float* out, unsigned long first,
                                 unsigned long last)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235D9C@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xcc@l(r9)`; the original has `lfs f13, 0x10(r5)` where ours has `lfs f1, 0x10(r5)`
    // near the call to samplePointTracks.
    const AnimationData* animData = (const AnimationData*)anim;
    float clamped = clampValueElse(time, 0.0f, animData->mLength);
    samplePointTracks(point->mDef, animData, clamped, out, first, last);
    if ((int)mFlags < 0) {
        if (first < 9 && last > 8) {
            out[8 - first] = -out[8 - first];
        }
        if (first < 2 && last > 1) {
            out[1 - first] = -out[1 - first];
        }
        if (first < 3 && last > 2) {
            out[2 - first] = -out[2 - first];
        }
    }
}

// 0x800F4E98
void AnimPlayer::setSpeed(float speed)
{
    mChannels[mChannel].mSpeed = speed;
    for (unsigned int i = 0; i < 4; i++) {
        mChannels[i].mSpeed = speed;
    }
}

// 0x800F4EC4
float AnimPlayer::getSpeed()
{
    return mChannels[mChannel].mSpeed;
}

// 0x800F4ED8
void AnimPlayer::setWeight(float time, int arg)
{
    if (arg) {
        for (int i = 0; i < 4; i++) {
            if (mChannels[i].mAnimation == (const AnimationData*)arg) {
                mChannels[i].mTargetWeight = time;
                mChannels[i].mWeight = time;
            }
        }
        return;
    }
    mChannels[mChannel].mTargetWeight = time;
}

// 0x800F4F2C
unsigned long AnimPlayer::getFlags()
{
    return mChannels[mChannel].mFlags;
}

// 0x800F4F40
void AnimPlayer::setTime(float time)
{
    mChannels[mChannel].mTime = time;
}

// 0x800F4F54
float AnimPlayer::getTime()
{
    return mChannels[mChannel].mTime;
}

// 0x800F4F68
float AnimPlayer::getMovedBack()
{
    return mChannels[mChannel].mMovedBack;
}

// 0x800F4F7C
void AnimPlayer::setMarker(float time)
{
    mChannels[mChannel].mMarker = time;
    mChannels[mChannel].mFlags |= 0x20;
    mChannels[mChannel].mFlags &= ~0x40;
}

// 0x800F4FBC
float AnimPlayer::getProgress()
{
    AnimPlayerChannel* animPlayerChannel = &mChannels[mChannel];
    if (!animPlayerChannel->mAnimation) {
        return 0.0f;
    }
    return animPlayerChannel->mTime / animPlayerChannel->mAnimation->mLength;
}

// 0x800F4FF4
float AnimPlayer::getLength()
{
    const AnimPlayerChannel& animPlayerChannel = mChannels[mChannel];
    if (!animPlayerChannel.mAnimation) {
        return 0.0f;
    }
    return animPlayerChannel.mAnimation->mLength;
}

// 0x800F5020
int AnimPlayer::findJoint(const char* name)
{
    if (s_lastJointFound < mSkeleton->mJoints.mCount) {
        const SkeletonJoint* joint = jointDef(mSkeleton, s_lastJointFound);
        if (!strcmp((const char*)joint + joint->mName, name)) {
            return s_lastJointFound;
        }
    }
    const Skeleton* skeleton = mSkeleton;
    const SkeletonJoint* joint = findSkeletonJoint(skeleton, name);
    int i;
    if (joint) {
        i = joint - jointDef(skeleton, 0);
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
    __typeof__(mSkeleton->mPoints)& points = mSkeleton->mPoints;
    if (s_lastPointFound < points.mCount) {
        const AttachPoint* attachPoint = pointDef(mSkeleton, s_lastPointFound);
        if (!strcmp((const char*)attachPoint + attachPoint->mName, name)) {
            return s_lastPointFound;
        }
    }
    const Skeleton* skeleton = mSkeleton;
    int i;
    const AttachPoint* attachPoint = findMeshPart((const char*)skeleton, name);
    if (attachPoint) {
        i = attachPoint - pointDef(skeleton, 0);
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
    SkeletonJoint* def = const_cast<SkeletonJoint*>(mJoints[joint].mDef);
    def->mRestPose.mValues[4] = scale;
    def->mRestPose.mValues[5] = scale;
    def->mRestPose.mValues[6] = scale;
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
    SkeletonJoint* def = const_cast<SkeletonJoint*>(mJoints[i].mDef);
    def->mRestPose.mValues[4] = scale;
    def->mRestPose.mValues[5] = scale;
    def->mRestPose.mValues[6] = scale;
}

// 0x800F52B8
Vec AnimPlayer::getBonePosition(const char* bone)
{
    int count = mSkeleton->mPoints.mCount;
    for (int i = 0; i < count; i++) {
        const AttachPoint* attachPoint = mPoints[i].mDef;
        if (!strcmp((const char*)attachPoint + attachPoint->mName, bone)) {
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
void AnimPlayer::updateChannelTimes()
{
    for (int i = 0; i < 4; i++) {
        updateChannelTime(&mChannels[i]);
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

// 0x800F0768
int AnimPlayer::findBone(const char* name)
{
    // NON-MATCHING: 31 of 91 instructions differ (ours has 2 fewer), starting before the call to
    // strcmp.
    int count = mSkeleton->mPoints.mCount;
    for (int i = 0; i < count; i++) {
        const AttachPoint* point = pointDef(mSkeleton, i);
        if (!strcmp((const char*)point + point->mName, name)) {
            return i | 0x8000;
        }
    }
    for (int i = 0; i < mSkeleton->mJoints.mCount; i++) {
        const SkeletonJoint* joint = jointDef(mSkeleton, i);
        if (!strcmp((const char*)joint + joint->mName, name)) {
            int result = i | 0x4000;
            for (int index = i; index >= 0 && !mJoints[index].mUsedByName; index = mJoints[index].mDef->mParent) {
                mJoints[index].mUsed = 1;
                mJoints[index].mUsedByName = 1;
            }
            return result;
        }
    }
    return 0;
}

// 0x800F08D4
void AttachPointState::getBoxAndMatrix(AABox& box, Mat& matrix) const
{
    Vec extent = Vec(*(const Vec*)&mPose.mValues[4]) * mPose.mValues[11];
    box.mMin = -extent;
    box.mMax = extent;
    Quat rot(*(const Quat*)&mPose.mValues[0]);
    rot.toMatrix(matrix);
    *(Vec*)matrix.mValues[3] += Vec(*(const Vec*)&mPose.mValues[8]);
}

AnimPlayer::AnimPlayer(void* model, TaskManager* mgr)
    : mSkeleton((Skeleton*)model), mScheduler(mgr), mChannel(0), mBlendTime(0.25f), mDetail(0),
      mColors(0.0f, 0.0f, 0.0f, 0.0f), mThirdColor(0.0f, 0.0f, 0.0f, 0.0f), mPoseFrame(0), mPointPoseFrame(0)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 54 of 329 instructions differ,
    // starting before the call to PSMTX44Identity.
    Skeleton* skeleton = (Skeleton*)model;
    mFlags &= 0x3FFFFFFF;
    PSMTX44Identity(mMatrix.mValues);
    int count = skeleton->mJoints.mCount;
    mJoints = new JointState[count];
    for (int i = 0; i < count; i++) {
        const SkeletonJoint* joint = jointDef(skeleton, i);
        int parent = joint->mParent;
        mJoints[i].mDef = joint;
        mJoints[i].mParent = parent >= 0 ? &mJoints[parent] : 0;
    }
    count = skeleton->mPoints.mCount;
    mPoints = new AttachPointState[count];
    for (int i = 0; i < count; i++) {
        mPoints[i].mDef = pointDef(skeleton, i);
    }
    for (int i = 0; i < 4; i++) {
        mChannels[i].mFrame = 0;
        mChannels[i].mFlags = 0;
        mChannels[i].mWeight = 0.0f;
    }
    int meshes = 0;
    const int* lods = (const int*)skeleton->mLods.elements();
    for (int i = 0; i < skeleton->mLods.mCount; i++) {
        const ModelLod* lod = (const ModelLod*)((const char*)&lods[i] + lods[i]);
        if (meshes < lod->mMeshCount) {
            meshes = lod->mMeshCount;
        }
    }
    mShaders = new GameShader[meshes];
    mMaterials.clear();
    for (int i = 0; i < meshes; i++) {
        mMaterials.push_back(0);
    }
    mMirrored = 0;
    mMirroredCount = 0;
}

// 0x800F0F28
Vec AnimPlayer::getBonePositionAt(float time, const char* bone, int anim)
{
    // NON-MATCHING: 13 of 49 instructions differ (ours has 2 fewer), starting before the call to
    // findMeshPart.
    Vec pos;
    getBoneChannels(time, bone, anim, &pos.mX, 8, 11);
    return pos;
}

// 0x800F0FEC
Vec AnimPlayer::getPointPositionAt(float time, const AttachPointState* point, int anim)
{
    // NON-MATCHING: the original has `lfs f12, lbl_80235CE0@l(r9)` where ours has `lfs f13,
    // [.rodata]+0xe8@l(r9)`; the original has `lfs f13, 0x10(r6)` where ours has `lfs f1, 0x10(r6)`
    // near the call to samplePointTracks.
    Vec pos;
    getPointChannels(time, point, anim, &pos.mX, 8, 11);
    return pos;
}

static inline Vec rotatedBy(const Quat& rot, const Vec& vec)  // rotates v
{
    Vec result;
    rot.rotate(vec, result);
    return result;
}

// 0x800F109C
void AnimPlayer::getRootMotion(float timeStep, Vec* move, Quat* turn, int anim)
{
    // NON-MATCHING: 103 of 193 instructions differ, starting before the call to
    // AnimPlayer::updateChannelTime.
    int index = mChannel;
    if (anim) {
        for (int i = 0; i < 4; i++) {
            if (mChannels[i].mFlags && mChannels[i].mAnimation == (const AnimationData*)anim) {
                index = i;
            }
        }
    }
    AnimPlayerChannel* channel = &mChannels[index];
    const AnimationData* animData = channel->mAnimation;
    if (!animData) {
        move->mX = 0.0f;
        move->mY = 0.0f;
        move->mZ = 0.0f;
        turn->mW = 1.0f;
        turn->mX = 0.0f;
        turn->mY = 0.0f;
        turn->mZ = 0.0f;
        return;
    }
    updateChannelTime(channel);
    float now = channel->mTime;
    float was = clampValue(now - timeStep * channel->mSpeed, 0.0f, animData->mLength);
    const AttachPoint* root = (const AttachPoint*)relPtrOrNull(&mSkeleton->mRoot);
    Pose wasPose;
    Pose nowPose;
    samplePointTracks(root, animData, was, wasPose.mValues, 0, 11);
    samplePointTracks(root, animData, now, nowPose.mValues, 0, 11);
    if ((int)mFlags < 0) {
        wasPose.mValues[8] = -wasPose.mValues[8];
        wasPose.mValues[1] = -wasPose.mValues[1];
        wasPose.mValues[2] = -wasPose.mValues[2];
        nowPose.mValues[8] = -nowPose.mValues[8];
        nowPose.mValues[1] = -nowPose.mValues[1];
        nowPose.mValues[2] = -nowPose.mValues[2];
    }
    Vec wasPos(wasPose.mValues[8], wasPose.mValues[9], wasPose.mValues[10]);
    Vec nowPos(nowPose.mValues[8], nowPose.mValues[9], nowPose.mValues[10]);
    Quat wasRot(*(const Quat*)wasPose.mValues);
    Quat nowRot(nowPose.mValues[0], nowPose.mValues[1], nowPose.mValues[2], nowPose.mValues[3]);
    Quat inv = wasRot.inverse();
    *move = rotatedBy(inv, Vec(nowPos.mX - wasPos.mX, nowPos.mY - wasPos.mY, nowPos.mZ - wasPos.mZ));
    *turn = inv * nowRot;
}

// 0x800F13A0
void AnimPlayer::playAnim(int anim, int mode)
{
    // NON-MATCHING: an if/else is laid out the other way round; 46 of 245 instructions differ (ours
    // has 3 more), starting before the call to AnimPlayer::mapTracks.
    const AnimationData* animData = (const AnimationData*)anim;
    unsigned long flags = mode;
    mPointPoseFrame = 0;
    mBlendTime = 0.25f;
    mPoseFrame = 0;
    if (!(flags & 8)) {
        for (int i = 0; i < 4; i++) {
            if (mChannels[i].mFlags) {
                (mChannels[i]).mFlags = (mChannels[i].mFlags & ~0x2000) | 0x4000;
            }
        }
    }
    AnimPlayerChannel* cur = &mChannels[mChannel];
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
    if (cur->mAnimation) {
        frac = cur->mTime / cur->mAnimation->mLength;
    } else {
        frac = 0.0f;
    }
    AnimPlayerChannel* channel = 0;
    float best = 1000.0f;
    for (int i = 0; i < 4; i++) {
        if (mChannels[i].mAnimation == animData && keep) {
            mChannel = i;
            channel = &mChannels[i];
            break;
        }
        unsigned long chanFlags = (mChannels[i]).mFlags;
        if (!chanFlags) {
            best = 0.0f;
            channel = &mChannels[i];
            mChannel = i;
        } else {
            float weight = mChannels[i].mWeight;
            if (chanFlags & 0x2000) {
                weight += 100.0f;
            }
            if (weight < best) {
                mChannel = i;
                channel = &mChannels[i];
                best = mChannels[i].mWeight;
            }
        }
    }
    if (animData) {
        int same = 0;
        if (channel->mFlags) {
            same = channel->mAnimation == animData;
        }
        channel->mFlags = (flags & ~0x4000) | 0x3000;
        channel->mSpeed = 1.0f;
        if (same) {
            channel->mWeight = maxValue(channel->mWeight, 0.01f);
            if (flags & 4) {
                start = minValue(start, animData->mLength);
                channel->mTargetWeight = 1.0f;
                channel->mTime = start;
                channel->mMovedBack = 0.0f;
            }
        } else {
            channel->mAnimation = animData;
            channel->mFrame = mScheduler->mFrame;
            if (flags & 0x100) {
                start = frac * animData->mLength;
            } else {
                start = minValue(start, animData->mLength);
            }
            channel->mWeight = 0.01f;
            channel->mMovedBack = 0.0f;
            channel->mTime = start;
            channel->mJointTracks.clear();
            channel->mPointTracks.clear();
            channel->mTargetWeight = 1.0f;
            channel->mMarker = animData->mLength;
            mapTracks(channel);
        }
    } else {
        channel->mAnimation = 0;
        channel->mFlags = 0;
        channel->mJointTracks.clear();
        channel->mPointTracks.clear();
    }
    if (flags & 1) {
        for (AnimPlayerChannel* chan = mChannels; chan != (mChannels + 4); chan++) {
            if (chan->mFlags & 0x2000) {
                chan->mWeight = chan->mTargetWeight;
            } else {
                chan->mFlags = 0;
                chan->mWeight = 0.0f;
            }
        }
    }
}

// 0x800F1768
void AnimPlayer::mapTracks(AnimPlayerChannel* channel)
{
    // NON-MATCHING: register allocation differs near the call to strcmp.
    if (!channel->mFlags) {
        return;
    }
    const AnimationData* animData = channel->mAnimation;
    unsigned long count = animData->mJointTrackCount;
    channel->mJointTracks.resize(count);
    for (int i = 0; i < (int)count; i++) {
        const int& offset = (*(const OffsetList*)&channel->mAnimation->mJointTrackCount)[i];
        const ChannelCurve* track = (const ChannelCurve*)((const char*)&offset + offset);
        channel->mJointTracks[i].mIndex = findJoint((const char*)track + track->mName);
    }
    count = channel->mAnimation->mPointTrackCount;
    channel->mPointTracks.resize(count);
    for (int i = 0; i < (int)count; i++) {
        const int& offset = (*(const OffsetList*)&channel->mAnimation->mPointTrackCount)[i];
        const ChannelCurve* track = (const ChannelCurve*)((const char*)&offset + offset);
        channel->mPointTracks[i].mIndex = findPoint((const char*)track + track->mName);
    }
}

static inline Vec transformedBy(const Mat& matrix, const Vec& point)  // transformed
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

// 0x800F1A54
Vec AnimPlayer::getPointPosition(const AttachPointState* attachPointState)
{
    Vec pos(0.0f, 0.0f, 0.0f);
    pos = Vec(*(const Vec*)&attachPointState->mPose.mValues[8]);
    if ((int)mFlags < 0) {
        pos.mX = -pos.mX;
        pos = transformedBy(mMatrix, pos);
        pos.mX = -pos.mX;
    } else {
        pos = transformedBy(mMatrix, pos);
    }
    return pos;
}

// 0x800F1B94
void AnimPlayer::updateChannelTime(AnimPlayerChannel* channel)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); an if/else is laid out the other way round; 23 of 121 instructions differ (ours
    // has 7 fewer), starting before the call to fmodf.
    unsigned long flags = channel->mFlags;
    if (!flags) {
        return;
    }
    int frame = mScheduler->mFrame;
    unsigned int frames = frame - channel->mFrame;
    if (!frames) {
        return;
    }
    float timeStep = (float)frames * mScheduler->mScaledFrameTime;
    float len = channel->mAnimation->mLength;
    float fade = timeStep / mBlendTime;
    if (flags & 0x2000) {
        float weight = channel->mWeight + fade;
        float time = channel->mTargetWeight;
        if (channel->mTargetWeight > weight) {
            time = weight;
        }
        channel->mWeight = time;
    } else if (flags & 0x4000) {
        float weight = channel->mWeight - fade;
        float time = 0.0f;
        if (weight > 0.0f) {
            time = weight;
        }
        channel->mWeight = time;
        if (time == 0.0f) {
            channel->mFlags = 0;
            return;
        }
    }
    float was = channel->mTime;
    float time = timeStep * channel->mSpeed + was;
    channel->mFrame = frame;
    channel->mTime = time;
    channel->mMovedBack = 0.0f;
    if (!(!(channel->mFlags & 2))) {
        float wrapped = fmodf(time, len);
        if (wrapped != channel->mTime) {
            channel->mTime = wrapped;
            channel->mFlags |= 0x10;
        }
    } else {
        float wrapped = clampValue(time, 0.0f, len);
        if (wrapped != channel->mTime) {
            channel->mMovedBack = channel->mTime - wrapped;
            channel->mTime = wrapped;
            channel->mFlags |= 0x10;
        }
    }
    if (channel->mFlags & 0x20) {
        int before = was < channel->mMarker;
        int after = channel->mTime < channel->mMarker;
        if (channel->mTime >= was ? before != after : before == after) {
            channel->mFlags |= 0x40;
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
    const ModelLod* modelLod = lodDef(mSkeleton, mDetail);
    for (i = 0; i < modelLod->mMeshCount; i++) {
        const LodMesh& lodMesh = (*modelLod)[i];
        int count = lodMesh.mJointCount;
        for (int mesh = 0; mesh < count; mesh++) {
            int index = (*(const OffsetList*)&lodMesh.mJointCount)[mesh];
            while (index >= 0 && !mJoints[index].mUsed) {
                mJoints[index].mUsed = 1;
                index = mJoints[index].mDef->mParent;
            }
        }
    }
}

// 0x800F1EB0
void AnimPlayer::restPose()
{
    // Matches, but at 69 RTL insns it is inlinable (the limit is 72), so updatePose and
    // posePoints inline it where the original calls it
    int count = getJointCount();
    for (int i = 0; i < count; i++) {
        for (int value = 0; value < 12; value++) {
            mJoints[i].mPose.mValues[value] = mJoints[i].mDef->mRestPose.mValues[value];
        }
    }
    int mode = getPointCount();
    for (int i = 0; i < mode; i++) {
        for (int value = 0; value < 12; value++) {
            mPoints[i].mPose.mValues[value] = mPoints[i].mDef->mRestPose.mValues[value];
        }
    }
    updateJointMatrices();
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

// 0x800F1F80
void AnimPlayer::updatePose(float timeStep, const Mat& matrix)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; an if/else is laid out the other
    // way round; 308 of 597 instructions differ (ours has 28 fewer), starting before the call to
    // AnimPlayer::posePoints.
    if (!mPoseFrame || timeStep < 0.0f || mPoseFrame + (int)(timeStep * 60.0f) < (unsigned long)mScheduler->mFrame) {
        posePoints();
        mMatrix = matrix;
        if ((int)mFlags < 0) {
            mMatrix.mValues[0][1] = -mMatrix.mValues[0][1];
            mMatrix.mValues[1][0] = -mMatrix.mValues[1][0];
            mMatrix.mValues[0][2] = -mMatrix.mValues[0][2];
            mMatrix.mValues[2][0] = -mMatrix.mValues[2][0];
            mMatrix.mValues[3][0] = -mMatrix.mValues[3][0];
        }
        mPoseFrame = mScheduler->mFrame;
        for (int i = 0; i < 4; i++) {
            updateChannelTime(&mChannels[i]);
        }
        float total = 0.0f;
        for (int i = 0; i < 4; i++) {
            if (mChannels[i].mFlags) {
                total += mChannels[i].mWeight;
            }
        }
        if (total == 0.0f) {
            restPose();
            return;
        }
        int jointCount = mSkeleton->mJoints.mCount;
        ScratchArray<JointBlend> buf(jointCount);
        for (int i = 0; i < jointCount; i++) {
            for (int value = 0; value < 12; value++) {
                buf[i].mSum.mValues[value] = 0.0f;
            }
        }
        for (int chanIndex = 0; chanIndex < 4; chanIndex++) {
            AnimPlayerChannel* channel = &mChannels[chanIndex];
            if (!channel->mFlags) {
                continue;
            }
            for (int i = 0; i < jointCount; i++) {
                for (int value = 0; value < 12; value++) {
                    buf[i].mPose.mValues[value] = mJoints[i].mDef->mRestPose.mValues[value];
                }
            }
            int count = channel->mAnimation->mJointTrackCount;
            for (int i = 0; i < count; i++) {
                int joint = channel->mJointTracks[i].mIndex;
                if (joint != -1 && mJoints[joint].mUsed) {
                    const ChannelCurve* track = (const ChannelCurve*)relPtrOrNull(
                        (const int*)((const char*)&channel->mAnimation->mJointTracks + channel->mAnimation->mJointTracks) + i);
                    int first = (track->mChannels >> 12) & 15;
                    sampleCurve(channel->mTime * g_frameRate, g_channelScales[first], track, &channel->mJointTracks[i].mHint, &buf[joint].mPose.mValues[first]);
                }
            }
            float weight = channel->mWeight / total;
            for (int i = 0; i < jointCount; i++) {
                if (!mJoints[i].mUsed) {
                    continue;
                }
                float* sample = buf[i].mPose.mValues;
                float* acc = buf[i].mSum.mValues;
                float jointWeight = weight * sample[7];
                if (jointWeight < 0.0f) {
                    jointWeight = 0.0f;
                }
                acc[7] += jointWeight;
                float frac = jointWeight / acc[7];
                Vec4 pos(*(const Vec4*)&sample[8]);
                Vec scale(*(const Vec*)&sample[4]);
                Quat rot(*(const Quat*)&sample[0]);
                float norm = fastRsqrt(rot.lengthSquared());
                if (rot.mW < 0.0f) {
                    norm = -norm;
                }
                rot.mX *= norm;
                rot.mZ *= norm;
                rot.mY *= norm;
                rot.mW *= norm;
                Vec4& sumPos = *(Vec4*)&acc[8];
                Vec& sumScale = *(Vec*)&acc[4];
                Quat& sumRot = *(Quat*)&acc[0];
                if (acc[7] != jointWeight) {
                    if (mJoints[i].mDef->mUnblended) {
                        if (chanIndex == mChannel) {
                            pos = sumPos;
                            scale = sumScale;
                            rot = sumRot;
                        }
                    } else {
                        pos = sumPos + (pos - sumPos) * frac;
                        scale = sumScale + (scale - sumScale) * frac;
                        rot = interpolateSwingTwist(sumRot, rot, 0, frac);
                    }
                }
                sumPos = pos;
                sumScale = scale;
                sumRot = rot;
            }
        }
        for (int i = 0; i < jointCount; i++) {
            unsigned long* summed = (unsigned long*)buf[i].mSum.mValues;
            unsigned long* current = (unsigned long*)mJoints[i].mPose.mValues;
            unsigned long scaleDiff = (current[5] ^ summed[5]) | (current[4] ^ summed[4]) | (current[6] ^ summed[6]);
            if (!((current[10] ^ summed[10]) | ((current[9] ^ summed[9]) | ((current[1] ^ summed[1]) | (current[0] ^ summed[0]) | (current[2] ^ summed[2]) | (current[3] ^ summed[3]) | scaleDiff | (current[8] ^ summed[8]))) | (current[11] ^ summed[11]))) {
                mJoints[i].mScaleChanged = 0;
            } else {
                for (int value = 0; value < 12; value++) {
                    if (value != 7) {
                        current[value] = summed[value];
                    }
                }
                mJoints[i].mValid = 0;
                mJoints[i].mScaleChanged = scaleDiff != 0;
            }
        }
        updateJointMatrices();
    }
}

// 0x800F28D4
void AnimPlayer::updateJointMatrices()
{
    // NON-MATCHING: 23 of 97 instructions differ (ours has 4 fewer), starting before the call to
    // computeJointMatrix.
    int count = mSkeleton->mJoints.mCount;
    for (int i = 0; count> i; i++) {
        JointState* joint = &mJoints[i];
        if (!joint->mUsed) {
            continue;
        }
        const SkeletonJoint* def = joint->mDef;
        if (def->mParent < 0) {
            static Vec one(1.0f, 1.0f, 1.0f);
            if (!joint->mValid || (joint->mParent && joint->mParent->mScaleChanged && def->mScalesWithParent)) {
                joint->mValid = 1;
                if (!joint->mSetOutside) {
                    computeJointMatrix(def, &joint->mPose, one, joint->mLocal);
                }
            }
            PSMTX44Concat(joint->mLocal.mValues, mMatrix.mValues, joint->mWorld.mValues);
        } else {
            JointState* parent = &mJoints[def->mParent];
            if (!joint->mValid || (joint->mParent && joint->mParent->mScaleChanged && def->mScalesWithParent)) {
                joint->mValid = 1;
                if (!joint->mSetOutside) {
                    computeJointMatrix(def, &joint->mPose, *(const Vec*)&parent->mPose.mValues[4], joint->mLocal);
                }
            }
            PSMTX44Concat(joint->mLocal.mValues, parent->mWorld.mValues, joint->mWorld.mValues);
        }
    }
}

// 0x800F2A58
void AnimPlayer::posePoints()
{
    // NON-MATCHING: 92 of 335 instructions differ, starting before the call to memset.
    if (mPointPoseFrame == (unsigned long)mScheduler->mFrame) {
        return;
    }
    mPointPoseFrame = mScheduler->mFrame;
    for (int i = 0; i < 4; i++) {
        updateChannelTime(&mChannels[i]);
    }
    float total = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (mChannels[i].mFlags) {
            total += mChannels[i].mWeight;
        }
    }
    if (total == 0.0f) {
        restPose();
        return;
    }
    int pointCount = mSkeleton->mPoints.mCount;
    ScratchArray<JointSample> buf(pointCount);
    for (int i = 0; i < pointCount; i++) {
        for (int value = 0; value < 12; value++) {
            mPoints[i].mPose.mValues[value] = 0.0f;
        }
    }
    float sum = 0.0f;
    for (int chanIndex = 0; chanIndex < 4; chanIndex++) {
        AnimPlayerChannel* channel = &mChannels[chanIndex];
        if (!channel->mFlags) {
            continue;
        }
        float weight = 0.0f;
        if (total != 0.0f) {
            weight = channel->mWeight / total;
        }
        float next = sum + weight;
        for (int i = 0; i < pointCount; i++) {
            for (int value = 0; value < 12; value++) {
                buf[i].mValues[value] = mPoints[i].mDef->mRestPose.mValues[value];
            }
        }
        int count = channel->mAnimation->mPointTrackCount;
        for (int i = 0; i < count; i++) {
            int point = channel->mPointTracks[i].mIndex;
            if (point != -1) {
                const ChannelCurve* track = (const ChannelCurve*)relPtrOrNull(
                    (const int*)((const char*)&channel->mAnimation->mPointTracks + channel->mAnimation->mPointTracks) + i);
                int first = (track->mChannels >> 12) & 15;
                sampleCurve(channel->mTime * g_frameRate, g_channelScales[first], track, &channel->mPointTracks[i].mHint, &buf[point].mValues[first]);
            }
        }
        sum = next;
        for (int i = 0; i < pointCount; i++) {
            float* sample = buf[i].mValues;
            float* pose = mPoints[i].mPose.mValues;
            pose[8] += sample[8] * weight;
            pose[9] += sample[9] * weight;
            pose[10] += sample[10] * weight;
            pose[4] += sample[4] * weight;
            pose[5] += sample[5] * weight;
            pose[6] += sample[6] * weight;
            pose[11] += sample[11] * weight;
            pose[7] += sample[7] * weight;
            Quat rot(sample[0], sample[1], sample[2], sample[3]);
            float norm = fastRsqrt(rot.lengthSquared());
            if (rot.mW < 0.0f) {
                norm = -norm;
            }
            rot.mW *= norm;
            rot.mX *= norm;
            rot.mY *= norm;
            rot.mZ *= norm;
            if (sum > weight) {
                rot = nlerp(Quat(pose[0], pose[1], pose[2], pose[3]), rot, weight / sum);
            }
            pose[0] = rot.mX;
            pose[1] = rot.mY;
            pose[2] = rot.mZ;
            pose[3] = rot.mW;
        }
    }
    if ((int)mFlags < 0) {
        for (int i = 0; i < pointCount; i++) {
            mPoints[i].mPose.mValues[8] = -mPoints[i].mPose.mValues[8];
            mPoints[i].mPose.mValues[1] = -mPoints[i].mPose.mValues[1];
            mPoints[i].mPose.mValues[2] = -mPoints[i].mPose.mValues[2];
        }
    }
}

// 0x800F2F94
void AnimPlayer::draw(Renderable* renderable, int pass, int shadow, float alpha, float lod)
{
    // NON-MATCHING: the original calls AnimPlayer::drawLod where ours inlines it; a float
    // test the original has in the bso form (cror + bso; unsolved, see CLAUDE.md); 55 of 195
    // instructions differ (ours has 7 fewer), starting before the call to floor.
    if (!g_renderCritters.getValue() || (alpha < 1.0f && !pass)) {
        return;
    }
    float last = mSkeleton->mLods.mCount - 1;
    if (lod > last) {
        lod = last;
    }
    int level = (int)floor(lod);
    int cur = mDetail;
    int use = level;
    float frac = lod - level;
    if (level < cur) {
        use = cur;
        frac = 0.0f;
    }
    if (level != cur && !shadow) {
        mDetail = level;
        getLodJoints();
    }
    if (frac <= 0.0f) {
        drawLod(alpha, renderable, lodDef(mSkeleton, use), pass, shadow);
    } else {
        if (frac < 0.5f) {
            drawLod(alpha, renderable, lodDef(mSkeleton, use), pass, shadow);
            drawLod((frac + frac) * (alpha - 0.0f) + 0.0f, renderable, lodDef(mSkeleton, use + 1), pass, shadow);
        } else {
            drawLod(alpha, renderable, lodDef(mSkeleton, use + 1), pass, shadow);
            drawLod(((frac - 0.5f) + (frac - 0.5f)) * (0.0f - alpha) + alpha, renderable, lodDef(mSkeleton, use),
                        pass, shadow);
        }
    }
}

// Sets a mesh's joint matrices
static inline void setMeshPalette(AnimPlayer* player, const LodMesh* mesh)
{
    int count = mesh->mJointCount;
    beginPalette(count);
    const int* joints = (const int*)((const char*)&mesh->mJoints + mesh->mJoints);
    if ((int)player->mFlags < 0 && player->mMirrored != 0 && player->mMirroredCount == player->mSkeleton->mJoints.mCount) {
        for (int index = 0; index < count; index++) {
            JointState* joint = &player->mJoints[player->mMirrored[joints[index]]];
            setPaletteProductMirrored(index, joint->mDef->mInverseBind, (const float(*)[4])joint->mWorld.mValues);
        }
    } else {
        for (int index = 0; index < count; index++) {
            JointState* const joint = &player->mJoints[joints[index]];
            setPaletteProduct(index, joint->mDef->mInverseBind, (const float(*)[4])joint->mWorld.mValues);
        }
    }
    endPalette();
}

// 0x800F32A0
void AnimPlayer::drawLod(float alpha, Renderable* renderable, const ModelLod* lod, int pass, int shadow)
{
    // NON-MATCHING: an if/else is laid out the other way round; 167 of 279 instructions differ
    // (ours has 6 fewer), starting before the call to AnimPlayer::drawLodFaded.
    if (alpha < 1.0f && !pass) {
        return;
    }
    if (alpha < 1.0f && pass && (mFlags & 0x40000000) && !shadow) {
        drawLodFaded(renderable, alpha, lod, pass, shadow);
        return;
    }
    if (!lod) {
        return;
    }
    for (int i = 0; lod->mMeshCount > i; i++) {
        const LodMesh* mesh =
            (const LodMesh*)((const char*)&lod->mMeshes + lod->mMeshes + i * sizeof(LodMesh));
        GameShader* shader = &mShaders[i];
        if (mMaterials[i]) {
            shader->setDef(mMaterials[i], renderable);
        } else {
            shader->setDef((MaterialDef*)relPtrOrNull(&mesh->mMaterial), renderable);
        }
        shader->setAlpha(alpha);
        int draw = !shadow;
        int translucent = shader->isTranslucent();
        if (shadow || (pass ? translucent != 0 : translucent == 0)) {
            setMeshPalette(this, mesh);
            Vec4 oldThird;
            Vec4 oldSecond;
            Vec4 oldFirst;
            if (!draw) {
                shader->setupPlainColor(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (mThirdColor.mW != 0.0f) {
                    oldThird = shader->setThirdColor(*(const Vec*)&mThirdColor);
                }
                if (mColors.mW != 0.0f) {
                    oldSecond = shader->setSecondColor(*(const Vec*)&mColors);
                    oldFirst = shader->setFirstColor(*(const Vec*)&mColors);
                }
            }
            MeshBatch batch;
            batch.mVertexCount = mesh->mVertexCount;
            batch.mIndexCount = mesh->mIndexCount;
            batch.mFlags = 3;
            batch.mVertexFormat = 1;
            batch.mPrimitive = 5;
            batch.mIndices = (const char*)&mesh->mIndices + mesh->mIndices;
            batch.mVertices = relPtrOrNull(&mesh->mVertices);
            batch.mLevelData = &lod->mData;
            shader->drawBatch(&batch, draw ? renderable->needsClipping() : 0);
            if (!draw) {
                shader->mSetUp = 0;
            } else {
                if (mThirdColor.mW != 0.0f) {
                    shader->setThirdColor(*(const Vec*)&oldThird);
                }
                if (mColors.mW != 0.0f) {
                    shader->setSecondColor(*(const Vec*)&oldSecond);
                    shader->setFirstColor(*(const Vec*)&oldFirst);
                }
            }
        }
    }
}

// 0x800F36FC
void AnimPlayer::drawLodFaded(Renderable* renderable, float alpha, const ModelLod* lod, int pass, int shadow)
{
    // NON-MATCHING: an if/else is laid out the other way round; 166 of 302 instructions differ
    // (ours has 7 fewer), starting before the call to GameShader::setDef.
    if (!lod) {
        return;
    }
    int count = lod->mMeshCount;
    for (int i = 0; i < count; i++) {
        const LodMesh* mesh =
            (const LodMesh*)((const char*)&lod->mMeshes + lod->mMeshes + i * sizeof(LodMesh));
        GameShader* shader = &mShaders[i];
        if (mMaterials[i]) {
            shader->setDef(mMaterials[i], renderable);
        } else {
            shader->setDef((MaterialDef*)relPtrOrNull(&mesh->mMaterial), renderable);
        }
        shader->setAlpha(alpha);
        int draw = !shadow;
        int translucent = shader->isTranslucent();
        if (shadow || (pass ? translucent != 0 : translucent == 0)) {
            setMeshPalette(this, mesh);
            Vec4 oldThird;
            Vec4 oldSecond;
            Vec4 oldFirst;
            if (!draw) {
                shader->setupPlainColor(Vec4(0.6f, 0.6f, 0.6f, 0.6f));
            } else {
                if (mThirdColor.mW != 0.0f) {
                    oldThird = shader->setThirdColor(*(const Vec*)&mThirdColor);
                }
                if (mColors.mW != 0.0f) {
                    oldSecond = shader->setSecondColor(*(const Vec*)&mColors);
                    oldFirst = shader->setFirstColor(*(const Vec*)&mColors);
                }
            }
            MeshBatch batch;
            batch.mFlags = 3;
            batch.mIndexCount = mesh->mIndexCount;
            batch.mVertexCount = mesh->mVertexCount;
            batch.mVertexFormat = 1;
            batch.mPrimitive = 5;
            batch.mIndices = (const char*)&mesh->mIndices + mesh->mIndices;
            batch.mVertices = relPtrOrNull(&mesh->mVertices);
            int ops = shader->mTev.mAlphaCompare;
            float blend = shader->mTev.mAlphaRef;
            batch.mLevelData = &lod->mData;
            // the depth first, then the color
            shader->setAlpha(0.0f);
            shader->setUp();
            shader->mTev.mAlphaCompare = 0;
            shader->mTev.mAlphaRef = 0.0f;
            shader->mTev.mFlagBits.mDepthUpdate = 1;
            shader->drawBatch(&batch, draw ? renderable->needsClipping() : 0);
            shader->mTev.mAlphaRef = blend;
            shader->mTev.mAlphaCompare = ops;
            shader->setAlpha(alpha);
            shader->drawBatch(&batch, draw ? renderable->needsClipping() : 0);
            if (!draw) {
                shader->mSetUp = 0;
            } else {
                if (mThirdColor.mW != 0.0f) {
                    shader->setThirdColor(*(const Vec*)&oldThird);
                }
                if (mColors.mW != 0.0f) {
                    shader->setSecondColor(*(const Vec*)&oldSecond);
                    shader->setFirstColor(*(const Vec*)&oldSecond);
                }
            }
        }
    }
}

// What a joint sphere hit
struct JointSphereHit {
    /* 0x00 */ Vec mPoint;   // where
    /* 0x0C */ Vec mNormal;
    /* 0x18 */ float mTime;
    /* 0x1C */ float mDepth;
};

static inline Vec rotatedVector(const Mat& matrix, const Vec& vec)  // rotated
{
    Vec result;
    rotateVector(matrix, vec, result);
    return result;
}

// 0x800F3BB4
int AnimPlayer::testBox(const Mat& matrix, float scale, const void* boxArg, const Mat* mats, void* outArg)
{
    const AABox* box = (const AABox*)boxArg;
    JointSphereHit* out = (JointSphereHit*)outArg;
    int count = mSkeleton->mJoints.mCount;
    for (int i = 0; i < count; i++) {
        JointState* joint = &mJoints[i];
        float radius = joint->mPose.mValues[11] * scale;
        if (radius > 0.0f) {
            Vec world = transformedBy(matrix, Vec(*(const Vec*)joint->mWorld.mValues[3]));
            Vec local = transformedBy(mats[1], world);
            Vec hit;
            if (box->sphereContact(local, radius, &hit)) {
                out->mPoint = transformedBy(mats[0], hit);
                out->mNormal = rotatedVector(mats[0], (box->mMin + box->mMax) * 0.5f - local);
                float len = out->mNormal.lengthSquared();
                if (len != 0.0f) {
                    out->mNormal *= fastRsqrt(len);
                }
                out->mTime = 0.0f;
                out->mDepth = 0.0f;
                return 1;
            }
        }
    }
    return 0;
}

// Its position, by value (filled frame-relative; see elem/mud/platform.cpp)
static inline Vec translationOf(const Mat& matrix)
{
    return Vec(matrix.mValues[3][0], matrix.mValues[3][1], matrix.mValues[3][2]);
}

// 0x800F3E54
void AnimPlayer::getBounds(float scale, AABox& out)
{
    out.makeEmpty();
    int count = mSkeleton->mJoints.mCount;
    for (int i = 0; count> i; i++) {
        JointState* joint = &mJoints[i];
        float radius = joint->mPose.mValues[11] * scale;
        if (radius > 0.0f) {
            const Mat& matrix = joint->mWorld;
            Vec center = translationOf(matrix);
            AABox box(center - Vec(radius, radius, radius), center + Vec(radius, radius, radius));
            out.setUnion(out, box);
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

static inline void copyVec(Vec& dest, const Vec& source)  // a vector copied field by field
{
    dest.mX = source.mX;
    dest.mY = source.mY;
    dest.mZ = source.mZ;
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
        const float* floats = joint->mPose.mValues;
        out->mRotation = *(const Quat*)&floats[0];
        copyVec(out->mScale, *(const Vec*)&floats[4]);
        copyVec(out->mPosition, *(const Vec*)&floats[8]);
        out->mRadius = joint->mPose.mValues[11];
        out->mMatrix = joint->mWorld;
        if ((int)mFlags < 0) {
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
        const float* floats = attachPointState->mPose.mValues;
        Quat rot(*(const Quat*)&floats[0]);
        rot.toMatrix(out->mMatrix);
        scaleRows(out->mMatrix, Vec(*(const Vec*)&floats[4]));
        Vec target(*(const Vec*)&floats[8]);
        out->mMatrix.mValues[3][0] += target.mX;
        out->mMatrix.mValues[3][1] += target.mY;
        out->mMatrix.mValues[3][2] += target.mZ;
        out->mRotation = *(const Quat*)&floats[0];
        copyVec(out->mScale, *(const Vec*)&floats[4]);
        copyVec(out->mPosition, *(const Vec*)&floats[8]);
        out->mRadius = attachPointState->mPose.mValues[11];
        out->mHasMatrix = 1;
        out->mValid = 1;
        break;
    }
    }
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
