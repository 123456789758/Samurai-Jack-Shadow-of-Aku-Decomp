#line 2 "c:/ad/jack/src/elem/mud/platformnode.cpp"
// The "platform" node (the type name, elem/mud/unk_801055C0.cpp): makes a platform
// (elem/mud/platform.cpp) from its surfaces, keeps it at the node's transform and turns what
// touches the platform into attributes (touched/left pulses, contact values).
#include "elem/macros.h"
#include <new>
#include "elem/mud/unk_800FCEF8.h"
#include "elem/mud/platform.h"
#include "elem/bent/unk_80180B00.h"
#include "elem/twig/restype.h"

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
void* fn_800625BC(const char* name, ResourceSet* fileSet);  // a 'surf' resource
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

    void fn_801294D8();  // sends the collision settings
    void fn_80129668(int slot, const void* texture);  // sets a texture slot of every surface
    const void* fn_80129798(int slot);  // the first surface's

    // (0x00 FollowerNode; 0x24 PlatformListener, its vtable; 0x28 Task, its vtable at 0x3C)
    /* 0x40 */ LocalRef<Platform> mPlatform;
    /* 0x48 */ LocalRef<RefList> mDrawZone;
    /* 0x50 */ unsigned long mOutputFlags;  // 1: outputs 3/4 read, 2: 6-8, 4: 1
    /* 0x54 */ unsigned long mReactMask;  // the things it reacts to
    /* 0x58 */ unsigned long mLeftEndFrame;  // when attribute 2 (left) goes back to 0
    /* 0x5C */ unsigned long mTouchedEndFrame;  // when attribute 1 (touched) goes back to 0
};

// The platform
static inline Platform* getPlatform(const PlatformNode* const& node)
{
    return node->mPlatform.get();
}

// The timer manager
static inline TaskManager* nodeManager(const PlatformNode* node)
{
    return node->getManager();
}

// The current frame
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

// A count in the node's data
static inline int readCount(const char* data, int offset)
{
    return *(const int*)(data + offset);
}

// A surface's i-th texture slot
static inline int* textureSlot(char* surface, int slot)
{
    return (int*)(surface + slot * 0x78 + 0x58);
}

// A part of the node's data
static inline const char* getPart(const char* def, int part)
{
    return relPointer(def + 0x24) + part * 0x44;
}

// A surface of a part
static inline const char* getPartSurface(const char* part, int index)
{
    return relPointer(relPointer(part + 0x40) + (index << 3));
}

// What a surface was loaded as
static inline char* getLoadedSurface(const PlatformNode* node, const char* surf)
{
    const PointerRemap& remap = node->Node::mGraph->mRemap;
    return (char*)remapPointer(remap, relPointerOrNull(surf + 4));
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

int PlatformNode::init(NodeInitContext* ctx)
{
    // NON-MATCHING: an if/else is laid out the other way round; 75 of 236 instructions differ (ours
    // has 21 fewer), starting before the call to __14Class_80181E2CPCciT1.
    CallScope scope("c:/ad/jack/src/elem/mud/platformnode.cpp", 44, "init");
    if (FollowerNode::init(ctx) == 0) {
        return 0;
    }
    NodeGraph* g = Node::mGraph;
    setManager(g->Task::mManager);
    setPriority(g->getPriority());
    const char* t = (const char*)mDef;
    mReactMask = parseCollisionGroups(relPointer(t + 0x30));
    mDrawZone.attach(*(RefList**)ctx);
    if (*(const int*)(t + 0x20) || relPointerOrNull(t + 0x28)) {
        PlatformDesc p;
        p.mName = relPointer(t + 0x34);
        p.mListener = this;
        p.mPartCount = *(const int*)(t + 0x20);
        p.mParts = relPointer(t + 0x24);
        p.mCollideMask = parseCollisionGroups(relPointer(t + 0x2C));
        p.mMesh = (const Terrain*)relPointerOrNull(t + 0x28);
        p.mInInstance = g->asEffectGraph() != 0;
        p.mAllocator = *(VAllocator**)(g->mAttributes + 4);
        Platform* plat = Platform::create(&p);
        mPlatform.attach(plat ? plat : 0);
        if (!getPlatform(this)) {
            return 0;
        }
        getPlatform(this)->setDrawZone(mDrawZone.mList);
        getPlatform(this)->fn_801284C0(getWorldScale());
        getPlatform(this)->fn_80128440(Node::mAttributes[9]);
        getPlatform(this)->fn_80128408(Node::mAttributes[25]);
        if (p.mInInstance) {
            getPlatform(this)->setCells((const char*)ctx + 8);
        }
        fn_801294D8();
    }
    float* a = Node::mAttributes;
    a[1] = a[2] = a[3] = a[4] = a[6] = a[7] = a[8] = 0.0f;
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
        fn_80149CAC_inline(getPlatform(this), mOutputFlags);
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
        float* a = Node::mAttributes;
        getPlatform(this)->fn_80128220(a[12], a[13], a[14], a[11]);
    }
    if (flags & 1) {
        getPlatform(this)->fn_801284C0(getWorldScale());
    }
    if (flags & 0x200) {
        getPlatform(this)->fn_80128440(Node::mAttributes[9]);
    }
    if (flags & 0x2000000) {
        getPlatform(this)->fn_80128408(Node::mAttributes[25]);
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
        fn_801294D8();
    }
}

