#line 2 "c:/ad/jack/src/elem/unk_80158FAC.cpp"
// An expression node: its type holds a program for the float expression interpreter
// (elem/bent/unk_80187000.cpp), which reads the node's last attributes as inputs, writes the ones
// after them as outputs and keeps its variables in the node. All names are placeholders (see
// CLAUDE.md).
#include <new>
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);

// A program's header (elem/bent/unk_80187B50.cpp)
class Class_80187B50 {
public:
    unsigned char fn_80187B58() const;  // number of variables
    unsigned char fn_80187B60() const;  // number of inputs
    unsigned char fn_80187B68() const;  // number of outputs

    unsigned char unk0;
    unsigned char unk1;
    unsigned char unk2;
    unsigned char unk3;
};

void fn_80187000(const unsigned char* code, const float* inputs, int numInputs, float* outputs, int numOutputs,
                 float* vars, int numVars);

class Class_80159088 : public Class_80110DEC {
public:
    float* fn_80159080() { return unk1C; }
    Class_80159088() : unk1C(0) {}
    virtual ~Class_80159088()
    {
        if (unk1C) {
            delete[] unk1C;
        }
    }
    virtual int fn_80110F74(Struct_80110F74* ctx);
    virtual void fn_v06(unsigned long flags);

    float* unk1C;  // variables
};

// the program in a node's type. Not a member: the vtable would emit it.
static inline const Class_80187B50* fn_80159088_inline(const Class_80110DEC* n)
{
    return (const Class_80187B50*)(n->unk14->unk20 + *(const int*)n->unk14->unk20);
}

int Class_80159088::fn_80110F74(Struct_80110F74* ctx)
{
    // NON-MATCHING: first draft
    int n = fn_80159088_inline(this)->fn_80187B58();
    if (n) {
        unk1C = new float[n];
        if (!unk1C) {
            return 0;
        }
        for (int i = 0; i < n; i++) {
            unk1C[i] = 0.0f;
        }
    }
    return 1;
}

void Class_80159088::fn_v06(unsigned long flags)
{
    // NON-MATCHING: first draft
    const Class_80187B50* p = fn_80159088_inline(this);
    int nVars = p->fn_80187B58();
    int nIn = p->fn_80187B60();
    int nOut = p->fn_80187B68();
    float* in;
    if (!nIn) {
        in = 0;
    } else {
        in = &unk8[numAttributes() - nOut - nIn];
    }
    float* out;
    if (!nOut) {
        out = 0;
    } else {
        out = &unk8[numAttributes() - nOut];
    }
    fn_80187000((const unsigned char*)p, in, nIn, out, nOut, unk1C, nVars);
}
