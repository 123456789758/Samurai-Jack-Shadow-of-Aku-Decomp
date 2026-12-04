#line 2 "c:/ad/jack/src/elem/mud/attachedeffect.cpp"
// The file name is made up (the original's isn't known).
// An effect attached to a parent object (at one of its bones) or placed in the world: it runs an
// effect graph through a handle and gives the graph its matrix (elem/mud/attachedeffect.h).
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "elem/mud/effecthandle.h"
#include "elem/mud/nodes.h"
#include "elem/mud/attachedeffect.h"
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

void makeTranslation(Mat& matrix, const Vec& pos);

// 0x80107F98
// Places it in the world
void AttachedEffect::placeInWorld(const char* name, const CellPosition* at, unsigned long flags)
{
    // NON-MATCHING: the original has `addi r3, r30, 0x8` where ours has `addi r29, r1, 0x48`; the
    // original has `addi r29, r1, 0x48` where ours has `addi r3, r30, 0x8` near the call to
    // EffectHandle::startNamedSim.
    Mat matrix;
    if (at) {
        makeTranslation(matrix, at->mPosition);
        mCell.set(at->mCell);
    } else {
        matrix = g_identity;
        mCell.mIndex = g_noCell.mIndex;
    }
    mParent.set(0);
    mParentBone = 0;
    CellId id;
    id.mIndex = mCell.mIndex;
    CellList cells;
    if (id.isValid()) {
        cells.pushBack(id);
    }
    mEffect.startNamedSim(name, &cells, flags, this, &matrix, -1);
}

// 0x80108190
// Attaches it to a parent's bone, in the parent's first cell
void AttachedEffect::attach(const char* name, EffectHost* parent, const char* bone,
                                 unsigned long flags)
{
    if (!parent) {
        return;
    }
    mParent.set(parent);
    mParentBone = parent->findBone(bone);
    CellList cells;
    parent->fn_v02(cells);
    mCell.mIndex = cells.begin() == cells.end() ? g_noCell.mIndex : cells.mData[0].mIndex;
    mEffect.startNamedSim(name, &cells, flags, this, 0, -1);
}

// 0x80108308
// The parent's cells (the first one kept as its own), or its own cell
void AttachedEffect::fn_v02(CellList& out)
{
    EffectHost* parent = mParent.get();
    if (parent) {
        parent->fn_v02(out);
        mCell.mIndex = out.mData == out.mEnd ? g_noCell.mIndex : out.mData[0].mIndex;
    } else {
        CellId id;
        id.mIndex = mCell.mIndex;
        CellList own;
        if (id.isValid()) {
            own.pushBack(id);
        }
        out = own;
    }
}

// 0x80108454
void AttachedEffect::getMatrix(Mat& matrix)
{
    EffectHost* parent = mParent.get();
    if (parent) {
        BoneInfo bone;
        parent->getBone(mParentBone, &bone);
        if (bone.mHasMatrix) {
            mParent.get()->getMatrix(matrix);
            PSMTX44Concat(bone.mMatrix.mValues, matrix.mValues, matrix.mValues);
        }
    }
}

// 0x801084EC
CellPosition AttachedEffect::getNodePosition(const char* name)
{
    CellPosition result;
    Node* node = mEffect.findTransformNode(name);
    if (node) {
        const Mat& matrix = ((TransformNode*)node)->mMatrix;
        result.mPosition = Vec(matrix.mValues[3][0], matrix.mValues[3][1], matrix.mValues[3][2]);
    } else {
        result.mPosition.set(0.0f, 0.0f, 0.0f);
    }
    result.mCell = mCell.mIndex;
    return result;
}

// 0x80108944
bool AttachedEffect::isFinished()
{
    return mEffect.isEmpty();
}

// 0x80108968
EffectGraph* AttachedEffect::getEffectGraph()
{
    return mEffect.getEffectGraph();
}

// 0x8010898C
Node* AttachedEffect::findTransformNode(const char* name)
{
    return mEffect.findTransformNode(name);
}

// 0x801089B0
AttachedEffect::AttachedEffect()
{
    mCell.mIndex = 0;
}

// 0x80108A08
void AttachedEffect::setPosition(float posX, float posY, float posZ)
{
    Mat matrix;
    makeTranslation(matrix, Vec(posX, posY, posZ));
    mEffect.setMatrix(matrix);
}

// 0x80108A54
void AttachedEffect::fn_80108A54()
{
}

// 0x80108A58
// A transform node's index + 1 (0: none)
int AttachedEffect::findBone(const char* name)
{
    EffectGraph* graph = mEffect.getEffectGraph();
    if (!graph) {
        return 0;
    }
    Node* node = (Node*)graph->findTransformNode(name);
    if (!node) {
        return 0;
    }
    return (unsigned short)node->mIndex + 1;
}

// 0x80108AB8
void AttachedEffect::getBone(int bone, BoneInfo* out)
{
    EffectGraph* graph = mEffect.getEffectGraph();
    if (graph && bone) {
        Node* node = graph->getNode(bone - 1);
        if (node) {
            TransformNode* transformNode = node->asTransformNode();
            if (transformNode) {
                transformNode->saveBone(out);
                return;
            }
        }
    }
    EffectHost::getBone(bone, out);
}

// 0x80108B4C
void AttachedEffect::stop()
{
    mEffect.stop(0);
}

#include "elem/unk_static88.h"
