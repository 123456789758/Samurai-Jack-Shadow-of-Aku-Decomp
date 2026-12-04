#pragma implementation "nodes.h"
#line 2 "c:/ad/jack/src/elem/mud/nodes.cpp"
// The file name is made up (the original's isn't known).
// The engine's node types (see elem/mud/nodes.h). Nodes read their attributes from mAttributes
// and mark themselves dirty when they change an output; most follow a transform. The node type
// names are real; the other names are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include <algorithm>
#include "elem/mud/nodes.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/nodeinitcontext.h"
#include "elem/mud/levelrequest.h"
#include "elem/light.h"
#include "elem/sound.h"
#include "elem/mud/particlebase.h"
#include "elem/mud/pcomponents.h"
#include "elem/mud/shadow.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/sim.h"
#include "elem/thing.h"
#include "elem/renderthing.h"
#include "elem/mud/inplacevector.h"
#include "elem/bent/quat.h"
#include "elem/settings.h"
#include "elem/twig/restype.h"
#include "game/camera.h"
#include "jackmain/vecops.h"

// The shadow texture size (elem/mud/shadow.h), and an unreferenced zero word after it
// (extern: emitted where it is defined, so the file's .sdata2 objects come before
// elem/unk_static88.h's block as in the original)
extern const int g_shadowTextureSize = 0x10;
extern const int lbl_803C25D4 = 0;

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);
extern "C" void PSMTX44Identity(float m[4][4]);

CellList getNodeCells(Node* n);  // the cells a node is in (elem/mud/nodecells.cpp)
void transformPoint4(const Mat& m, const Vec& in, Vec4& out);

// The transform expressions (elem/curves.cpp)
void buildJointMatrix(const NodeDef* type, const float* pos, const float* rot, const float* scale, void* out);
void buildJointMatrixQuat(const NodeDef* type, TransformContext* ctx, const float* pos, const float* rot,
                 const float* scale, void* out);
void computeJoint(const NodeDef* type, TransformContext* ctx, const float* attrs, Mat& out);
Quat rotationFromEuler(const Vec& euler, int order);  // a rotation from angles
Vec& eulerFromRotation(Vec& out, const Vec4& q, int order);       // angles from a rotation
int matricesEqual(const Mat& a, const Mat& b);                // equal
float randomFloat(float lo, float hi);                      // a random number
void evaluateExpression(const int* ops, const Vec* in, int nIn, Vec* out, int nOut);  // an expression
void combineLogic(int n, float* values, int a, float* out, float* out2, int flag);    // combines

struct SoundData;
class SoundBus;
class ResourceSet;
void* findResource(const char* name, unsigned long type, ResourceSet* fileSet);  // a resource
inline void* findSound(const char* name, ResourceSet* fileSet);  // a 'wave' resource (defined at the end)

// A self-relative pointer, and one that can be null (1)
static inline const char* relative(const int* off)
{
    return (const char*)off + *off;
}

static inline const char* relativeOrNull(const int* off)
{
    return *off == 1 ? 0 : relative(off);
}

LevelCell* getCellZone(Sim* sim, const CellId* cell);

// Stand-ins for the particle classes, with only what the nodes use (the real ones are in
// elem/mud/particlesystem.h, particlething.cpp and particlerenderer.cpp; their parameter types differ
// from these, so some of the calls here name other manglings)
class ParticleSystem;
class ParticleSystem {
public:
    ParticleSystem(TaskManager* manager);
    int setup(int a, int n);
    void addComponent(ParticleComponent* c);
    void sortComponents();
    void setRenderer(ParticleComponent* c);

    /* 0x00 */ char unk0[0x90];
    /* 0x90 */ struct {
        /* 0x00 */ short unk0[4];
        /* 0x08 */ short unk8;
        /* 0x0A */ short unkA;
        /* 0x0C */ void (*unkC)(void*, int);
    }* unk90;
    /* 0x94 */ char unk94[0x40];
    /* 0xD4 */ int mEnabled;
    /* 0xD8 */ char unkD8[0x20];
};

class ParticleThing : public Thing, public Renderable {
public:
    ParticleThing(ParticleSystem* psys);
    virtual ~ParticleThing();
    virtual const AABox* getRenderBounds();
    void setEmitInterval(float t);
    void setSimulateInterval(float t);
    void moveToCells(const CellList& cells);
    void setMatrix(const Mat& m);

    /* 0x000 Thing, 0x090 Renderable */
    /* 0x128 */ ParticleSystem* mSystem;  // the particle system
    /* 0x12C */ char unk12C[0x10];  // update and emission timers and intervals
    /* 0x13C */ float unk13C;
    /* 0x140 */ int mDrawDistance;
    /* 0x144 */ char unk144[0x2C];
};

// The particle renderers
class ParticleRenderer {
public:
    /* 0x00 */ int mEnabled;  // on
    /* 0x04 vtable */
    virtual void draw();
    virtual void sort();
    virtual ~ParticleRenderer();
};

class StandardParticleRenderer : public ParticleRenderer {
public:
    StandardParticleRenderer();
    void setTexture(const char* texture, const char* shader);
    void setColors(const Vec4& a, const Vec4& b);
    void setSizes(float a, float b);
    void setColorAges(float a, float b);
    void setAlphaAges(float a, float b);
    void setSizeAges(float a, float b);
    void setBlendMode(int a);
    void setDrawMode(int a);

    /* 0x08 */ char unk8[0x4C];  // how its particles look
    /* 0x54 */ unsigned long mFlags;  // the axes it faces
    /* 0x58 */ int mDrawMode;
};

// A stand-in for the poly trail (elem/mud/polytrail.cpp has the class), with what the node uses
class PolyTrail : public RenderableThing {
public:
    PolyTrail();
    virtual ~PolyTrail();
    void addFramePoints();
    void setCells(const CellList& cells);
    void setShader(const void* shader);
    void setFollowedMatrix(const Mat& matrix);
    void setTextureAxis(int axis);

    /* 0x000 Thing, 0x090 Renderable */
    /* 0x128 */ char unk128[0xD4];  // its matrices and points
    /* 0x1FC */ float mHalfWidth;
    /* 0x200 */ float mMaxLength;
    /* 0x204 */ float mMaxAge;
    /* 0x208 */ Vec mStartColor;
    /* 0x214 */ Vec mEndColor;
    /* 0x220 */ char unk220[0x19];  // mMinStep to mTextureAxis
    /* 0x239 */ char mSubdivisions;
    /* 0x23A */ unsigned char mFacesCamera;
    /* 0x23B */ char unk23B[0x475];  // mStartFrame and the shader
};

// The fader
class Fader {  // (elem/mud/fader.cpp)
public:
    virtual void fadeIn(float t, const float* color);
    virtual void fadeOut(float t, const float* color);
};

// Allocates a T from a graph's allocator (templates: their copies come at the end of the file,
// so the nodes call them)
// The original instantiates STLport's find over a vector of pointers here (its copy at 8011ADC4,
// unreferenced): an inline that searches one. Which element type it was is unknown.
static inline bool containsShadow(std::vector<Shadow*>& shadows, Shadow* shadow)
{
    return std::find(shadows.begin(), shadows.end(), shadow) != shadows.end();
}

// Allocates and constructs a T from the graph's allocator
template <class T>
T* allocNodePart(NodeAllocator* alloc)
{
    // NON-MATCHING: the emitters' copies, whose inline constructors are scheduled differently, and
    // the shadow's, which calls its constructor instead of inlining it.
    void* memory = alloc->fn_v01(sizeof(T));
    if (memory) {
        return new (memory) T;
    }
    return 0;
}

template <class T, class A>
T* allocNodePart(NodeAllocator* alloc, const A& arg)
{
    void* memory = alloc->fn_v01(sizeof(T));
    if (memory) {
        return new (memory) T(arg);
    }
    return 0;
}

// Destroys a T and gives it back to the allocator
template <class T>
void freeNodePart(NodeAllocator* alloc, T* part)
{
    if (part) {
        part->~T();
        alloc->fn_v03(part);
    }
}

SettingHandle g_lodCrossfade("lod/Crossfade transitions", 1, 0, 2, 0);

static inline void markNodeDirty(Node* node, unsigned long flags)
{
    node->markDirty(flags);
}

static inline Vec vecFrom(const float* values)
{
    return Vec((*(values + 0)), values[1], values[2]);
}

// The node types' parts of their NodeDefs (see PSystemNodeDef in the header)

struct TransformNodeDef {
    /* 0x00 */ char unk0[0x50];  // the NodeDef
    /* 0x50 */ unsigned char mKind;  // what its matrix is built from
    /* 0x51 */ unsigned char mRotationOrder;
    /* 0x52 */ unsigned char mFindable;  // NodeDef::unk52
    /* 0x53 */ unsigned char unk53;
    /* 0x54 */ unsigned char mScaleCompensate;  // a joint divides out its parent's scale (so it rebuilds when it changes)
};

struct LodNodeDef {
    /* 0x00 */ char unk0[0x38];  // the NodeDef
    /* 0x38 */ Vec mCenter;  // in the node's space
    /* 0x44 */ char unk44[0x10];
    /* 0x54 */ float mDistances[9];  // where each level ends (0 for the last one)
};

struct CombinerNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
};

