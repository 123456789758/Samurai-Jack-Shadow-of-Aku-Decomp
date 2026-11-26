#line 2 "c:/ad/jack/src/game/unk_800EE050.cpp"
// The debug menu's "Character preview..." (jackmain/unk_80062640.cpp adds it): an animated model
// placed in front of the camera, a submenu per model of the "animlist" resource with its
// animations, the models shown and the animations playing (numbered in their labels), and the
// "Super-Deluxe Character Preview Tool" (elem/unk_80147104.cpp). All names are placeholders (see
// CLAUDE.md).
// NON-MATCHING: first draft
#include <new>
#include "elem/unk_80149CAC.h"
#include "elem/unk_80149624.h"
#include "elem/unk_8008D2AC.h"
#include "elem/unk_80147104.h"
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/unk_800FCC7C.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE('surf', 0x21, 0x80);
ELEM_RESTYPE('gshd', 9, 0x20);
ELEM_RESTYPE('tern', 6, 0x20);
ELEM_RESTYPE('wave', 5, 0x20);
ELEM_RESTYPE('sdta', 1, 0x20);
ELEM_RESTYPE('rdms', 0x22, 0x20);
ELEM_RESTYPE('ndbg', 4, 0x20);
ELEM_RESTYPE('node', 0x85, 0x20);
ELEM_RESTYPE('minf', 1, 8);
ELEM_RESTYPE('bmsh', 0x12, 0x20);
ELEM_RESTYPE('body', 0x1B, 0x20);
ELEM_RESTYPE('banm', 0xF, 0x20);

class Class_8013EA5C;
void* fn_8013C9B0(const char* name, unsigned long tag, Class_8013EA5C* a);  // finds a resource
void fn_8013D1DC(const char* name);  // loads a resource file
void* fn_80170788(char* list, const char* name);       // a model's entry in an "animlist"
void* fn_80170828(char* list, int type, char* from);   // the next entry of a type
unsigned long fn_80191BC0(char* dst, const char* src, unsigned long size);  // strlcpy
inline void* fn_800F01D8(const char* name, Class_8013EA5C* a);  // a 'minf' resource

// An animated model (elem/mud/unk_8012E958.cpp)
class Class_8012FCD0 : public Class_80149CAC {
public:
    Class_8012FCD0();
    virtual ~Class_8012FCD0();

    int fn_8012EB44(const char* name, void* a, void* b);  // adds a channel with a model
    int fn_8012EC6C(const char* name, int channel);       // attaches an effect
    void fn_8012FDFC(const Vec& pos, const Quat& q, void* cell);  // places it
    int fn_8012FEBC(const char* name, int channel, int blend);    // plays an animation
    void fn_80130078(int channel);  // removes the channels
    void fn_80130120(int channel);  // stops the animations

    char unk90[0xE0];
};

// The tool's page and its "Transform..." submenu (elem/unk_80147104.cpp)
class Class_801484B8 : public Class_8010AC9C {
public:
    Class_801484B8(Struct_80147104* s);
    virtual void fn_8010E378();

    Struct_80147104* unk178;
};

class Class_80148E4C : public Class_8010DED8 {
public:
    Class_80148E4C(Struct_80147104* s);

    Struct_80147104* unk98;
    float unk9C[6];
};

class Class_800EFCE4;
class Class_800EFF2C;

// "Character preview..."
class Class_800EE768 : public Class_8010DED8 {
public:
    Class_800EE768();
    virtual ~Class_800EE768();
    virtual int fn_v07(int open);

    int fn_800EFB64() { return unkA4.size(); }
    int fn_800EFB78() { return unkB4.size(); }

    void fn_800EE3B4();                      // places the model in front of the camera
    void fn_800EED84(Class_800EFCE4* anim);  // plays an animation
    void fn_800EF070();                      // stops the animations
    void fn_800EF1A4(Class_800EFF2C* body);  // shows a model
    void fn_800EF498();                      // removes the models
    void fn_800EF5D0();                      // opens the tool
    void fn_800F0150();                      // attaches the proxy effect

