#line 2 "c:/ad/jack/src/elem/mud/animatedmodel.cpp"
// The file name is made up (the original's isn't known).
// An animated model in the world: a simulated, renderable set of models ('body') with animation
// channels, each with a queue of animations ('banm') and effects attached to it. Used by
// game/charpreviewitem.cpp's model viewer and elem/charpreview.cpp's tool.
#include "elem/macros.h"
#include <new>
#include <string.h>
#include <stdarg.h>
#include <bitset>
#include "elem/thing.h"
#include "elem/mud/renderable.h"
#include "elem/renderthing.h"
#include "elem/mud/sim.h"
#include "elem/mud/effecthandle.h"
#include "elem/bent/box.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"
#include "elem/bent/quat.h"
#include "elem/bent/labels.h"
#include "elem/fixedstring.h"
#include "game/animplayer.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);
ELEM_RESTYPE(FOURCC('m', 'i', 'n', 'f'), 1, 8);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* fileSet);
void* findInList(char* list, const char* name);  // a model's entry in an "animlist"
void addPermanentFile(const char* name);
void placeThing(Thing* thing, const Vec& pos, LevelCell* zone);
CellId getThingCell(Thing* thing);

// A set of models (elem/modelset.cpp)
class ModelSet {
public:
    ModelSet(TaskManager* manager);
    void updateAttached(float time);
    int addModel(int id, void* res, int parent, const char* bone);
    void removeModel(int id);
    void playAnim(int id, void* anim, int flags);
    void updateChannelTimes();
    void fn_8015A074(int mode);
    AnimPlayer* getModel(int id);

    /* 0x00 */ char unk0[0x10];
};


// A queued animation
struct QueuedAnim {
    /* 0x00 */ void* mAnim;  // the 'banm' resource (0: stop)
    /* 0x04 */ float mBlendTime;  // always 0
    /* 0x08 */ QueuedAnim* mNext;
    /* 0x0C */ int mLoop;
};

class AnimatedModel;

// An effect attached to a channel's model
class ChannelEffect : public EffectHost {
public:
    virtual void getMatrix(Mat& matrix);  // the model's
    virtual void fn_v02(CellList& out);
    virtual int findBone(const char* name);
    virtual void getBone(int bone, BoneInfo* out);
    virtual ~ChannelEffect();

    // (0x00 EffectHost, its vtable at 0x04)
    /* 0x08 */ EffectHandle mEffect;
    /* 0x14 */ AnimatedModel* mOwner;
    /* 0x18 */ AnimPlayer* mModel;  // the bones are its
    /* 0x1C */ ChannelEffect* mNext;
};

// An animation channel
struct AnimChannel {
    /* 0x00 */ int mId;
    /* 0x04 */ std::bitset<128> mShown;  // what to draw: 0 the model, 1 the joints' links,
                                         // then the attachment points and the joints
    /* 0x14 */ AnimChannel* mNext;
    /* 0x18 */ QueuedAnim* mQueue;
    /* 0x1C */ QueuedAnim* mPlaying;  // in mQueue
    /* 0x20 */ ChannelEffect* mEffects;
    /* 0x24 */ int mState;  // 0 idle, 1 playing, 2 done
};

class AnimatedModel : public RenderableThing {
public:
    AnimatedModel();
    virtual ~AnimatedModel();
    virtual void update();
    virtual Quat getRotation() const;
    virtual void drawItem(int what, const void* arg);
    virtual const AABox* getRenderBounds();
    virtual int isReflection();
    virtual void fn_v22(Mat& matrix);  // its matrix

    void updateBounds();  // updates the bounds
    int addChannel(const char* name, void* parent, void* bone);  // the channel's id, or -1
    int attachEffect(const char* name, int channel);
    void setPlacement(const Vec& pos, const Quat& rotation, void* zone);
    void setPlacement(const Vec& pos, const Quat& rotation);
    int queueAnimation(const char* name, int channel, int loop);
    int queueStop(int channel);
    void removeChannel(int channel);
    void clearQueue(int channel);
    void removeEffects(int channel);
    AnimChannel* getChannels();
    ModelSet* getModels();

