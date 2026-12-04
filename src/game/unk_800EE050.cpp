#line 2 "c:/ad/jack/src/game/unk_800EE050.cpp"
// The debug menu's "Character preview..." (jackmain/unk_80062640.cpp adds it): an animated model
// placed in front of the camera, a submenu per model of the "animlist" resource with its
// animations, the models shown and the animations playing (numbered in their labels), and the
// "Super-Deluxe Character Preview Tool" (elem/unk_80147104.cpp). All names are placeholders (see
// CLAUDE.md).
// NON-MATCHING: 4 of 36 functions still differ (each has a note).
#include "elem/macros.h"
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
#include "jackmain/vecops.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('m', 'i', 'n', 'f'), 1, 8);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* a);  // finds a resource
void addPermanentFile(const char* name);  // loads a resource file
void* findInList(char* list, const char* name);       // a model's entry in an "animlist"
void* findNextOfType(char* list, int type, char* from);   // the next entry of a type
unsigned long strlcpy(char* dst, const char* src, unsigned long size);  // strlcpy
inline void* findMinfResource(const char* name, ResourceSet* a);  // a 'minf' resource

// An animated model (elem/mud/unk_8012E958.cpp)
class AnimatedModel : public Thing {
public:
    AnimatedModel();
    virtual ~AnimatedModel();

    int addChannel(const char* name, void* a, void* b);  // adds a channel with a model
    int attachEffect(const char* name, int channel);       // attaches an effect
    void setPlacement(const Vec& pos, const Quat& q, void* cell);  // places it
    int queueAnimation(const char* name, int channel, int blend);    // plays an animation
    void removeChannel(int channel);  // removes the channels
    void clearQueue(int channel);  // stops the animations

    char unk90[0xE0];
};

// The tool's page and its "Transform..." submenu (elem/unk_80147104.cpp)
class CharacterPreviewPage : public MenuPage {
public:
    CharacterPreviewPage(CharacterPreview* s);
    virtual void refreshAll();

    CharacterPreview* mPreview;
};

class TransformSubmenu : public MenuItem {
public:
    TransformSubmenu(CharacterPreview* s);

    CharacterPreview* mPreview;
    float mValues[6];
};

class Class_800EFCE4;
class Class_800EFF2C;

// "Character preview..."
class Class_800EE768 : public MenuItem {
public:
    Class_800EE768();
    virtual ~Class_800EE768();
    virtual int setOpen(int open);

    int fn_800EFB64() { return unkA4.size(); }
    int fn_800EFB78() { return unkB4.size(); }

    void fn_800EE3B4();                      // places the model in front of the camera
    void fn_800EED84(Class_800EFCE4* anim);  // plays an animation
    void fn_800EF070();                      // stops the animations
    void fn_800EF1A4(Class_800EFF2C* body);  // shows a model
    void fn_800EF498();                      // removes the models
    void fn_800EF5D0();                      // opens the tool
    void fn_800F0150();                      // attaches the proxy effect

    AnimatedModel* unk98;
    CountedRef<CharacterPreviewPage> unk9C;  // the tool's page
    CharacterPreview* unkA0;                    // what the tool works on
    std::vector<CountedRef<Class_800EFCE4> > unkA4;  // the animations playing
    std::vector<CountedRef<Class_800EFF2C> > unkB4;  // the models shown
    int unkC4;  // blend animation transitions
};

// An animation (or a model): its name and the numbers it was started as
class Class_800EFCE4 : public MenuItem {
public:
    Class_800EFCE4(const char* name);

    void fn_800EE050(int n);  // adds a number to the label
    void fn_800EFE54();  // clears them

    FixedString<100> unk98;  // name
    FixedString<100> unkFC;  // numbers
};

Class_800EFCE4::Class_800EFCE4(const char* name) : unk98(name)
{
    mName = unk98;
}

void Class_800EFCE4::fn_800EFE54()
{
    unkFC.mText[0] = 0;
    mName = unk98;
}

// A model: a submenu of its animations
class Class_800EFF2C : public Class_800EFCE4 {
public:
    Class_800EFF2C(const char* name, Class_800EE768* owner);
    virtual ~Class_800EFF2C() {}
    virtual int setOpen(int open)
    {
        if (open) {
            fn_800EE1A0();
        } else {
            int n = mItems.size();
            for (int i = 3; i < n; i++) {
                if (((Class_800EFCE4*)mItems[i].mPtr)->unkFC.mText[0]) {
                    return 1;
                }
            }
            clearItems();
        }
        return open;
    }

