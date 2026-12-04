#ifndef GAME_ANIMPLAYER_H
#define GAME_ANIMPLAYER_H
// The file name is made up (the original's isn't known).
// The animation player (game/animplayer.cpp): a model's joints and attachment points, posed by up
// to four blended animations, and drawn with a material per mesh. The names are made up, and the
// unmatched functions keep their address names.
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
    /* 0x00 */ float unk0[12];
};

// An attachment point of a skeleton (self-relative name at 0)
struct AttachPoint {
    /* 0x00 */ int unk0;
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
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;  // (from unk10)
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;  // (self-relative, 1 for none)
    /* 0x1C */ char unk1C[0x8];
    /* 0x24 */ int mMaterial;  // self-relative, 1 for none
};

// A detail level
struct ModelLod {
    const LodMesh* fn_800F32A0_inline() const { return (const LodMesh*)((const char*)&mMeshes + mMeshes); }
    const LodMesh& operator[](int i) const { return fn_800F32A0_inline()[i]; }

    /* 0x00 */ int mMeshCount;  // number of meshes
    /* 0x04 */ int mMeshes;  // self-relative
    /* 0x08 */ float mData;  // the first float of its data (MeshBatch::unk1C points here)
};

// A self-relative array: its number of elements and where they are
struct SkeletonArray {
    const char* fn_8016C984_inline() const { return (const char*)&mOffset + mOffset; }  // the elements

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
    /* 0xB0 */ const SkeletonJoint* unkB0;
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
    void fn_800F08D4(AABox& box, Mat& m) const;  // its box and matrix

    /* 0x00 */ const AttachPoint* unk0;
    /* 0x04 */ Pose mPose;  // the alpha bone's value at 0x2C
};

// A track's joint (or attachment point) and its key hint
struct TrackJoint {
    TrackJoint() : unk0(-1), unk2(0) {}  // no joint

    /* 0x00 */ short unk0;
    /* 0x02 */ unsigned short unk2;
};

// An animation channel
struct AnimPlayerChannel {
    // 0x800F498C: the implicit destructor
    /* 0x00 */ const AnimationData* unk0;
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
    AnimPlayer(void* model, TaskManager* mgr);  // fn_800F0A04
    ~AnimPlayer();  // fn_800F3FA4
    int fn_800F0768(const char* name);  // a joint (0x4000) or attachment point (0x8000) by name
    Vec fn_800F0F28(float t, const char* bone, int anim);  // a point's position at a time
    Vec fn_800F0FEC(float t, const AttachPointState* a, int anim);
    void fn_800F109C(float t, Vec* move, Quat* turn, int a);  // its root motion
    void fn_800F13A0(int anim, int mode);  // plays an animation
    void fn_800F1768(AnimPlayerChannel* c);  // maps its tracks
    Vec getPointPosition(const AttachPointState* a);  // an attachment point's position
    void fn_800F1B94(AnimPlayerChannel* c);  // updates a channel's time
    void getLodJoints();  // the joints the detail level uses
    void restPose();
    void fn_800F1F80(float t, const Mat& m);  // poses it
    void fn_800F28D4();  // the joints' matrices
    void fn_800F2A58();  // poses the attachment points
    void fn_800F2F94(Renderable* r, int a, int b, float alpha, float lod);  // draws it
    void fn_800F32A0(float alpha, Renderable* r, const ModelLod* lod, int a, int b);
    void fn_800F36FC(Renderable* r, float alpha, const ModelLod* lod, int a, int b);
    int fn_800F3BB4(const Mat& m, float scale, const void* box, const Mat* mats, void* out);  // swept test
    void getBounds(float scale, AABox& out);
    void getBone(int bone, BoneInfo* out);
    AttachPointState* fn_800F4A60(const char* bone);
    JointState* fn_800F4AFC(const char* bone);
    void fn_800F4CA0(float t, const char* name, int anim, float* out, unsigned long lo, unsigned long hi);  // a point's channels
    void fn_800F4DA4(float t, const AttachPointState* a, int anim, float* out, unsigned long lo, unsigned long hi);
    void setSpeed(float speed);
    float getSpeed();
    void fn_800F4ED8(float t, int a);
    unsigned long getFlags();
    void setTime(float t);
    float getTime();
    float getMovedBack();
    void setMarker(float t);
    float getProgress();          // time through the animation, 0 to 1
    float getLength();
    int findJoint(const char* name);  // a joint's index
    int findPoint(const char* name);  // an attachment point's index
    void scaleJoint(float s, int joint);  // scales a joint's rest pose
    void hideJoint(const char* name, int on);  // hides a joint
    Vec fn_800F52B8(const char* bone);  // an attachment point's position
    int getJointCount();  // the number of joints
    int getPointCount();  // the number of attachment points
    int getLodCount();  // its number of detail levels
    void fn_800F5384();
    void setMaterial(int i, void* a);  // a mesh's material description
    void deleteMaterials();
    void* getMaterialInUse(int i);  // a mesh's material description in use

    /* 0x000 */ Mat mMatrix;  // where it is
    /* 0x040 */ Skeleton* mSkeleton;
    /* 0x044 */ TaskManager* mScheduler;
    /* 0x048 */ JointState* mJoints;
    /* 0x04C */ AttachPointState* mPoints;  // the attachment points
    /* 0x050 */ int mChannel;    // the current channel
    /* 0x054 */ float mBlendTime;
    /* 0x058 */ int mDetail;    // detail level
    /* 0x05C */ Vec4 mColors;  // colours
    /* 0x06C */ Vec4 unk6C;
    /* 0x07C */ unsigned long mPoseFrame;  // the frame it was posed
    /* 0x080 */ unsigned long mPointPoseFrame;  // the frame its attachment points were posed
    /* 0x084 */ AnimPlayerChannel unk84[4];
    /* 0x194 */ GameShader* mShaders;  // a material per mesh
    /* 0x198 */ std::vector<MaterialDef*> mMaterials;  // their descriptions, if set
    /* 0x1A8 */ int* mMirrored;  // the mirrored joints
    /* 0x1AC */ int unk1AC;
    union {
        unsigned long unk1B0;  // flags (sign: mirrored, 0x40000000: faded)
        struct {
            unsigned long b31 : 1;  // mirrored
            unsigned long : 31;
        } unk1B0_f;
    };
};

#endif
