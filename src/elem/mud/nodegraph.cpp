#pragma implementation "nodegraph.h"
#line 2 "c:/ad/jack/src/elem/mud/nodegraph.cpp"
// The node graph: the registry of node types, creating a graph's nodes from its resource, saving
// and loading their state, and the update that runs the dirty nodes and pushes their outputs
// along the links (through curves). Also the base node's defaults and accessors
// (elem/mud/nodegraph.h).
#include "elem/macros.h"
#include <new>
#include <map>
#include <vector>
#include <string.h>
#include "elem/mud/nodegraph.h"
#include "elem/mud/nodeinitcontext.h"
#include "elem/bent/debug.h"
#include "elem/bent/scope.h"
#include "elem/bent/scratch.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// A link from a node's attribute to another's (in the resource)
struct NodeLink {
    /* 0x00 */ float mScale;  // before the curve
    /* 0x04 */ int mCurve;  // self-relative, 1 for none
    /* 0x08 */ float mOutputScale;  // after it
    /* 0x0C */ unsigned char mSource;  // the attribute, or 0xFF
    /* 0x0D */ unsigned char mTarget;  // the attribute
    /* 0x0E */ short unkE;
    /* 0x10 */ unsigned short mSourceNode;
    /* 0x12 */ unsigned short mTargetNode;
    /* 0x14 */ int mNext;  // the target's next input (self-relative, 1 for none)
};

// An attribute of a node type (twig)
struct NodeAttributeInfo {
    /* 0x00 */ int mId;
    /* 0x04 */ const char* mName;
    /* 0x08 */ unsigned long mType;  // flags: 0x100 saved
};

