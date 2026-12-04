#ifndef ELEM_MUD_NODEGRAPH_H
#define ELEM_MUD_NODEGRAPH_H
#pragma interface
#include <vector>
#include <map>
#include "elem/mud/pointerremap.h"
// The file name is made up (the original's isn't known).
// The node graph and its nodes (elem/mud/nodegraph.cpp). NodeGraph and Node are real (the debug
// menu's "NodeGraph has vanished", "Node type: %s"); init and updateNode are real (profiler
// scopes of overrides in elem/mud/platformnode.cpp and elem/mud/effectnode.cpp).

class Node;

struct NodeInitContext;  // what init gets (elem/mud/nodegraph.cpp)

// A read position in a buffer
struct ReadCursor {
    /* 0x00 */ const char* mPos;
    /* 0x04 */ const char* mEnd;
};

// A node in the graph resource. The ints are self-relative offsets; 1 means none. From 0x1C on the
// data is the node type's own.
struct NodeDef {
    /* 0x00 */ int mTypeName;
    /* 0x04 */ int mName;
    /* 0x08 */ int mInitialValues;  // of the attributes
    /* 0x0C */ int mStrings;  // the string attributes and the names of the last attributes
    /* 0x10 */ int mOutputs;  // an array of NodeLink
    /* 0x14 */ unsigned short mAttributeCount;
    /* 0x16 */ unsigned short mOutputCount;
    /* 0x18 */ int mInputs;  // a list of NodeLink
    /* 0x1C */ int mFollowedNode;  // follower types: the node whose transform it follows, or -1
    /* 0x20 */ unsigned char unk20[0x32];
    /* 0x52 */ char mTransformTypes;  // set if findTransformNode may return it
};

// A node's strings (NodeDef::mStrings)
struct NodeStrings {
    /* 0x00 */ int mNames;  // the names of the last mNamedCount attributes
    /* 0x04 */ int mPairs;  // the string attributes: name and value pairs, sorted by name
    /* 0x08 */ unsigned short mNamedCount;
    /* 0x0A */ unsigned short mPairCount;
};

// The graph resource
struct NodeGraphDef {
    /* 0x00 */ int mNodeCount;
    /* 0x04 */ int mNodeDefs;  // an array of offsets
    /* 0x08 */ char unk8[0x4];
    /* 0x0C */ int mSavedCount;  // the nodes whose state is saved
    /* 0x10 */ int mSavedNodes;  // their indices
    /* 0x14 */ int mNamedCount;
    /* 0x18 */ int mNamedNodes;  // index and name pairs
    /* 0x1C */ int mDebugGraph;  // see getDebugGraph
};

struct NamedNode {
    /* 0x00 */ const char* mName;
    /* 0x04 */ Node* mNode;
};

// What a graph allocates its nodes and arrays from
class NodeAllocator {
public:
    virtual void* fn_v01(unsigned long size);  // allocates
    virtual void fn_v02();
    virtual void fn_v03(void* ptr);  // frees

    /* 0x00 vtable */
};

#include "elem/weakref.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/inplacevector.h"

// The graph's pointer remap: the shared resources' copies (elem/mud/pointerremap.cpp). A map
// with no constructor of its own: its synthesized one is out of line.
class GraphRemap : public PointerRemap {
    // 0x801119A4: the implicit constructor
};

// The graph: a timer task, with the list of its nodes' Lua handles as a second base
class NodeGraph : public Task, public ScopedRefList {
public:
    NodeGraph(TaskManager* manager, int priority);
    virtual ~NodeGraph();
    virtual void update();  // real (Task)
    virtual void* asEffectGraph();

    int init(const NodeGraphDef* def, ReadCursor* state, const CellList& cells,
             int parent, NodeAllocator* allocator);  // real (profiler scope)
    void freeNodes();
    void saveNodeStates(std::vector<char>& out);  // saves the nodes' state
    int loadState(ReadCursor& in);
    void updateNodegraph();  // real (profiler scope)
    void clearFlags(unsigned long flags);
    void markNodeDirty(int index);
    void setUpToDate();
    int isUpToDate() const;
    const NodeGraphDef* getDef() const;
    unsigned long getFlags() const;
    PointerRemap* getRemap();
    const char* getNodeName(Node* node);  // "NULL" for none
    const char* getNodeNameAt(int index);
    NodeAllocator* getAllocator() const;
    int getNodeCount() const;
    Node* getNode(int index);
    Node* getNodeAlt(int index);  // the same
    void setCells(const void* cells);  // passes them on to every node
    const char* getName();  // the source file's, from the debug graph
    Node* findNode(const char* name);
    int findFollower(const char* name);  // the named node's findFollower
    Node* findNodeContaining(const char* name);  // the first whose name contains it
    void setFlags(unsigned long flags);  // 2 stops the updates
    Node* findNamedNode(const char* name);
    class TransformNode* findTransformNode(const char* name);
    const struct DebugGraph* getDebugGraph();  // real (assert); the names and source, if loaded

