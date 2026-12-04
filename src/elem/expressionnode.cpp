#line 2 "c:/ad/jack/src/elem/expressionnode.cpp"
// The file name is made up (the original's isn't known).
// An expression node: its type holds a program for the float expression interpreter
// (elem/bent/expression.cpp), which reads the node's last attributes as inputs, writes the ones
// after them as outputs and keeps its variables in the node. ExpressionNode follows the type name
// ("expression"); the other names are made up.
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"
#include "elem/bent/intersect.h"
#include "elem/mud/relativearray.h"
#include "elem/twig/restype.h"
#include "elem/unk_static48.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

void runExpression(const unsigned char* code, const float* inputs, int numInputs, float* outputs, int numOutputs,
                 float* vars, int numVars);

class ExpressionNode : public Node {
public:
    // 0x80159080
    float* getVariables() { return mVariables; }
    // 0x80159088
    ExpressionNode() : mVariables(0) {}
    // 0x801590CC
    virtual ~ExpressionNode()
    {
        if (mVariables) {
            delete[] mVariables;
        }
    }
    virtual int init(NodeInitContext* ctx);
    virtual void updateNode(unsigned long flags);

    /* 0x00 Node */
    /* 0x1C */ float* mVariables;
};

// The expression node's part of its NodeDef (as in elem/mud/nodeinspector.cpp)
struct ExpressionNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef
    /* 0x1C */ RelativeArray mProgram;  // its bytes: a ProgramHeader, the constants, the code
};

// The program in a node's type. Not a member: the vtable would emit it.
static inline const ProgramHeader* getProgram(const Node* node)
{
    return (const ProgramHeader*)((const ExpressionNodeDef*)node->mDef)->mProgram.begin();
}

// 0x80159120
int ExpressionNode::init(NodeInitContext* ctx)
{
    int count = getProgram(this)->getVariableCount();
    if (count) {
        mVariables = new float[count];
        if (!mVariables) {
            return 0;
        }
        for (int i = 0; i < count; i++) {
            mVariables[i] = 0.0f;
        }
    }
    return 1;
}

// 0x801591B0
void ExpressionNode::updateNode(unsigned long flags)
{
    const ProgramHeader* program = getProgram(this);
    int nVars = program->getVariableCount();
    int nIn = program->getInputCount();
    int nOut = program->getOutputCount();
    float* in;
    if (nIn) {
        in = &mAttributes[numAttributes() - nOut - nIn];
    } else {
        in = 0;
    }
    float* out;
    if (nOut) {
        out = &mAttributes[numAttributes() - nOut];
    } else {
        out = 0;
    }
    runExpression((const unsigned char*)program, in, nIn, out, nOut, mVariables, nVars);
}
