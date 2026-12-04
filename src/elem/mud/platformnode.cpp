#line 2 "c:/ad/jack/src/elem/mud/platformnode.cpp"
// The "platform" node (the type name, elem/mud/noderegistry.cpp): makes a platform
// (elem/mud/platform.cpp) from its surfaces, keeps it at the node's transform and turns what
// touches the platform into attributes (touched/left pulses, contact values).
#include "elem/macros.h"
#include <new>
#include <stddef.h>
#include "elem/mud/transform.h"
#include "elem/mud/platform.h"
#include "elem/bent/scope.h"
#include "elem/twig/restype.h"
#include "elem/mud/material.h"
#include "elem/mud/nodeinitcontext.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class ResourceSet;

unsigned long parseCollisionGroups(const char* names);  // a mask from names
void* findTexture(const char* name, ResourceSet* fileSet);  // a 'surf' resource
int fn_8015A568(const PlatformEvent* event);
void* findResource(const char* name, unsigned long tag, ResourceSet* set);

// A self-relative pointer (the node data's)
static inline const char* relPointer(const void* ptr)
{
    return (const char*)ptr + *(const int*)ptr;
}

// A self-relative pointer where 1 is null
static inline const char* relPointerOrNull(const void* ptr)
{
    if (1 == *(const int*)ptr) {
        return 0;
    }
    return (const char*)ptr + *(const int*)ptr;
}

// A reference to something that keeps a list of what refers to it (like WeakRef)
template <class T>
class LocalRef : public RefLink {
public:
    LocalRef()
    {
        mList = 0;
        mNext = 0;
    }
    ~LocalRef()
    {
        if (mList != 0) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
    }
    void attach(RefList* list)  // to the list's owner
    {
        if (mList) {
            RefLink** link = (RefLink**)mList;
            while (*link != this) {
                link = &(*link)->mNext;
            }
            *link = mNext;
        }
        if (list) {
            mList = list;
            mNext = list->mFirst;
            list->mFirst = this;
        } else {
            mList = 0;
            mNext = 0;
        }
    }
    T* get() const { return static_cast<T*>(mList); }
};

void deletePlatform(VAllocator* allocator, Platform* platform);

class PlatformNode : public FollowerNode, public PlatformListener, public Task {
public:
    PlatformNode();
    virtual ~PlatformNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual void setCells(const void* arg);
    virtual int asPlatformNode();
    virtual const char* getSurfaceName();  // nodemenu.cpp shows it as the "GroundType"

    virtual void fn_v01(const PlatformEvent* event);
    virtual void update();

    void updateSurface();  // sends the collision settings
    void setTextureSlot(int slot, const void* texture);  // sets a texture slot of every surface
    const void* getTextureSlot(int slot);  // the first surface's

    // (0x00 FollowerNode; 0x24 PlatformListener, its vtable; 0x28 Task, its vtable at 0x3C)
    /* 0x40 */ LocalRef<Platform> mPlatform;
    /* 0x48 */ LocalRef<RefList> mDrawZone;
    /* 0x50 */ unsigned long mOutputFlags;  // 1: outputs 3/4 read, 2: 6-8, 4: 1
    /* 0x54 */ unsigned long mReactMask;  // the things it reacts to
    /* 0x58 */ unsigned long mLeftEndFrame;  // when attribute 2 (left) goes back to 0
    /* 0x5C */ unsigned long mTouchedEndFrame;  // when attribute 1 (touched) goes back to 0
};

static inline Platform* getPlatform(const PlatformNode* const& node)
{
    return node->mPlatform.get();
}

// The timer manager
static inline TaskManager* nodeManager(const PlatformNode* node)
{
    return node->getManager();
}

static inline unsigned long currentFrame(const PlatformNode* node)
{
    return nodeManager(node)->mFrame;
}

// Runs the task next frame
static inline void scheduleForNextFrame(Task* task)
{
    task->mFrame = task->getManager()->mFrame + 1;
    task->linkBefore(&task->getManager()->mFrameLists[task->mFrame & 63]);
}

