#pragma implementation "unk_80116DBC.h"
#line 2 "c:/ad/jack/src/elem/mud/unk_80116DBC.cpp"
// The engine's node types (see elem/mud/unk_80116DBC.h). Nodes read their attributes from mAttributes
// and mark themselves dirty when they change an output; most follow a transform. The node type
// names are real; the other names are made up.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <math.h>
#include <algorithm>
#include "elem/mud/unk_80116DBC.h"
#include "elem/mud/unk_800FD99C.h"
#include "elem/mud/nodeinitcontext.h"
#include "elem/mud/levelrequest.h"
#include "elem/unk_8015EC1C.h"
#include "elem/unk_801435C8.h"
#include "elem/mud/unk_8011FDF4.h"
#include "elem/mud/pcomponents.h"
#include "elem/mud/unk_8013864C.h"
#include "elem/mud/cellportalgraph.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/sim.h"
#include "elem/unk_80149CAC.h"
#include "elem/unk_8014928C.h"
#include "elem/mud/unk_80107BB0.h"
#include "elem/bent/unk_8018D6C8.h"
#include "elem/unk_80183234.h"
#include "elem/twig/restype.h"
#include "game/unk_800F5AE0.h"
#include "jackmain/vecops.h"

// The shadow texture size (elem/mud/unk_8013864C.h), and an unreferenced zero word after it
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

CellList fn_80107BB0(Node* n);  // the cells a node is in (elem/mud/unk_80107BB0.cpp)
void transformPoint4(const Mat& m, const Vec& in, Vec4& out);

// The transform expressions (elem/unk_8016F4A0.cpp)
void buildJointMatrix(const NodeDef* type, const float* pos, const float* rot, const float* scale, void* out);
void buildJointMatrixQuat(const NodeDef* type, TransformContext* ctx, const float* pos, const float* rot,
                 const float* scale, void* out);
void fn_8016F7FC(const NodeDef* type, TransformContext* ctx, const float* attrs, Mat& out);
Quat fn_80185EF4(const Vec& euler, int order);  // a rotation from angles
Vec& fn_80186538(Vec& out, const Vec4& q, int order);       // angles from a rotation
int matricesEqual(const Mat& a, const Mat& b);                // equal
float randomFloat(float lo, float hi);                      // a random number
void fn_8018A2F8(const int* ops, const Vec* in, int nIn, Vec* out, int nOut);  // an expression
void fn_80186864(int n, float* values, int a, float* out, float* out2, int flag);    // combines

struct SoundData;
class Class_800F04A4;
class ResourceSet;
void* findResource(const char* name, unsigned long type, ResourceSet* fileSet);  // a resource
inline void* fn_8006CAE0(const char* name, ResourceSet* fileSet);  // a 'wave' resource (defined at the end)

// A self-relative pointer, and one that can be null (1)
static inline const char* relative(const int* off)
{
    return (const char*)off + *off;
}

static inline const char* relativeOrNull(const int* off)
{
    return *off == 1 ? 0 : relative(off);
}

LevelCell* fn_80143410(Sim* sim, const CellId* cell);

// Stand-ins for the particle classes, with only what the nodes use (the real ones are in
// elem/mud/unk_80130518.h, particlething.cpp and unk_8012D558.cpp; their parameter types differ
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
};

class ParticleThing : public Thing, public Renderable {
public:
    ParticleThing(ParticleSystem* psys);
    virtual ~ParticleThing();
    virtual const AABox* fn_v19();
    void fn_8011F664(float t);
    void fn_8011F76C(float t);
    void fn_8011F874(const CellList& cells);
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
    /* 0x54 */ unsigned long mFlags;  // flags: the axes it faces
    /* 0x58 */ int mDrawMode;
};