    Class_8012FCD0* unk98;
    Class_80107B24_Ref<Class_801484B8> unk9C;  // the tool's page
    Struct_80147104* unkA0;                    // what the tool works on
    std::vector<Class_80107B24_Ref<Class_800EFCE4> > unkA4;  // the animations playing
    std::vector<Class_80107B24_Ref<Class_800EFF2C> > unkB4;  // the models shown
    int unkC4;  // blend animation transitions
};

// An animation (or a model): its name and the numbers it was started as
class Class_800EFCE4 : public Class_8010DED8 {
public:
    Class_800EFCE4(const char* name);

    void fn_800EE050(int n);  // adds a number to the label
    void fn_800EFE54();  // clears them

    Class_8008D2AC<100> unk98;  // name
    Class_8008D2AC<100> unkFC;  // numbers
};

Class_800EFCE4::Class_800EFCE4(const char* name) : unk98(name)
{
    *(Class_8008D2AC<100>*)unk20 = unk98;
}

void Class_800EFCE4::fn_800EFE54()
{
    unkFC.unk0[0] = 0;
    *(Class_8008D2AC<100>*)unk20 = unk98;
}

// A model: a submenu of its animations
class Class_800EFF2C : public Class_800EFCE4 {
public:
    Class_800EFF2C(const char* name, Class_800EE768* owner);
    virtual ~Class_800EFF2C() {}
    virtual int fn_v07(int open)
    {
        if (open) {
            fn_800EE1A0();
        } else {
            int n = unk10.size();
            for (int i = 3; i < n; i++) {
                if (((Class_800EFCE4*)unk10[i].unk0)->unkFC.unk0[0]) {
                    return 1;
                }
            }
            fn_8010A5D0();
        }
        return open;
    }

    void fn_800EE1A0();  // fills it

    Class_800EE768* unk160;
};

Class_800EFF2C::Class_800EFF2C(const char* name, Class_800EE768* owner) : Class_800EFCE4(name)
{
    unk160 = owner;
    unk8C = fn_8010E3FC;
    unk90 = 0;
}

static void fn_800EFCC0(Class_8010DED8* item, Class_800EE768* p);
static void fn_800EFEB4(Class_8010DED8* item, Class_800EFF2C* body);
static void fn_800EFED8(Class_800EFCE4* anim, Class_800EFF2C* body);
static void fn_800F0090(Class_8010DED8* item, int* blend);

// A self-relative offset: 1 is none
static inline int* fn_800EE1A0_inline(int* p)
{
    if (1 == (*p)) {
        return 0;
    }
    return (int*)((char*)p + *p);
}

void Class_800EFCE4::fn_800EE050(int n)
{
    // NON-MATCHING: first draft
    Class_8008D2AC<100> s;
    if (!unkFC.unk0[0]) {
        unkFC.fn_8008D2AC("%d", n);
    } else {
        s.fn_8008D2AC("%s, %d", unkFC.unk0, n);
        unkFC = s;
    }
    s.fn_8008D2AC("%s [%s]", unk98.unk0, unkFC.unk0);
    *(Class_8008D2AC<100>*)unk20 = s;
}

void Class_800EFF2C::fn_800EE1A0()
{
    // NON-MATCHING: first draft
    fn_8013D1DC("animlist.res");
    char* list = (char*)fn_800F01D8("animlist", 0);
    if (list) {
        int* info = (int*)fn_80170788(list, unk98.unk0);
        if (info) {
            Class_8010DED8* item = new Class_8010DED8("Show this model");
            item->unk8C = (Func_8010DED8)fn_800EFEB4;
            item->unk90 = (int)this;
            fn_8010A660(item);
            int* anims = fn_800EE1A0_inline(info + 1);
            unsigned int n = anims[1];
            for (int i = 0; i < n; i++) {
                int* e = fn_800EE1A0_inline((int*)((char*)anims + anims[2] + 8) + i);
                if (e[2] == 'banm') {
                    Class_800EFCE4* a = new Class_800EFCE4((char*)e + e[0]);
                    a->unk8C = (Func_8010DED8)fn_800EFED8;
                    a->unk90 = (int)this;
                    fn_8010A660(a);
                }
            }
        } else {
            fn_8010A660(new Class_8010DED8("couldn't find body resource info"));
        }
    } else {
        fn_8010A660(new Class_8010DED8("couldn't get animlist"));
    }
}