struct LightNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ unsigned char mType;
    /* 0x29 */ unsigned char mFalloff;
    /* 0x2A */ unsigned char mLightFlag4;
    /* 0x2B */ unsigned char mLightFlag8;
    /* 0x2C */ unsigned short mLightId;
};

struct SndfxNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ int mSoundName;  // self-relative
    /* 0x2C */ unsigned short mFlags;  // 2: loops, 8: a 'wave' resource; 1 and 4 set sound flags 0x10 and 0x20
    /* 0x2E */ unsigned short mSoundFlags;  // the sound instance's flags
    /* 0x30 */ float mFadeInTime;
    /* 0x34 */ float mFadeOutTime;
    /* 0x38 */ float mDelay;
};

struct PBurstEmitterNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ RelativeArray mEmitters;  // the emitter nodes
};

struct PlayerLocationNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ float mFadeOutTime;
    /* 0x2C */ float mFadeOutColor[4];
    /* 0x3C */ float mFadeInTime;
    /* 0x40 */ float mFadeInColor[4];
};

struct LevelSwitchNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ float mFadeTime;
    /* 0x2C */ float mFadeColor[4];
};

struct GameSaveControlNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ int mLevelName;  // self-relative
};

// The transform ("transform")

// 0x8011BA24
TransformNode::TransformNode()
{
    mHasInputs = 1;
    mHasLocalMatrix = 0;
    mAbsolute = 0;
}

// 0x8011BAA4
int TransformNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    buildMatrix(&mLocalMatrix);
    updateWorldMatrix();
    return 1;
}

// 0x8011BB08
int TransformNode::postInit(NodeInitContext* ctx)
{
    if (!Node::postInit(ctx)) {
        return 0;
    }
    mHasInputs = hasOutput(4) || hasOutput(5) || hasOutput(6);
    return 1;
}

// 0x8011BB8C
int TransformNode::isFindable()
{
    if (mDef->mTransformTypes) {
        return 1;
    }
    return 0;
}

// 0x80116DBC
void TransformNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 14 of 78 instructions differ (ours has 1 fewer), starting before the call to
    // TransformNode::updateWorldMatrix.
    if ((flags & 0x3FE) && !mHasLocalMatrix) {
        buildMatrix(&mLocalMatrix);
    }
    if (flags & 0x400003FE) {
        char kind = ((const TransformNodeDef*)mDef)->mKind;
        bool update;
        if (kind < 9) {
            if (kind < 7 && (kind > 5 || kind < 3)) {
                update = true;
            } else {
                markDirty(0x40000000);
                update = true;
            }
        } else if (kind == 9) {
            update = (flags & 0x3FE) != 0;
            mAbsolute = 1;
        } else {
            update = true;
        }
        if (update) {
            updateWorldMatrix();
        }
    }
    if (flags & 1) {
        setScale(getWorldScale());
    }
}

// 0x80116EF4
void TransformNode::saveBone(BoneInfo* out)
{
    Vec euler(mAttributes[4], mAttributes[5], mAttributes[6]);
    Quat rotation = rotationFromEuler(euler, ((const TransformNodeDef*)mDef)->mRotationOrder);
    out->mRotation = rotation;
    out->mScale.mX = mAttributes[7];
    out->mScale.mY = mAttributes[8];
    out->mScale.mZ = mAttributes[9];
    out->mPosition.mX = mAttributes[1];
    out->mPosition.mY = mAttributes[2];
    out->mPosition.mZ = mAttributes[3];
    out->mRadius = 1.0f;
    out->mMatrix = mLocalMatrix;
    out->mHasMatrix = 1;
    out->mValid = 1;
}

// 0x80117044
void TransformNode::restoreBone(const BoneInfo* in)
{
    if (in->mValid) {
        const Vec& position = in->mPosition;
        setAttribute(1, position.mX);
        setAttribute(2, position.mY);
        setAttribute(3, position.mZ);
        const Vec& scale = in->mScale;
        setAttribute(7, scale.mX);
        setAttribute(8, scale.mY);
        setAttribute(9, scale.mZ);
        if (!mHasInputs && in->mHasMatrix) {
            setLocalMatrix(in->mMatrix);
            return;
        } else {
            Vec euler;
            eulerFromRotation(euler, (const Vec4&)in->mRotation, ((const TransformNodeDef*)mDef)->mRotationOrder);
            setAttribute(4, euler.mX);
            setAttribute(5, euler.mY);
            setAttribute(6, euler.mZ);
        }
    }
    if (in->mHasMatrix) {
        setLocalMatrix(in->mMatrix);
    } else {
        mHasLocalMatrix = 0;
    }
}

// 0x8011BBA8
void TransformNode::setLocalMatrix(const Mat& matrix)
{
    mHasLocalMatrix = 1;
    if (matricesEqual(mLocalMatrix, matrix) != 1) {
        mLocalMatrix = matrix;
        markDirty(0x40000000);
    }
}

// 0x8011BC98
void TransformNode::setAbsoluteMatrix(const Mat& matrix)
{
    mAbsolute = 1;
    mHasLocalMatrix = 1;
    if (matricesEqual(mLocalMatrix, matrix) != 1) {
        mLocalMatrix = matrix;
        markDirty(0x40000000);
    }
}

// 0x8011BD8C
void TransformNode::updateWorldMatrix()
{
    // NON-MATCHING: 12 of 31 instructions differ (ours has 1 more), starting before the call to
    // Transform::setMatrix.
    if (mAbsolute) {
        setMatrix(mLocalMatrix);
    } else {
        Mat joint;
        Mat result;
        computeJoint(mDef, this, &mAttributes[1], joint);
        PSMTX44Concat(mLocalMatrix.mValues, joint.mValues, result.mValues);
        setMatrix(result);
    }
}

// 0x8011BE04
Vec TransformNode::getScaleVector() const
{
    return Vec(*(const Vec*)(mAttributes + 7));
}

// 0x8011BE2C
int TransformNode::getFollowedNode()
{
    return (int)this;
}

// 0x8011BE30
int TransformNode::findFollower()
{
    FollowerNode* follower = mFirstFollower;
    if (!follower || follower->mNextFollower) {
        return 0;
    }
    return follower->findFollower();
}

// 0x8011BE84
void TransformNode::buildMatrix(void* out)
{
    buildJointMatrix(mDef, &mAttributes[1], &mAttributes[4], &mAttributes[7], out);
}

// 0x8011BEBC
void TransformNode::getWorldMatrix(Mat& out)
{
    out = getFollowedMatrix();
}

// 0x8011BF4C
void TransformNode::getParentScale(Vec& out)
{
    Transform* parent = mTransform;
    if (parent) {
        out = parent->getScaleVector();
    } else {
        out.set(0.0f, 0.0f, 0.0f);
    }
}

// 0x8011BFD0
void TransformNode::getCameraPosition(Vec& out)
{
    Camera* camera = (Camera*)g_sim->cameraStack->top();
    if (camera) {
        out = camera->getEye();
    } else {
        out.set(0.0f, 0.0f, 0.0f);
    }
}