    void fn_800EE1A0();  // fills it

    Class_800EE768* unk160;
};

Class_800EFF2C::Class_800EFF2C(const char* name, Class_800EE768* owner) : Class_800EFCE4(name)
{
    unk160 = owner;
    mCallback = toggleSubmenu;
    mData = 0;
}

static void fn_800EFCC0(MenuItem* item, Class_800EE768* p);
static void fn_800EFEB4(MenuItem* item, Class_800EFF2C* body);
static void fn_800EFED8(Class_800EFCE4* anim, Class_800EFF2C* body);
static void fn_800F0090(MenuItem* item, int* blend);

// A self-relative offset: 1 is none
static inline int* fn_800EE1A0_inline(int* p)
{
    if (*p != 1) {
        return (int*)((char*)p + *p);
    }
    return 0;
}

void Class_800EFCE4::fn_800EE050(int n)
{
    // NON-MATCHING: the original calls this out of line (its RTL is over the inlining limit) and
    // shares one copy of the last call between the arms (cross-jumped); writing that call in each
    // arm keeps it out of line here too, but our two copies differ in how they set r3
    FixedString<100> s;
    FixedString<100>& f = unkFC;
    if (!f.mText[0]) {
        f.format("%d", n);
        s.format("%s [%s]", unk98.mText, f.mText);
    } else {
        s.format("%s, %d", f.mText, n);
        f = s;
        s.format("%s [%s]", unk98.mText, f.mText);
    }
    mName = s;
}

void Class_800EFF2C::fn_800EE1A0()
{
    // NON-MATCHING: 52 of 133 instructions differ (ours has 3 fewer), starting before the call to
    // addPermanentFile.
    addPermanentFile("animlist.res");
    char* list = (char*)findMinfResource("animlist", 0);
    if (list) {
        int* info = (int*)findInList(list, unk98.mText);
        if (info) {
            MenuItem* item = new MenuItem("Show this model");
            item->mCallback = (MenuCallback)fn_800EFEB4;
            item->mData = (int)this;
            addItem(item);
            int* anims = fn_800EE1A0_inline(info + 1);
            int n = anims[1];
            for (int i = 0; i < n; i++) {
                int* e = fn_800EE1A0_inline((int*)((char*)anims + anims[2] + 8) + i);
                if (e[2] == FOURCC('b', 'a', 'n', 'm')) {
                    Class_800EFCE4* a = new Class_800EFCE4((char*)e + e[0]);
                    a->mCallback = (MenuCallback)fn_800EFED8;
                    a->mData = (int)this;
                    addItem(a);
                }
            }
        } else {
            addItem(new MenuItem("couldn't find body resource info"));
        }
    } else {
        addItem(new MenuItem("couldn't get animlist"));
    }
}

void Class_800EE768::fn_800EE3B4()
{
    // NON-MATCHING: only offsets or constants differ near the call to rotationFromDirection; the original has
    // `stfs f0, 0x4(r31)` where ours has `stfs f0, 0xc(r1)` near the call to rotationFromDirection.
    if (!unk98) {
        return;
    }
    Thing* cam = (Thing*)g_sim->cameraStack->top();
    Thing* target = (Thing*)cam->getTarget();
    if (!target) {
        target = cam;
    }
    Vec dir = cam->getRotation().getYAxis();
    dir[2] = 0.0f;
    if (dir.lengthSquared() < 0.001f) {
        dir = target->getRotation().getYAxis();
        dir[2] = 0.0f;
        if (dir.lengthSquared() < 0.001f) {
            dir.mX = 0.0f;
            dir.mY = 1.0f;
        }
    }
    fn_vecops_inline2(dir, 2.5f);
    Vec pos = target->mPosition + dir;
    Quat q = rotationFromDirection(-dir, 0.0f);
    void* cell = target->mZone;
    Vec from = pos + Vec(0.0f, 0.0f, 2.0f);
    Vec to = from - Vec(0.0f, 0.0f, 10.0f);
    SweepHit hit;
    if (fn_80149624((BoxTree*)g_sim->things, unk98, from, to, 0.0f, 0.0f, 0.0f, 0x2010, &hit)) {
        pos = from + (to - from) * hit.mTime;
    }
    unk98->setPlacement(pos, q, cell);
}