// A stand-in for the poly trail (elem/mud/unk_80129D5C.cpp has the class), with what the node uses
class PolyTrail : public RenderableThing {
public:
    PolyTrail();
    virtual ~PolyTrail();
    void fn_8012B4C8();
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
class Fader {  // (elem/mud/unk_800FE754.cpp)
public:
    virtual void fadeIn(float t, const float* color);  // fade in
    virtual void fadeOut(float t, const float* color);  // fade out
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

static inline void markNodeDirty(Node* node, unsigned long flags)  // marks the node dirty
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
    /* 0x2A */ unsigned char unk2A;  // light flag 4
    /* 0x2B */ unsigned char unk2B;  // light flag 8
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
    fn_8011BD8C();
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
    if (mDef->unk52) {
        return 1;
    }
    return 0;
}

void TransformNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 14 of 78 instructions differ (ours has 1 fewer), starting before the call to
    // TransformNode::fn_8011BD8C.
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
            fn_8011BD8C();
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
    Quat rotation = fn_80185EF4(euler, ((const TransformNodeDef*)mDef)->mRotationOrder);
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
            fn_80186538(euler, (const Vec4&)in->mRotation, ((const TransformNodeDef*)mDef)->mRotationOrder);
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

void TransformNode::fn_8011BD8C()
{
    // NON-MATCHING: 12 of 31 instructions differ (ours has 1 more), starting before the call to
    // Transform::setMatrix.
    if (mAbsolute) {
        setMatrix(mLocalMatrix);
    } else {
        Mat m;
        Mat r;
        fn_8016F7FC(mDef, this, &mAttributes[1], m);
        PSMTX44Concat(mLocalMatrix.mValues, m.mValues, r.mValues);
        setMatrix(r);
    }
}

// 0x8011BE04
Vec TransformNode::getScaleVector() const
{
    return Vec(*(const Vec*)(mAttributes + 7));
}

// 0x8011BE2C
int TransformNode::fn_800FD490()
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
    Class_800F5AE0* camera = (Class_800F5AE0*)g_sim->cameraStack->top();
    if (camera) {
        out = camera->fn_800F59E4();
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
        Vec& r = mCenter;
        r = transformedPoint(Transform::mMatrix, ((const LodNodeDef*)mDef)->mCenter);
    }
    if (!g_sim) {
        return;
    }
    Class_800F5AE0* cam = (Class_800F5AE0*)g_sim->cameraStack->top();
    if (!cam) {
        return;
    }
    const float* dists = ((const LodNodeDef*)mDef)->mDistances;
    Vec d = cam->fn_800F59E4() - mCenter;
    float dist = fastSqrt(d.lengthSquared());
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
    int lo = (int)floor(to);
    float a = 1.0f - (to - (float)lo);
    if (!(a < 0.0f)) {
        if (a > 1.0f) {
        a = 1.0f;
    }
    } else {
        a = 0.0f;
    }
    storeAttribute(11 + lo, a);
    int hi = (int)ceil(to);
    float b = 1.0f - ((float)hi - to);
    if (!(b < 0.0f)) {
        if (b > 1.0f) {
        b = 1.0f;
    }
    } else {
        b = 0.0f;
    }
    storeAttribute(11 + hi, b);
}

// The combiner ("combiner")

// 0x8011C410
void CombinerNode::updateNode(unsigned long flags)
{
    float* attrs = mAttributes;
    const CombinerNodeDef* def = (const CombinerNodeDef*)mDef;
    fn_80186864(def->unk20, attrs, def->unk1C, attrs + 16, attrs + 17, flags >> 16 & 1);
}

// The maths node ("mathNode")

// 0x80117588
void MathNode::updateNode(unsigned long flags)
{
    int op = (int)mAttributes[0];
    Vec in[2];
    in[0] = *(const Vec*)&mAttributes[1];
    in[1] = *(const Vec*)&mAttributes[4];
    Vec out;
    fn_8018A2F8(&op, in, 2, &out, 1);
    storeAttribute(7, out.mX);
    storeAttribute(8, out.mY);
    storeAttribute(9, out.mZ);
}

// The toggle ("toggle")

void ToggleNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: ours turns a branch into fsel; an if/else is laid out the other way round; 7 of
    // 114 instructions differ (ours has 3 more).
    float* a = mAttributes;
    if (a[0] != 0.0f) {
        return;
    }
    float dt = mGraph->getManager()->mScaledFrameTime;
    float target = a[8];
    float cur = a[7];
    if (a[4] == 0.0f) {
        if (a[1] != 0.0f) {
            target = 1.0f;
        } else if (a[2] != 0.0f) {
            target = 0.0f;
        } else if ((flags & 8) && a[3] != 0.0f) {
            target = 1.0f - target;
        }
        mAttributes[8] = target;
    } else if (cur == target) {
        if ((flags & 8) && a[3] != 0.0f) {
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
                cur += dt / mAttributes[5];
                if (cur > target) {
                    cur = target;
                }
            } else {
                cur = target;
            }
        } else if (mAttributes[6] > 0.0f) {
            cur -= dt / mAttributes[6];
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
    fn_80140F24(mVariable, this);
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
    unsigned long* f = &mLight->mFlags;
    if (!def->unk2A) {
        *f &= ~4;
    } else {
        *f |= 4;
    }
    f = &mLight->mFlags;
    if (def->unk2B) {
        *f |= 8;
    } else {
        *f &= ~8;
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
        setLightPosition(mLight, (const Vec&)Vec4(*(const Vec4*)matrix.mValues[3]));
    }
    if (flags & 0x80) {
        fn_8015ECBC(mAttributes[7], mLight);
    }
    fn_8015EE88(mLight, Vec4(mAttributes[4], mAttributes[5], mAttributes[6], 1.0f));
}

// The sound effect ("sndfx")

