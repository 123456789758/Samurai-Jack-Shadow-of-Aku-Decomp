#line 2 "c:/ad/jack/src/elem/mud/audioducking.cpp"
// Audio ducking: while something is playing, two volume controls are moved towards the
// attenuation (one of them inverted) at the activate rate, and back at the deactivate rate. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/debug.h"

extern "C" long long OSGetTime();

#include "game/unk_800F0344.h"  // the sound buses and their volume controls

// A time stamp (elem/bent/timer.cpp)
class Class_80193504 {
public:
    Class_80193504() { unk0 = OSGetTime(); }
    float fn_80193504();  // seconds since it was set
    void fn_80193504_inline() { unk0 = OSGetTime(); }

    long long unk0;
};

class Class_80153AC8 : public Class_80191558 {
public:
    Class_80153AC8()
        : Class_80191558(fn_80192DE8(), 5), unk18(0.0f), unk1C(-200.0f), unk20(20.0f), unk24(fn_800F03EC(1)),
          unk28(fn_800F0344()), unk34(unk24)
    {
    }
    virtual void fn_801916B8();
    void fn_80153B70(float attenuation, float activateRate, float deactivateRate)
    {
        unk1C = activateRate;
        unk20 = deactivateRate;
        unk18 = attenuation;
        if (attenuation != 0.0f && !fn_80191558_inline()) {
            fn_80191558_inline6();
            unk40.fn_80193504_inline();
        }
    }

    float unk18;  // attenuation
    float unk1C;  // activate rate
    float unk20;  // deactivate rate
    Class_800F04A4* unk24;  // the bus it watches
    Class_800F05D8 unk28;
    Class_800F05D8 unk34;
    Class_80193504 unk40;  // the last update
};

static Class_80153AC8 lbl_80378FA8;

void Class_80153AC8::fn_801916B8()
{
    // NON-MATCHING: the original tests n >= target (n <= target) and jumps over one shared
    // n = target (cross-jumped); a goto to `v = n` after a single clamp gives that (98.7%), the
    // early-return min/max inlines don't
    float target = unk24->fn_800F05D0() ? unk18 : 0.0f;
    float v = unk28.fn_800F0728();
    float dt = unk40.fn_80193504();
    unk40.fn_80193504_inline();
    if (v != target) {
        if (target < v) {
            float n = unk1C * dt + v;
            if (n < target) {
                n = target;
            }
            v = n;
        } else {
            float n = unk20 * dt + v;
            if (n > target) {
                n = target;
            }
            v = n;
        }
        unk28.fn_800F06C8(v);
        unk34.fn_800F06C8(-v);
    }
    if (v != target || unk18 != 0.0f) {
        unkC = unk8->unk0 + 1;
        fn_80191558_inline4(&unk8->unk31C[unkC & 63]);
    }
}

void fn_801537D8(float attenuation, float activateRate, float deactivateRate)
{
#line 85
    ELEM_ASSERT(attenuation <= 0.0f);
    ELEM_ASSERT(activateRate < 0.0f);
    ELEM_ASSERT(deactivateRate > 0.0f);
    lbl_80378FA8.fn_80153B70(attenuation, activateRate, deactivateRate);
}

#include "elem/unk_static48.h"