Class_800EE768::Class_800EE768() : unk98(0), unk9C(0), unkA0(0)
{
    setName("Character preview...");
    mData = 0;
    mCallback = toggleSubmenu;
}

Class_800EE768::~Class_800EE768()
{
    // the call goes through the vtable: called on `this` it would be resolved statically (the
    // dynamic type is fixed in a destructor), so the original reached it through a pointer
    Class_800EE768* self = this;
    mOpen = self->setOpen(0);
}

int Class_800EE768::setOpen(int open)
{
    // NON-MATCHING: 31 of 193 instructions differ, starting before the call to
    // MenuItem::addItem.
    if (open) {
        unk98 = new AnimatedModel;
        fn_800EE3B4();
        addPermanentFile("animlist.res");
        char* list = (char*)findMinfResource("animlist", 0);
        if (list) {
            MenuItem* item = new MenuItem("Clear all animations");
            item->mCallback = (MenuCallback)fn_800EFCC0;
            item->mData = (int)this;
            addItem(item);
            item = new MenuItem;
            item->mCallback = (MenuCallback)fn_800F0090;
            item->mData = (int)&unkC4;
            addItem(item);
            unkC4 = 1;
            item->activate();
            if (!unkA0) {
                unkA0 = new CharacterPreview(unk98);
            }
            addItem(new TransformSubmenu(unkA0));
            for (char* e = (char*)findNextOfType(list, FOURCC('b', 'o', 'd', 'y'), 0); e; e = (char*)findNextOfType(list, FOURCC('b', 'o', 'd', 'y'), e)) {
                addItem(new Class_800EFF2C(e + *(int*)e, this));
            }
        } else {
            setName("Couldn't get anim list resource.");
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
        clearItems();
        setName("Character preview...");
    }
    return open;
}

void Class_800EE768::fn_800EED84(Class_800EFCE4* anim)
{
    if (unk98 && unk98->queueAnimation(anim->unk98.mText, -1, unkC4)) {
        unkA4.push_back(CountedRef<Class_800EFCE4>(anim));
        anim->fn_800EE050(unkA4.size());
    }
}

void Class_800EE768::fn_800EF070()
{
    for (CountedRef<Class_800EFCE4>* it = unkA4.begin(); it != unkA4.end(); it++) {
        (*it)->fn_800EFE54();
    }
    unkA4.clear();
    if (unk98) {
        unk98->clearQueue(-1);
    }
}

void Class_800EE768::fn_800EF1A4(Class_800EFF2C* body)
{
    if (unk98) {
        fn_800EF498();
        if (unk98->addChannel(body->unk98.mText, (void*)-1, 0) != -1) {
            unkB4.push_back(CountedRef<Class_800EFF2C>(body));
            body->fn_800EE050(unkB4.size());
        }
    }
}

void Class_800EE768::fn_800EF498()
{
    fn_800EF070();
    for (CountedRef<Class_800EFF2C>* it = unkB4.begin(); it != unkB4.end(); it++) {
        (*it)->fn_800EFE54();
    }
    unkB4.clear();
    if (unk98) {
        unk98->removeChannel(-1);
    }
}

void Class_800EE768::fn_800EF5D0()
{
    if (unk98) {
        CountedRef<CharacterPreviewPage>& p = unk9C;
        if (!p.mPtr) {
            if (!unkA0) {
                unkA0 = new CharacterPreview(unk98);
            }
            p = new CharacterPreviewPage(unkA0);
        }
        getRootPage()->mStack->openPage(CountedRef<MenuPage>(unk9C.mPtr));
    }
}

static void fn_800EFCC0(MenuItem* item, Class_800EE768* p)
{
    p->fn_800EF070();
}

static void fn_800EFEB4(MenuItem* item, Class_800EFF2C* body)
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
static void fn_800F0090(MenuItem* item, int* blend)
{
    *blend ^= 1;
    FixedString<100> s;
    s.format("Blend animation transitions: %s", *blend ? "true" : "false");
    item->mName = s;
}

void Class_800EE768::fn_800F0150()
{
    if (unk98) {
        addPermanentFile("levels/test/josh/fx/fx_slug.res");
        addPermanentFile("levels/test/josh/fx/fx_proxy.res");
        unk98->attachEffect("levels/test/josh/fx/fx_proxy", 0);
    }
}

inline void* findMinfResource(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('m', 'i', 'n', 'f'), a);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
