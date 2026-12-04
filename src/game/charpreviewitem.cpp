#line 2 "c:/ad/jack/src/game/charpreviewitem.cpp"
// The file name is made up (the original's isn't known).
// The debug menu's "Character preview..." (jackmain/debugmenu.cpp adds it): an animated model
// placed in front of the camera, a submenu per model of the "animlist" resource with its
// animations, the models shown and the animations playing (numbered in their labels), and the
// "Super-Deluxe Character Preview Tool" (elem/charpreview.cpp). The names are made up.
// NON-MATCHING: 4 of 36 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include "elem/thing.h"
#include "elem/sweep.h"
#include "elem/fixedstring.h"
#include "elem/charpreview.h"
#include "elem/mud/menus.h"
#include "elem/mud/sim.h"
#include "elem/mud/camerastack.h"
#include "elem/mud/angles.h"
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
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void addPermanentFile(const char* name);  // loads a resource file
void* findInList(char* list, const char* name);       // a model's entry in an "animlist"
void* findNextOfType(char* list, int type, char* from);   // the next entry of a type
unsigned long strlcpy(char* dst, const char* src, unsigned long size);
inline void* findMinfResource(const char* name, ResourceSet* set);  // a 'minf' resource

// An animated model (elem/mud/animatedmodel.cpp)
class AnimatedModel : public Thing {
public:
    AnimatedModel();
    virtual ~AnimatedModel();

    int addChannel(const char* name, void* a, void* b);  // adds a channel with a model
    int attachEffect(const char* name, int channel);
    void setPlacement(const Vec& pos, const Quat& q, void* cell);  // places it
    int queueAnimation(const char* name, int channel, int blend);    // plays an animation
    void removeChannel(int channel);  // removes the channels
    void clearQueue(int channel);  // stops the animations

    /* 0x90 */ char unk90[0xE0];
};

// The tool's page and its "Transform..." submenu (elem/charpreview.cpp)
class CharacterPreviewPage : public MenuPage {
public:
    CharacterPreviewPage(CharacterPreview* s);
    virtual void refreshAll();

    /* 0x178 */ CharacterPreview* mPreview;
};

class TransformSubmenu : public MenuItem {
public:
    TransformSubmenu(CharacterPreview* s);

    /* 0x98 */ CharacterPreview* mPreview;
    /* 0x9C */ float mValues[6];
};

class PreviewAnimItem;
class PreviewModelItem;

// "Character preview..."
class CharacterPreviewItem : public MenuItem {
public:
    CharacterPreviewItem();
    virtual ~CharacterPreviewItem();
    virtual int setOpen(int open);

    // 0x800EFB64
    int animCount() { return mAnims.size(); }
    // 0x800EFB78
    int modelCount() { return mModels.size(); }

    void placeInFront();                      // places the model in front of the camera
    void playAnimation(PreviewAnimItem* anim);
    void stopAnimations();
    void showModel(PreviewModelItem* body);
    void removeModels();                      // removes the models
    void openTool();
    void attachProxyEffect();

    /* 0x98 */ AnimatedModel* mModel;
    /* 0x9C */ CountedRef<CharacterPreviewPage> mPage;  // the tool's page
    /* 0xA0 */ CharacterPreview* mPreview;                    // what the tool works on
    /* 0xA4 */ std::vector<CountedRef<PreviewAnimItem> > mAnims;  // the animations playing
    /* 0xB4 */ std::vector<CountedRef<PreviewModelItem> > mModels;  // the models shown
    /* 0xC4 */ int mBlendTransitions;  // blend animation transitions
};

// An animation (or a model): its name and the numbers it was started as
class PreviewAnimItem : public MenuItem {
public:
    // 0x800EFA48: the implicit destructor
    PreviewAnimItem(const char* name);

    void addNumber(int n);  // adds a number to the label
    void clear();

    /* 0x98 */ FixedString<100> mAnimName;  // name
    /* 0xFC */ FixedString<100> mNumbers;
};

// 0x800EFCE4
PreviewAnimItem::PreviewAnimItem(const char* name) : mAnimName(name)
{
    mName = mAnimName;
}

// 0x800EFE54
void PreviewAnimItem::clear()
{
    mNumbers.mText[0] = 0;
    mName = mAnimName;
}

// A model: a submenu of its animations
class PreviewModelItem : public PreviewAnimItem {
public:
    PreviewModelItem(const char* name, CharacterPreviewItem* owner);
    // 0x800EFB34
    virtual ~PreviewModelItem() {}
    // 0x800F000C
    virtual int setOpen(int open)
    {
        if (open) {
            fill();
        } else {
            int count = mItems.size();
            for (int i = 3; i < count; i++) {
                if (((PreviewAnimItem*)mItems[i].mPtr)->mNumbers.mText[0]) {
                    return 1;
                }
            }
            clearItems();
        }
        return open;
    }

