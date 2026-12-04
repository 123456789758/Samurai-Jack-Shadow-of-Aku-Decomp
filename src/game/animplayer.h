#ifndef GAME_ANIMPLAYER_H
#define GAME_ANIMPLAYER_H
// The file name is made up (the original's isn't known).
// The animation player (game/animplayer.cpp): a model's joints and attachment points, posed by up
// to four blended animations, and drawn with a material per mesh. The names are made up.
#include <vector>
#include "elem/bent/vecmath.h"
#include "elem/bent/quat.h"

class TaskManager;
class Renderable;
class AABox;
class GameShader;
struct BoneInfo;
struct MaterialDef;

// A pose: rotation (0-3), scale (4-6), position (8-10) and radius (11)
struct Pose {
    /* 0x00 */ float mValues[12];
};

// An attachment point of a skeleton
struct AttachPoint {
    /* 0x00 */ int mName;  // self-relative
    /* 0x04 */ Pose mRestPose;
};

// A joint of a skeleton
struct SkeletonJoint {
    /* 0x00 */ int mName;    // self-relative
    /* 0x04 */ char unk4[4];
    /* 0x08 */ short mParent;  // -1: none
    /* 0x0A */ char mUnblended;   // its pose is taken from one animation, not blended
    /* 0x0B */ char mScalesWithParent;   // it scales with its parent
    /* 0x0C */ char unkC[0x24];
    /* 0x30 */ Pose mRestPose;
    /* 0x60 */ float mInverseBind[3][4];      // the inverse of its bind pose
    /* 0x90 */ char unk90[0x10];
};

// An animation track (elem/jointcurve.cpp)
struct ChannelCurve {
    /* 0x00 */ int mName;  // self-relative
    /* 0x04 */ short mKeyCount;
    /* 0x06 */ unsigned short mChannels;  // flags: the component in bits 12-15
};

// An animation ('banm'): self-relative offsets
struct AnimationData {
    /* 0x00 */ int mJointTrackCount;   // number of joint tracks
    /* 0x04 */ int mJointTracks;   // offsets, self-relative
    /* 0x08 */ int mPointTrackCount;   // number of attachment point tracks
    /* 0x0C */ int mPointTracks;   // the attachment point tracks (offsets, self-relative)
    /* 0x10 */ float mLength;
};

// A mesh of a detail level
struct LodMesh {
    /* 0x00 */ int unk0;
    /* 0x04 */ int mJointCount;   // number of joints
    /* 0x08 */ int mJoints;   // self-relative
    /* 0x0C */ int mIndexCount;
    /* 0x10 */ int mIndices;  // self-relative
    /* 0x14 */ int mVertexCount;
    /* 0x18 */ int mVertices;  // self-relative, 1 for none
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ int mMaterial;  // self-relative, 1 for none
};

// A detail level
struct ModelLod {
    const LodMesh* setMeshPalette() const { return (const LodMesh*)((const char*)&mMeshes + mMeshes); }
    const LodMesh& operator[](int i) const { return setMeshPalette()[i]; }

    /* 0x00 */ int mMeshCount;  // number of meshes
    /* 0x04 */ int mMeshes;  // self-relative
    /* 0x08 */ float mData;  // the first float of its data (MeshBatch::unk1C points here)
};

// A self-relative array: its number of elements and where they are
struct SkeletonArray {
    const char* elements() const { return (const char*)&mOffset + mOffset; }

    /* 0x00 */ int mCount;  // number
    /* 0x04 */ int mOffset;  // the elements (self-relative)
};

// A skeleton ('body' resource): self-relative offsets
struct Skeleton {
    /* 0x00 */ SkeletonArray mJoints;
    /* 0x08 */ SkeletonArray mLods;   // the detail levels (offsets, 1 for none)
    /* 0x10 */ SkeletonArray mPoints;  // the attachment points
    /* 0x18 */ int mRoot;  // an attachment point, 1 for none
};

// A joint's state in an animation player
struct JointState {
    JointState();  // game/animplayer.cpp

    /* 0x00 */ Mat mLocal;   // relative to its parent
    /* 0x40 */ Mat mWorld;  // in the world (the position at 0x70)
    /* 0x80 */ Pose mPose;
    /* 0xB0 */ const SkeletonJoint* mDef;  // the skeleton's
    /* 0xB4 */ JointState* mParent;
    /* 0xB8 */ char mValid;  // its matrix is up to date
    /* 0xB9 */ char mUsed;
    /* 0xBA */ char mUsedByName;
    /* 0xBB */ char mScaleChanged;
    /* 0xBC */ char mSetOutside;  // its matrix is set from outside
};

// An attachment point's state
struct AttachPointState {
    AttachPointState();  // game/animplayer.cpp
    void getBoxAndMatrix(AABox& box, Mat& matrix) const;

    /* 0x00 */ const AttachPoint* mDef;  // the skeleton's
    /* 0x04 */ Pose mPose;  // the alpha bone's value at 0x2C
};

// A track's joint (or attachment point) and its key hint
struct TrackJoint {
    TrackJoint() : mIndex(-1), mHint(0) {}  // no joint