// The registry's key
struct NodeTypeName {
    NodeTypeName(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }
    NodeTypeName(const NodeTypeName& other)
    {
        if (other.mText) {
            strlcpy(mText, other.mText, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }

    /* 0x000 */ char mText[0x104];
};

inline bool operator<(const NodeTypeName& left, const NodeTypeName& right)
{
    return 0 > strcmp(left.mText, right.mText);
}

typedef Node* (*NodeCreateFunc)(const NodeDef* def, NodeAllocator* allocator);

// A registered node type
struct NodeType {
    /* 0x00 */ void* mType;  // a NodeTypeInfo
    /* 0x04 */ NodeCreateFunc mCreate;
};

void* findNodeTypeInfo(const char* name);  // a type by name
// A node type (elem/nodetypeinfo.cpp)
class NodeTypeInfo {
public:
    const NodeAttributeInfo* getAttribute(int attr) const;
};
float sampleHermite(const void* curve, float x, int* hint);  // evaluates a curve

static std::map<NodeTypeName, NodeType> s_nodeTypes;
static int s_maxGraphs = 500;
static int s_graphCount = 0;

// A self-relative pointer
static inline const char* relative(const void* ptr)
{
    return (*(const int*)ptr) + ((const char*)ptr);
}

// A self-relative pointer that can be null (1). Going through the plain accessor keeps both arms
// of the test: the arm is two insns (the inline's result, then the copy), which jump.c's
// conditional-set rewrite doesn't take.
static inline const char* relativeOrNull(const void* ptr)
{
    return *(const int*)ptr == 1 ? 0 : relative(ptr);
}

// Reads up to size bytes (no more than are left)
static inline void readBytes(ReadCursor& in, void* dest, unsigned long size)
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
}

// 0x80111804 (Node*), 0x8011183C (unsigned long), 0x80111874 (float), 0x801118AC (NamedNode)
template <class T>
T* allocArray(NodeAllocator* allocator, int count)
{
    return (T*)allocator->fn_v01(count * sizeof(T));
}

// 0x801118E4 (Node)
template <class T>
void destroyObject(NodeAllocator* allocator, T* object)
{
    if (object) {
        object->~T();
        allocator->fn_v03(object);
    }
}

// 0x8010E6A4
// Registers a node type (elem/mud/noderegistry.cpp registers the engine's)
void registerNodeType(const char* name, NodeCreateFunc create)
{
    NodeType type;
    type.mType = findNodeTypeInfo(name);
    type.mCreate = create;
    s_nodeTypes[NodeTypeName(name)] = type;
}

// 0x8010E7FC
// real (profiler scope)
Node* createNode(const NodeDef* def, NodeGraph* graph)
{
    ELEM_SCOPE(182);
    std::map<NodeTypeName, NodeType>::iterator found =
        s_nodeTypes.find(NodeTypeName(relative(&def->mTypeName)));
    if (found == s_nodeTypes.end()) {
        return 0;
    }
    NodeType& type = (*found).second;
    Node* node = type.mCreate(def, graph->mAllocator);
    if (!node) {
        return 0;
    }
    node->mType = type.mType;
    node->mDef = (NodeDef*)def;
    node->mGraph = graph;
    return node;
}

// 0x8010E930
// The attributes flagged as saved and the named ones
void Node::saveState(std::vector<char>& out)
{
    const NodeStrings* strings = (const NodeStrings*)relativeOrNull(&mDef->mStrings);
    unsigned namedCount = strings ? strings->mNamedCount : 0;
    int count = mDef->mAttributeCount;
    int firstNamed = count - namedCount;
    for (int i = 0; i < count; i++) {
        if (i >= firstNamed || (((const NodeTypeInfo*)mType)->getAttribute(i)->mType & 0x100)) {
            out.insert(out.end(), (char*)&mAttributes[i], (char*)(&mAttributes[i] + 1));
        }
    }
}

// 0x8010EB24
int Node::loadState(ReadCursor& in)
{
    const NodeStrings* strings = (const NodeStrings*)relativeOrNull(&mDef->mStrings);
    unsigned namedCount = strings ? strings->mNamedCount : 0;
    int count = mDef->mAttributeCount;
    int firstNamed = count - namedCount;
    for (int i = 0; i < count; i++) {
        if (i >= firstNamed || (((const NodeTypeInfo*)mType)->getAttribute(i)->mType & 0x100)) {
            float value = 0.0f;
            readBytes(in, &value, sizeof(value));
            storeAttribute(i, value);
        }
    }
    return 1;
}

// 0x8010EC44
const char* Node::getStringAttribute(const char* name)
{
    // NON-MATCHING: register allocation differs near the call to strcmp.
    const char* strings = relativeOrNull(&mDef->mStrings);
    if (strings) {
        const int* pairs = (const int*)relativeOrNull(strings + 4);
        int low = 0;
        int high = *(const unsigned short*)(strings + 10);
        while (low < high) {
            int mid = (low + high) >> 1;
            int order = strcmp(name, relative(pairs + mid * 2));
            if (order == 0) {
                return relative(pairs + mid * 2 + 1);
            }
            if (order < 0) {
                high = mid;
            } else {
                low = mid + 1;
            }
        }
    }
    return 0;
}

// 0x8010ED10
NodeGraph::~NodeGraph()
{
    s_graphCount--;
    freeNodes();
}

// 0x8010EDC0
int NodeGraph::init(const NodeGraphDef* def, ReadCursor* state, const CellList& cells,
                         int arg, NodeAllocator* alloc)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 165 of 359 instructions differ
    // (ours has 7 fewer), starting before the call to __14Class_80181E2CPCciT1.
    ELEM_SCOPE(338);
    if (s_graphCount > s_maxGraphs) {
        return 0;
    }
    mDef = def;
    mAllocator = alloc;
    int count = def->mNodeCount;
    mNodes = allocArray<Node*>(alloc, count);
    if (!mNodes) {
        return 0;
    }
    int words = (count + 31) >> 5;
    mNodesEnd = mNodes;
    mDirtyBits = allocArray<unsigned long>(mAllocator, words);
    if (!mDirtyBits) {
        return 0;
    }
    memset(mDirtyBits, 0xFF, words << 2);
    const int* types = (const int*)relative(&mDef->mNodeDefs);
    int total = 0;
    int i;
    for (i = 0; i < count; i++) {
        total += ((const NodeDef*)relative(types + i))->mAttributeCount;
    }
    mAttributes = allocArray<float>(mAllocator, total);
    if (!mAttributes) {
        return 0;
    }
    int index = 0;
    for (i = 0; i < count; i++) {
        const NodeDef* nodeDef =
            (const NodeDef*)relative((const int*)relative(&mDef->mNodeDefs) + i);
        Node* node = createNode(nodeDef, this);
        if (!node) {
            return 0;
        }
        node->mIndex = i;
        node->mAttributes = mAttributes + index;
        node->setAttributes((const float*)relativeOrNull(&node->mDef->mInitialValues), node->mDef->mAttributeCount);
        *mNodesEnd++ = node;
        index += nodeDef->mAttributeCount;
    }
    if (state) {
        loadState(*state);
    }
    mNamedCount = mDef->mNamedCount;
    if (mNamedCount) {
        mNamed = allocArray<NamedNode>(mAllocator, mNamedCount);
        if (!mNamed) {
            return 0;
        }
        memset(mNamed, 0, mNamedCount << 3);
        for (i = 0; i < mNamedCount; i++) {
            const int* entry = (const int*)relative(&mDef->mNamedNodes) + i * 2;
            mNamed[i].mName = relative(entry + 1);
            if (!mNamed[i].mName) {
                return 0;
            }
            mNamed[i].mNode = mNodes[entry[0]];
        }
    }
    NodeInitContext ctx(arg, &mRemap, cells, mAllocator);
    for (i = 0; i < count; i++) {
        if (!mNodes[i]->init(&ctx)) {
            return 0;
        }
    }
    ctx.mRemap = 0;
    for (i = 0; i < count; i++) {
        if (!mNodes[i]->postInit(&ctx)) {
            return 0;
        }
    }
    mUpToDate = 0;
    if (isScheduled()) {
        unlink();
    }
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
    mFlags |= 8;
    return 1;
}