    void fill();  // fills it

    /* 0x160 */ CharacterPreviewItem* mOwner;
};

// 0x800EFF2C
PreviewModelItem::PreviewModelItem(const char* name, CharacterPreviewItem* owner) : PreviewAnimItem(name)
{
    mOwner = owner;
    mCallback = toggleSubmenu;
    mData = 0;
}

static void previewStop(MenuItem* item, CharacterPreviewItem* p);
static void previewShowModel(MenuItem* item, PreviewModelItem* body);
static void previewPlayAnim(PreviewAnimItem* anim, PreviewModelItem* body);
static void toggleBlend(MenuItem* item, int* blend);

// A self-relative offset: 1 is none
static inline int* relOffset(int* offset)
{
    if (*offset != 1) {
        return (int*)((char*)offset + *offset);
    }
    return 0;
}

// 0x800EE050
void PreviewAnimItem::addNumber(int number)
{
    // NON-MATCHING: the original calls this out of line (its RTL is over the inlining limit) and
    // shares one copy of the last call between the arms (cross-jumped); writing that call in each
    // arm keeps it out of line here too, but our two copies differ in how they set r3
    FixedString<100> text;
    FixedString<100>& numbers = mNumbers;
    if (!numbers.mText[0]) {
        numbers.format("%d", number);
        text.format("%s [%s]", mAnimName.mText, numbers.mText);
    } else {
        text.format("%s, %d", numbers.mText, number);
        numbers = text;
        text.format("%s [%s]", mAnimName.mText, numbers.mText);
    }
    mName = text;
}

// 0x800EE1A0
void PreviewModelItem::fill()
{
    // NON-MATCHING: 52 of 133 instructions differ (ours has 3 fewer), starting before the call to
    // addPermanentFile.
    addPermanentFile("animlist.res");
    char* list = (char*)findMinfResource("animlist", 0);
    if (list) {
        int* info = (int*)findInList(list, mAnimName.mText);
        if (info) {
            MenuItem* item = new MenuItem("Show this model");
            item->mCallback = (MenuCallback)previewShowModel;
            item->mData = (int)this;
            addItem(item);
            int* anims = relOffset(info + 1);
            int count = anims[1];
            for (int i = 0; i < count; i++) {
                int* entry = relOffset((int*)((char*)anims + anims[2] + 8) + i);
                if (entry[2] == FOURCC('b', 'a', 'n', 'm')) {
                    PreviewAnimItem* animItem = new PreviewAnimItem((char*)entry + entry[0]);
                    animItem->mCallback = (MenuCallback)previewPlayAnim;
                    animItem->mData = (int)this;
                    addItem(animItem);
                }
            }
        } else {
            addItem(new MenuItem("couldn't find body resource info"));
        }
    } else {
        addItem(new MenuItem("couldn't get animlist"));
    }
}