    // (0x14 vtable, from Task)
    /* 0x1C */ Node** mNodes;
    /* 0x20 */ Node** mNodesEnd;
    /* 0x24 */ unsigned long mFlags;  // 8 initialized
    /* 0x28 */ int mNamedCount;
    /* 0x2C */ NamedNode* mNamed;
    /* 0x30 */ const NodeGraphDef* mDef;
    /* 0x34 */ int mUpToDate;  // no node dirty
    /* 0x38 */ char unk38[0x4];
    /* 0x3C */ unsigned long* mDirtyBits;  // a bit per node
    /* 0x40 */ float* mAttributes;  // all the nodes' attribute values
    /* 0x44 */ NodeAllocator* mAllocator;
    /* 0x48 */ GraphRemap mRemap;
};

class Transform;
class TransformNode;  // the transform node (elem/mud/nodes.h)

// A node. The asX virtuals return the node as that type if it is one, or null; the toX
// functions are non-virtual wrappers of them.
class Node {
public:
    Node();
    virtual ~Node();
    virtual int init(NodeInitContext* ctx);  // real (profiler scope)
    virtual int postInit(NodeInitContext* ctx);  // once every node is initialized
    virtual void saveState(std::vector<char>& out);
    virtual int loadState(ReadCursor& in);
    virtual void updateNode(unsigned long flags) = 0;  // real (profiler scope); flags: the dirty attributes
    virtual void setCells(const void* cells);  // the cells the graph is in
    virtual int findFollower();  // a follower node, or a transform node's only follower's
    virtual int asFollower();
    virtual int asLocator();
    virtual TransformNode* asTransformNode();
    virtual int asLod();
    virtual int asPlatformNode();
    virtual int asLight();
    virtual int asEffectControl();
    virtual int asEffectNode();
    virtual int asGameState();
    virtual int asLatch();
    virtual int asTimer();
    virtual int asPlayerLocation();
    virtual int asGameSaveControl();
    virtual int asCamera();

    NodeGraph* getGraph() const;
    void* getType() const;
    NodeDef* getDef() const;
    float* getAttributeAddress(int index);
    const float* getAttributeAddress(int index) const;
    float getAttribute(int index) const;
    float& attribute(int index);
    const float& attribute(int index) const;
    int toFollower();
    int toLocator();
    TransformNode* toTransformNode();
    int toLod();
    int toPlatformNode();
    int toLight();
    int toEffectControl();
    int toEffectNode();
    int toGameState();
    int toLatch();
    int toCamera();
    unsigned short getIndex() const;
    void markDirty(unsigned long flags);
    void storeAttribute(int index, float value);  // without marking it dirty
    void incrementAttribute(int index);
    void decrementAttribute(int index);
    const char* getName();
    void resetAttributes();  // to the initial values
    void setAttributes(const float* values, int nValues);  // nValues: real (assert)
    float* getAttributes(int* count);
    int isValidAttribute(int attr, float value);  // a finite value for an existing attribute
    void setAttribute(int attr, float value);  // marks it dirty if it changed
    int hasOutput(unsigned char attr);  // whether an output link reads it
    int numAttributes() const;  // real (assert)
    int getAttributeIndex(const char* name);  // -1 if there is none
    const char* getAttributeName(int attr);
    const char* getStringAttribute(const char* name);  // a string attribute

    /* 0x00 */ NodeGraph* mGraph;
    /* 0x04 */ int mIndex;
    /* 0x08 */ float* mAttributes;
    /* 0x0C */ unsigned long mDirtyFlags;
    /* 0x10 */ void* mType;  // a NodeTypeInfo (elem/nodetypeinfo.cpp)
    /* 0x14 */ NodeDef* mDef;
    /* 0x18 vtable */
};

// The header's inline functions; nodegraph.cpp emits them all (#pragma implementation). Files
// that include this header have an unreferenced "NULL" string right after "bad_alloc": the one of
// getNodeName.

