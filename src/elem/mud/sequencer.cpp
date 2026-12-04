#line 2 "c:/ad/jack/src/elem/mud/sequencer.cpp"
// The file name is made up (the original's isn't known).
// A state sequencer node: the current state's value runs from its start to its end at the node's
// speed, then the first enabled state in its transition list follows. Attributes: 0 enabled,
// 1 speed, 2 state (1-based, 0 for none), 3 value, then per state: active, enabled, start, end.
// The type name is "sequencer" (elem/mud/noderegistry.cpp).
#include "elem/macros.h"
#include <new>
#include "elem/mud/nodegraph.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

// The states' transition lists: their number, then where they are (each a self-relative
// string of signed state numbers)
struct TransitionLists {
    const int* begin() const { return (const int*)((const char*)&mOffset + mOffset); }
    const int& operator[](int i) const { return begin()[i]; }

    /* 0x00 */ int mCount;
    /* 0x04 */ int mOffset;
};

// The sequencer's part of its NodeDef
struct SequencerNodeDef {
    /* 0x00 */ char unk0[0x1C];  // the NodeDef
    /* 0x1C */ TransitionLists mTransitions;
};

class SequencerNode : public Node {
public:
    // 0x8013F64C: the implicit destructor
    virtual void updateNode(unsigned long flags);

    // 0x8013F66C
    // The next enabled state after state (once it is done, only from the negative entries)
    int findNextState(int state, int done)
    {
        const TransitionLists& lists = ((const SequencerNodeDef*)mDef)->mTransitions;
        const int& offset = lists[state - 1];
        const char* entry = (const char*)&offset + offset;
        int code;
        while ((code = *entry++) != 0) {
            if (!done || code < 1) {
                int next = code < 0 ? -code : code;
                if (getAttribute(next * 4 + 1) != 0.0f) {
                    return next;
                }
            }
        }
        return 0;
    }
};

// 0x8013F2F8
void SequencerNode::updateNode(unsigned long flags)
{
    // NON-MATCHING: a float test the original has in the bso form (cror + bso; unsolved, see
    // CLAUDE.md); the original's stack frame is 0x8 bytes larger; 106 of 160 instructions differ
    // (ours has 6 fewer).
    float* attrs = mAttributes;
    if (attrs[0] == 0.0f) {
        return;
    }
    int count = ((const SequencerNodeDef*)mDef)->mTransitions.mCount;
    int state = (int)attrs[2];
    if (state <= 0 || state > count) {
        return;
    }
    int first = (state - 1) * 4;
    int cur = first;
    float speed = attrs[1];
    if (attrs[1] < 0.0f) {
        speed = 0.0f;
    }
    float end = attrs[cur + 7];
    float timeStep = mGraph->mManager->mScaledFrameTime;
    float value;
    bool done;
    if (!(end < attrs[cur + 6])) {
        value = speed * timeStep + attrs[3];
        done = value >= end;
    } else {
        value = attrs[3] - speed * timeStep;
        done = value <= end;
    }
    for (int i = 0;; i++) {
        int next = findNextState(state, done);
        if (next == 0) {
            if (done) {
                value = end;
            }
            break;
        }
        cur = (next - 1) * 4;
        end = attrs[cur + 7];
        value = attrs[cur + 6];
        done = value == end;
        if (i > count) {
            state = 0;
            done = true;
            break;
        }
        state = next;
    }
    attrs[3] = value;
    mAttributes[2] = state;
    mAttributes[first + 4] = 0.0f;
    mAttributes[cur + 4] = 1.0f;
    if (!done) {
        markDirty(0x80000000);
    }
}

#include "elem/unk_static48.h"