void PlatformNode::fn_801294D8()
{
    // NON-MATCHING: 26 of 100 instructions differ (ours has 6 fewer).
    SurfaceInfo p;
    p.mFlags = 0xC000;
    p.mName = relPointer((const char*)mDef + 0x34);
    if (Node::mAttributes[10] != 0.0f) {
        p.mFlags = 0xC010;
    }
    if (Node::mAttributes[19] != 0.0f) {
        p.mFlags |= 1;
    }
    if (Node::mAttributes[20] != 0.0f) {
        p.mFlags |= 8;
    }
    p.mSpeed.mX = Node::mAttributes[21];
    p.mSpeed.mY = Node::mAttributes[22];
    p.mSpeed.mZ = Node::mAttributes[23];
    if (!(p.mFlags & 0x10)) {
        if ((p.mFlags & 8) || (mOutputFlags & 4) || *p.mName) {
            p.mFlags |= 0x20;
        }
    }
    if (p.mFlags & 0x10) {
        p.mFlags |= 0x40;
    }
    if (getPlatform(this)) {
        getPlatform(this)->setSurface(&p);
        getPlatform(this)->mTurnSpeed = Node::mAttributes[24];
    }
}

void PlatformNode::fn_80129668(int i, const void* v)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; an if/else is laid out the
    // other way round; 60 of 76 instructions differ (ours has 4 fewer), starting before the call to
    // remapPointer.
    const char* t = (const char*)mDef;
    for (int k = 0; k < readCount(t, 0x20); k++) {
        const char* part = getPart(t, k);
        for (int j = 0; j < readCount(part, 0x3C); j++) {
            char* s = getLoadedSurface(this, getPartSurface(part, j));
            if (0 <= i && i < readCount(s, 0x54)) {
                int* f = textureSlot(s, i);
                f[0] = 0;
                setRelative(&f[1], v);
            }
        }
    }
}

const void* PlatformNode::fn_80129798(int i)
{
    // NON-MATCHING: an if/else is laid out the other way round; 40 of 61 instructions differ (ours
    // has 4 fewer), starting before the call to remapPointer.
    const char* t = (const char*)mDef;
    if (*(const int*)(t + 0x20)) {
        const char* part = getPart(t, 0);
        if (!*(const int*)(part + 0x3C)) {
            return 0;
        }
        char* s = getLoadedSurface(this, getPartSurface(part, 0));
        if (i < 0 || i >= *(int*)(s + 0x54)) {
            return 0;
        }
        int* f = textureSlot(s, i);
        if (f[0]) {
            return fn_800625BC(relPointer(&f[1]), 0);
        }
        return relPointerOrNull(&f[1]);
    }
    return 0;
}

void PlatformNode::fn_v01(const PlatformEvent* e)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 25 of 134 instructions differ
    // (ours has 1 fewer), starting before the call to fn_8015A568.
    switch (e->unk0) {
    case 0:
        setAttribute(3, (float)fn_8015A568(e));
        setAttribute(4, e->unk8);
        return;
    case 1:
        setAttribute(6, (float)e->unk10.i);
        setAttribute(7, e->unk8);
        setAttribute(8, e->unkC.f);
        return;
    case 2:
        if (!(e->unk4->mFlags & mReactMask)) {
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
        setAttribute(0x10, e->unk8);
        setAttribute(0x11, e->unkC.f);
        setAttribute(0x12, e->unk10.f);
        setAttribute(0xF, e->unk14);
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
    return relPointer((const char*)mDef + 0x34);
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
