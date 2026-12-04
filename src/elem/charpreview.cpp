#line 2 "c:/ad/jack/src/elem/charpreview.cpp"
// The file name is made up (the original's isn't known).
// The "Super-Deluxe Character Preview Tool" debug menu: a page for an animated model with a
// "Targets..." submenu (the attachment target and the animation channels that are targets) and a
// "Transform..." submenu of float sliders for its position and rotation. The names are made up.
#include "elem/macros.h"
#include <new>
#include <map>
#include <set>
#include <math.h>
#include "elem/thing.h"
#include "elem/fixedstring.h"
#include "elem/mud/menus.h"
#include "elem/charpreview.h"
#include "elem/twig/restype.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);

Vec4 rotationFromEuler(const Vec& angles, int order);  // a rotation from angles
Vec& eulerFromRotation(Vec& angles, const Vec4& rotation, int order);  // angles from a rotation

// An animation channel (elem/mud/animatedmodel.cpp)
struct AnimChannel {
    /* 0x00 */ int mId;
    /* 0x04 */ char mShown[0x10];
    /* 0x14 */ AnimChannel* mNext;
};

// An animated model (elem/mud/animatedmodel.cpp)
class AnimatedModel : public Thing {
public:
    void setPlacement(const Vec& pos, const Quat& rotation);

    /* 0x000 Thing */
    /* 0x090 */ char unk90[0xA8];
    /* 0x138 */ AnimChannel* mChannels;
};

// 0x80147104
CharacterPreview::CharacterPreview(AnimatedModel* model) : mOnChange(0), mChangeData(0), mModel(model), mAttachModel(-1)
{
}

// A submenu that rebuilds its items when it's opened
class RebuildingSubmenu : public MenuItem {
public:
    /* 0x00 MenuItem */

    // 0x801485BC
    RebuildingSubmenu()
    {
        mCallback = toggleSubmenu;
        mData = 0;
    }
    // 0x8014860C
    RebuildingSubmenu(const char* name) : MenuItem(name)
    {
        mCallback = toggleSubmenu;
        mData = 0;
    }
    virtual ~RebuildingSubmenu();
    // 0x8014865C
    virtual int setOpen(int open)
    {
        rebuild(open);
        return open;
    }
    // 0x801486A0
    virtual void refresh() { rebuild(mOpen); }
    virtual void rebuild(int open);
};

// A float slider
class FloatSlider : public MenuItem {
public:
    typedef void (*Func)(FloatSlider* item, int data);

    /* 0x00 MenuItem */

    virtual ~FloatSlider();

    // 0x801486D8
    static void handlePad(const MenuPadInput* pad, int data)
    {
        FloatSlider* item = (FloatSlider*)data;
        if (pad->mBack) {
            item->setValue(item->mChosenValue);
        }
        if (pad->mBack || pad->mChoose) {
            MenuPage* page = item->getRootPage();
            page->clearPadHandler();
            item->highlight(item == page->mSelection.get());
        } else {
            float value = item->mValue;
            item->setValue(pad->mStickX * pad->mFrameTime * item->mStep + value);
        }
    }
    // 0x801487A4
    static void choose(FloatSlider* item)
    {
        item->mChosenValue = item->mValue;
        item->getRootPage()->setPadHandler(handlePad, (int)item);
        item->mColor = 6;
    }
    // 0x801487F0
    FloatSlider()
    {
        mValue = 0.0f;
        mMin = -3.4028235e38f;
        mMax = 3.4028235e38f;
        mStep = 5.0f;
        mCallback = (MenuCallback)choose;
        mOnChange = 0;
        mChangeData = 0;
        mWrap = 0;
        mData = 0;
    }
    // 0x8014887C
    FloatSlider(const char* name, float value, float min, float max, float step, int wrap) : MenuItem(name)
    {
        mOnChange = 0;
        mChangeData = 0;
        mMin = min;
        mMax = max;
        mStep = step;
        mWrap = wrap;
        setValue(value);
        mCallback = (MenuCallback)choose;
        mData = 0;
    }
    void setValue(float value);
    void setMin(float min);
    void setMax(float max);
    void setWrap(int wrap);
    void setStep(float step);
    void setCallback(Func callback, int data);

    /* 0x98 */ Func mOnChange;  // called when the value changes
    /* 0x9C */ int mChangeData;
    /* 0xA0 */ float mChosenValue;  // the value when it was chosen (the back button restores it)
    /* 0xA4 */ float mValue;
    /* 0xA8 */ float mMin;
    /* 0xAC */ float mMax;
    /* 0xB0 */ float mStep;  // per second at full stick
    /* 0xB4 */ int mWrap;  // wraps around instead of clamping
};