    // (0x000 Thing; 0x090 Renderable)
    /* 0x128 */ ModelSet mModels;  // a model per channel
    /* 0x138 */ AnimChannel* mChannels;
    /* 0x13C */ int unk13C;
    /* 0x140 */ AABox mBounds;
    /* 0x158 */ Quat mRotation;
    /* 0x168 */ int mLastChannel;  // the newest channel's id
};

// 0x8012E958
// Its owner's cell
void ChannelEffect::fn_v02(CellList& out)
{
    CellList cells(getThingCell(mOwner));
    out = cells;
}

static inline void growBox(AABox& box, Vec delta)  // grows it by delta on each side
{
    box.mMin -= delta;
    box.mMax += delta;
}

// 0x8012EA68
void AnimatedModel::updateBounds()
{
    // NON-MATCHING: the original's `+=` reads d's y and z through the address register of its
    // constructor, its `-=` at frame offsets; here both read the frame
    mBounds.makeEmpty();
    mBounds.addPoint(Thing::mPosition);
    growBox(mBounds, Vec(2.0f, 2.0f, 2.0f));
}

void* findBody(const char* name, const char* list);
void* findAnim(const char* name, const char* list);

// 0x8012EB44
// Adds a channel with a model (from the "animlist" mission resources if it isn't loaded)
int AnimatedModel::addChannel(const char* name, void* parent, void* bone)
{
    void* res = findBody(name, "animlist");
    if (!res) {
        return -1;
    }
    AnimChannel* channel = (AnimChannel*)operator new(sizeof(AnimChannel));
    memset(&channel->mShown, 0, 0x10);
    switch (mLastChannel) {
    case -1:
        channel->mId = 0;
        break;
    case 0:
        channel->mId = 1;
        break;
    default:
        channel->mId = mLastChannel + 1;
        break;
    }
    channel->mNext = mChannels;
    channel->mQueue = 0;
    channel->mPlaying = 0;
    channel->mEffects = 0;
    channel->mState = 0;
    channel->mShown.set(0);
    if (!mModels.addModel(channel->mId, res, (int)parent, (const char*)bone)) {
        operator delete(channel);
        return -1;
    }
    mChannels = channel;
    mLastChannel = channel->mId;
    mModels.updateAttached(0.0f);
    updateBounds();
    return channel->mId;
}

