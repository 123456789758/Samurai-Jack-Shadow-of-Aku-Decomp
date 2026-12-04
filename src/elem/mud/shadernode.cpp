#line 2 "c:/ad/jack/src/elem/mud/shadernode.cpp"
// The file name is made up (the original's isn't known).
// The "shader" node (the type name, elem/mud/noderegistry.cpp): drives a material's parameters
// (elem/mud/material.h; on its own copy of the material in an effect graph), with texture
// transforms from other nodes. ShaderNode follows the type name; the other names are made up.
#include "elem/macros.h"
#include <new>
#include <map>
#include "elem/mud/transform.h"
#include "elem/mud/nodes.h"
#include "elem/mud/nodeinitcontext.h"
#include "elem/mud/material.h"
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

// A self-relative pointer to a material
static inline MaterialDef* materialAt(int* offset)
{
    return (MaterialDef*)((char*)offset + *offset);
}

// 1 is the null offset
static inline MaterialDef* materialAtOrNull(int* offset)
{
    return *offset == 1 ? 0 : materialAt(offset);
}

// The shader node's part of its NodeDef
struct ShaderNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef
    /* 0x1C */ int mShader;  // self-relative
    /* 0x20 */ int mTransformNodes[4];  // a node per layer, or -1
};

class ShaderNode : public Node {
public:
    ShaderNode();
    virtual ~ShaderNode();
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x1C */ MaterialDef* mShader;
};

// 0x8013F730
// An effect graph gets its own copy of the shader, in the graph's pointer remap
int ShaderNode::init(NodeInitContext* ctx)
{
    if (!Node::init(ctx)) {
        return 0;
    }
    ShaderNodeDef* def = (ShaderNodeDef*)mDef;
    if (mGraph->asEffectGraph()) {
        mShader = new MaterialDef;
        *mShader = *materialAtOrNull(&def->mShader);
        addRemap(*ctx->mRemap, materialAtOrNull(&def->mShader), mShader);
    } else {
        mShader = materialAtOrNull(&def->mShader);
    }
    mShader->mMoves = 1;
    return 1;
}

// 0x8013F8EC
void ShaderNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: the original reads the bone id as base + scaled index (`lwzx`, base t + 0x20
    // in a register) and swaps the matrix copy's source and destination registers (97%)
    char* def = (char*)mDef;
    for (int i = 0; i < mShader->mLayerCount; i++) {
        MaterialLayer* layer = &mShader->mLayers[i];
        int attr;
        switch (i) {
        case 1:
            attr = 8;
            break;
        case 2:
            attr = 0x10;
            break;
        case 3:
            attr = 0x18;
            break;
        case 0:
            attr = 0;
            break;
        default:
            attr = 0;
            break;
        }
        layer->mFrame = getAttribute(attr);
        layer->mFrameSpeed = getAttribute(attr + 1);
        layer->mScale = getAttribute(attr + 2);
        layer->mRotation = getAttribute(attr + 3);
        layer->mOffset.mU = getAttribute(attr + 4);
        layer->mOffset.mV = getAttribute(attr + 5);
        int id = ((int*)(def + 0x20))[i];
        if (id != -1) {
            TransformNode* transform = mGraph->getNode(id)->asTransformNode();
            if (transform) {
                Mat matrix = static_cast<Transform*>(transform)->mMatrix;
                matrix.mValues[2][0] = matrix.mValues[3][0] - (float)((int)matrix.mValues[3][0] & ~1);
                matrix.mValues[2][1] = matrix.mValues[3][1] - (float)((int)matrix.mValues[3][1] & ~1);
                *(Mat*)layer->mMatrix = matrix;
            }
        }
    }
    if (mAttributes[0x20] != 0.0f) {
        mShader->mFlags |= 0x10;
    } else {
        mShader->mFlags &= ~0x10;
    }
    mShader->mColors.mSecond.mX = mAttributes[0x21];
    mShader->mColors.mSecond.mY = mAttributes[0x22];
    mShader->mColors.mSecond.mZ = mAttributes[0x23];
    mShader->mColors.mFirst.mX = mAttributes[0x24];
    mShader->mColors.mFirst.mY = mAttributes[0x25];
    mShader->mColors.mFirst.mZ = mAttributes[0x26];
    mShader->mColors.unk18.mX = mAttributes[0x27];
    mShader->mColors.unk18.mY = mAttributes[0x28];
    mShader->mColors.unk18.mZ = mAttributes[0x29];
    mShader->mColors.mThird.mX = mAttributes[0x2A];
    mShader->mColors.mThird.mY = mAttributes[0x2B];
    mShader->mColors.mThird.mZ = mAttributes[0x2C];
    mShader->mColors.unk30 = mAttributes[0x2D];
    mShader->mAlpha = mAttributes[0x2E];
    mShader->unk48 = mAttributes[0x2F];
}

// 0x801400AC
ShaderNode::ShaderNode() : mShader(0)
{
}

// 0x801400F0
ShaderNode::~ShaderNode()
{
    if (mShader != materialAtOrNull(&((ShaderNodeDef*)mDef)->mShader)) {  // its own copy
        delete mShader;
    }
}

#include "elem/unk_static48.h"