// 0x8011C05C
void TransformNode::getCameraRotation(Quat& out)
{
    Thing* camera = (Thing*)g_sim->cameraStack->top();
    if (camera) {
        out = camera->getRotation();
    } else {
        out.set(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// 0x8011C0FC
void TransformNode::getPlayerPosition(Vec& out)
{
    Thing* player = (Thing*)g_sim->playerThing;
    if (player) {
        out = player->getCenter();
    } else {
        out.set(0.0f, 0.0f, 0.0f);
    }
}

// 0x8011C184
void TransformNode::getPlayerRotation(Quat& out)
{
    Thing* player = (Thing*)g_sim->playerThing;
    if (player) {
        out = player->getRotation();
    } else {
        out.set(0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// The joint ("joint")

// 0x8011C220
void JointNode::buildMatrix(void* out)
{
    buildJointMatrixQuat(mDef, this, &mAttributes[1], &mAttributes[4], &mAttributes[7], out);
}

// 0x8011C25C
void JointNode::updateNode(unsigned long flags)
{
    if (((const TransformNodeDef*)mDef)->mScaleCompensate && (flags & 0x40000000)) {
        flags |= 0x3FE;
    }
    TransformNode::updateNode(flags);
}

// The level of detail switch ("lod")

// 0x8011C298
LodNode::LodNode() : mCenter(Vec(0.0f, 0.0f, 0.0f)), mLevel(-1.0f), mLastDistance(0.0f)
{
    
}

// 0x8011C340
int LodNode::init(NodeInitContext* ctx)
{
    if (!TransformNode::init(ctx)) {
        return 0;
    }
    mLevel = 1.0f;
    mCenter.set(0.0f, 0.0f, 0.0f);
    mLastDistance = 0.0f;
    for (int i = 0; i < 9; i++) {
        storeAttribute(11 + i, 0.0f);
    }
    mAttributes[20] = 1.0f;
    return 1;
}

static inline Vec transformedPoint(const Mat& matrix, const Vec& point)  // transformed
{
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

// 0x8011715C
void LodNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); ours turns a branch into fsel; an if/else is laid out the other way round; 47 of
    // 267 instructions differ (ours has 7 fewer), starting before the call to transformPoint.
    markDirty(0x80000000);
    float step;
    if (g_lodCrossfade.getValue()) {
        step = 0.1f;
    } else {
        step = 1.0f;
    }
    if ((flags & 0x7FFFFFFF) && (TransformNode::updateNode(flags), (flags & 0x400003FE))) {
        Vec& center = mCenter;
        center = transformedPoint(Transform::mMatrix, ((const LodNodeDef*)mDef)->mCenter);
    }
    if (!g_sim) {
        return;
    }
    Camera* cam = (Camera*)g_sim->cameraStack->top();
    if (!cam) {
        return;
    }
    const float* dists = ((const LodNodeDef*)mDef)->mDistances;
    Vec toEye = cam->getEye() - mCenter;
    float dist = fastSqrt(toEye.lengthSquared());
    mAttributes[10] = dist;
    float level = 9.0f;
    for (int i = 0; i < 9; i++) {
        if (dist <= dists[i] || dists[i] == 0.0f) {
            level = (float)i;
            break;
        }
    }
    float last = mLastDistance;
    float cur = mLevel;
    mLastDistance = dist;
    bool jump = fabsf(dist - last) > 10.0f;
    float to = level;
    if (cur < level) {
        if (!(cur < level - 1.0f || jump || (to = cur + step) >= level)) {
            to = level;
        }
    } else {
        if (cur <= level) {
            return;
        }
        if (!(cur > (level + 1.0f) || jump || (to = cur - step) <= level)) {
            to = level;
        }
    }
    storeAttribute(11 + (int)floor(mLevel), 0.0f);
    storeAttribute(11 + (int)ceil(mLevel), 0.0f);
    mLevel = to;
    int lower = (int)floor(to);
    float lowerWeight = 1.0f - (to - (float)lower);
    if (!(lowerWeight < 0.0f)) {
        if (lowerWeight > 1.0f) {
        lowerWeight = 1.0f;
    }
    } else {
        lowerWeight = 0.0f;
    }
    storeAttribute(11 + lower, lowerWeight);
    int upper = (int)ceil(to);
    float upperWeight = 1.0f - ((float)upper - to);
    if (!(upperWeight < 0.0f)) {
        if (upperWeight > 1.0f) {
        upperWeight = 1.0f;
    }
    } else {
        upperWeight = 0.0f;
    }
    storeAttribute(11 + upper, upperWeight);
}

// The combiner ("combiner")

// 0x8011C410
void CombinerNode::updateNode(unsigned long flags)
{
    float* attrs = mAttributes;
    const CombinerNodeDef* def = (const CombinerNodeDef*)mDef;
    combineLogic(def->unk20, attrs, def->unk1C, attrs + 16, attrs + 17, flags >> 16 & 1);
}

// The maths node ("mathNode")

// 0x80117588
void MathNode::updateNode(unsigned long flags)
{
    int operation = (int)mAttributes[0];
    Vec in[2];
    in[0] = *(const Vec*)&mAttributes[1];
    in[1] = *(const Vec*)&mAttributes[4];
    Vec out;
    evaluateExpression(&operation, in, 2, &out, 1);
    storeAttribute(7, out.mX);
    storeAttribute(8, out.mY);
    storeAttribute(9, out.mZ);
}

// The toggle ("toggle")

// 0x80117658
void ToggleNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: ours turns a branch into fsel; an if/else is laid out the other way round; 7 of
    // 114 instructions differ (ours has 3 more).
    float* attrs = mAttributes;
    if (attrs[0] != 0.0f) {
        return;
    }
    float timeStep = mGraph->getManager()->mScaledFrameTime;
    float target = attrs[8];
    float cur = attrs[7];
    if (attrs[4] == 0.0f) {
        if (attrs[1] != 0.0f) {
            target = 1.0f;
        } else if (attrs[2] != 0.0f) {
            target = 0.0f;
        } else if ((flags & 8) && attrs[3] != 0.0f) {
            target = 1.0f - target;
        }
        mAttributes[8] = target;
    } else if (cur == target) {
        if ((flags & 8) && attrs[3] != 0.0f) {
            target = 1.0f - target;
        } else if (mAttributes[1] != 0.0f) {
            target = 1.0f;
        } else if (mAttributes[2] != 0.0f) {
            target = 0.0f;
        }
        mAttributes[8] = target;
    }
    if (cur != target) {
        if (target > 0.5f) {
            if (mAttributes[5] > 0.0f) {
                cur += timeStep / mAttributes[5];
                if (cur > target) {
                    cur = target;
                }
            } else {
                cur = target;
            }
        } else if (mAttributes[6] > 0.0f) {
            cur -= timeStep / mAttributes[6];
            if (cur < target) {
                cur = target;
            }
        } else {
            cur = target;
        }
        markDirty(0x80000000);
        mAttributes[7] = cur;
    }
    if (cur == target) {
        mAttributes[9] = target;
        mAttributes[10] = 1.0f;
    } else {
        mAttributes[10] = 0.0f;
    }
}

// The latch ("latch")

// 0x8011C44C
LatchNode::~LatchNode()
{
    if (mVariable) {
        onReleased();
    }
}

// 0x8011C4AC
int LatchNode::init(NodeInitContext* ctx)
{
    const int* nameOffset = &mDef->mFollowedNode;
    if (strlen((const char*)nameOffset + *nameOffset)) {
        mVariable = findSharedVar((const char*)nameOffset + *nameOffset);
        addListener(mVariable, this);
        mAttributes[2] = mVariable->mValue;
    }
    return 1;
}

// 0x8011C520
void LatchNode::updateNode(unsigned long flags)
{
    float* attrs = mAttributes;
    if (attrs[1] != 0.0f) {
        attrs[2] = attrs[0];
        SharedVar* variable = mVariable;
        if (variable) {
            variable->mValue = attrs[0];
            if (!variable->mListeners.empty()) {
                variable->notify();
            }
        }
    }
}

// 0x8011C580
void LatchNode::onChanged()
{
    setAttribute(2, mVariable->mValue);
}

// 0x8011C5AC
void LatchNode::onReleased()
{
    removeListener(mVariable, this);
    mVariable = 0;
}

// The light ("light")

// 0x8011C5E8
LightNode::LightNode() : mLight(0)
{
}

// 0x8011C62C
LightNode::~LightNode()
{
    if (mLight) {
        deleteLight(mLight);
    }
}

// 0x80117814
int LightNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: an if/else is laid out the other way round; 38 of 88 instructions differ (ours
    // has 8 fewer), starting before the call to newLight.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const LightNodeDef* def = (const LightNodeDef*)mDef;
    mLight = newLight(def->mLightId, ctx->mParent != 0);
    if (!mLight) {
        return 1;
    }
    int type = def->mType;
    if (type != 1) {
        if (type >= 2) {
        if (type != 2) {
            return 1;
        }
        type = 1;
    } else {
        if (type != 0) {
            return 1;
        }
    }
    } else {
        type = 2;
    }
    mLight->mType = type;
    int falloff = 0;
    switch (def->mFalloff) {
    case 2:
        falloff = 3;
        break;
    case 1:
        falloff = 1;
        break;
    case 3:
        falloff = 2;
        break;
    }
    setLightAttenuationKind(mLight, falloff);
    unsigned long* flags = &mLight->mFlags;
    if (!def->mLightFlag4) {
        *flags &= ~4;
    } else {
        *flags |= 4;
    }
    flags = &mLight->mFlags;
    if (def->mLightFlag8) {
        *flags |= 8;
    } else {
        *flags &= ~8;
    }
    return 1;
}

// 0x80117974
void LightNode::updateNode(unsigned long flags)
{
    if (!mLight) {
        return;
    }
    if (flags & 0x40000000) {
        const Mat& matrix = getFollowedMatrix();
        Quat rotation;
        rotation.setFromScaledMatrix(matrix);
        setLightRotation(mLight, rotation);
        setLightPosition(mLight, TEMP_CAST(const Vec&, Vec4(*(const Vec4*)matrix.mValues[3])));
    }
    if (flags & 0x80) {
        setLightRadius(mAttributes[7], mLight);
    }
    setLightColor(mLight, Vec4(mAttributes[4], mAttributes[5], mAttributes[6], 1.0f));
}

// The sound effect ("sndfx")

class SndfxNode : public LocatorNode {
public:
    SndfxNode();
    virtual ~SndfxNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ void* mSoundData;
    /* 0x28 */ unsigned long mFlags;
    /* 0x2C */ int mLooping;
    /* 0x30 */ float mFadeInTime;
    /* 0x34 */ float mFadeOutTime;
    /* 0x38 */ float mDelay;
    /* 0x3C */ Sound* mSound;
};

// 0x8011C680
SndfxNode::SndfxNode() : mSound(0)
{
}

// 0x8011C6C4
SndfxNode::~SndfxNode()
{
    if (mSound) {
        mSound->stop();
        mSound->releaseWhenDone();
    }
}

// 0x80117A54
int SndfxNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const SndfxNodeDef* def = (const SndfxNodeDef*)mDef;
    unsigned short defFlags = def->mFlags;
    if (defFlags & 8) {
        mSoundData = findSound(relative(&def->mSoundName), 0);
    } else {
        mSoundData = (void*)relativeOrNull(&def->mSoundName);
    }
    unsigned short loop = def->mFlags >> 1;
    mLooping = loop & 1;
    mFlags = def->mSoundFlags;
    if ((loop & 1) == 0 && (def->mFlags & 1)) {
        mFlags |= 0x10;
    }
    if (def->mFlags & 4) {
        mFlags |= 0x20;
    }
    mFadeInTime = def->mFadeInTime;
    mFadeOutTime = def->mFadeOutTime;
    mDelay = def->mDelay;
    return 1;
}

// 0x80117B40
void SndfxNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 140 of 327 instructions differ (ours has 20 fewer),
    // starting before the call to createSound.
    if (!mSoundData) {
        return;
    }
    float* attrs = mAttributes;
    if (attrs[4] != 0.0f) {
        if (!mSound) {
        mSound = createSound((const SoundData*)mSoundData, mFlags, 0);
        if (mSound) {
            mSound->setVolume(attrs[5]);
            mSound->setEnvelope(attrs[10], attrs[11], attrs[12], attrs[13]);
            mSound->setPitch(attrs[7] / 30.0f);
            if (mFlags & 0x20) {
                float falloff = attrs[9];
                if (falloff < 0.0f) {
                    falloff = 0.0f;
                }
                mSound->setFalloffStart(falloff);
                if (falloff < attrs[8]) {
                    falloff = attrs[8];
                }
                mSound->setFalloffEnd(falloff);
                mSound->setFadeInTime(mFadeInTime);
                mSound->setFadeOutTime(mFadeOutTime);
                mSound->setPosition(pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(attrs + 1))));
            } else {
                mSound->setPan(attrs[6]);
            }
            mSound->playAfter(mDelay);
        }
    } else if (!mLooping) {
        if (flags & 0x20) {
            mSound->setVolume(attrs[5]);
        }
        if (flags & 0x80) {
            mSound->setPitch(attrs[7] / 30.0f);
        }
        if (flags & 0x3C00) {
            mSound->setEnvelope(attrs[10], attrs[11], attrs[12], attrs[13]);
        }
        if (mFlags & 0x20) {
            if (flags & 0x300) {
                float falloff = attrs[9];
                if (falloff < 0.0f) {
                    falloff = 0.0f;
                }
                mSound->setFalloffStart(falloff);
                if (falloff < attrs[8]) {
                    falloff = attrs[8];
                }
                mSound->setFalloffEnd(falloff);
            }
            if (flags & 0x4000000E) {
                mSound->setPosition(pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(attrs + 1))));
            }
        } else {
            if (flags & 0x40) {
                mSound->setPan(attrs[6]);
            }
        }
    }
    } else {
        if (mSound) {
            if (!mLooping) {
                mSound->stop();
            }
            mSound->releaseWhenDone();
            mSound = 0;
        }
    }
    if (mSound && mSound->isPlaying()) {
        mAttributes[14] = 1.0f;
        markDirty(0x80000000);
        return;
    }
    mAttributes[14] = 0.0f;
}

