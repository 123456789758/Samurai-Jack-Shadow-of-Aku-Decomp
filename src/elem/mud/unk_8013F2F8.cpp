#line 2 "c:/ad/jack/src/elem/mud/unk_8013F2F8.cpp"
// A state sequencer node: the current state's value runs from its start to its end at the node's
// speed, then the first enabled state in its transition list follows. Attributes: 0 enabled,
// 1 speed, 2 state (1-based, 0 for none), 3 value, then per state: active, enabled, start, end.
// All names are placeholders (see CLAUDE.md).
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

class Class_8013F2F8 : public Class_80110DEC {
public:
    virtual void fn_v06(unsigned long flags);

    // The next enabled state after state (only backward ones, negative, unless done)
    int fn_8013F66C(int state, int done)
    {
        // NON-MATCHING: first draft
        char* t = (char*)unk14 + 0x20;
        int* e = (int*)(t + *(int*)t) + (state - 1);
        const char* p = (const char*)e + *e;
        int c = *p;
        while (c) {
            p++;
            if (!done || c < 1) {
                int s = c < 0 ? -c : c;
                if (unk8[s * 4 + 1] != 0.0f) {
                    return s;
                }
            }
            c = *p;
        }
        return 0;
    }
};

void Class_8013F2F8::fn_v06(unsigned long flags)
{
    // NON-MATCHING: first draft
    float* a = unk8;
    if (a[0] == 0.0f) {
        return;
    }
    char* t = (char*)unk14;
    int n = *(int*)(t + 0x1C);
    int state = (int)a[2];
    if (state <= 0 || state > n) {
        return;
    }
    int first = (state - 1) * 4;
    int cur = first;
    float speed = a[1];
    if (a[1] < 0.0f) {
        speed = 0.0f;
    }
    float end = a[cur + 7];
    float dt = unk0->unk8->unk18;
    float v;
    bool done;
    if (!(end < a[cur + 6])) {
        v = speed * dt + a[3];
        done = v >= end;
    } else {
        v = a[3] - speed * dt;
        done = v <= end;
    }
    for (int i = 0;; i++) {
        int next = fn_8013F66C(state, done);
        if (next == 0) {
            if (done) {
                v = end;
            }
            break;
        }
        cur = (next - 1) * 4;
        end = a[cur + 7];
        v = a[cur + 6];
        done = v == end;
        if (i > n) {
            state = 0;
            done = true;
            break;
        }
        state = next;
    }
    a[3] = v;
    unk8[2] = state;
    unk8[first + 4] = 0.0f;
    unk8[cur + 4] = 1.0f;
    if (!done) {
        fn_80110D58(0x80000000);
    }
}

#include "elem/unk_static48.h"