// The node's data
struct PlatformNodeDef {
    /* 0x00 */ char unk0[0x20];  // the NodeDef (elem/mud/nodegraph.h)
    /* 0x20 */ int mPartCount;
    /* 0x24 */ int mParts;  // self-relative: mPartCount sectors (SectorDef, elem/mud/sector.h)
    /* 0x28 */ int mMesh;  // self-relative or 1: the collision mesh (a Terrain)
    /* 0x2C */ int mCollideGroups;  // self-relative: the names of the groups it collides with
    /* 0x30 */ int mReactGroups;  // self-relative: the names of the groups that touch it
    /* 0x34 */ int mSurfaceName;  // self-relative
};

// A count in the node's data
static inline int readCount(const int& count)
{
    return count;
}

// A material's i-th layer (the index added before the array's offset, as the original adds them)
static inline MaterialLayer* getLayer(MaterialDef* material, int i)
{
    return (MaterialLayer*)((char*)material + i * sizeof(MaterialLayer) + offsetof(MaterialDef, mLayers));
}

// A part of the platform
static inline const SectorDef* getPart(const PlatformNodeDef* def, int part)
{
    return (const SectorDef*)relPointer(&def->mParts) + part;
}

// A detail level of a part
static inline const DetailLevelData* getPartLevel(const SectorDef* part, int index)
{
    // (each 8-byte DetailLevelDef starts with mData; the original shifts the index)
    return (const DetailLevelData*)relPointer(relPointer(&part->mDetailLevels.mOffset) + (index << 3));
}

// What a detail level's material was loaded as
static inline MaterialDef* getLoadedMaterial(const PlatformNode* node, const DetailLevelData* level)
{
    const PointerRemap& remap = node->Node::mGraph->mRemap;
    return (MaterialDef*)remapPointer(remap, relPointerOrNull(&level->mMaterial));
}

// Sets a self-relative pointer (1 for null)
static inline void setRelative(int* ptr, const void* target)
{
    if (target) {
        *ptr = (const char*)target - (const char*)ptr;
    } else {
        *ptr = 1;
    }
}

// 0x80128BC0
PlatformNode::~PlatformNode()
{
    if (getPlatform(this)) {
        deletePlatform(getPlatform(this)->mAllocator, getPlatform(this));
    }
}

// 0x80128CE0
int PlatformNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: an if/else is laid out the other way round; 75 of 236 instructions differ (ours
    // has 21 fewer), starting before the call to __14Class_80181E2CPCciT1.
    CallScope scope("c:/ad/jack/src/elem/mud/platformnode.cpp", 44, "init");
    if (FollowerNode::init(ctx) == 0) {
        return 0;
    }
    NodeGraph* graph = Node::mGraph;
    setManager(graph->Task::mManager);
    setPriority(graph->getPriority());
    const PlatformNodeDef* def = (const PlatformNodeDef*)mDef;
    mReactMask = parseCollisionGroups(relPointer(&def->mReactGroups));
    mDrawZone.attach((RefList*)ctx->mParent);
    if (def->mPartCount || relPointerOrNull(&def->mMesh)) {
        PlatformDesc desc;
        desc.mName = relPointer(&def->mSurfaceName);
        desc.mListener = this;
        desc.mPartCount = def->mPartCount;
        desc.mParts = (const SectorDef*)relPointer(&def->mParts);
        desc.mCollideMask = parseCollisionGroups(relPointer(&def->mCollideGroups));
        desc.mMesh = (const Terrain*)relPointerOrNull(&def->mMesh);
        desc.mInInstance = graph->asEffectGraph() != 0;
        // the graph's fifth attribute value, read as a pointer (the original does that; what puts an
        // allocator there is unknown)
        desc.mAllocator = *(VAllocator**)(graph->mAttributes + 4);
        Platform* plat = Platform::create(&desc);
        mPlatform.attach(plat ? plat : 0);
        if (!getPlatform(this)) {
            return 0;
        }
        getPlatform(this)->setDrawZone(mDrawZone.mList);
        getPlatform(this)->setFadeLevel(getWorldScale());
        getPlatform(this)->setAlphaLevel(Node::mAttributes[9]);
        getPlatform(this)->setAttribute25(Node::mAttributes[25]);
        if (desc.mInInstance) {
            getPlatform(this)->setCells(&ctx->mCells);
        }
        updateSurface();
    }
    float* attrs = Node::mAttributes;
    attrs[1] = attrs[2] = attrs[3] = attrs[4] = attrs[6] = attrs[7] = attrs[8] = 0.0f;
    return 1;
}

