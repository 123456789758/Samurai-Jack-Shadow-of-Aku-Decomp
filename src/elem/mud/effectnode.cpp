#line 2 "c:/ad/jack/src/elem/mud/effectnode.cpp"
// The "effect" node, which runs an effect (an effect graph and its sound) while its scale is set,
// and the "effectControl" node an effect graph uses to stop itself (the type names,
// elem/mud/noderegistry.cpp).
#include "elem/macros.h"
#include <new>
#include <stdarg.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/nodes.h"
#include "elem/mud/nodeinitcontext.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/levelrequest.h"
#include "elem/unk_nodealloc.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

class ResourceSet;
void* findNodeResource(const char* name, ResourceSet* fileSet);  // a 'node' resource
void* findSound(const char* name, ResourceSet* fileSet);  // a 'wave' resource
void formatFilePath(char* buf, const char* fmt, ...);
void* findResource(const char* name, unsigned long tag, ResourceSet* fileSet);
void transformPoint4(const Mat& matrix, const Vec& in, Vec4& out);
CellList getNodeCells(Node* node);  // the node's cells

// The effect node's part of its NodeDef
struct EffectNodeDef {
    /* 0x00 */ char unk0[0x28];  // the NodeDef
    /* 0x28 */ int mEffectName;  // self-relative
};

// CallScope (elem/bent): a profiling scope
class CallScope {
public:
    CallScope(const char* file, int line, const char* func);
    ~CallScope();

    /* 0x00 */ char unk0[0x18];
};

class EffectNode : public FollowerNode, public EffectHost {
public:
    EffectNode();
    virtual ~EffectNode();
    virtual int init(NodeInitContext* ctx);
    virtual int postInit(NodeInitContext* ctx);
    virtual void saveState(std::vector<char>& out);
    virtual int loadState(ReadCursor& in);
    virtual void updateNode(unsigned long flags);
    virtual int asEffectNode();

    virtual void getMatrix(Mat& matrix);  // its followed matrix, moved by attributes 1-3
    virtual void fn_v02(CellList& out);  // the cells
    virtual void getControls(float* controls);  // attributes 11-20
    virtual void setControls(const float* controls);  // attributes 21-30
    virtual int findBone(const char* name);
    virtual void getBone(int bone, BoneInfo* out);

    // (0x00 FollowerNode, its vtable at 0x18; 0x24 EffectHost, its vtable at 0x28)
    /* 0x2C */ const char* mEffectName;
    /* 0x30 */ EffectHandle mEffect;
    /* 0x3C */ void* mGraphResource;
    /* 0x40 */ void* mSound;  // "<name>_sfx"
    /* 0x44 */ WeakRef<EffectHost> mParent;  // the graph's parent, if the graph is an effect graph
    /* 0x4C */ int mRunningRead;  // an output reads attribute 8 (running)
    /* 0x50 */ int mActive;  // attribute 4 set and the scale nonzero
    /* 0x54 */ int mEnabled;  // saved
};

// 0x80157DC8
int EffectNode::init(NodeInitContext* ctx)
{
    if (!FollowerNode::init(ctx)) {
        return 0;
    }
    const int* name = &((const EffectNodeDef*)mDef)->mEffectName;
    mEffectName = (const char*)name + *name;
    if (!mEffectName) {
        return 0;
    }
    mGraphResource = findNodeResource(mEffectName, 0);
    PathBuffer sfx;
    formatFilePath(sfx.mText, "%s_sfx", mEffectName);
    mSound = findSound(sfx.mText, 0);
    mParent.attach(&((EffectHost*)ctx->mParent)->mChildren);
    return 1;
}

// 0x80157ED0
void EffectNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: 15 of 236 instructions differ, starting before the call to
    // EffectHandle::start.
    CallScope scope("c:/ad/jack/src/elem/mud/effectnode.cpp", 65, "updateNode");
    if (!mEnabled) {
        return;
    }
    if (flags & 0x11) {
        int on = 0;
        if (mAttributes[4] != 0.0f) {
            on = getWorldScale() != 0.0f;
        }
        int changed = mActive != on;
        mActive = on;
        if (!changed) {
            return;
        }
        if (on) {
            unsigned long followFlag = mAttributes[9] != 0.0f;
            if (mAttributes[10] != 0.0f) {
                followFlag |= 2;
            }
            if ((void**)Node::mGraph->mAllocator == g_sim->mLevelAllocator) {
                followFlag |= 8;
            }
            if (!mGraphResource) {
                mGraphResource = findNodeResource(mEffectName, 0);
            }
            if (!mSound) {
                char buf[0x104];
                buf[0] = 0;
                formatFilePath(buf, "%s_sfx", mEffectName);
                mSound = findSound(buf, 0);
            }
            if (mGraphResource || mSound) {
                CellList cells = getNodeCells(this);
                mEffect.start(mGraphResource, mSound, &cells, followFlag, this, 0, g_sim->scheduler,
                                 Node::mGraph->mPriority);
            }
            markDirty(0x60);
            if (!mEffect.isEmpty()) {
                mAttributes[7] += 1.0f;
                if (mRunningRead) {
                    mAttributes[8] = 1.0f;
                }
            }
        } else {
            if (!mEffect.isEmpty()) {
                mEffect.release();
            }
        }
    }
    if (!mEffect.isEmpty()) {
        if ((flags & 0x20) && mAttributes[5] != 0.0f) {
            mEffect.stop(0);
        }
        if ((flags & 0x40) && mAttributes[6] != 0.0f) {
            mEffect.detach();
        }
    }
    if (mRunningRead && mAttributes[8] != 0.0f) {
        if (mEffect.isEmpty()) {
            mAttributes[8] = 0.0f;
        } else {
            markDirty(0x80000000);
        }
    }
}

