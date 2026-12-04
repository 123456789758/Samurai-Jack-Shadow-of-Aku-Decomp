#line 2 "c:/ad/jack/src/elem/mud/effectGraph.cpp"
// An effect graph: a node graph instance that follows its parent object (or one of the parent's
// bones), with nodes that follow other bones, and an optional effect control node that stops it
// (elem/mud/effectGraph.h).
#include "elem/macros.h"
#include <new>
#include "elem/mud/effectGraph.h"
#include "elem/mud/nodes.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/bent/debug.h"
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

extern "C" void PSMTX44Concat(const float a[4][4], const float b[4][4], float ab[4][4]);

// A profiling scope (elem/bent)
class CallScope {
public:
    CallScope(const char* file, int line, const char* func);
    ~CallScope();

    /* 0x00 */ char unk0[0x18];
};

// 0x80156C58
// On the sim's list of effect graphs
EffectGraph::EffectGraph(TaskManager* manager, int priority) : NodeGraph(manager, priority), controlNode(0), parentBone(0)
{
    g_sim->fxGraphs.push_back(this);
}

// 0x80156E14
EffectGraph::~EffectGraph()
{
}

// 0x80156F3C
int EffectGraph::initEffect(void* res, const CellList* cells, EffectHost* parent,
                                void* scene, const Mat* matrix)
{
    // NON-MATCHING: an if/else is laid out the other way round; 26 of 116 instructions differ (ours
    // has 4 fewer), starting before the call to Transform::reset.
    CallScope scope("c:/ad/jack/src/elem/mud/effectGraph.cpp", 63, "initEffect");
    if (res) {
        parentRef.attach(&parent->mChildren);
        currentCells = *cells;
        transform.reset();
        if (init((const NodeGraphDef*)res, 0, *cells, (int)parent, (NodeAllocator*)scene)) {
            collectNodes();
            findBones();
            if (matrix) {
                setMatrix(*matrix);
            }
            if (Task::mNext) {
                unlink();
            }
            update();
            return 1;
        }
    }
    stop(0);
    return 0;
}

// 0x8015710C
void EffectGraph::moveToCells(const CellList& cells)
{
    // NON-MATCHING: small enough to be inlined into followParent here; the original calls it.
    bool same = false;
    if (currentCells.mEnd - currentCells.mData == cells.mEnd - cells.mData) {
        const CellId* newCell = cells.mData;
        const CellId* oldCell = currentCells.mData;
        for (; newCell != cells.mEnd; newCell++, oldCell++) {
            if (newCell->mIndex != oldCell->mIndex) {
                break;
            }
        }
        same = newCell == cells.mEnd;
    }
    if (!same) {
        currentCells = cells;
        setCells(&currentCells);
    }
}

// 0x801571D4
// Transform nodes flagged to follow a bone start at the identity; the others follow the graph's
// transform
void EffectGraph::collectNodes()
{
    boneFollowers.erase(boneFollowers.begin(), boneFollowers.end());
    int count = getNodeCount();
    for (int i = 0; i < count; i++) {
        Node* node = getNode(i);
        TransformNode* transformNode = node->asTransformNode();
        if (transformNode) {
            if (transformNode->isFindable()) {
                BoneFollower follower;
                follower.mNode = transformNode;
                follower.mBone = 0;
                boneFollowers.push_back(follower);
                transformNode->setLocalMatrix(g_identity);
            }
            if (!transformNode->mTransform) {
                transformNode->follow(&transform);
            }
        } else {
            Node* control = (Node*)node->asEffectControl();
            if (control) {
                // the assert's condition text names the field (an ELEM_ASSERT_MSG on one line)
                if (controlNode && assertFailed("!controlNode", "Multiple effectControls found", __FILE__, 180) == 1) OSPanic(__FILE__, 180, "");
                controlNode = control;
            }
        }
    }
}

// 0x801574F0
void EffectGraph::followParent()
{
    // NON-MATCHING: the original calls EffectGraph::moveToCells where ours inlines it; ours
    // calls NodeGraph::setCells where the original inlines it; the original's stack frame
    // is 0x8 bytes smaller; 125 of 224 instructions differ (ours has 44 more), starting before the
    // call to EffectGraph::moveToCells.
    EffectHost* parent = (EffectHost*)parentRef.mList;
    if (!parent) {
        return;
    }
    CellList cells(currentCells);
    parent->fn_v02(cells);
    moveToCells(cells);
    Mat matrix = transform.mMatrix;
    parent->getMatrix(matrix);
    if (parentBone) {
        BoneInfo bone;
        parent->getBone(parentBone, &bone);
        if (bone.mHasMatrix) {
            PSMTX44Concat(bone.mMatrix.mValues, matrix.mValues, matrix.mValues);
        }
    }
    transform.setMatrix(matrix);
    for (BoneFollower* follower = boneFollowers.begin(); follower != boneFollowers.end(); follower++) {
        BoneInfo bone;
        bone.mValid = 0;
        bone.mHasMatrix = 0;
        parent->getBone(follower->mBone, &bone);
        follower->mNode->restoreBone(&bone);
    }
    if (controlNode) {
        float values[10];
        float* attrs = controlNode->mAttributes + 4;
        for (int i = 0; i < 10; i++) {
            values[i] = attrs[i];
        }
        parent->getControls(values);
        for (int control = 0; control < 10; control++) {
            controlNode->setAttribute(control + 4, values[control]);
        }
    }
}

// 0x80157AA8
RefList* EffectGraph::getParent()
{
    return parentRef.mList;
}

// 0x80157AB0
CellList EffectGraph::getCells()
{
    return currentCells;
}

// 0x80157AEC
float EffectGraph::getScale()
{
    return transform.mScale;
}

// 0x80157AF4
void EffectGraph::setScale(float scale)
{
    transform.setScale(scale);
}

// 0x80157B18
void* EffectGraph::asEffectGraph()
{
    return this;
}

// 0x80157B1C
// Flag 1: stopped; flag 4: stops once the parent is gone
void EffectGraph::update()
{
    if ((mFlags & 1) == 0) {
        if ((mFlags & 4) && !parentRef.mList) {
            clearFlags(4);
            stop(0);
        }
        followParent();
        NodeGraph::update();
    }
}

// 0x80157B88
// The control node's attribute 1 lets it finish; otherwise it stops at once
void EffectGraph::stop(int now)
{
    if (controlNode && !now) {
        controlNode->setAttribute(1, 1.0f);
    } else {
        setFlags(1);
    }
}

// 0x80157BDC
void EffectGraph::setParent(EffectHost* parent)
{
    parentRef.attach(&parent->mChildren);
    findBones();
    parentBone = 0;
}

// 0x80157C70
void EffectGraph::setMatrix(const Mat& matrix)
{
    transform.setMatrix(matrix);
}

// 0x80157C94
Transform* EffectGraph::getTransform()
{
    return &transform;
}

// 0x80157C9C
void EffectGraph::setParentBone(const char* bone)
{
    parentBone = ((EffectHost*)parentRef.mList)->findBone(bone);
}

// 0x80157CE4
void EffectGraph::findBones()
{
    if (parentRef.mList) {
        for (BoneFollower* follower = boneFollowers.begin(); follower != boneFollowers.end(); follower++) {
            follower->mBone = ((EffectHost*)parentRef.mList)->findBone(follower->mNode->getName());
        }
    }
}

#include "elem/unk_static88.h"
