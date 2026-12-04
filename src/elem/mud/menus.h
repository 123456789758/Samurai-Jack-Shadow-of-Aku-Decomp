#ifndef ELEM_MUD_MENUS_H
#define ELEM_MUD_MENUS_H
// The file name is made up (the original's isn't known).
// The debug menus (elem/mud/menus.cpp): reference-counted items that hold items (a tree,
// shown one item per line), pages (an item drawn in a window of its own, with a selection) and the
// stack of open pages. All the names are made up.
#include <vector>
#include "elem/bent/vecmath.h"
#include "elem/weakref.h"
#include "elem/fixedstring.h"

// Reference counted, deleted through the virtual destructor (its vtable is at 0x80228978)
class RefCounted {
public:
    RefCounted() : mRefs(0) {}
    // 0x80064684 (the first copy; one per file that deletes menu items)
    virtual ~RefCounted() {}

    /* 0x00 */ int mRefs;
    /* 0x04 vtable */
};

// A counted reference to a RefCounted object
template <class T>
class CountedRef {
public:
    CountedRef(T* target) : mPtr(target)
    {
        if (mPtr) {
            mPtr->RefCounted::mRefs++;
        }
    }
    CountedRef(const CountedRef& other) : mPtr(other.mPtr)
    {
        if (mPtr) {
            mPtr->RefCounted::mRefs++;
        }
    }
    ~CountedRef()
    {
        T* target = mPtr;
        if (target && --target->RefCounted::mRefs == 0) {
            delete target;
        }
        mPtr = 0;
    }
    CountedRef& operator=(const CountedRef& other)
    {
        T* target = other.mPtr;
        if (mPtr != target) {
            if (target) {
                target->RefCounted::mRefs++;
            }
            T* old = mPtr;
            if (old && --old->RefCounted::mRefs == 0) {
                delete old;
            }
            mPtr = target;
        }
        return *this;
    }
    CountedRef& operator=(T* target)
    {
        if (mPtr != target) {
            if (target) {
                target->RefCounted::mRefs++;
            }
            T* old = mPtr;
            if (old && --old->RefCounted::mRefs == 0) {
                delete old;
            }
            mPtr = target;
        }
        return *this;
    }
    T* operator->() const { return mPtr; }

    /* 0x00 */ T* mPtr;
};

template <class T>
inline bool operator==(const CountedRef<T>& left, const CountedRef<T>& right)
{
    return left.mPtr == right.mPtr;
}

template <class T>
inline bool operator==(const CountedRef<T>& left, T* const& right)
{
    return left.mPtr == right;
}

class MenuItem;
class MenuPage;

// An item's name, copied as a whole
struct MenuItemName {
    /* 0x00 */ char mText[0x64];
};

typedef void (*MenuCallback)(MenuItem* item, int data);

// An item. Its list base holds the pages' weak pointers to it (their selection).
class MenuItem : public RefCounted, public ScopedRefList {
public:
    MenuItem();
    MenuItem(const char* name);
    MenuItem(char* name);
    // 0x8010D924
    virtual ~MenuItem() {}
    virtual MenuPage* asPage();  // the page it is, or 0
    virtual int isSelectable();
    virtual void activate();     // chosen: calls the callback
    virtual void highlight(int on);  // sets the color for (not) being the selection
    virtual void refresh();      // called on every item by refreshAll (nothing here)
    virtual void refreshAll();
    virtual int setOpen(int open);  // fills or empties a submenu; returns whether it is open

    void clearItems();
    void addItem(MenuItem* item);
    MenuItem* addTextItem(const char* fmt, ...);  // a new item named with the formatted text
    MenuItem* setName(const char* fmt, ...);
    int drawItems(const float* pos, const struct MenuStyle* style, int skip, int count);  // draws
    MenuItem* getParent() const;
    int getItemCount() const;
    MenuItem* getItem(int index) const;
    MenuItem& copyName(const MenuItemName& name);
    char* getName();
    void setColor(int color);
    void setFixedColor(int color);
    MenuItem* setCallback(MenuCallback callback, int data);
    int isOpen() const;
    void open();
    int close();   // returns whether it closed
    int toggle();  // returns whether it is open now
    void sortItems();  // by name
    void sortItemRange(int first, int last);
    int countLines();      // its lines and those after it
    MenuItem* nextLine();  // the item on the next line, in the whole tree
    MenuItem* prevLine();
    MenuItem* lineAfter(MenuItem* item);   // the line after one of its items' lines
    MenuItem* lineBefore(MenuItem* item);  // the line before one of its items
    MenuItem* lastLine();  // its last item's last line, or itself
    int getLine();         // its line number in the tree
    MenuPage* getPage();
    MenuPage* getRootPage();  // the page that is on a stack