// 0x800EE3B4
void CharacterPreviewItem::placeInFront()
{
    // NON-MATCHING: only offsets or constants differ near the call to rotationFromDirection; the original has
    // `stfs f0, 0x4(r31)` where ours has `stfs f0, 0xc(r1)` near the call to rotationFromDirection.
    if (!mModel) {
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
    scaleToLength(dir, 2.5f);
    Vec pos = target->mPosition + dir;
    Quat rot = rotationFromDirection(-dir, 0.0f);
    void* cell = target->mZone;
    Vec from = pos + Vec(0.0f, 0.0f, 2.0f);
    Vec to = from - Vec(0.0f, 0.0f, 10.0f);
    SweepHit hit;
    if (sweepTree((BoxTree*)g_sim->things, mModel, from, to, 0.0f, 0.0f, 0.0f, 0x2010, &hit)) {
        pos = from + (to - from) * hit.mTime;
    }
    mModel->setPlacement(pos, rot, cell);
}

// 0x800EE768
CharacterPreviewItem::CharacterPreviewItem() : mModel(0), mPage(0), mPreview(0)
{
    setName("Character preview...");
    mData = 0;
    mCallback = toggleSubmenu;
}

// 0x800EE800
CharacterPreviewItem::~CharacterPreviewItem()
{
    // the call goes through the vtable: called on `this` it would be resolved statically (the
    // dynamic type is fixed in a destructor), so the original reached it through a pointer
    CharacterPreviewItem* self = this;
    mOpen = self->setOpen(0);
}

// 0x800EEA80
int CharacterPreviewItem::setOpen(int open)
{
    // NON-MATCHING: 31 of 193 instructions differ, starting before the call to
    // MenuItem::addItem.
    if (open) {
        mModel = new AnimatedModel;
        placeInFront();
        addPermanentFile("animlist.res");
        char* list = (char*)findMinfResource("animlist", 0);
        if (list) {
            MenuItem* item = new MenuItem("Clear all animations");
            item->mCallback = (MenuCallback)previewStop;
            item->mData = (int)this;
            addItem(item);
            item = new MenuItem;
            item->mCallback = (MenuCallback)toggleBlend;
            item->mData = (int)&mBlendTransitions;
            addItem(item);
            mBlendTransitions = 1;
            item->activate();
            if (!mPreview) {
                mPreview = new CharacterPreview(mModel);
            }
            addItem(new TransformSubmenu(mPreview));
            for (char* body = (char*)findNextOfType(list, FOURCC('b', 'o', 'd', 'y'), 0); body; body = (char*)findNextOfType(list, FOURCC('b', 'o', 'd', 'y'), body)) {
                addItem(new PreviewModelItem(body + *(int*)body, this));
            }
        } else {
            setName("Couldn't get anim list resource.");
        }
    } else {
        stopAnimations();
        removeModels();
        delete mModel;
        mModel = 0;
        if (mPreview) {
            delete mPreview;
        }
        mPreview = 0;
        mPage = 0;
        clearItems();
        setName("Character preview...");
    }
    return open;
}

// 0x800EED84
void CharacterPreviewItem::playAnimation(PreviewAnimItem* anim)
{
    if (mModel && mModel->queueAnimation(anim->mAnimName.mText, -1, mBlendTransitions)) {
        mAnims.push_back(CountedRef<PreviewAnimItem>(anim));
        anim->addNumber(mAnims.size());
    }
}

// 0x800EF070
void CharacterPreviewItem::stopAnimations()
{
    for (CountedRef<PreviewAnimItem>* it = mAnims.begin(); it != mAnims.end(); it++) {
        (*it)->clear();
    }
    mAnims.clear();
    if (mModel) {
        mModel->clearQueue(-1);
    }
}

// 0x800EF1A4
void CharacterPreviewItem::showModel(PreviewModelItem* body)
{
    if (mModel) {
        removeModels();
        if (mModel->addChannel(body->mAnimName.mText, (void*)-1, 0) != -1) {
            mModels.push_back(CountedRef<PreviewModelItem>(body));
            body->addNumber(mModels.size());
        }
    }
}

// 0x800EF498
void CharacterPreviewItem::removeModels()
{
    stopAnimations();
    for (CountedRef<PreviewModelItem>* it = mModels.begin(); it != mModels.end(); it++) {
        (*it)->clear();
    }
    mModels.clear();
    if (mModel) {
        mModel->removeChannel(-1);
    }
}

// 0x800EF5D0
void CharacterPreviewItem::openTool()
{
    if (mModel) {
        CountedRef<CharacterPreviewPage>& countedRef = mPage;
        if (!countedRef.mPtr) {
            if (!mPreview) {
                mPreview = new CharacterPreview(mModel);
            }
            countedRef = new CharacterPreviewPage(mPreview);
        }
        getRootPage()->mStack->openPage(CountedRef<MenuPage>(mPage.mPtr));
    }
}

// 0x800EFCC0
static void previewStop(MenuItem* item, CharacterPreviewItem* characterPreviewItem)
{
    characterPreviewItem->stopAnimations();
}

// 0x800EFEB4
static void previewShowModel(MenuItem* item, PreviewModelItem* body)
{
    body->mOwner->showModel(body);
}

// 0x800EFED8
static void previewPlayAnim(PreviewAnimItem* anim, PreviewModelItem* body)
{
    if (!body->mOwner->modelCount()) {
        body->mOwner->showModel(body);
    }
    body->mOwner->playAnimation(anim);
}

// 0x800F0090
// "Blend animation transitions"
static void toggleBlend(MenuItem* item, int* blend)
{
    *blend ^= 1;
    FixedString<100> fixedString;
    fixedString.format("Blend animation transitions: %s", *blend ? "true" : "false");
    item->mName = fixedString;
}

// 0x800F0150
void CharacterPreviewItem::attachProxyEffect()
{
    if (mModel) {
        addPermanentFile("levels/test/josh/fx/fx_slug.res");
        addPermanentFile("levels/test/josh/fx/fx_proxy.res");
        mModel->attachEffect("levels/test/josh/fx/fx_proxy", 0);
    }
}

// 0x800F01D8 (the first copy)
inline void* findMinfResource(const char* name, ResourceSet* files)
{
    return findResource(name, FOURCC('m', 'i', 'n', 'f'), files);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