// 0x8014816C
FloatSlider::~FloatSlider() {}

// Sets the value, clamped or wrapped
static inline void setClamped(FloatSlider* slider, float value)
{
    if (slider->mWrap) {
        slider->mValue = wrapValue(value, slider->mMin, slider->mMax);
    } else {
        float low = slider->mMin;
        float high = slider->mMax;
        float result;
        if (value > low) {
            if (value < high) {
                result = value;
            } else {
                result = high;
            }
        } else {
            result = low;
        }
        slider->mValue = result;
    }
}

// 0x80148924
void FloatSlider::setValue(float value)
{
    float old = mValue;
    setClamped(this, value);
    if (mOnChange && mValue != old) {
        mOnChange(this, mChangeData);
    }
}

// 0x801489F4
void FloatSlider::setMin(float min)
{
    float old = mValue;
    mMin = min;
    setClamped(this, old);
    if (mOnChange && mValue != old) {
        mOnChange(this, mChangeData);
    }
}

// 0x80148AD0
void FloatSlider::setMax(float max)
{
    float old = mValue;
    mMax = max;
    setClamped(this, old);
    if (mOnChange && mValue != old) {
        mOnChange(this, mChangeData);
    }
}

// 0x80148B9C
void FloatSlider::setWrap(int wrap)
{
    mWrap = wrap;
}

// 0x80148BA4
void FloatSlider::setStep(float step)
{
    mStep = step;
}

// 0x80148BAC
void FloatSlider::setCallback(Func callback, int data)
{
    mOnChange = callback;
    mChangeData = data;
}

static void clearAttachment(MenuItem* item, CharacterPreview* preview);
static void setAllAnimTargets(MenuItem* item, CharacterPreview* preview);
static void clearAllAnimTargets(MenuItem* item, CharacterPreview* preview);

// "Targets..."
class TargetsSubmenu : public RebuildingSubmenu {
public:
    TargetsSubmenu(CharacterPreview* preview);
    // 0x80148424
    virtual ~TargetsSubmenu() {}
    virtual void rebuild(int open);

    /* 0x00 RebuildingSubmenu */
    /* 0x98 */ CharacterPreview* mPreview;
};

// "Transform...": position and rotation (in degrees)
class TransformSubmenu : public RebuildingSubmenu {
public:
    TransformSubmenu(CharacterPreview* preview);
    // 0x80148454
    virtual ~TransformSubmenu() {}
    virtual void rebuild(int open);
    void readTransform();  // reads them from the model
    // 0x80148EAC
    void applyTransform()  // places the model
    {
        Vec pos(*(const Vec*)&mValues[0]);
        Vec angles(*(const Vec*)&mValues[3]);
        Vec4 rotation = rotationFromEuler(Vec(angles *= 0.017453292f), 0);  // degrees to radians
        mPreview->mModel->setPlacement(pos, (const Quat&)rotation);
    }

    /* 0x00 RebuildingSubmenu */
    /* 0x98 */ CharacterPreview* mPreview;
    /* 0x9C */ float mValues[6];  // the position, then the rotation
};

// 0x80148334
RebuildingSubmenu::~RebuildingSubmenu()
{
}

// 0x80148420
void RebuildingSubmenu::rebuild(int open)
{
}

// The tool's page
class CharacterPreviewPage : public MenuPage {
public:
    // 0x80147FA8: the implicit destructor

    CharacterPreviewPage(CharacterPreview* preview);
    virtual void refreshAll();

    /* 0x000 MenuPage */
    /* 0x178 */ CharacterPreview* mPreview;
};

// 0x8014719C
void TargetsSubmenu::rebuild(int open)
{
    // NON-MATCHING: the original'preview iterator compare keeps no stack temporaries
    clearItems();
    if (open) {
        CharacterPreview* preview = mPreview;
        FixedString<100> name;
        const char* model = "<none>";
        std::map<int, ModelName>::iterator it = preview->mModelNames.find((int)preview->mAttachModel);
        if (!(it == preview->mModelNames.end())) {
            model = (*it).second.mText;
        }
        name.format("Attachment model: %s", model);
        addItem(new MenuItem((const char*)name.mText));
        const char* point = mPreview->mAttachPoint.mText;
        if (!*point) {
            point = "<none>";
        }
        name.format("Attachment point: %s", point);
        addItem(new MenuItem((const char*)name.mText));
        MenuItem* item = new MenuItem("Clear attachment target");
        item->mCallback = (MenuCallback)clearAttachment;
        item->mData = (int)mPreview;
        addItem(item);
        item = new MenuItem("Set all anim targets");
        item->mCallback = (MenuCallback)setAllAnimTargets;
        item->mData = (int)mPreview;
        addItem(item);
        item = new MenuItem("Clear all anim targets");
        item->mCallback = (MenuCallback)clearAllAnimTargets;
        item->mData = (int)mPreview;
        addItem(item);
    }
}