class SndfxNode : public LocatorNode {
public:
    SndfxNode();
    virtual ~SndfxNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x24 */ void* mSoundData;  // a SoundData
    /* 0x28 */ unsigned long mFlags;  // flags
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
        mSoundData = fn_8006CAE0(relative(&def->mSoundName), 0);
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

void SndfxNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x10 bytes smaller; the original copies a struct
    // field by field where ours copies words; 140 of 327 instructions differ (ours has 20 fewer),
    // starting before the call to createSound.
    if (!mSoundData) {
        return;
    }
    float* a = mAttributes;
    if (a[4] != 0.0f) {
        if (!mSound) {
        mSound = createSound((const SoundData*)mSoundData, mFlags, 0);
        if (mSound) {
            mSound->setVolume(a[5]);
            mSound->setEnvelope(a[10], a[11], a[12], a[13]);
            mSound->setPitch(a[7] / 30.0f);
            if (mFlags & 0x20) {
                float t = a[9];
                if (t < 0.0f) {
                    t = 0.0f;
                }
                mSound->setFalloffStart(t);
                if (t < a[8]) {
                    t = a[8];
                }
                mSound->setFalloffEnd(t);
                mSound->setFadeInTime(mFadeInTime);
                mSound->setFadeOutTime(mFadeOutTime);
                mSound->setPosition(pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(a + 1))));
            } else {
                mSound->setPan(a[6]);
            }
            mSound->playAfter(mDelay);
        }
    } else if (!mLooping) {
        if (flags & 0x20) {
            mSound->setVolume(a[5]);
        }
        if (flags & 0x80) {
            mSound->setPitch(a[7] / 30.0f);
        }
        if (flags & 0x3C00) {
            mSound->setEnvelope(a[10], a[11], a[12], a[13]);
        }
        if (mFlags & 0x20) {
            if (flags & 0x300) {
                float t = a[9];
                if (t < 0.0f) {
                    t = 0.0f;
                }
                mSound->setFalloffStart(t);
                if (t < a[8]) {
                    t = a[8];
                }
                mSound->setFalloffEnd(t);
            }
            if (flags & 0x4000000E) {
                mSound->setPosition(pointThroughMatrix(getFollowedMatrix(), Vec(*(const Vec*)(a + 1))));
            }
        } else {
            if (flags & 0x40) {
                mSound->setPan(a[6]);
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
    mBuses[0].fn_800F0654(fn_800F0344());
    mBuses[1].fn_800F0654(fn_800F03EC(0));
    mBuses[2].fn_800F0654(fn_800F03EC(1));
    mBuses[3].fn_800F0654(fn_800F03EC(2));
    mBuses[4].fn_800F0654(fn_800F03EC(3));
    int attr = 0;
    for (int i = 0; i < ARRAY_SIZE(mBuses); i++) {
        mBuses[i].fn_800F06C8(getAttribute(attr++));
        mBuses[i].fn_800F0730(getAttribute(attr++) / 100.0f);
    }
    return 1;
}

void AudioBusManipulatorNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; 38 of 47 instructions differ
    // (ours has 3 more), starting before the call to Class_800F05D8::fn_800F06C8.
    for (int i = 0; i < 5; i++) {
        if (flags & (1 << (i * 2))) {
            mBuses[i].fn_800F06C8(mAttributes[i * 2]);
        }
        if (flags & (1 << (i * 2 + 1))) {
            mBuses[i].fn_800F0730(mAttributes[i * 2 + 1] / 100.0f);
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
    mCamera->fn_800F5EAC(id);
}

int CameraNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: 51 of 120 instructions differ (ours has 5 fewer), starting before the call to
    // FollowerNode::init.
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    int active = mGraph->asEffectGraph() != 0;
    mCamera = allocNodePart<Class_800F5DFC>(ctx->mAllocator, active);
    if (!mCamera) {
        return 0;
    }
    CellId id;
    {
        CellList cells = fn_80107BB0(this);
        if (cells.mEnd == cells.mData) {
            id = g_noCell;
        } else {
            id = cells.mData[0];
        }
    }
    const Mat& m = getFollowedMatrix();
    Vec p;
    transformPoint(m, Vec(*(const Vec*)(mAttributes + 1)), p);
    Quat q(m);
    mCamera->fn_800F5B70(p, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * q, fn_80143410(g_sim, &id));
    return 1;
}

void CameraNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 40 of 92 instructions differ (ours has 5 fewer), starting before the call to
    // Class_800F5AE0::fn_800F5DA0.
    mCamera->fn_800F5AC0(mAttributes[5] != 0.0f);
    mCamera->fn_800F5AC8(mAttributes[6] != 0.0f);
    mCamera->fn_800F5AB8(mAttributes[7] * 0.017453292f);
    if (flags & 0x10) {
        mCamera->fn_800F5DA0(mAttributes[4] != 0.0f);
    }
    if (flags & 0x4000000E) {
        const Mat& m = getFollowedMatrix();
        Vec p;
        transformPoint(m, Vec(*(const Vec*)(mAttributes + 1)), p);
        Quat q(m);
        mCamera->fn_800F5F1C(p, Quat(-0.70710677f, 0.0f, 0.0f, 0.70710677f) * q);
    }
}

// The timer ("timer")

void TimerNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; 54 of 107 instructions differ,
    // starting before the call to fmodf.
    float* a = mAttributes;
    float start = a[0];
    if (a[5] != 0.0f) {
        a[6] = a[0];
        return;
    }
    if (a[3] == 0.0f) {
        return;
    }
    float speed = a[2];
    float end = a[1];
    float t = speed * mGraph->getManager()->mScaledFrameTime + a[6];
    float v = start;
    if (start < end) {
        if (a[4] != 0.0f) {
            float r;
            if (fabsf(start - end) < 0.001f) {
                r = (start + end) * 0.5f;
            } else {
                float m = fmodf(t - start, end - start);
                if (m < 0.0f) {
                    m += end - start;
                }
                r = m + start;
            }
            markDirty(0x80000000);
            v = r;
        } else {
            if (!(speed <= 0.0f)) {
                v = end;
                if (t >= end) {
                    goto done;
                }
            } else {
                v = t;
                if (speed >= 0.0f || t <= start) {
                    goto done;
                }
            }
            markDirty(0x80000000);
            v = t;
        }
    }
done:
    mAttributes[6] = v;
}

// The damper ("damper")

void DamperNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 16 of 53 instructions differ (ours has 2 fewer).
    float* a = mAttributes;
    if (a[0] == 0.0f) {
        return;
    }
    float target = a[1];
    float v = a[4];
    float dt = mGraph->getManager()->mScaledFrameTime;
    if (target > v) {
        v = a[2] * dt + v;
        if (v > target) {
            v = target;
        }
    } else if (target < v) {
        v = v - a[2] * dt;
        if (v < target) {
            v = target;
        }
    }
    mAttributes[4] = v;
    mAttributes[5] = v - target;
    if (v - target != 0.0f) {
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
    CellList cells = fn_80107BB0(this);
    mSystem->fn_8011F874(cells);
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
    mSystem->fn_8011F874(*(const CellList*)arg);
}