// The audio bus manipulator ("audioBusManipulator")


// 0x8011C748
int AudioBusManipulatorNode::init(NodeInitContext* ctx)
{
    mBuses[0].setBus(getMasterBus());
    mBuses[1].setBus(getSoundBus(0));
    mBuses[2].setBus(getSoundBus(1));
    mBuses[3].setBus(getSoundBus(2));
    mBuses[4].setBus(getSoundBus(3));
    int attr = 0;
    for (int i = 0; i < ARRAY_SIZE(mBuses); i++) {
        mBuses[i].setVolume(getAttribute(attr++));
        mBuses[i].setPitch(getAttribute(attr++) / 100.0f);
    }
    return 1;
}

// 0x8011C848
void AudioBusManipulatorNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 38 of 47 instructions differ
    // (ours has 3 more), starting before the call to VolumeControl::setVolume.
    for (int i = 0; i < 5; i++) {
        if (flags & (1 << (i * 2))) {
            mBuses[i].setVolume(mAttributes[i * 2]);
        }
        if (flags & (1 << (i * 2 + 1))) {
            mBuses[i].setPitch(mAttributes[i * 2 + 1] / 100.0f);
        }
    }
}

// The camera ("camera")

// 0x8011C8F8
CameraNode::CameraNode() : mCamera(0)
{
}

// 0x8011C93C
CameraNode::~CameraNode()
{
    freeNodePart(mGraph->mAllocator, mCamera);
}

// 0x8011C990
void CameraNode::setCells(const void* arg)
{
    const CellList& cells = *(const CellList*)arg;
    CellId id;
    if (cells.mData == cells.mEnd) {
        id = g_noCell;
    } else {
        id = cells.mData[0];
    }
    mCamera->moveToCell(id);
}

// 0x8011805C
int CameraNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: 51 of 120 instructions differ (ours has 5 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    int active = mGraph->asEffectGraph() != 0;
    mCamera = allocNodePart<NodeCamera>(ctx->mAllocator, active);
    if (!mCamera) {
        return 0;
    }
    CellId id;
    {
        CellList cells = getNodeCells(this);
        if (cells.mEnd == cells.mData) {
            id = g_noCell;
        } else {
            id = cells.mData[0];
        }
    }
    const Mat& matrix = getFollowedMatrix();
    Vec pos;
    transformPoint(matrix, Vec(*(const Vec*)(mAttributes + 1)), pos);
    Quat rot(matrix);
    mCamera->place(pos, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * rot, getCellZone(g_sim, &id));
    return 1;
}

// 0x8011823C
void CameraNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 40 of 92 instructions differ (ours has 5 fewer), starting before the call to
    // Camera::setActive.
    mCamera->fn_800F5AC0(mAttributes[5] != 0.0f);
    mCamera->setLooksAtPlayer(mAttributes[6] != 0.0f);
    mCamera->setFov(mAttributes[7] * 0.017453292f);
    if (flags & 0x10) {
        mCamera->setActive(mAttributes[4] != 0.0f);
    }
    if (flags & 0x4000000E) {
        const Mat& matrix = getFollowedMatrix();
        Vec pos;
        transformPoint(matrix, Vec(*(const Vec*)(mAttributes + 1)), pos);
        Quat rot(matrix);
        mCamera->moveTo(pos, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * rot);
    }
}

// The timer ("timer")

// 0x801183AC
void TimerNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 54 of 107 instructions differ,
    // starting before the call to fmodf.
    float* attrs = mAttributes;
    float start = attrs[0];
    if (attrs[5] != 0.0f) {
        attrs[6] = attrs[0];
        return;
    }
    if (attrs[3] == 0.0f) {
        return;
    }
    float speed = attrs[2];
    float end = attrs[1];
    float time = speed * mGraph->getManager()->mScaledFrameTime + attrs[6];
    float value = start;
    if (start < end) {
        if (attrs[4] != 0.0f) {
            float wrapped;
            if (fabsf(start - end) < 0.001f) {
                wrapped = (start + end) * 0.5f;
            } else {
                float phase = fmodf(time - start, end - start);
                if (phase < 0.0f) {
                    phase += end - start;
                }
                wrapped = phase + start;
            }
            markDirty(0x80000000);
            value = wrapped;
        } else {
            if (!(speed <= 0.0f)) {
                value = end;
                if (time >= end) {
                    goto done;
                }
            } else {
                value = time;
                if (speed >= 0.0f || time <= start) {
                    goto done;
                }
            }
            markDirty(0x80000000);
            value = time;
        }
    }
done:
    mAttributes[6] = value;
}

// The damper ("damper")

// 0x80118558
void DamperNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 16 of 53 instructions differ (ours has 2 fewer).
    float* attrs = mAttributes;
    if (attrs[0] == 0.0f) {
        return;
    }
    float target = attrs[1];
    float value = attrs[4];
    float timeStep = mGraph->getManager()->mScaledFrameTime;
    if (target > value) {
        value = attrs[2] * timeStep + value;
        if (value > target) {
            value = target;
        }
    } else if (target < value) {
        value = value - attrs[2] * timeStep;
        if (value < target) {
            value = target;
        }
    }
    mAttributes[4] = value;
    mAttributes[5] = value - target;
    if (value - target != 0.0f) {
        markDirty(0x80000000);
    }
}

// The particle system ("pSystem")

class PSystemNode : public LocatorNode {
public:
    PSystemNode();
    virtual ~PSystemNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void setCells(const void* arg);

    ParticleSystem* getParticleSystem();

    /* 0x24 */ ParticleThing* mSystem;
};

// 0x8011C9D8
PSystemNode::PSystemNode() : mSystem(0)
{
}

// 0x8011CA1C
PSystemNode::~PSystemNode()
{
    freeNodePart(mGraph->mAllocator, mSystem);
}

// 0x8011CA70
ParticleSystem* PSystemNode::getParticleSystem()
{
    return !mSystem ? 0 : mSystem->mSystem;
}

// 0x8011862C
int PSystemNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: the original calls __14Class_801320B0P21Struct_801320B0_Clock where ours
    // inlines it; ours calls __14Class_801320B0Pv where the original inlines it; 36 of 81
    // instructions differ (ours has 7 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const PSystemNodeDef* def = (const PSystemNodeDef*)mDef;
    ParticleSystem* psys = new ParticleSystem(mGraph->mManager);
    if (!psys) {
        return 0;
    }
    mSystem = allocNodePart<ParticleThing>(ctx->mAllocator, psys);
    if (!(mSystem)) {
        if (psys) {
            delete psys;
        }
        return 0;
    }
    mSystem->setMatrix(getFollowedMatrix());
    CellList cells = getNodeCells(this);
    mSystem->moveToCells(cells);
    mSystem->mDrawDistance = def->unk30;
    return 1;
}