void Class_800EE768::fn_800EE3B4()
{
    // NON-MATCHING: first draft
    if (!unk98) {
        return;
    }
    Class_80149CAC* cam = (Class_80149CAC*)lbl_803C020C->cameraStack->fn_800F681C();
    Class_80149CAC* target = (Class_80149CAC*)cam->fn_8014A3B4();
    if (!target) {
        target = cam;
    }
    Vec dir = cam->fn_8014A354().fn_8018EF1C();
    dir.unk8 = 0.0f;
    if (dir.fn_80194800_inline2() < 0.001f) {
        dir = target->fn_8014A354().fn_8018EF1C();
        dir.unk8 = 0.0f;
        if (dir.fn_80194800_inline2() < 0.001f) {
            dir.unk0 = 0.0f;
            dir.unk4 = 1.0f;
        }
    }
    dir = dir.fn_80194800_inline3() * 2.5f;
    Vec pos(target->unk7C.unk0 + dir.unk0, target->unk7C.unk4 + dir.unk4, target->unk7C.unk8 + dir.unk8);
    Quat q = fn_800FCBB8(-dir, 0.0f);
    Struct_80149624_Hit hit;
    void* cell = target->unk78;
    Vec from(pos.unk0 + 0.0f, pos.unk4 + 0.0f, pos.unk8 + 2.0f);
    Vec to(from.unk0 - 0.0f, from.unk4 - 0.0f, from.unk8 - 10.0f);
    if (fn_80149624(0.0f, 0.0f, 0.0f, (Class_8017D3F8*)lbl_803C020C->things, unk98, from, to, 0x2010, &hit)) {
        float t = hit.unk18;
        pos.unk0 = from.unk0 + (to.unk0 - from.unk0) * t;
        pos.unk4 = from.unk4 + (to.unk4 - from.unk4) * t;
        pos.unk8 = from.unk8 + (to.unk8 - from.unk8) * t;
    }
    unk98->fn_8012FDFC(pos, q, cell);
}

Class_800EE768::Class_800EE768() : unk98(0), unk9C(0), unkA0(0)
{
    // NON-MATCHING: first draft
    fn_8010AA38("Character preview...");
    unk90 = 0;
    unk8C = fn_8010E3FC;
}

Class_800EE768::~Class_800EE768()
{
    // NON-MATCHING: first draft
    unk94 = fn_v07(0);
}

int Class_800EE768::fn_v07(int open)
{
    // NON-MATCHING: first draft
    if (open) {
        unk98 = new Class_8012FCD0;
        fn_800EE3B4();
        fn_8013D1DC("animlist.res");
        char* list = (char*)fn_800F01D8("animlist", 0);
        if (list) {
            Class_8010DED8* item = new Class_8010DED8("Clear all animations");
            item->unk8C = (Func_8010DED8)fn_800EFCC0;
            item->unk90 = (int)this;
            fn_8010A660(item);
            item = new Class_8010DED8;
            item->unk8C = (Func_8010DED8)fn_800F0090;
            item->unk90 = (int)&unkC4;
            fn_8010A660(item);
            unkC4 = 1;
            item->fn_8010E2F4();
            if (!unkA0) {
                unkA0 = new Struct_80147104(unk98);
            }
            fn_8010A660(new Class_80148E4C(unkA0));
            for (char* e = (char*)fn_80170828(list, 'body', 0); e; e = (char*)fn_80170828(list, 'body', e)) {
                fn_8010A660(new Class_800EFF2C(e + *(int*)e, this));
            }
        } else {
            fn_8010AA38("Couldn't get anim list resource.");
        }
    } else {
        fn_800EF070();
        fn_800EF498();
        delete unk98;
        unk98 = 0;
        if (unkA0) {
            delete unkA0;
        }
        unkA0 = 0;
        unk9C = 0;
        fn_8010A5D0();
        fn_8010AA38("Character preview...");
    }
    return open;
}