// 0x80110958
inline NodeGraph* Node::getGraph() const { return mGraph; }
// 0x80110960
inline void* Node::getType() const { return mType; }
// 0x80110968
inline NodeDef* Node::getDef() const { return mDef; }
// 0x80110970
inline float* Node::getAttributeAddress(int index) { return &mAttributes[index]; }
// 0x80110980
inline const float* Node::getAttributeAddress(int index) const { return &mAttributes[index]; }
// 0x80110990
inline float Node::getAttribute(int index) const { return mAttributes[index]; }
// 0x801109A0
inline float& Node::attribute(int index) { return mAttributes[index]; }
// 0x801109B0
inline const float& Node::attribute(int index) const { return mAttributes[index]; }
// 0x801109C0
inline void Node::setCells(const void* cells) {}
// 0x801109C4
inline int Node::findFollower() { return 0; }
// 0x801109CC
inline int Node::asFollower() { return 0; }
// 0x801109D4
inline int Node::asLocator() { return 0; }
// 0x801109DC
inline TransformNode* Node::asTransformNode() { return 0; }
// 0x801109E4
inline int Node::asLod() { return 0; }
// 0x801109EC
inline int Node::asPlatformNode() { return 0; }
// 0x801109F4
inline int Node::asLight() { return 0; }
// 0x801109FC
inline int Node::asEffectControl() { return 0; }
// 0x80110A04
inline int Node::asEffectNode() { return 0; }
// 0x80110A0C
inline int Node::asGameState() { return 0; }
// 0x80110A14
inline int Node::asLatch() { return 0; }
// 0x80110A1C
inline int Node::asTimer() { return 0; }
// 0x80110A24
inline int Node::asPlayerLocation() { return 0; }
// 0x80110A2C
inline int Node::asGameSaveControl() { return 0; }
// 0x80110A34
inline int Node::asCamera() { return 0; }
// 0x80110A3C
inline int Node::toFollower() { return asFollower(); }
// 0x80110A70
inline int Node::toLocator() { return asLocator(); }
// 0x80110AA4
inline TransformNode* Node::toTransformNode() { return asTransformNode(); }
// 0x80110AD8
inline int Node::toLod() { return asLod(); }
// 0x80110B0C
inline int Node::toPlatformNode() { return asPlatformNode(); }
// 0x80110B40
inline int Node::toLight() { return asLight(); }
// 0x80110B74
inline int Node::toEffectControl() { return asEffectControl(); }
// 0x80110BA8
inline int Node::toEffectNode() { return asEffectNode(); }
// 0x80110BDC
inline int Node::toGameState() { return asGameState(); }
// 0x80110C10
inline int Node::toLatch() { return asLatch(); }
// 0x80110C44
inline int Node::toCamera() { return asCamera(); }

// 0x80110C78
inline void NodeGraph::markNodeDirty(int index)
{
    mDirtyBits[index >> 5] |= 1 << (index & 31);
    mUpToDate = 0;
}

// 0x80110CA8
inline void NodeGraph::setUpToDate() { mUpToDate = 1; }
// 0x80110CB4
inline int NodeGraph::isUpToDate() const { return mUpToDate; }
// 0x80110CBC
inline const NodeGraphDef* NodeGraph::getDef() const { return mDef; }
// 0x80110CC4
inline unsigned short Node::getIndex() const { return mIndex; }
// 0x80110CCC
inline unsigned long NodeGraph::getFlags() const { return mFlags; }
// 0x80110CD4
inline PointerRemap* NodeGraph::getRemap() { return &mRemap; }
// 0x80110CDC
inline void* NodeGraph::asEffectGraph() { return 0; }
// 0x80110CE4
inline const char* NodeGraph::getNodeName(Node* node) { return node ? node->getName() : "NULL"; }
// 0x80110D18
inline const char* NodeGraph::getNodeNameAt(int index) { return getNodeName(getNodeAlt(index)); }
// 0x80110D50
inline NodeAllocator* NodeGraph::getAllocator() const { return mAllocator; }

// 0x80110D58
inline void Node::markDirty(unsigned long flags)
{
    mDirtyFlags |= flags;
    NodeGraph* graph = mGraph;
    graph->mDirtyBits[mIndex >> 5] |= 1 << (mIndex & 31);
    graph->mUpToDate = 0;
}

// 0x80110D9C
inline void Node::storeAttribute(int index, float value) { mAttributes[index] = value; }
// 0x80110DAC
inline void Node::incrementAttribute(int index) { mAttributes[index] += 1.0f; }
// 0x80110DCC
inline void Node::decrementAttribute(int index) { mAttributes[index] -= 1.0f; }

#endif