// A self-relative list of cell ids: the number, then where they are
struct RelativeCellArray {
    const CellId* begin() const { return (const CellId*)((const char*)&mOffset + mOffset); }
    const CellId& operator[](int i) const { return begin()[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// 0x80118770
int PSystemNode::postInit(NodeInitContext* ctx)
{
    if (!Node::postInit(ctx)) {
        return 0;
    }
    const PSystemNodeDef* def = (const PSystemNodeDef*)mDef;
    ParticleSystem* psys = mSystem->mSystem;
    if (!psys->setup(def->unk28, def->mComponents.mCount + 1)) {
        return 0;
    }
    for (int i = 0; i < def->mComponents.mCount; i++) {
        ParticleComponentNode* node = (ParticleComponentNode*)mGraph->getNode(def->mComponents[i]);
        psys->addComponent(node->getParticlePart());
    }
    static NullComponent endComponent;
    psys->addComponent(&endComponent);
    psys->sortComponents();
    if (def->mRenderer != -1) {
        ParticleComponentNode* node = (ParticleComponentNode*)mGraph->getNode(def->mRenderer);
        psys->setRenderer(node->getParticlePart());
    }
    return 1;
}

// 0x8011CA9C
void PSystemNode::setCells(const void* arg)
{
    mSystem->moveToCells(*(const CellList*)arg);
}

// The determinant of the rotation part
static inline float rotationDeterminant(const Mat& matrix)
{
    return matrix.mValues[2][0] * (matrix.mValues[0][1] * matrix.mValues[1][2] - matrix.mValues[0][2] * matrix.mValues[1][1]) +
           matrix.mValues[0][0] * (matrix.mValues[1][1] * matrix.mValues[2][2] - matrix.mValues[2][1] * matrix.mValues[1][2]) +
           matrix.mValues[1][0] * (matrix.mValues[2][1] * matrix.mValues[0][2] - matrix.mValues[0][1] * matrix.mValues[2][2]);
}

// 0x801188D0
void PSystemNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 39 of 124 instructions differ, starting before the call to transformPoint4.
    mSystem->mSystem->mEnabled = mAttributes[4] > 0.0f;
    if (flags & 0x4000000E) {
        Mat matrix = getFollowedMatrix();
        transformPoint4(matrix, Vec(*(const Vec*)(mAttributes + 1)), *(Vec4*)matrix.mValues[3]);
        mSystem->setMatrix(matrix);
        if (rotationDeterminant(matrix) == 0.0f) {
            PSMTX44Identity(matrix.mValues);
            mSystem->setMatrix(matrix);
        }
    }
    if (flags & 0x60) {
        if (mAttributes[5] > 0.0f) {
            mSystem->setEmitInterval(1.0f / mAttributes[5]);
        }
        if (mAttributes[6] > 0.0f) {
            mSystem->setSimulateInterval(1.0f / mAttributes[6]);
        }
    }
    mSystem->unk13C = mAttributes[7];
}

// The component nodes. Each evaluate starts like the null node's.

class PNullNode : public ParticleComponentNode {  // "pNull"
public:
    PNullNode();
    virtual ~PNullNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual ParticleComponent* getParticlePart();

    /* 0x24 */ NullComponent* mComponent;
};

static inline float larger(float first, float second)
{
    if (first >= second) {
        return first;
    }
    return second;
}

static inline ParticleComponent* updateComponent(ParticleComponentNode* node, unsigned long flags)
{
    ParticleComponent* component = node->getParticlePart();
    component->mEnabled = node->mAttributes[4] > 0.0f;
    if (0x40000000 & flags) {
        component->setMatrix(node->getFollowedMatrix());
    }
    if (flags & 0xE) {
        component->setPosition(Vec(*(const Vec*)&node->mAttributes[1]));
    }
    return component;
}

// 0x8011CAC0
void PNullNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
}

#define ELEM_PNODE(cls, comp)                                                   \
    class cls : public ParticleComponentNode {                                  \
    public:                                                                     \
        cls();                                                                  \
        virtual ~cls();                                                         \
        virtual int init(NodeInitContext* ctx);                                 \
        virtual void updateNode(unsigned long flags);                           \
        virtual ParticleComponent* getParticlePart();                              \
                                                                                \
        /* 0x24 */ comp* mComponent;                                            \
    };                                                                          \
    cls::cls() : mComponent(0) {}                                               \
    cls::~cls() { freeNodePart(mGraph->mAllocator, mComponent); }               \
    int cls::init(NodeInitContext* ctx)                                         \
    {                                                                           \
        if (!FollowerNode::init(ctx)) {                                         \
            return false;                                                       \
        }                                                                       \
        mComponent = allocNodePart<comp>(ctx->mAllocator);                      \
        return mComponent != 0;                                                 \
    }

// The accelerator ("pAccelerator")
// 0x8011CB74 constructor, 0x8011CBB8 destructor, 0x8011CC0C init
ELEM_PNODE(PAcceleratorNode, Accelerator)

// 0x80118AC0
void PAcceleratorNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mInnerStrength = mAttributes[5];
    mComponent->mOuterStrength = mAttributes[6];
    mComponent->mRadius = mAttributes[7];
}

// 0x8011CC68
ParticleComponent* PAcceleratorNode::getParticlePart()
{
    return mComponent;
}

// The attractor ("pGravity")
// 0x8011CC70 constructor, 0x8011CCB4 destructor, 0x8011CD08 init
ELEM_PNODE(PGravityNode, Gravity)

// 0x80118BA4
void PGravityNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mStrength = mAttributes[5];
    mComponent->mRadius = mAttributes[6];
}

// 0x8011CD64
ParticleComponent* PGravityNode::getParticlePart()
{
    return mComponent;
}

// The vortex ("pVortex")
// 0x8011CD6C constructor, 0x8011CDB0 destructor, 0x8011CE04 init
ELEM_PNODE(PVortexNode, Vortex)

// 0x8011CE60
void PVortexNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mRadius = mAttributes[5];
}

// 0x8011CF24
ParticleComponent* PVortexNode::getParticlePart()
{
    return mComponent;
}

// The plane deflector ("pPlaneDeflector")
// 0x8011CF2C constructor, 0x8011CF70 destructor, 0x8011CFC4 init
ELEM_PNODE(PPlaneDeflectorNode, PlaneDeflector)

// 0x80118C78
void PPlaneDeflectorNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mBounce = mAttributes[5];
    mComponent->mFriction = mAttributes[6];
}

// 0x8011D020
ParticleComponent* PPlaneDeflectorNode::getParticlePart()
{
    return mComponent;
}

// The sphere deflector ("pSphereDeflector")
// 0x8011D028 constructor, 0x8011D06C destructor, 0x8011D0C0 init
ELEM_PNODE(PSphereDeflectorNode, SphereDeflector)

// 0x80118D4C
void PSphereDeflectorNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mRadius = mAttributes[7];
    mComponent->mBounce = mAttributes[5];
    mComponent->mFriction = mAttributes[6];
}

// 0x8011D11C
ParticleComponent* PSphereDeflectorNode::getParticlePart()
{
    return mComponent;
}

// The point emitter ("pEmitter")
// 0x8011D124 constructor, 0x8011D168 destructor, 0x8011D1BC init
ELEM_PNODE(PEmitterNode, PointEmitter)

// 0x80118E30
void PEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x2134` where ours has `bns updateNode__14Class_8011D124Ul+0xc4`.
    updateComponent(this, flags);
    float& rate = mComponent->mRate.mPerSecond;
    rate = larger(mAttributes[5], 0.0f);
    mComponent->mOffset = *(const Vec*)&mAttributes[6];
    mComponent->mVelocity = *(const Vec*)&mAttributes[9];
    mComponent->mVelocityVariation = *(const Vec*)&mAttributes[12];
    mComponent->mSizeRange = *(const RandomRange*)&mAttributes[15];
    mComponent->mInheritedVelocity = mAttributes[17];
}

// 0x8011D218
ParticleComponent* PEmitterNode::getParticlePart()
{
    return mComponent;
}

// The body emitter ("pBodyEmitter")
class PBodyEmitterNode : public ParticleComponentNode {
public:
    PBodyEmitterNode();
    virtual ~PBodyEmitterNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual ParticleComponent* getParticlePart();

    /* 0x24 */ BodyEmitter* mComponent;
};

// 0x8011D220
PBodyEmitterNode::PBodyEmitterNode() : mComponent(0)
{
}

// 0x8011D264
PBodyEmitterNode::~PBodyEmitterNode()
{
    freeNodePart(mGraph->mAllocator, mComponent);
}

// 0x8011D2B8
int PBodyEmitterNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return false;
    }
    mComponent = allocNodePart<BodyEmitter>(ctx->mAllocator, (EmitterSkeleton*)ctx->mParent);
    return mComponent != 0;
}

// 0x80118FAC
void PBodyEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x22b0` where ours has `bns updateNode__14Class_8011D220Ul+0xc4`.
    updateComponent(this, flags);
    float& rate = mComponent->mRate.mPerSecond;
    rate = larger(mAttributes[5], 0.0f);
    mComponent->mOffset = *(const Vec*)&mAttributes[6];
    mComponent->mVelocity = *(const Vec*)&mAttributes[9];
    mComponent->mVelocityVariation = *(const Vec*)&mAttributes[12];
    mComponent->mSizeRange = *(const RandomRange*)&mAttributes[15];
    mComponent->mInheritedVelocity = mAttributes[17];
}