// 0x8012EC6C
// Attaches an effect to a channel's model
int AnimatedModel::attachEffect(const char* name, int channel)
{
    for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
        if (chan->mId == channel) {
            AnimPlayer* model = mModels.getModel(channel);
            if (model) {
                ChannelEffect* effect = new ChannelEffect;
                effect->mModel = model;
                effect->mOwner = this;
                effect->mNext = chan->mEffects;
                chan->mEffects = effect;
                Mat matrix;
                fn_v22(matrix);
                CellId id = getThingCell(this);
                CellList cells;
                if (id.isValid()) {
                    cells.pushBack(id);
                }
                effect->mEffect.startNamedSim(name, &cells, 1, effect, &matrix, -1);
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

// 0x8012EE00
// Every frame: starts each channel's next queued animation when the current one ends (the
// queue starts over at its end); a stop ends the channel, and once every channel has ended
// they all start over
void AnimatedModel::update()
{
    mModels.updateChannelTimes();
    int state;
    do {
        state = 0;
        for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
            if (!chan->mQueue) {
                continue;
            }
            if (chan->mState == 2) {
                if (!state) {
                    state = 1;
                }
                continue;
            }
            AnimPlayer* model = mModels.getModel(chan->mId);
            unsigned long flags = model->getFlags();
            if (!flags || (flags & 0x10)) {
                QueuedAnim* next = chan->mPlaying;
                if (!next || !(next = next->mNext)) {
                    next = chan->mQueue;
                }
                if (next->mAnim) {
                    model->playAnim((int)next->mAnim, next->mLoop ? 4 : 5);
                } else {
                    chan->mState = 2;
                    if (!state) {
                        state = 1;
                    }
                }
                chan->mPlaying = next;
            }
            if (chan->mState == 1) {
                state = 2;
            }
        }
        if (state != 1) {
            break;
        }
        for (AnimChannel* other = mChannels; other; other = other->mNext) {
            if (other->mState == 2) {
                other->mState = 1;
            }
        }
    } while (state == 1);
    mModels.updateAttached(0.0f);
    updateBounds();
    scheduleNextFrame(this);
}

extern "C" void PSMTX44Concat(const float first[4][4], const float second[4][4], float product[4][4]);
void setModelMatrix(const Mat& matrix, int unused);  // loads the model matrix (elem/rancid/gamecube/rancid.cpp)
void drawLine(const Vec& from, const Vec& to, const Vec4& color);  // a debug line (elem/debugdraw.cpp)
void drawEllipsoid(const Vec& center, const Vec& radii, const Vec4& color);  // a debug ellipsoid
extern Mat g_modelMatrices;  // the current model matrix

static inline Mat concatMatrices(const Mat& first, const Mat& second)
{
    Mat product;
    PSMTX44Concat(first.mValues, second.mValues, product.mValues);
    return product;
}

static inline Vec operator+(const Vec& left, const Vec& right)
{
    return Vec(left.mX + right.mX, left.mY + right.mY, left.mZ + right.mZ);
}

// 0x8012EF98
void AnimatedModel::drawItem(int what, const void* arg)
{
    // NON-MATCHING: 27 of 563 instructions differ (ours has 1 fewer), starting before the call to
    // puts.
    Mat matrix;
    fn_v22(matrix);
    float alpha = 1.0f;
    float lod = 0.0f;
    for (AnimChannel* channel = mChannels; channel; channel = channel->mNext) {
        AnimPlayer* model = (AnimPlayer*)mModels.getModel(channel->mId);
        if (what & 1) {
            if (channel->mShown.test(0)) {
                setModelMatrix(matrix, 0);
                model->draw(this, 0, 0, alpha, lod);
            }
            {
                FixedString<64> label;
                int count = model->getPointCount();
                for (int i = 0; i < count; i++) {
                    if (!channel->mShown.test(i + 2)) {
                        continue;
                    }
                    const AttachPointState& point = model->mPoints[i];
                    Mat pose;
                    Quat(*(const Quat*)&point.mPose.mValues[0]).toMatrix(pose);
                    pose.setTranslation(Vec(*(const Vec*)&point.mPose.mValues[8]));
                    setModelMatrix(concatMatrices(matrix, pose), 0);
                    Vec scale(*(const Vec*)&point.mPose.mValues[4]);
                    float rad = point.mPose.mValues[11];
                    int sel = point.mPose.mValues[7] >= 0.5f;
                    drawLine(Vec(0.0f, 0.0f, 0.0f), Vec(scale.mX * 0.25f, 0.0f, 0.0f), Vec4(1.0f, 0.0f, 0.0f, 1.0f));
                    drawLine(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, scale.mY * 0.25f, 0.0f), Vec4(0.0f, 1.0f, 0.0f, 1.0f));
                    drawLine(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, 0.0f, scale.mZ * 0.25f), Vec4(0.0f, 0.0f, 1.0f, 1.0f));
                    if (rad > 0.0f) {
                        drawEllipsoid(Vec(0.0f, 0.0f, 0.0f), scale * rad, Vec4(0.0f, 1.0f, 1.0f, 1.0f));
                    }
                    label.format("%s%s", (const char*)point.mDef + point.mDef->mName, sel ? "*" : "");
                    addLabel(getLabels(), Vec(-0.25f, -0.25f, -0.25f), label.mText,
                                LabelColor(1.0f, 1.0f, 1.0f, 1.0f), g_modelMatrices);
                    drawLine(Vec(0.0f, 0.0f, 0.0f), Vec(-0.25f, -0.25f, -0.25f), Vec4(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }
            int line = model->getPointCount() + 2;
            int count = model->getJointCount();
            for (int joint = 0; count > joint; joint++) {
                const JointState& state = model->mJoints[joint];
                int parent = state.mDef->mParent;
                if (parent != -1) {
                    setModelMatrix(concatMatrices(model->mJoints[parent].mWorld, matrix), 0);
                } else {
                    setModelMatrix(matrix, 0);
                }
                Vec pos(state.mLocal.mValues[3][0], state.mLocal.mValues[3][1], state.mLocal.mValues[3][2]);
                Vec xAxis(state.mLocal.mValues[0][0], state.mLocal.mValues[0][1], state.mLocal.mValues[0][2]);
                Vec yAxis(state.mLocal.mValues[1][0], state.mLocal.mValues[1][1], state.mLocal.mValues[1][2]);
                Vec zAxis(state.mLocal.mValues[2][0], state.mLocal.mValues[2][1], state.mLocal.mValues[2][2]);
                if (channel->mShown.test(line + joint)) {
                    drawLine(pos, pos + xAxis * 0.1f, Vec4(1.0f, 0.0f, 0.0f, 1.0f));
                    drawLine(pos, pos + yAxis * 0.1f, Vec4(0.0f, 1.0f, 0.0f, 1.0f));
                    drawLine(pos, pos + zAxis * 0.1f, Vec4(0.0f, 0.0f, 1.0f, 1.0f));
                    addLabel(getLabels(), Vec(0.0f, 0.0f, -0.5f), (const char*)state.mDef + state.mDef->mName,
                                LabelColor(1.0f, 1.0f, 1.0f, 1.0f), g_modelMatrices);
                    drawLine(Vec(0.0f, 0.0f, 0.0f), Vec(0.0f, 0.0f, -0.5f), Vec4(0.5f, 0.5f, 1.0f, 1.0f));
                }
                if (state.mUsed && channel->mShown.test(1)) {
                    drawLine(Vec(0.0f, 0.0f, 0.0f), pos, Vec4(1.0f, 1.0f, 1.0f, 1.0f));
                }
            }
        }
        if ((what & 4) && channel->mShown.test(0)) {
            setModelMatrix(matrix, 0);
            model->draw(this, 1, 0, alpha, lod);
        }
    }
}

// 0x8012FB9C
ChannelEffect::~ChannelEffect()
{
}

// 0x8012FC04
Quat AnimatedModel::getRotation() const
{
    return mRotation;
}

// 0x8012FC30
AnimChannel* AnimatedModel::getChannels()
{
    return mChannels;
}

// 0x8012FC38
ModelSet* AnimatedModel::getModels()
{
    return &mModels;
}

// 0x8012FC40
const AABox* AnimatedModel::getRenderBounds()
{
    return &mBounds;
}

// 0x8012FC48
int AnimatedModel::isReflection()
{
    return 1;
}

// 0x8012FC50
int ChannelEffect::findBone(const char* name)
{
    return mModel->findBone(name);
}

// 0x8012FC74
void ChannelEffect::getBone(int bone, BoneInfo* out)
{
    mModel->getBone(bone, out);
}

// 0x8012FC98
void ChannelEffect::getMatrix(Mat& matrix)
{
    mOwner->fn_v22(matrix);
}

// 0x8012FCD0
// Running from the start
AnimatedModel::AnimatedModel() : mModels(g_sim->scheduler), mChannels(0), unk13C(0), mLastChannel(-1)
{
    start();
    Renderable::mRenderFlags = 5;
}

// 0x8012FD8C
AnimatedModel::~AnimatedModel()
{
    removeChannel(-1);
    removeEffects(-1);
    mModels.fn_8015A074(2);
}

// 0x8012FDFC
// In a cell, without following portals
void AnimatedModel::setPlacement(const Vec& pos, const Quat& rotation, void* zone)
{
    mRotation = rotation;
    placeThing(this, pos, (LevelCell*)zone);
    updateBounds();
}

// 0x8012FE5C
// In its own cell
void AnimatedModel::setPlacement(const Vec& pos, const Quat& rotation)
{
    setPlacement(pos, rotation, mZone);
}

// 0x8012FEBC
// Queues an animation on a channel (or all of them, -1); 0 if there is none
int AnimatedModel::queueAnimation(const char* name, int channel, int loop)
{
    void* res = findAnim(name, "animlist");
    if (!res) {
        return 0;
    }
    int queued = 0;
    for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
        if (channel == -1 || chan->mId == channel) {
            QueuedAnim* anim = (QueuedAnim*)operator new(sizeof(QueuedAnim));
            anim->mAnim = res;
            anim->mBlendTime = 0.0f;
            anim->mNext = 0;
            anim->mLoop = loop;
            QueuedAnim** link = &chan->mQueue;
            while (*link) {
                link = &(*link)->mNext;
            }
            *link = anim;
            queued = 1;
        }
    }
    return queued;
}

// 0x8012FFA4
// Queues a stop: the channel ends after the animations before it
int AnimatedModel::queueStop(int channel)
{
    int queued = 0;
    for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
        if (channel == -1 || chan->mId == channel) {
            QueuedAnim* anim = (QueuedAnim*)operator new(sizeof(QueuedAnim));
            anim->mAnim = 0;
            anim->mBlendTime = 0.0f;
            anim->mNext = 0;
            anim->mLoop = 0;
            QueuedAnim** link = &chan->mQueue;
            while (*link) {
                link = &(*link)->mNext;
            }
            *link = anim;
            if (chan->mState == 0) {
                chan->mState = 1;
            }
            queued = 1;
        }
    }
    return queued;
}

// 0x80130078
// With its queue and effects (-1: all)
void AnimatedModel::removeChannel(int channel)
{
    clearQueue(channel);
    removeEffects(channel);
    AnimChannel** link = &mChannels;
    while (*link) {
        if (channel == -1 || (*link)->mId == channel) {
            AnimChannel* chan = *link;
            *link = chan->mNext;
            mModels.removeModel(chan->mId);
            operator delete(chan);
        } else {
            link = &(*link)->mNext;
        }
    }
}

// 0x80130120
// And stops its animation
void AnimatedModel::clearQueue(int channel)
{
    for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
        if (channel == -1 || chan->mId == channel) {
            QueuedAnim* anim = chan->mQueue;
            while (anim) {
                QueuedAnim* next = anim->mNext;
                operator delete(anim);
                anim = next;
            }
            chan->mQueue = 0;
            chan->mPlaying = 0;
            chan->mState = 0;
            mModels.playAnim(chan->mId, 0, 0);
        }
    }
}