    /* 0x00 */ short mIndex;
    /* 0x02 */ unsigned short mHint;
};

// An animation channel
struct AnimPlayerChannel {
    // 0x800F498C: the implicit destructor
    /* 0x00 */ const AnimationData* mAnimation;
    /* 0x04 */ unsigned long mFlags;  // 2 loops, 0x10 moved, 0x20 marker, 0x40 marker passed, 0x2000 fading in, 0x4000 out
    /* 0x08 */ unsigned long mFrame;  // the frame it was updated
    /* 0x0C */ float mTime;
    /* 0x10 */ float mMovedBack;  // how far it moved back
    /* 0x14 */ float mWeight;
    /* 0x18 */ float mTargetWeight;
    /* 0x1C */ float mSpeed;
    /* 0x20 */ float mMarker;
    /* 0x24 */ std::vector<TrackJoint> mJointTracks;  // per joint track
    /* 0x34 */ std::vector<TrackJoint> mPointTracks;  // per attachment point track
};

// A character's animation player
class AnimPlayer {
public:
    // 0x800F0A04
    AnimPlayer(void* model, TaskManager* mgr);
    // 0x800F3FA4
    ~AnimPlayer();
    int findBone(const char* name);  // a joint (0x4000 | index) or attachment point (0x8000 | index)
    Vec getBonePositionAt(float time, const char* bone, int anim);  // in an animation, by point name
    Vec getPointPositionAt(float time, const AttachPointState* point, int anim);
    void getRootMotion(float timeStep, Vec* move, Quat* turn, int anim);  // the root's last step
    void playAnim(int anim, int mode);
    void mapTracks(AnimPlayerChannel* channel);  // finds each track's joint or point
    Vec getPointPosition(const AttachPointState* point);  // in the world
    void updateChannelTime(AnimPlayerChannel* channel);
    void getLodJoints();  // marks the joints the detail level uses
    void restPose();
    void updatePose(float timeStep, const Mat& matrix);
    void updateJointMatrices();
    void posePoints();
    void draw(Renderable* renderable, int pass, int shadow, float alpha, float lod);
    void drawLod(float alpha, Renderable* renderable, const ModelLod* lod, int pass, int shadow);
    void drawLodFaded(Renderable* renderable, float alpha, const ModelLod* lod, int pass, int shadow);  // depth first
    int testBox(const Mat& matrix, float scale, const void* box, const Mat* matrices, void* out);  // its joints' spheres
    void getBounds(float scale, AABox& out);
    void getBone(int bone, BoneInfo* out);
    AttachPointState* findPointState(const char* bone);
    JointState* findJointState(const char* bone);
    // Channels first to last of a point in an animation (by name)
    void getBoneChannels(float time, const char* name, int anim, float* out, unsigned long first, unsigned long last);
    void getPointChannels(float time, const AttachPointState* point, int anim, float* out, unsigned long first, unsigned long last);
    void setSpeed(float speed);
    float getSpeed();
    void setWeight(float weight, int anim);  // anim 0: the current channel's target weight
    unsigned long getFlags();
    void setTime(float time);
    float getTime();
    float getMovedBack();
    void setMarker(float time);
    float getProgress();  // 0 to 1
    float getLength();
    int findJoint(const char* name);
    int findPoint(const char* name);
    void scaleJoint(float scale, int joint);  // its rest pose
    void hideJoint(const char* name, int on);
    Vec getBonePosition(const char* bone);  // an attachment point's, in the world
    int getJointCount();
    int getPointCount();
    int getLodCount();
    void updateChannelTimes();
    void setMaterial(int i, void* def);  // a mesh's material description
    void deleteMaterials();
    void* getMaterialInUse(int i);

    /* 0x000 */ Mat mMatrix;  // where it is
    /* 0x040 */ Skeleton* mSkeleton;
    /* 0x044 */ TaskManager* mScheduler;
    /* 0x048 */ JointState* mJoints;
    /* 0x04C */ AttachPointState* mPoints;  // the attachment points
    /* 0x050 */ int mChannel;    // the current channel
    /* 0x054 */ float mBlendTime;
    /* 0x058 */ int mDetail;    // detail level
    /* 0x05C */ Vec4 mColors;  // colours
    /* 0x06C */ Vec4 mThirdColor;  // the materials' third colour while its w isn't 0
    /* 0x07C */ unsigned long mPoseFrame;  // the frame it was posed
    /* 0x080 */ unsigned long mPointPoseFrame;  // the frame its attachment points were posed
    /* 0x084 */ AnimPlayerChannel mChannels[4];  // blended
    /* 0x194 */ GameShader* mShaders;  // a material per mesh
    /* 0x198 */ std::vector<MaterialDef*> mMaterials;  // their descriptions, if set
    /* 0x1A8 */ int* mMirrored;  // the mirrored joints
    /* 0x1AC */ int mMirroredCount;  // mirroring needs it to be the joint count
    union {
        unsigned long mFlags;  // flags (sign: mirrored, 0x40000000: faded)
        struct {
            unsigned long b31 : 1;  // mirrored
            unsigned long : 31;
        } mFlagBits;
    };
};

#endif