// 0x8011D318
ParticleComponent* PBodyEmitterNode::getParticlePart()
{
    return mComponent;
}

// The burst emitter ("pBurstEmitter")
class PBurstEmitterNode : public ParticleComponentNode {
public:
    PBurstEmitterNode();
    virtual ~PBurstEmitterNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual ParticleComponent* getParticlePart();

    /* 0x24 */ BurstEmitter* mComponent;
};

// 0x8011D320
PBurstEmitterNode::PBurstEmitterNode() : mComponent(0)
{
}

// 0x8011D364
PBurstEmitterNode::~PBurstEmitterNode()
{
    freeNodePart(mGraph->mAllocator, mComponent);
}

// 0x8011D3B8
int PBurstEmitterNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return false;
    }
    mComponent = allocNodePart<BurstEmitter>(ctx->mAllocator);
    return mComponent != 0;
}

// 0x8011D414
int PBurstEmitterNode::postInit(NodeInitContext* ctx)
{
    if (!Node::postInit(ctx)) {
        return 0;
    }
    const PBurstEmitterNodeDef* def = (const PBurstEmitterNodeDef*)mDef;
    if (!mComponent->reserveTargets(def->mEmitters.mCount)) {
        return 0;
    }
    for (int i = 0; i < def->mEmitters.mCount; i++) {
        ParticleComponentNode* emitter = (ParticleComponentNode*)mGraph->getNode(def->mEmitters[i]);
        ParticleComponent* part = emitter->getParticlePart();
        mComponent->addTarget(part);
    }
    return 1;
}

