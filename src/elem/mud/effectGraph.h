#ifndef ELEM_MUD_EFFECTGRAPH_H
#define ELEM_MUD_EFFECTGRAPH_H
// The file name is made up (the original's isn't known).
// An effect graph (elem/mud/effectGraph.cpp): a node graph instance that follows a parent object
// (or one of its bones) and drives its nodes' transforms. controlNode is real (assert); the other
// fields follow its style.
#include <vector>
#include "elem/mud/nodegraph.h"
#include "elem/mud/transform.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/inplacevector.h"
#include "elem/weakref.h"

// A transform node that follows a bone of the parent
struct BoneFollower {
    /* 0x00 */ TransformNode* mNode;
    /* 0x04 */ int mBone;
};

class EffectGraph : public NodeGraph {
public:
    EffectGraph(TaskManager* manager, int priority);
    virtual ~EffectGraph();
    virtual void update();
    virtual void* asEffectGraph();

    int initEffect(void* res, const CellList* cells, EffectHost* parent, void* scene,  // real (profiler scope)
                   const Mat* matrix);
    void moveToCells(const CellList& cells);
    void collectNodes();  // the bone followers and the control node
    void followParent();
    RefList* getParent();
    CellList getCells();
    float getScale();
    void setScale(float scale);
    void stop(int now);  // through the control node, unless now
    void setParent(EffectHost* parent);
    void setMatrix(const Mat& matrix);
    Transform* getTransform();
    void setParentBone(const char* bone);
    void findBones();  // the bone followers' bones, by their names

    /* 0x58 */ CellList currentCells;
    /* 0x64 */ char unk64[0x4];
    /* 0x68 */ WeakRef<EffectHost> parentRef;  // in its list
    /* 0x70 */ Node* controlNode;  // real (assert); an "effectControl" node
    /* 0x74 */ Transform transform;  // the nodes follow it
    /* 0xC0 */ int parentBone;  // 0: none
    /* 0xC4 */ std::vector<BoneFollower> boneFollowers;
    /* 0xD4 */ char unkD4[0x4];  // the size is 0xD8 (new in the original)
};

#endif
