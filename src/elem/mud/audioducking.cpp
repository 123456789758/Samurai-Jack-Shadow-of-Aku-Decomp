#line 2 "c:/ad/jack/src/elem/mud/audioducking.cpp"
// Audio ducking: while something is playing, two volume controls are moved towards the
// attenuation (one of them inverted) at the activate rate, and back at the deactivate rate. All
// names are placeholders (see CLAUDE.md).
#include <new>
#include "elem/bent/unk_80190F58.h"
#include "elem/bent/debug.h"

extern "C" long long OSGetTime();

// A volume control (game/)
class Class_800F05D8 {
public:
    Class_800F05D8(void* handle);  // fn_800F05D8
    ~Class_800F05D8();             // fn_800F05F4
    void fn_800F06C8(float v);
    float fn_800F0728();

    char unk0[0xC];
};

void* fn_800F03EC(int a);
void* fn_800F0344();
int fn_800F05D0(void* handle);  // playing
float fn_80193504(const long long* t);  // seconds since t

class Class_80153AC8 : public Class_80191558 {
public:
    virtual ~Class_80153AC8() {}
    Class_80153AC8()
        : Class_80191558(fn_80192DE8(), 5), unk18(0.0f), unk1C(-200.0f), unk20(20.0f), unk24(fn_800F03EC(1)),
          unk28(fn_800F0344()), unk34(unk24)
    {
        unk40 = OSGetTime();
    }
    virtual void fn_801916B8();
    void fn_80153B70(float attenuation, float activateRate, float deactivateRate)
    {
        unk1C = activateRate;
        unk20 = deactivateRate;
        unk18 = attenuation;
        if (attenuation != 0.0f && !fn_80191558_inline()) {
            fn_80191558_inline6();
            unk40 = OSGetTime();
        }
    }

    float unk18;  // attenuation
    float unk1C;  // activate rate
    float unk20;  // deactivate rate
    void* unk24;
    Class_800F05D8 unk28;
    Class_800F05D8 unk34;
    long long unk40;  // the last update
};

static Class_80153AC8 lbl_80378FA8;

void Class_80153AC8::fn_801916B8()
{
    // NON-MATCHING: first draft
    float target = fn_800F05D0(unk24) ? unk18 : 0.0f;
    float v = unk28.fn_800F0728();
    float dt = fn_80193504(&unk40);
    unk40 = OSGetTime();
    if (v != target) {
        if (v > target) {
            v = unk1C * dt + v;
            if (v < target) {
                v = target;
            }
        } else {
            v = unk20 * dt + v;
            if (v > target) {
                v = target;
            }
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
    // NON-MATCHING: first draft
#line 85
    ELEM_ASSERT(attenuation <= 0.0f);
    ELEM_ASSERT(activateRate < 0.0f);
    ELEM_ASSERT(deactivateRate > 0.0f);
    lbl_80378FA8.fn_80153B70(attenuation, activateRate, deactivateRate);
}

#include "elem/unk_static48.h"