// 0x80158280
void EffectNode::fn_v02(CellList& out)
{
    CellList cells = getNodeCells(this);
    out = cells;
}

// 0x80158348
// Saves whether it is enabled: not once its effect has ended
void EffectNode::saveState(std::vector<char>& out)
{
    if (mEffect.isEmpty()) {
        mEnabled = 0;
    }
    FollowerNode::saveState(out);
    out.insert(out.end(), (char*)&mEnabled, (char*)(&mEnabled + 1));
}

// The effect control node: stops its graph (attribute 2, or 0 and 1), detaches it from its parent
// (3), and passes attributes 14-23 to the parent's controls
class EffectControlNode : public Node {
public:
    // 0x80158904: the implicit destructor
    EffectControlNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);
    virtual int asEffectControl();
};

// 0x801584E4
void EffectControlNode::updateNode(unsigned long flags)
{
    float* attrs = mAttributes;
    if (attrs[2] != 0.0f || (attrs[0] != 0.0f && attrs[1] != 0.0f)) {
        mGraph->setFlags(1);
    }
    if ((flags & 8) && mAttributes[3] != 0.0f) {
        EffectGraph* graph = (EffectGraph*)mGraph->asEffectGraph();
        if (graph) {
            graph->setParent(0);
        }
    }
    if (flags & 0xFFC000) {
        EffectGraph* graph = (EffectGraph*)mGraph->asEffectGraph();
        if (graph) {
            EffectHost* parent = (EffectHost*)graph->parentRef.mList;
            if (parent) {
                float controls[10];
                const float* src = mAttributes + 14;
                for (int i = 0; i < 10; i++) {
                    controls[i] = src[i];
                }
                parent->setControls(controls);
            }
        }
    }
}

// 0x801588FC
// Empty, unreferenced
void fn_801588FC()
{
}

// 0x80158900
int EffectNode::asEffectNode()
{
    // a bare blr: returns this
}

// 0x80158924
int EffectControlNode::asEffectControl()
{
    return (int)this;
}

// 0x80158928
EffectNode::EffectNode() : mEffectName(0), mRunningRead(0), mActive(0), mEnabled(1)
{
}

// 0x801589A0
EffectNode::~EffectNode()
{
}

// 0x80158A4C
// Formats into a 0x104-byte path (unused)
static void formatPath(char* path, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(path, 0x104, fmt, args);
    path[0x103] = 0;
}

// 0x80158B00
// Whether an output reads attribute 8
int EffectNode::postInit(NodeInitContext* ctx)
{
    if (!FollowerNode::postInit(ctx)) {
        return 0;
    }
    mRunningRead = hasOutput(8);
    return 1;
}

// 0x80158B4C
// A bone of the effect graph (1..), or of the parent (0x10000..)
int EffectNode::findBone(const char* name)
{
    Node* node = (Node*)Node::mGraph->findTransformNode(name);
    if (node) {
        return (unsigned short)node->mIndex + 1;
    }
    EffectHost* parent = (EffectHost*)mParent.mList;
    if (parent) {
        int bone = parent->findBone(name);
        return bone > 0 ? bone + 0x10000 : 0;
    }
    return 0;
}

// 0x80158BD8
void EffectNode::getBone(int bone, BoneInfo* out)
{
    if (bone <= 0) {
        return;
    }
    if (bone < 0x10000) {
        TransformNode* transformNode = Node::mGraph->getNode(bone - 1)->asTransformNode();
        if (transformNode) {
            transformNode->saveBone(out);
        }
    } else {
        EffectHost* parent = (EffectHost*)mParent.mList;
        if (parent) {
            parent->getBone(bone - 0x10000, out);
        }
    }
}

// 0x80158C7C
void EffectNode::getMatrix(Mat& matrix)
{
    // NON-MATCHING: the original fills the vector at 0x8(r1) frame-relative and passes its address
    // straight in r4; ours fills it through the copy constructor's this (r8)
    matrix = getFollowedMatrix();
    Vec pos(*(const Vec*)(mAttributes + 1));
    transformPoint4(matrix, pos, *(Vec4*)matrix.mValues[3]);
}

// 0x80158D44
void EffectNode::getControls(float* controls)
{
    for (int i = 11; i < 21; i++) {
        *controls++ = mAttributes[i];
    }
}

// 0x80158D6C
void EffectNode::setControls(const float* controls)
{
    for (int i = 0; i < 10; i++) {
        setAttribute(i + 0x15, *controls++);
    }
    markDirty(0x80000000);
}

// Reads up to size bytes and returns how many it read (elem/mud/nodegraph.cpp has a copy)
static inline unsigned long readBytes(ReadCursor& in, void* dest, unsigned long size)
{
    unsigned long count = size;
    if (count > (unsigned long)(in.mEnd - in.mPos)) {
        count = in.mEnd - in.mPos;
    }
    char* out = (char*)dest;
    const char* end = in.mPos + count;
    while (in.mPos < end) {
        *out++ = *in.mPos++;
    }
    return count;
}

// 0x80158DFC
int EffectNode::loadState(ReadCursor& in)
{
    int loaded = FollowerNode::loadState(in);
    return readBytes(in, &mEnabled, 4) == 4 && loaded;
}

// 0x80158E94
EffectControlNode::EffectControlNode()
{
}

// 0x80158ED0
int EffectControlNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    return 1;
}

// 0x80158F28
// The resource lookups (unreferenced copies)
void* fn_80158F28(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('n', 'o', 'd', 'e'), fileSet);
}

// 0x80158F54
void* fn_80158F54(const char* name, ResourceSet* fileSet)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), fileSet);
}

#include "elem/unk_static88.h"