// 0x80129090
// Which outputs are read decides what the platform reports
int PlatformNode::postInit(NodeInitContext* ctx)
{
    if (!FollowerNode::postInit(ctx)) {
        return 0;
    }
    if (getPlatform(this)) {
        getPlatform(this)->remapPointers(Node::mGraph->mRemap, 0);
        if (hasOutput(3) || hasOutput(4)) {
            mOutputFlags |= 1;
        }
        if (hasOutput(6) || hasOutput(7) || hasOutput(8)) {
            mOutputFlags |= 2;
        }
        if (hasOutput(1)) {
            mOutputFlags |= 4;
        }
        addFlags2(getPlatform(this), mOutputFlags);
        if (hasOutput(2)) {
            Platform* platform = getPlatform(this);
            platform->setFlags(platform->mFlags | 0x10000000);
        }
    }
    return 1;
}

// 0x801291FC
// Ends the touched and left pulses
void PlatformNode::update()
{
    if (mTouchedEndFrame && mTouchedEndFrame <= currentFrame(this)) {
        setAttribute(1, 0.0f);
        mTouchedEndFrame = 0;
    }
    if (mLeftEndFrame && mLeftEndFrame <= currentFrame(this)) {
        setAttribute(2, 0.0f);
        mLeftEndFrame = 0;
    }
    if (mTouchedEndFrame || mLeftEndFrame) {
        scheduleForNextFrame(this);
    }
}

// 0x801292E4
void PlatformNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 13 of 126 instructions differ (ours has 1 more), starting before the call to
    // FollowerNode::getWorldScale.
    if (!getPlatform(this)) {
        return;
    }
    if (flags & 0x40000000) {
        getPlatform(this)->setMatrix(getFollowedMatrix());
    }
    if (!(flags & ~0x40000000)) {
        return;
    }
    if (flags & 0x7800) {
        float* attrs = Node::mAttributes;
        getPlatform(this)->fn_80128220(attrs[12], attrs[13], attrs[14], attrs[11]);
    }
    if (flags & 1) {
        getPlatform(this)->setFadeLevel(getWorldScale());
    }
    if (flags & 0x200) {
        getPlatform(this)->setAlphaLevel(Node::mAttributes[9]);
    }
    if (flags & 0x2000000) {
        getPlatform(this)->setAttribute25(Node::mAttributes[25]);
    }
    if (mOutputFlags && (flags & 0x20)) {
        if (Node::mAttributes[5] != 0.0f) {
            getPlatform(this)->mFlags2 |= mOutputFlags & 2;
        } else {
            getPlatform(this)->mFlags2 &= ~2;
            Node::mAttributes[7] = 0.0f;
            Node::mAttributes[8] = 0.0f;
            Node::mAttributes[6] = 0.0f;
        }
    }
    if (flags & 0x1F80400) {
        updateSurface();
    }
}

// 0x801294D8
void PlatformNode::updateSurface()
{
    SurfaceInfo surface(0xC000);
    surface.mName = relPointer(&((const PlatformNodeDef*)mDef)->mSurfaceName);
    if (Node::mAttributes[10] != 0.0f) {
        surface.mFlags |= 0x10;
    }
    if (Node::mAttributes[19] != 0.0f) {
        surface.mFlags |= 1;
    }
    if (Node::mAttributes[20] != 0.0f) {
        surface.mFlags |= 8;
    }
    surface.mSpeed.mX = Node::mAttributes[21];
    surface.mSpeed.mY = Node::mAttributes[22];
    surface.mSpeed.mZ = Node::mAttributes[23];
    if (!(surface.mFlags & 0x10)) {
        if ((surface.mFlags & 8) || (mOutputFlags & 4) || *surface.mName) {
            surface.mFlags |= 0x20;
        }
    }
    if (surface.mFlags & 0x10) {
        surface.mFlags |= 0x40;
    }
    if (getPlatform(this)) {
        getPlatform(this)->setSurface(&surface);
        getPlatform(this)->mTurnSpeed = Node::mAttributes[24];
    }
}