    /* 0x00 RefCounted */
    /* 0x08 ScopedRefList */
    /* 0x0C */ MenuItem* mParent;
    /* 0x10 */ std::vector<CountedRef<MenuItem> > mItems;
    /* 0x20 */ FixedString<0x64> mName;
    /* 0x84 */ int mColor;  // an index into MenuStyle::mColors
    /* 0x88 */ int mFixedColor;  // the color when not selected, or -1
    /* 0x8C */ MenuCallback mCallback;  // called when it is chosen
    /* 0x90 */ int mData;  // the callback's data
    /* 0x94 */ int mOpen;
};

// New items with no name
MenuItem* newItem(int color);
MenuItem* newFixedItem(int color, int fixedColor);
MenuItem* newCallbackItem(int color, MenuCallback callback, int data);
MenuItem* newFixedCallbackItem(int color, int fixedColor, MenuCallback callback, int data);
// A callback: opens or closes the item, and shows its last line
void toggleSubmenu(MenuItem* item, int unused);

class Font;

// How a page draws its items
struct MenuStyle {
    /* 0x00 */ Vec4 mColors[8];  // 0 root, 1 submenu, 2 item, 3 selection, 4 background, 5 frame
    /* 0x80 */ float mMarginX;
    /* 0x84 */ float mMarginY;
    /* 0x88 */ Font* mFont;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float mIndent;  // per level, in spaces
    /* 0x98 */ float unk98;
};

class MenuStack;

// What a page's pad handler gets each frame (MenuPage::handlePad)
struct MenuPadInput {
    /* 0x00 */ float mFrameTime;
    /* 0x04 */ float mStickX;
    /* 0x08 */ float mStickY;
    /* 0x0C */ int mChoose;  // pressed
    /* 0x10 */ int mBack;    // pressed
    /* 0x14 */ int mUp;      // held
    /* 0x18 */ int mDown;    // held
};

typedef void (*MenuPadHandler)(const MenuPadInput* input, int data);

// A page: a menu shown in a window of its own
class MenuPage : public MenuItem {
public:
    MenuPage();
    // 0x800646B8 (the first copy; one per file that uses pages)
    virtual ~MenuPage() {}
    // 0x800634D4 (the first copy)
    virtual MenuPage* asPage() { return this; }
    // 0x800634D8 (the first copy)
    virtual int isSelectable() { return 0; }

    void drawPage();            // draws it
    void handlePad(float timeStep);    // reads the pad
    void moveSelection(int n);       // moves the selection
    void scrollTo(MenuItem* item);  // shows the item's line when it is next drawn
    void setTitle(const char* title);
    void setPadHandler(MenuPadHandler handler, int data);
    void clearPadHandler();

    /* 0x000 MenuItem */
    /* 0x098 */ MenuStyle mStyle;
    /* 0x134 */ int mState;  // what the pad is doing
    /* 0x138 */ float mRepeatTimer;
    /* 0x13C */ WeakRef<MenuItem> mSelection;
    /* 0x144 */ int mSelectionLine;
    /* 0x148 */ int mFirstLine;  // the first line shown
    /* 0x14C */ std::vector<CountedRef<MenuItem> > mScrollTo;  // items to show
    /* 0x15C */ int mPageLines;  // lines per page
    /* 0x160 */ MenuCallback mCloseCallback;  // called on "back"
    /* 0x164 */ int mCloseData;
    /* 0x168 */ MenuPadHandler mPadHandler;  // reads the pad instead, when set
    /* 0x16C */ int mPadData;
    /* 0x170 */ MenuStack* mStack;  // the stack it is on
    /* 0x174 */ char unk174[0x4];
};

// The open pages; only the top one is updated and drawn
class MenuStack {
public:
    // 0x8006487C: the implicit destructor
    void openPage(CountedRef<MenuPage> page);
    void closePage(CountedRef<MenuPage> page);
    void update(float timeStep);
    void draw();
    void closeTop();

    /* 0x00 */ std::vector<CountedRef<MenuPage> > mPages;
};

#endif