// 0x8010F35C
void NodeGraph::freeNodes()
{
    mFlags = 0;
    int count = getNodeCount();
    for (int i = 0; i < count; i++) {
        destroyObject(mAllocator, mNodes[i]);
    }
    if (mAttributes) {
        mAllocator->fn_v03(mAttributes);
        mAttributes = 0;
    }
    if (mNodes) {
        mAllocator->fn_v03(mNodes);
        mNodes = 0;
        mNodesEnd = 0;
    }
    if (mDirtyBits) {
        mAllocator->fn_v03(mDirtyBits);
        mDirtyBits = 0;
    }
    if (mNamed) {
        mAllocator->fn_v03(mNamed);
        mNamed = 0;
    }
    mNamedCount = 0;
}

void NodeGraph::saveNodeStates(std::vector<char>& out)
{
    // NON-MATCHING: 11 of 208 instructions differ (ours has 1 fewer).
    int version = 2;
    out.insert(out.end(), (const char*)&version, (const char*)(&version + 1));
    int count = mDef->mSavedCount;
    out.insert(out.end(), (const char*)&count, (const char*)(&count + 1));
    for (int i = 0; i < count; i++) {
        mNodes[((const int*)relative(&mDef->mSavedNodes))[i]]->saveState(out);
    }
}