void Class_800EE768::fn_800EED84(Class_800EFCE4* anim)
{
    // NON-MATCHING: first draft
    if (unk98 && unk98->fn_8012FEBC(anim->unk98.unk0, -1, unkC4)) {
        unkA4.push_back(Class_80107B24_Ref<Class_800EFCE4>(anim));
        anim->fn_800EE050(unkA4.size());
    }
}

void Class_800EE768::fn_800EF070()
{
    // NON-MATCHING: first draft
    for (Class_80107B24_Ref<Class_800EFCE4>* it = unkA4.begin(); it != unkA4.end(); it++) {
        (*it)->fn_800EFE54();
    }
    unkA4.clear();
    if (unk98) {
        unk98->fn_80130120(-1);
    }
}

void Class_800EE768::fn_800EF1A4(Class_800EFF2C* body)
{
    // NON-MATCHING: first draft
    if (unk98) {
        fn_800EF498();
        if (unk98->fn_8012EB44(body->unk98.unk0, (void*)-1, 0) != -1) {
            unkB4.push_back(Class_80107B24_Ref<Class_800EFF2C>(body));
            body->fn_800EE050(unkB4.size());
        }
    }
}

void Class_800EE768::fn_800EF498()
{
    // NON-MATCHING: first draft
    fn_800EF070();
    for (Class_80107B24_Ref<Class_800EFF2C>* it = unkB4.begin(); it != unkB4.end(); it++) {
        (*it)->fn_800EFE54();
    }
    unkB4.clear();
    if (unk98) {
        unk98->fn_80130078(-1);
    }
}

void Class_800EE768::fn_800EF5D0()
{
    // NON-MATCHING: first draft
    if (unk98) {
        if (!unk9C.unk0) {
            if (!unkA0) {
                unkA0 = new Struct_80147104(unk98);
            }
            unk9C = new Class_801484B8(unkA0);
        }
        fn_8010E4E0()->unk170->fn_8010BFCC(Class_80107B24_Ref<Class_8010AC9C>(unk9C.unk0));
    }
}

static void fn_800EFCC0(Class_8010DED8* item, Class_800EE768* p)
{
    p->fn_800EF070();
}

static void fn_800EFEB4(Class_8010DED8* item, Class_800EFF2C* body)
{
    body->unk160->fn_800EF1A4(body);
}

static void fn_800EFED8(Class_800EFCE4* anim, Class_800EFF2C* body)
{
    if (!body->unk160->fn_800EFB78()) {
        body->unk160->fn_800EF1A4(body);
    }
    body->unk160->fn_800EED84(anim);
}

// "Blend animation transitions"
static void fn_800F0090(Class_8010DED8* item, int* blend)
{
    *blend ^= 1;
    Class_8008D2AC<100> s;
    s.fn_8008D2AC("Blend animation transitions: %s", *blend ? "true" : "false");
    *(Class_8008D2AC<100>*)item->unk20 = s;
}

void Class_800EE768::fn_800F0150()
{
    if (unk98) {
        fn_8013D1DC("levels/test/josh/fx/fx_slug.res");
        fn_8013D1DC("levels/test/josh/fx/fx_proxy.res");
        unk98->fn_8012EC6C("levels/test/josh/fx/fx_proxy", 0);
    }
}

inline void* fn_800F01D8(const char* name, Class_8013EA5C* a)
{
    return fn_8013C9B0(name, 'minf', a);
}

#include "elem/unk_static48.h"