// 0x80129668
void PlatformNode::setTextureSlot(int i, const void* texture)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; an if/else is laid out the
    // other way round; 60 of 76 instructions differ (ours has 4 fewer), starting before the call to
    // remapPointer.
    const PlatformNodeDef* def = (const PlatformNodeDef*)mDef;
    for (int partIndex = 0; partIndex < readCount(def->mPartCount); partIndex++) {
        const SectorDef* part = getPart(def, partIndex);
        for (int levelIndex = 0; levelIndex < readCount(part->mDetailLevels.mCount); levelIndex++) {
            MaterialDef* material = getLoadedMaterial(this, getPartLevel(part, levelIndex));
            if (0 <= i && i < readCount(material->mLayerCount)) {
                MaterialLayer* layer = getLayer(material, i);
                layer->mByName = 0;
                setRelative(&layer->mTexture.mOffset, texture);
            }
        }
    }
}

// 0x80129798
const void* PlatformNode::getTextureSlot(int i)
{
    // NON-MATCHING: an if/else is laid out the other way round; 40 of 61 instructions differ (ours
    // has 4 fewer), starting before the call to remapPointer.
    const PlatformNodeDef* def = (const PlatformNodeDef*)mDef;
    if (def->mPartCount) {
        const SectorDef* part = getPart(def, 0);
        if (!part->mDetailLevels.mCount) {
            return 0;
        }
        MaterialDef* material = getLoadedMaterial(this, getPartLevel(part, 0));
        if (i < 0 || i >= material->mLayerCount) {
            return 0;
        }
        MaterialLayer* layer = getLayer(material, i);
        if (layer->mByName) {
            return findTexture(relPointer(&layer->mTexture), 0);
        }
        return relPointerOrNull(&layer->mTexture);
    }
    return 0;
}

// 0x8012988C
void PlatformNode::fn_v01(const PlatformEvent* event)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 25 of 134 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8015A568.
    switch (event->mType) {
    case 0:
        setAttribute(3, (float)fn_8015A568(event));
        setAttribute(4, event->unk8);
        return;
    case 1:
        setAttribute(6, (float)event->unk10.i);
        setAttribute(7, event->unk8);
        setAttribute(8, event->unkC.f);
        return;
    case 2:
        if (!(event->mThing->mFlags & mReactMask)) {
            return;
        }
        setAttribute(1, 1.0f);
        mTouchedEndFrame = currentFrame(this) + 1;
        scheduleNextFrameIfIdle(this);
        return;
    case 3:
        setAttribute(2, 1.0f);
        mLeftEndFrame = currentFrame(this) + 1;
        scheduleNextFrameIfIdle(this);
        return;
    case 12:
        setAttribute(0x10, event->unk8);
        setAttribute(0x11, event->unkC.f);
        setAttribute(0x12, event->unk10.f);
        setAttribute(0xF, event->unk14);
        return;
    }
}

// 0x80129BAC
int PlatformNode::asPlatformNode()
{
    // a bare blr: returns this
}

// 0x80129BB0
PlatformNode::PlatformNode()
{
    mOutputFlags = 0;
    mLeftEndFrame = 0;
    mTouchedEndFrame = 0;
}

// 0x80129C3C
void PlatformNode::setCells(const void* arg)
{
    if (getPlatform(this)) {
        getPlatform(this)->setCells(arg);
    }
}

// 0x80129C84
const char* PlatformNode::getSurfaceName()
{
    return relPointer(&((const PlatformNodeDef*)mDef)->mSurfaceName);
}

// 0x80129C98
void deletePlatform(VAllocator* allocator, Platform* platform)
{
    if (platform) {
        platform->~Platform();
        allocator->deallocate(platform);
    }
}

// 0x80129D04
// The 'surf' lookup (an unreferenced copy)
void* fn_80129D04(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

#include "elem/unk_static48.h"