// The saved nodes' indices: a count and their self-relative offset
struct SavedNodeIds {
    const int* begin() const { return (const int*)((const char*)&mOffset + mOffset); }
    const int& operator[](int i) const { return begin()[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// 0x8010F7CC
// Version 2: the count, then each saved node's state
int NodeGraph::loadState(ReadCursor& in)
{
    int version = 0;
    readBytes(in, &version, sizeof(version));
    if (2 != version) {
        return 0;
    }
    int saved = 0;
    readBytes(in, &saved, sizeof(saved));
    int count = saved;
    if (count != ((const SavedNodeIds*)&mDef->mSavedCount)->mCount) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (!mNodes[(*(const SavedNodeIds*)&mDef->mSavedCount)[i]]->loadState(in)) {
            return 0;
        }
    }
    return 1;
}

// 0x8010F93C
void NodeGraph::updateNodegraph()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 92 of 161 instructions differ
    // (ours has 1 fewer), starting before the call to __14Class_80181E2CPCciT1.
    ELEM_SCOPE(513);
    if (!(mFlags & 8) || mUpToDate) {
        return;
    }
    mUpToDate = 1;
    unsigned long bits = 0;
    int nodeCount = getNodeCount();
    int i = 0;
    while (nodeCount > i) {
        if (!(i & 31)) {
            bits = mDirtyBits[i >> 5];
            mDirtyBits[i >> 5] = 0;
        }
        if (!bits) {
            i = (i & ~31) + 32;
            continue;
        }
        const unsigned int index = i++;
        unsigned long bit = bits & 1;
        bits >>= 1;
        Node* node;
        if (bit && (node = mNodes[index])->mDirtyFlags) {
            unsigned long flags = node->mDirtyFlags;
            node->mDirtyFlags = 0;
            node->updateNode(flags);
            const NodeDef* nodeDef = node->mDef;
            int count = nodeDef->mOutputCount;
            for (int link = 0; link < count; link++) {
                const NodeLink* nodeLink = (const NodeLink*)relativeOrNull(&nodeDef->mOutputs) + link;
                Node* dst = mNodes[nodeLink->mTargetNode];
                if (nodeLink->mSource != 0xFF) {
                    float value = node->mAttributes[nodeLink->mSource] * nodeLink->mScale;
                    const void* curve = relativeOrNull(&nodeLink->mCurve);
                    if (curve) {
                        int hint = -1;
                        value = sampleHermite(curve, value, &hint);
                    }
                    unsigned target = nodeLink->mTarget;
                    value *= nodeLink->mOutputScale;
                    if (dst->mAttributes[target] != value) {
                        dst->mAttributes[target] = value;
                        dst->markDirty(target < 30 ? 1 << target : 0x80000000);
                    }
                } else {
                    dst->markDirty(0x80000000);
                }
            }
            unsigned shift = (index & 31) + 1;
            if (shift < 32) {
                unsigned long more = mDirtyBits[index >> 5] >> shift;
                bits |= more;
                mDirtyBits[index >> 5] ^= more << shift;
            }
        }
    }
}

// 0x8010FBC0
// Clearing 2 restarts the updates
void NodeGraph::clearFlags(unsigned long flags)
{
    mFlags &= ~flags;
    if (flags & 2) {
        scheduleNextFrameIfIdle(this);
    }
}

// The small functions, emitted after the static initializer (after the header's inlines)

// 0x80110DEC
Node::Node() : mGraph(0), mAttributes(0), mDirtyFlags(0xFFFFFFFF), mType(0), mDef(0)
{
}

// 0x80110E1C
Node::~Node()
{
}

// 0x80110E50
const char* Node::getName()
{
    return relative(&mDef->mName);
}

// 0x80110E60
void Node::resetAttributes()
{
    setAttributes((const float*)relativeOrNull(&mDef->mInitialValues), mDef->mAttributeCount);
}

// 0x80110EA8
void Node::setAttributes(const float* values, int nValues)
{
    ELEM_ASSERT_MSG(100, nValues==numAttributes(), "Attribute count mismatch.");
    memcpy(mAttributes, values, nValues * sizeof(float));
}

// 0x80110F38
float* Node::getAttributes(int* count)
{
    if (count) {
        *count = numAttributes();
    }
    return mAttributes;
}

// 0x80110F74
int Node::init(NodeInitContext* ctx)
{
    return 1;
}

// 0x80110F7C
int Node::postInit(NodeInitContext* ctx)
{
    return 1;
}

// Whether a float is finite (its exponent isn't all ones)
static inline int isFinite(float value)
{
    return (*(int*)&value & 0x7F800000) - 0x7F800000 < 0;
}

// 0x80110F84
int Node::isValidAttribute(int attr, float value)
{
    int valid = 0;
    if (attr >= 0 && attr < numAttributes() && isFinite(value)) {
        valid = 1;
    }
    if (!valid && attr >= 0) {
        numAttributes();  // in a debug message
    }
    return valid;
}

// 0x80111008
void Node::setAttribute(int attr, float value)
{
    if (mAttributes[attr] == value) {
        return;
    }
    mAttributes[attr] = value;
    if ((unsigned)attr < 30) {
        markDirty(1 << attr);
    } else {
        markDirty(0x80000000);
    }
}

// 0x801110B4
int Node::hasOutput(unsigned char attr)
{
    const NodeDef* def = mDef;
    int count = def->mOutputCount;
    for (int i = 0; i < count; i++) {
        if (((const NodeLink*)relativeOrNull(&def->mOutputs))[i].mSource == attr) {
            return 1;
        }
    }
    return 0;
}

// 0x80111118
int Node::numAttributes() const
{
    return mDef->mAttributeCount;
}

// 0x80111124
int Node::getAttributeIndex(const char* name)
{
    const NodeStrings* strings = (const NodeStrings*)relativeOrNull(&mDef->mStrings);
    if (strings) {
        const int* names = (const int*)relativeOrNull(&strings->mNames);
        for (int i = 0; i < strings->mNamedCount; i++) {
            if (!strcmp(name, relative(names + i))) {
                return mDef->mAttributeCount - strings->mNamedCount + i;
            }
        }
    }
    return -1;
}

// 0x801111F0
// A named attribute's own name, or the node type's attribute name
const char* Node::getAttributeName(int attr)
{
    const NodeDef* def = mDef;
    int count = def->mAttributeCount;
    const NodeStrings* strings = (const NodeStrings*)relativeOrNull(&def->mStrings);
    int named;
    if (!(!strings || (named = attr + strings->mNamedCount - count) < 0)) {
        return relative((const int*)relativeOrNull(&strings->mNames) + named);
    }
    return ((const NodeTypeInfo*)mType)->getAttribute(attr)->mName;
}

// 0x8011127C
NodeGraph::NodeGraph(TaskManager* manager, int priority)
    : Task(manager, priority), mNodes(0), mNodesEnd(0), mFlags(0), mNamedCount(0), mNamed(0), mDef(0), mUpToDate(0),
      mDirtyBits(0), mAttributes(0), mAllocator(0)
{
    s_graphCount++;
}

// 0x801112FC
// Runs every frame
void NodeGraph::update()
{
    updateNodegraph();
    mFrame = mManager->mFrame + 1;
    linkBefore(&mManager->mFrameLists[mFrame & 63]);
}

// 0x80111360
int NodeGraph::getNodeCount() const
{
    return mNodesEnd - mNodes;
}

// 0x80111374
Node* NodeGraph::getNode(int index)
{
    return mNodes[index];
}

// 0x80111384
Node* NodeGraph::getNodeAlt(int index)
{
    return mNodes[index];
}

// 0x80111394
void NodeGraph::setCells(const void* cells)
{
    int count = mNodesEnd - mNodes;
    for (int i = 0; i < count; i++) {
        mNodes[i]->setCells(cells);
    }
}

// 0x80111410
const char* NodeGraph::getName()
{
    const DebugGraph* debug = getDebugGraph();
    return debug ? relative(debug) : "<unknown>";
}

// 0x8011144C
Node* NodeGraph::findNode(const char* name)
{
    Node** end = mNodesEnd;
    for (Node** entry = mNodes; entry != end; entry++) {
        if (!strcmp((*entry)->getName(), name)) {
            return *entry;
        }
    }
    return 0;
}

// 0x801114BC
int NodeGraph::findFollower(const char* name)
{
    // One variable holds the node, then its value: the original returns the null node itself
    // (the lookup's 0) when there is none
    int result = (int)findNode(name);
    if (result) {
        result = ((Node*)result)->findFollower();
    }
    return result;
}

// 0x80111554
Node* NodeGraph::findNodeContaining(const char* name)
{
    int count = mNodesEnd - mNodes;
    for (int i = 0; i < count; i++) {
        Node* node = mNodes[i];
        if (strstr(node->getName(), name)) {
            return node;
        }
    }
    return 0;
}

// 0x801115E0
void NodeGraph::setFlags(unsigned long flags)
{
    mFlags |= flags;
    if ((flags & 2) && isScheduled()) {
        unlink();
    }
}

// 0x80111634
Node* NodeGraph::findNamedNode(const char* name)
{
    for (int i = 0; i < mNamedCount; i++) {
        if (!strcmp(name, mNamed[i].mName)) {
            return mNamed[i].mNode;
        }
    }
    return 0;
}

// 0x801116B4
TransformNode* NodeGraph::findTransformNode(const char* name)
{
    for (Node** entry = mNodes; entry != mNodesEnd; entry++) {
        TransformNode* transform = (*entry)->asTransformNode();
        if (transform && (*entry)->mDef->mTransformTypes && !strcmp((*entry)->getName(), name)) {
            return transform;
        }
    }
    return 0;
}

// 0x8011175C
const DebugGraph* NodeGraph::getDebugGraph()
{
    return (const DebugGraph*)relativeOrNull(&mDef->mDebugGraph);
}

#include "elem/unk_static88.h"