// 0x801301D0
void AnimatedModel::removeEffects(int channel)
{
    for (AnimChannel* chan = mChannels; chan; chan = chan->mNext) {
        if (channel == -1 || chan->mId == channel) {
            ChannelEffect* effect = chan->mEffects;
            while (effect) {
                ChannelEffect* next = effect->mNext;
                delete effect;
                effect = next;
            }
            chan->mEffects = 0;
        }
    }
}

// 0x80130278
// Formats into a 0x40-byte name (unused)
static void formatName(char* name, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(name, 0x40, fmt, args);
    name[0x3F] = 0;
}

// 0x8013032C
void AnimatedModel::fn_v22(Mat& matrix)
{
    mRotation.toMatrix(matrix);
    matrix.setTranslation(Thing::mPosition);
}

// A resource of a type, loading the level's mission resources ('minf') if it isn't there yet
// A self-relative offset: the address it points to
static inline const char* relPointer(const void* ptr)
{
    return (const char*)ptr + *(const int*)ptr;
}

// 0x8013037C
void* findBody(const char* name, const char* list)
{
    void* body = findResource(name, FOURCC('b', 'o', 'd', 'y'), 0);
    if (!body) {
        void* missions = findResource(list, FOURCC('m', 'i', 'n', 'f'), 0);
        if (missions) {
            int* entry = (int*)findInList((char*)missions, name);
            if (entry) {
                addPermanentFile(relPointer(relPointer(entry + 1)));
                body = findResource(name, FOURCC('b', 'o', 'd', 'y'), 0);
            }
        }
    }
    return body;
}

// 0x8013044C
void* findAnim(const char* name, const char* list)
{
    void* anim = findResource(name, FOURCC('b', 'a', 'n', 'm'), 0);
    if (!anim) {
        void* missions = findResource(list, FOURCC('m', 'i', 'n', 'f'), 0);
        if (missions) {
            int* entry = (int*)findInList((char*)missions, name);
            if (entry) {
                addPermanentFile(relPointer(relPointer(entry + 1)));
                anim = findResource(name, FOURCC('b', 'a', 'n', 'm'), 0);
            }
        }
    }
    return anim;
}