// 0x80147390
void TransformSubmenu::readTransform()
{
    const Vec& pos = Vec(mPreview->mModel->mPosition);  // a bound temporary (its address stays in a register)
    Quat rotation = mPreview->mModel->getRotation();
    Vec angles;
    eulerFromRotation(angles, (const Vec4&)rotation, 0);
    mValues[0] = pos.mX;
    mValues[1] = pos[1];
    mValues[2] = pos[2];
    mValues[3] = angles.mX * 57.295776f;
    mValues[4] = angles.mY * 57.295776f;
    mValues[5] = angles.mZ * 57.295776f;
}

// 0x80147458
// A transform slider changed
static void onTransformSlider(FloatSlider* item, int data)
{
    float* value = (float*)data;
    TransformSubmenu* submenu = (TransformSubmenu*)item->mParent;
    int i = value - submenu->mValues;
    FixedString<100> name;
    const char* kinds[2] = {"Translate", "Rotate"};
    const char* axes[3] = {"X", "Y", "Z"};
    *value = item->mValue;
    name.format("%s %s: %.2f", kinds[i / 3], axes[i % 3], *value);
    *(MenuItemName*)item->mName.mText = *(MenuItemName*)name.mText;
    if (submenu->mOpen) {
        submenu->applyTransform();
    }
}

// 0x80147618
void TransformSubmenu::rebuild(int open)
{
    clearItems();
    if (open) {
        readTransform();
        for (int i = 0; i < 6; i++) {
            FloatSlider* item;
            if ((unsigned int)(i - 3) < 3) {
                item = new FloatSlider("", (mValues[i]), -180.0f, 180.0f, 120.0f, 1);
            } else {
                item = new FloatSlider("", mValues[i], -3.4028235e38f, 3.4028235e38f, 2.0f, 0);
            }
            addItem(item);
            item->setCallback(onTransformSlider, (int)&mValues[i]);
            onTransformSlider(item, (int)&mValues[i]);
        }
    }
}

// 0x80148484
// Tells the tool that something changed
void notifyChanged(CharacterPreview* preview)
{
    if (preview->mOnChange) {
        preview->mOnChange(preview->mChangeData);
    }
}

// 0x80148F94
static void refreshPreviewPage(void* data)
{
    static_cast<CharacterPreviewPage*>(data)->refreshAll();
}

// 0x80148FC8
static void closePreviewPage(MenuItem* item, int unused)
{
    MenuPage* page = item->getRootPage();
    page->mStack->closePage(page);
}

// 0x801484B8
CharacterPreviewPage::CharacterPreviewPage(CharacterPreview* preview)
{
    mPreview = preview;
    preview->mOnChange = refreshPreviewPage;
    mPreview->mChangeData = this;
    setName("Super-Deluxe Character Preview Tool");
    mCloseData = 0;
    mCloseCallback = closePreviewPage;
    addItem(new TargetsSubmenu(mPreview));
    addItem(new TransformSubmenu(mPreview));
}

// 0x80148D38
TargetsSubmenu::TargetsSubmenu(CharacterPreview* preview) : RebuildingSubmenu("Targets...")
{
    mPreview = preview;
}

// 0x80148E4C
TransformSubmenu::TransformSubmenu(CharacterPreview* preview) : RebuildingSubmenu("Transform...")
{
    mPreview = preview;
}

// 0x80148570
void CharacterPreviewPage::refreshAll()
{
    int line = mSelectionLine;
    MenuItem::refreshAll();
    moveSelection(0);
    moveSelection(line - mSelectionLine);
}

// 0x80148BB8
static void clearAttachment(MenuItem* item, CharacterPreview* preview)
{
    preview->mAttachModel = -1;
    preview->mAttachPoint.mText[0] = 0;
    notifyChanged(preview);
}

// 0x80148BFC
static void setAllAnimTargets(MenuItem* item, CharacterPreview* preview)
{
    preview->mTargetChannels.clear();
    for (AnimChannel* channel = preview->mModel->mChannels; channel; channel = channel->mNext) {
        preview->mTargetChannels.insert(channel->mId);
    }
    notifyChanged(preview);
}

// 0x80148CB8
static void clearAllAnimTargets(MenuItem* item, CharacterPreview* preview)
{
    preview->mTargetChannels.clear();
    notifyChanged(preview);
}

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