// 0x80119128
void PBurstEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x242c` where ours has `bns updateNode__14Class_8011D320Ul+0xc4`.
    updateComponent(this, flags);
    float& rate = mComponent->mRate.mPerSecond;
    rate = larger(mAttributes[5], 0.0f);
    mComponent->mSpacing = mAttributes[6];
    mComponent->mMaxParticles = (int)mAttributes[7];
    mComponent->mVelocity = *(const Vec*)&mAttributes[8];
    mComponent->mVelocityVariation = *(const Vec*)&mAttributes[11];
    mComponent->mSegments = *(const RandomRange*)&mAttributes[14];
    mComponent->mStray = *(const RandomRange*)&mAttributes[16];
    mComponent->mStrayAlong = *(const RandomRange*)&mAttributes[18];
    mComponent->mSmoothing = *(const RandomRange*)&mAttributes[20];
    mComponent->mBranchPoint = *(const RandomRange*)&mAttributes[22];
    mComponent->mBranches = *(const RandomRange*)&mAttributes[24];
}

// 0x8011D4D4
ParticleComponent* PBurstEmitterNode::getParticlePart()
{
    return mComponent;
}

// The sink ("pSink")
class PSinkNode : public ParticleComponentNode {
public:
    PSinkNode();
    virtual ~PSinkNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual ParticleComponent* getParticlePart();

    /* 0x24 */ Sink* mComponent;
    /* 0x28 */ unsigned long mDirtyOutputs;  // outputs to update
};

// 0x8011D4DC
PSinkNode::PSinkNode() : mComponent(0), mDirtyOutputs(0)
{
}

// 0x8011D524
PSinkNode::~PSinkNode()
{
    freeNodePart(mGraph->mAllocator, mComponent);
}

// 0x8011D578
int PSinkNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return false;
    }
    mComponent = allocNodePart<Sink>(ctx->mAllocator);
    return mComponent != 0;
}

// 0x8011D5D4
int PSinkNode::postInit(NodeInitContext* ctx)
{
    if (!Node::postInit(ctx)) {
        return 0;
    }
    if (hasOutput(7) || hasOutput(8)) {
        mDirtyOutputs = 0x80000000;
    }
    return 1;
}

// 0x80119310
void PSinkNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mMaxAge = mAttributes[5];
    mComponent->mRadius = mAttributes[6];
    setAttribute(7, (float)mComponent->mKilledLast);
    setAttribute(8, (float)mComponent->mKilledTotal);
    if (mDirtyOutputs) {
        markDirty(mDirtyOutputs);
    }
}

// 0x8011D640
ParticleComponent* PSinkNode::getParticlePart()
{
    return mComponent;
}

// The box sink ("pBoxSink")
class PBoxSinkNode : public ParticleComponentNode {
public:
    PBoxSinkNode();
    virtual ~PBoxSinkNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual ParticleComponent* getParticlePart();

    /* 0x24 */ BoxSink* mComponent;
    /* 0x28 */ unsigned long mDirtyOutputs;
};

// 0x8011D648
PBoxSinkNode::PBoxSinkNode() : mComponent(0), mDirtyOutputs(0)
{
}

// 0x8011D690
PBoxSinkNode::~PBoxSinkNode()
{
    freeNodePart(mGraph->mAllocator, mComponent);
}

// 0x8011D6E4
int PBoxSinkNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return false;
    }
    mComponent = allocNodePart<BoxSink>(ctx->mAllocator);
    return mComponent != 0;
}

// 0x8011D740
int PBoxSinkNode::postInit(NodeInitContext* ctx)
{
    if (!Node::postInit(ctx)) {
        return 0;
    }
    if (hasOutput(8) || hasOutput(9)) {
        mDirtyOutputs = 0x80000000;
    }
    return 1;
}

// 0x80119494
void PBoxSinkNode::updateNode(unsigned long flags)
{
    updateComponent(this, flags);
    mComponent->mSize = *(const Vec*)&mAttributes[5];
    setAttribute(8, (float)mComponent->mKilledLast);
    setAttribute(9, (float)mComponent->mKilledTotal);
    if (mDirtyOutputs) {
        markDirty(mDirtyOutputs);
    }
}

// 0x8011D7AC
ParticleComponent* PBoxSinkNode::getParticlePart()
{
    return mComponent;
}

// The renderers ("pRenderer", "pRendererB")
class PRendererNode : public Node {
public:
    PRendererNode();
    virtual ~PRendererNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual StandardParticleRenderer* getParticlePart();

    /* 0x1C */ StandardParticleRenderer* mRenderer;
};

class PRendererBNode : public Node {
public:
    PRendererBNode();
    virtual ~PRendererBNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual StandardParticleRenderer* getParticlePart();

    /* 0x1C */ StandardParticleRenderer* mRenderer;
};

// 0x80119620
void PRendererNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 58 of 95 instructions differ
    // (ours has 4 fewer), starting before the call to StandardParticleRenderer::setColors.
    StandardParticleRenderer* renderer = mRenderer;
    renderer->mEnabled = mAttributes[0] > 0.0f;
    Vec4 startColor(mAttributes[6], mAttributes[7], mAttributes[8], mAttributes[12]);
    Vec4 endColor(mAttributes[9], mAttributes[10], mAttributes[11], mAttributes[13]);
    renderer->setColors(startColor, endColor);
    renderer->setSizes(mAttributes[14], mAttributes[15]);
    renderer->setColorAges(mAttributes[4], mAttributes[5]);
    renderer->setAlphaAges(mAttributes[4], mAttributes[5]);
    renderer->setSizeAges(mAttributes[4], mAttributes[5]);
    if (flags & 0x1000E) {
        unsigned long axes = mAttributes[1] != 0.0f;
        if (mAttributes[2] != 0.0f) {
            axes |= 2;
        }
        if (mAttributes[3] != 0.0f) {
            axes |= 4;
        }
        mRenderer->mFlags = axes;
        mRenderer->setDrawMode((int)mAttributes[16]);
    }
}

// 0x8011979C
void PRendererBNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 41 of 98 instructions differ,
    // starting before the call to StandardParticleRenderer::setColors.
    StandardParticleRenderer* renderer = mRenderer;
    renderer->mEnabled = mAttributes[0] > 0.0f;
    Vec4 startColor(mAttributes[5], mAttributes[6], mAttributes[7], mAttributes[13]);
    Vec4 endColor(mAttributes[8], mAttributes[9], mAttributes[10], mAttributes[14]);
    renderer->setColors(startColor, endColor);
    renderer->setSizes(mAttributes[17], mAttributes[18]);
    renderer->setColorAges(mAttributes[11], mAttributes[12]);
    renderer->setAlphaAges(mAttributes[15], mAttributes[16]);
    renderer->setSizeAges(mAttributes[19], mAttributes[20]);
    if (flags & 0x20001E) {
        unsigned long axes = mAttributes[1] != 0.0f;
        if (mAttributes[2] != 0.0f) {
            axes |= 2;
        }
        if (mAttributes[3] != 0.0f) {
            axes |= 4;
        }
        mRenderer->mFlags = axes;
        mRenderer->setBlendMode((int)mAttributes[4]);
        mRenderer->setDrawMode((int)mAttributes[21]);
    }
}

// The renderers' small functions

// 0x8011D7B4
PRendererNode::PRendererNode() : mRenderer(0)
{
}

// 0x8011D7F8
PRendererNode::~PRendererNode()
{
    freeNodePart(mGraph->mAllocator, mRenderer);
}

// 0x8011D84C
int PRendererNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    const NodeDef* def = mDef;
    mRenderer = allocNodePart<StandardParticleRenderer>(ctx->mAllocator);
    if (!mRenderer) {
        return 0;
    }
    mRenderer->setTexture(relativeOrNull(&def->mFollowedNode), relativeOrNull(&def->mFollowedNode + 1));
    updateNode(0xFFFFFFFF);
    return 1;
}

// 0x8011D904
StandardParticleRenderer* PRendererNode::getParticlePart()
{
    return mRenderer;
}

// 0x8011D90C
PRendererBNode::PRendererBNode() : mRenderer(0)
{
}

// 0x8011D950
PRendererBNode::~PRendererBNode()
{
    freeNodePart(mGraph->mAllocator, mRenderer);
}

// 0x8011D9A4
int PRendererBNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    const NodeDef* def = mDef;
    mRenderer = allocNodePart<StandardParticleRenderer>(ctx->mAllocator);
    if (!mRenderer) {
        return 0;
    }
    mRenderer->setTexture(relativeOrNull(&def->mFollowedNode), relativeOrNull(&def->mFollowedNode + 1));
    updateNode(0xFFFFFFFF);
    return 1;
}

// 0x8011DA5C
StandardParticleRenderer* PRendererBNode::getParticlePart()
{
    return mRenderer;
}

// The null node's small functions

// 0x8011DA64
PNullNode::PNullNode() : mComponent(0)
{
}

// 0x8011DAA8
PNullNode::~PNullNode()
{
    freeNodePart(mGraph->mAllocator, mComponent);
}

// 0x8011DAFC
int PNullNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return false;
    }
    mComponent = allocNodePart<NullComponent>(ctx->mAllocator);
    return mComponent != 0;
}

// 0x8011DB58
ParticleComponent* PNullNode::getParticlePart()
{
    return mComponent;
}

// The player's start ("playerLocation")

struct PlayerStart {
    PlayerStart() : mCell(0xFFFF) {}

    /* 0x00 */ Vec mPosition;
    /* 0x0C */ Quat mRotation;
    /* 0x1C */ unsigned short mCell;
};

// 0x80119924
void PlayerLocationNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original has an extra `cror un, eq, gt`; the original has `bso 0x2c38` where
    // ours has `bge updateNode__14Class_80119924Ul+0xcc` near the call to ceil.
    if (mDelay) {
        if (--mDelay == 0) {
        fn_v23();
    } else {
        markDirty(0x80000000);
    }
    } else {
        if ((flags & 0x10) && mAttributes[4] != 0.0f) {
            float fadeTime = ((const PlayerLocationNodeDef*)mDef)->mFadeOutTime;
            float fade = 0.0f;
            if (fade < fadeTime) {
                fade = fadeTime;
            }
            if (fade > 0.0f) {
                g_sim->fader->fadeOut(fade, ((const PlayerLocationNodeDef*)mDef)->mFadeOutColor);
                mDelay = (int)ceil(fade * 30.0f);
                markDirty(0x80000000);
            } else {
                fn_v23();
            }
        }
    }
    if (mAttributes[6] != 0.0f) {
        setAttribute(5, 0.0f);
    }
}

// 0x80119AD8
void PlayerLocationNode::fn_v23()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 31 of 114 instructions differ (ours has 2 fewer), starting before the call to
    // FollowerNode::getFollowedMatrix.
    static PlayerStart start;
    const Mat& matrix = getFollowedMatrix();
    start.mPosition = transformedPoint(matrix, Vec(*(const Vec*)&mAttributes[1]));
    start.mRotation.setFromScaledMatrix(matrix);
    {
        CellList cells = getNodeCells(this);
        start.mCell = cells.mData == cells.mEnd ? g_noCell.mIndex : cells.mData[0].mIndex;
    }
    g_sim->requests->mPlayerStart = &start;
    setAttribute(5, 1.0f);
    float fadeTime = ((const PlayerLocationNodeDef*)mDef)->mFadeInTime;
    float fade = 0.0f;
    if (fadeTime > 0.0f) {
        fade = fadeTime;
    }
    g_sim->fader->fadeIn(fade, ((const PlayerLocationNodeDef*)mDef)->mFadeInColor);
    mDelay = 0;
}

// The player's start's init

// 0x8011DB60
int PlayerLocationNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    return 1;
}

// The level switch ("levelSwitch")

// 0x80119CA0
void LevelSwitchNode::updateNode(unsigned long flags)
{
    if (mDelay) {
        if (--mDelay == 0) {
            switchLevel();
        } else {
            markDirty(0x80000000);
        }
    } else {
        if ((flags & 1) && mAttributes[0] != 0.0f) {
            const LevelSwitchNodeDef* def = (const LevelSwitchNodeDef*)mDef;
            if (def->mFadeTime > 0.0f) {
                g_sim->fader->fadeOut(def->mFadeTime, def->mFadeColor);
                mDelay = (int)ceil(def->mFadeTime * 30.0f);
                markDirty(0x80000000);
            } else {
                switchLevel();
            }
        }
    }
}


static inline const char* nonEmptyName(const int* off)
{
    const char* name = (const char*)off + *off;
    if (*name) {
        return name;
    }
    return 0;
}

// 0x80119DF0
void LevelSwitchNode::switchLevel()
{
    static LevelRequest request;
    request.mCutScene.set(nonEmptyName(&mDef->mFollowedNode));
    request.mLevel.set(nonEmptyName(&mDef->mFollowedNode + 1));
    request.mStartSpot.set(nonEmptyName(&mDef->mFollowedNode + 2));
    g_sim->requests->mLevelRequest = &request;
    mDelay = 0;
}

// 0x8011DB90
const char* LevelSwitchNode::getCutScene()
{
    const int* const off = &mDef->mFollowedNode;
    const char* name = (const char*)off + *off;
    if (*name) {
        return name;
    }
    return 0;
}

// 0x8011DBB4
const char* LevelSwitchNode::getTargetLevel()
{
    const int* const off = &mDef->mFollowedNode + 1;
    const char* name = (const char*)off + *off;
    if (*name) {
        return name;
    }
    return 0;
}

// 0x8011DBD8
const char* LevelSwitchNode::getTargetLocation()
{
    const int* const off = &mDef->mFollowedNode + 2;
    const char* name = (const char*)off + *off;
    if (*name) {
        return name;
    }
    return 0;
}

// The random number ("randomNumber")

// 0x80119F28
int RandomNumberNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    mNext = randomFloat(mAttributes[1], mAttributes[2]);
    float last = randomFloat(mAttributes[1], mAttributes[2]);
    mLast = last;
    if (mAttributes[4] == 0.0f) {
        last = mNext;
    }
    mAttributes[5] = last;
    mElapsed = 0.0f;
    return 1;
}

// 0x80119FB4
void RandomNumberNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: ours has an extra `li r8, 0x1`; ours has an extra `li r6, 0x0`.
    float* attrs = mAttributes;
    if (attrs[0] == 0.0f) {
        return;
    }
    mElapsed += mGraph->getManager()->mScaledFrameTime;
    float period = attrs[3];
    if (mElapsed >= period) {
        mLast = mNext;
        mNext = randomFloat(attrs[1], attrs[2]);
        mElapsed = 0.0f;
    }
    float value;
    if (period > 0.0f && mAttributes[4] != 0.0f) {
        value = mElapsed / period * (mNext - mLast) + mLast;
    } else {
        value = mNext;
    }
    mAttributes[5] = value;
    markDirty(0x80000000);
}

// The weighted blend ("blendWeighted")

// 0x8011DBFC
BlendWeightedNode::BlendWeightedNode() : mInputCount(0)
{
}

// 0x8011DC40
int BlendWeightedNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    mInputCount = mDef->mFollowedNode;
    return 1;
}

// 0x8011DC8C
void BlendWeightedNode::updateNode(unsigned long flags)
{
    float sum = 0.0f;
    for (int i = 0; i < mInputCount; i++) {
        sum += mAttributes[i] * mAttributes[i + 10];
    }
    mAttributes[20] = sum;
}

// The game save control ("gameSaveControl")

// 0x8011DCC8
GameSaveControlNode::GameSaveControlNode()
{
    mSaveId = 0xFFFF;
    unk78 = 0;
}

// 0x8011DD14
int GameSaveControlNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const int* nameOffset = &((const GameSaveControlNodeDef*)mDef)->mLevelName;
    strncpy(mLevelName, (const char*)nameOffset + *nameOffset, 0x51);
    if (!strcmp(g_sim->mLevelName, mLevelName)) {
        mAttributes[5] = 1.0f;
    }
    return 1;
}

// 0x8011DD9C
void GameSaveControlNode::updateNode(unsigned long flags)
{
}

// The game state ("gameState")

// 0x8011DDA0
GameStateNode::GameStateNode()
{
    for (int i = 9; i >= 0; i--) {
        mVariables[i] = 0;
    }
}

// 0x8011DE04
GameStateNode::~GameStateNode()
{
    onReleased();
}

// 0x8011DE58
int GameStateNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    const NodeDef* def = mDef;
    for (int i = 0; i < ARRAY_SIZE(mVariables); i++) {
        const int* off = &def->mFollowedNode + i;
        if (*((const char*)off + *off)) {
            mVariables[i] = findSharedVar((const char*)off + *off);
            addListener(mVariables[i], this);
        }
    }
    return 1;
}

// 0x8011DEE0
void GameStateNode::updateNode(unsigned long flags)
{
    if ((long)flags < 0) {
        for (int i = 0; i < ARRAY_SIZE(mVariables); i++) {
            if (mVariables[i]) {
                mAttributes[i] = mVariables[i]->mValue;
            }
        }
        return;
    }
    for (int i = 0; i < ARRAY_SIZE(mVariables); i++) {
        SharedVar* variable = mVariables[i];
        if (variable && (flags & (1 << i))) {
            variable->mValue = mAttributes[i];
            if (!variable->mListeners.empty()) {
                variable->notify();
            }
        }
    }
}

// 0x8011DF9C
void GameStateNode::onChanged()
{
    markDirty(0x80000000);
}

// 0x8011DFE0
void GameStateNode::onReleased()
{
    for (int i = 0; i < ARRAY_SIZE(mVariables); i++) {
        if (mVariables[i]) {
            removeListener(mVariables[i], this);
            mVariables[i] = 0;
        }
    }
}

// 0x8011E03C
SharedVar* GameStateNode::getVariable(unsigned long i)
{
    if (!(i > 9)) {
        return mVariables[i];
    }
    return 0;
}

// The poly trail ("polyTrail")

struct PolyTrailNodeDef {
    /* 0x00 */ char unk0[0x20];  // the NodeDef
    /* 0x20 */ int mShader;  // its name (self-relative)
    /* 0x24 */ RelativeCellArray mCells;
};

class PolyTrailNode : public LocatorNode {
public:
    PolyTrailNode();
    virtual ~PolyTrailNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void setCells(const void* arg);

    /* 0x24 */ PolyTrail* mTrail;
};

// 0x8011A0C4
int PolyTrailNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    mTrail = allocNodePart<PolyTrail>(ctx->mAllocator);
    if (!mTrail) {
        return 0;
    }
    CellList cells(ctx->mCells);
    if (cells.begin() == cells.end()) {
        const RelativeCellArray& defCells = ((const PolyTrailNodeDef*)mDef)->mCells;
        cells.initFrom(defCells.begin(), defCells.begin() + defCells.mCount);
    }
    mTrail->setCells(cells);
    return 1;
}

// 0x8011A224
void PolyTrailNode::updateNode(unsigned long flags)
{
    if ((flags & 0x40000000) && mAttributes[1] != 0.0f) {
        mTrail->setFollowedMatrix(getFollowedMatrix());
        mTrail->addFramePoints();
    }
    if (flags & 0xBFFFFFFF) {
        mTrail->mHalfWidth = mAttributes[2] * 30.0f;
        mTrail->mMaxLength = mAttributes[3];
        mTrail->mMaxAge = mAttributes[4];
        mTrail->mStartColor = *(const Vec*)&mAttributes[5];
        mTrail->mEndColor = *(const Vec*)&mAttributes[8];
        mTrail->mSubdivisions = (char)(int)mAttributes[11];
        mTrail->setTextureAxis((int)mAttributes[13]);
        mTrail->mFacesCamera = mAttributes[12] != 0.0f;
    }
}

// The poly trail's small functions

// 0x8011E05C
PolyTrailNode::PolyTrailNode() : mTrail(0)
{
}

// 0x8011E0A0
PolyTrailNode::~PolyTrailNode()
{
    freeNodePart(mGraph->mAllocator, mTrail);
}

// 0x8011E0F4
int PolyTrailNode::postInit(NodeInitContext* ctx)
{
    if (mTrail) {
        const char* name = relativeOrNull(&((const PolyTrailNodeDef*)mDef)->mShader);
        const void* shader = remapPointer(mGraph->mRemap, name);
        mTrail->setShader(shader);
    }
    return 1;
}

// 0x8011E164
void PolyTrailNode::setCells(const void* arg)
{
    mTrail->setCells(*(const CellList*)arg);
}

// The point transform

// 0x8011A384
void WorldLocatorNode::updateNode(unsigned long flags)
{
    if (flags & 0x4000000E) {
        Vec pos = pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(mAttributes + 1)));
        storeAttribute(4, pos.mX);
        storeAttribute(5, pos.mY);
        storeAttribute(6, pos.mZ);
    }
}

// The rumble ("rumble")

// 0x8011A410
void RumbleNode::updateNode(unsigned long flags)
{
    float strength = mAttributes[4];
    mRumble.setRumble(mAttributes[5] * strength, mAttributes[6] * strength);
    mRumble.setShake(mAttributes[7] * strength, mAttributes[8] * strength);
    if (mAttributes[9] != 0.0f) {
        Vec pos = pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(mAttributes + 1)));
        mRumble.place(pos, mAttributes[10], mAttributes[11]);
    } else {
        mRumble.makeGlobal();
    }
}

// The puppet master ("puppetMaster")

// 0x8011E188
void PuppetMasterNode::updateNode(unsigned long flags)
{
    if (flags & 0x4000000E) {
        Vec pos = pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(mAttributes + 1)));
        mPath.mPosition = pos;
    }
    if (flags & 0x10) {
        if (mAttributes[4] != 0.0f) {
            moveToFront(&g_sim->mActivePaths, &mPath);
        } else {
            unlinkNode(&mPath);
        }
    }
}

// The help node ("helpnode")

class HelpNode : public Node {
public:
    HelpNode();
    virtual ~HelpNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ char* mText;
    /* 0x20 */ int mShown;
};

// 0x8011E250
HelpNode::HelpNode() : mText(0)
{
}

// 0x8011E294
HelpNode::~HelpNode()
{
    mGraph->mAllocator->fn_v03(mText);
}

// 0x8011E2FC
int HelpNode::init(NodeInitContext* ctx)
{
    if (Node::init(ctx)) {
        NodeAllocator* alloc = ctx->mAllocator;
        const int* off = &mDef->mFollowedNode;
        char* text = (char*)alloc->fn_v01(strlen((const char*)off + *off) + 1);
        if (text) {
            strcpy(text, (const char*)off + *off);
            mText = text;
            mShown = 0;
            return 1;
        }
    }
    return 0;
}

// 0x8011E3A0
void HelpNode::updateNode(unsigned long flags)
{
    OverlayManager* overlays = g_sim->overlays;
    if (overlays && (flags & 1)) {
        bool on = mAttributes[0] != 0.0f;
        if (on) {
            if (!mShown) {
                overlays->startOverlay(mText);
            }
        } else if (mShown) {
            overlays->stopOverlay(mText);
        }
        mShown = on;
    }
}

// The projector ("projector"): a fixed shadow

struct ProjectorNodeDef {
    /* 0x00 */ char unk0[0x20];  // the NodeDef
    /* 0x20 */ int mTexture;  // its name (self-relative)
    /* 0x24 */ int mBlendType;
    /* 0x28 */ RelativeCellArray mCells;
};

class ProjectorNode : public FollowerNode {
public:
    ProjectorNode();
    virtual ~ProjectorNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ void* mTexture;
    /* 0x28 */ int mBlendType;
    /* 0x2C */ Shadow* mShadow;
    /* 0x30 */ std::vector<CellId> mCells;
};

// 0x8011A4F0
ProjectorNode::~ProjectorNode()
{
    for (unsigned int i = 0; i < mCells.size(); i++) {
        LevelCell* cell =
            ((CellPortalGraph*)g_sim->renderer->cellGraph)->getCell(mCells[i].mIndex);
        cell->removeShadow(mShadow);
    }
    freeNodePart(mGraph->mAllocator, mShadow);
}

// 0x8011A5F0
int ProjectorNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 30 of 368 instructions differ
    // (ours has 1 fewer), starting before the call to FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const ProjectorNodeDef* def = (const ProjectorNodeDef*)mDef;
    mTexture = (void*)relativeOrNull(&def->mTexture);
    mBlendType = def->mBlendType;
    mShadow = allocNodePart<Shadow>(ctx->mAllocator);
    if (!mShadow) {
        return 0;
    }
    mShadow->setFixed(getFollowedMatrix(), mTexture, mAttributes[2], mBlendType, (int)mAttributes[1]);
    int count = def->mCells.mCount;
    mCells.reserve(count);
    for (int i = 0; i < count; i++) {
        mCells.push_back(def->mCells[i]);
    }
    if (mCells.begin() == mCells.end()) {
        mCells.assign(ctx->mCells.mData, ctx->mCells.mEnd);
    }
    for (unsigned int i = 0; i < mCells.size(); i++) {
        LevelCell* cell =
            ((CellPortalGraph*)g_sim->renderer->cellGraph)->getCell(mCells[i].mIndex);
        cell->mShadows.push_back(mShadow);
    }
    return 1;
}

// The projector's update

// 0x8011E45C
void ProjectorNode::updateNode(unsigned long flags)
{
    if (flags & 0x40000006) {
        mShadow->setFixed(getFollowedMatrix(), mTexture, mAttributes[2], mBlendType, (int)mAttributes[1]);
    }
}

#include "elem/unk_static48.h"

// 0x8011B99C
Vec pointThroughMatrix(const Mat& matrix, const Vec& point)
{
    // NON-MATCHING: its callers call it, as here, but the original emits it among the header's
    // inline functions (after the puppet master's destructor), not last
    Vec result;
    transformPoint(matrix, point, result);
    return result;
}

inline void* findSound(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}

#include "elem/unk_static88.h"