// The determinant of the rotation part
static inline float rotationDeterminant(const Mat& matrix)
{
    return matrix.mValues[2][0] * (matrix.mValues[0][1] * matrix.mValues[1][2] - matrix.mValues[0][2] * matrix.mValues[1][1]) +
           matrix.mValues[0][0] * (matrix.mValues[1][1] * matrix.mValues[2][2] - matrix.mValues[2][1] * matrix.mValues[1][2]) +
           matrix.mValues[1][0] * (matrix.mValues[2][1] * matrix.mValues[0][2] - matrix.mValues[0][1] * matrix.mValues[2][2]);
}

void PSystemNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 39 of 124 instructions differ, starting before the call to transformPoint4.
    *(int*)((char*)mSystem->mSystem + 0xD4) = mAttributes[4] > 0.0f;
    if (flags & 0x4000000E) {
        Mat m = getFollowedMatrix();
        transformPoint4(m, Vec(*(const Vec*)(mAttributes + 1)), *(Vec4*)m.mValues[3]);
        mSystem->setMatrix(m);
        if (rotationDeterminant(m) == 0.0f) {
            PSMTX44Identity(m.mValues);
            mSystem->setMatrix(m);
        }
    }
    if (flags & 0x60) {
        if (mAttributes[5] > 0.0f) {
            mSystem->fn_8011F664(1.0f / mAttributes[5]);
        }
        if (mAttributes[6] > 0.0f) {
            mSystem->fn_8011F76C(1.0f / mAttributes[6]);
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

// The larger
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

void PEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x2134` where ours has `bns updateNode__14Class_8011D124Ul+0xc4`.
    updateComponent(this, flags);
    float& r = mComponent->mRate.mPerSecond;
    r = larger(mAttributes[5], 0.0f);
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

void PBodyEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x22b0` where ours has `bns updateNode__14Class_8011D220Ul+0xc4`.
    updateComponent(this, flags);
    float& r = mComponent->mRate.mPerSecond;
    r = larger(mAttributes[5], 0.0f);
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

void PBurstEmitterNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: an if/else is laid out the other way round; ours has an extra `fmr f13, f31`;
    // the original has `bso 0x242c` where ours has `bns updateNode__14Class_8011D320Ul+0xc4`.
    updateComponent(this, flags);
    float& r = mComponent->mRate.mPerSecond;
    r = larger(mAttributes[5], 0.0f);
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

void PRendererNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 58 of 95 instructions differ
    // (ours has 4 fewer), starting before the call to StandardParticleRenderer::setColors.
    StandardParticleRenderer* r = mRenderer;
    r->mEnabled = mAttributes[0] > 0.0f;
    Vec4 a(mAttributes[6], mAttributes[7], mAttributes[8], mAttributes[12]);
    Vec4 b(mAttributes[9], mAttributes[10], mAttributes[11], mAttributes[13]);
    r->setColors(a, b);
    r->setSizes(mAttributes[14], mAttributes[15]);
    r->setColorAges(mAttributes[4], mAttributes[5]);
    r->setAlphaAges(mAttributes[4], mAttributes[5]);
    r->setSizeAges(mAttributes[4], mAttributes[5]);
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

void PRendererBNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 41 of 98 instructions differ,
    // starting before the call to StandardParticleRenderer::setColors.
    StandardParticleRenderer* r = mRenderer;
    r->mEnabled = mAttributes[0] > 0.0f;
    Vec4 a(mAttributes[5], mAttributes[6], mAttributes[7], mAttributes[13]);
    Vec4 b(mAttributes[8], mAttributes[9], mAttributes[10], mAttributes[14]);
    r->setColors(a, b);
    r->setSizes(mAttributes[17], mAttributes[18]);
    r->setColorAges(mAttributes[11], mAttributes[12]);
    r->setAlphaAges(mAttributes[15], mAttributes[16]);
    r->setSizeAges(mAttributes[19], mAttributes[20]);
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
            float t = ((const PlayerLocationNodeDef*)mDef)->mFadeOutTime;
            float d = 0.0f;
            if (d < t) {
                d = t;
            }
            if (d > 0.0f) {
                g_sim->fader->fadeOut(d, ((const PlayerLocationNodeDef*)mDef)->mFadeOutColor);
                mDelay = (int)ceil(d * 30.0f);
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

void PlayerLocationNode::fn_v23()
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); 31 of 114 instructions differ (ours has 2 fewer), starting before the call to
    // FollowerNode::getFollowedMatrix.
    static PlayerStart start;
    const Mat& m = getFollowedMatrix();
    start.mPosition = transformedPoint(m, Vec(*(const Vec*)&mAttributes[1]));
    start.mRotation.setFromScaledMatrix(m);
    {
        CellList cells = fn_80107BB0(this);
        start.mCell = cells.mData == cells.mEnd ? g_noCell.mIndex : cells.mData[0].mIndex;
    }
    g_sim->requests->mPlayerStart = (int)&start;
    setAttribute(5, 1.0f);
    float t = ((const PlayerLocationNodeDef*)mDef)->mFadeInTime;
    float d = 0.0f;
    if (t > 0.0f) {
        d = t;
    }
    g_sim->fader->fadeIn(d, ((const PlayerLocationNodeDef*)mDef)->mFadeInColor);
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
    g_sim->requests->mLevelRequest = (int)&request;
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

void RandomNumberNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: ours has an extra `li r8, 0x1`; ours has an extra `li r6, 0x0`.
    float* a = mAttributes;
    if (a[0] == 0.0f) {
        return;
    }
    mElapsed += mGraph->getManager()->mScaledFrameTime;
    float period = a[3];
    if (mElapsed >= period) {
        mLast = mNext;
        mNext = randomFloat(a[1], a[2]);
        mElapsed = 0.0f;
    }
    float v;
    if (period > 0.0f && mAttributes[4] != 0.0f) {
        v = mElapsed / period * (mNext - mLast) + mLast;
    } else {
        v = mNext;
    }
    mAttributes[5] = v;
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
    if (!strcmp(g_sim->unk5C, mLevelName)) {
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
            fn_80140F24(mVariables[i], this);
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
        const RelativeCellArray& l = ((const PolyTrailNodeDef*)mDef)->mCells;
        cells.initFrom(l.begin(), l.begin() + l.mCount);
    }
    mTrail->setCells(cells);
    return 1;
}

// 0x8011A224
void PolyTrailNode::updateNode(unsigned long flags)
{
    if ((flags & 0x40000000) && mAttributes[1] != 0.0f) {
        mTrail->setFollowedMatrix(getFollowedMatrix());
        mTrail->fn_8012B4C8();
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
        mRumble.fn_80190CE0(pos, mAttributes[10], mAttributes[11]);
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
        mPosition = pos;
    }
    if (flags & 0x10) {
        if (mAttributes[4] != 0.0f) {
            moveToFront(&g_sim->unkCC, &mSimLink);
        } else {
            unlinkNode(&mSimLink);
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

    /* 0x1C */ char* mText;  // its text
    /* 0x20 */ int mShown;    // shown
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

    /* 0x24 */ void* mTexture;  // the texture
    /* 0x28 */ int mBlendType;
    /* 0x2C */ Shadow* mShadow;
    /* 0x30 */ std::vector<CellId> mCells;  // its cells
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
    int n = def->mCells.mCount;
    mCells.reserve(n);
    for (int i = 0; i < n; i++) {
        mCells.push_back(def->mCells[i]);
    }
    if (mCells.begin() == mCells.end()) {
        mCells.assign(ctx->mCells.mData, ctx->mCells.mEnd);
    }
    for (unsigned int i = 0; i < mCells.size(); i++) {
        LevelCell* z =
            ((CellPortalGraph*)g_sim->renderer->cellGraph)->getCell(mCells[i].mIndex);
        z->mShadows.push_back(mShadow);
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

inline void* fn_8006CAE0(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}

#include "elem/unk_static88.h"
