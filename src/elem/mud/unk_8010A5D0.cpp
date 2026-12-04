#line 2 "c:/ad/jack/src/elem/mud/unk_8010A5D0.cpp"
// The debug menus: items that hold items (a tree, shown as lines), pages that draw a tree in a
// window and move a selection through it with the pad, and the stack of open pages. Items are
// reference counted; a page keeps a weak pointer to its selection. All the names are made up.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <algorithm>
#include <math.h>
#include <string.h>
#include <stdarg.h>
#include "elem/mud/unk_8010A5D0.h"
#include "elem/mud/unk_800FFE88.h"
#include "elem/bent/unk_801960B8.h"
#include "elem/bent/unk_80191A1C.h"
#include "elem/twig/restype.h"
#include "elem/unk_8014B978.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

extern "C" int strcasecmp(const char* first, const char* second);

struct Struct_80078F5C {
    char unk0[0x20];
};

Struct_80078F5C fn_80078F5C(Font* font, const float* pos, const char* text, float scale);  // draws text
Font* fn_8014BDB0();  // the debug font
void setImmediateMaterial(const Vec4& color, void* texture, float arg2, int arg3, int arg4);
void addRect(float x, float y, float width, float height);  // a filled rectangle
void addLine2D(const float* from, const float* to);  // a line
void flushImmediate();

// The pad buttons the pages read (PadState indices; jackmain/unk_8009166C.cpp changes them)
int g_menuChooseButton = 7;
int g_menuChooseButton2 = 7;
int g_menuBackButton = 4;
int g_menuBackButton2 = 1;
int g_menuPageUpButton = 5;
int g_menuPageDownButton = 6;

// Sorts items by name, ignoring case. NON-MATCHING: this file's __adjust_heap copy differs.
struct ByItemName {
    bool operator()(const CountedRef<MenuItem>& left, const CountedRef<MenuItem>& right) const
    {
        return strcasecmp(left->mName.mText, right->mName.mText) < 0;
    }
};

// Whether a button was just pressed (it is marked as seen)
static inline bool wasPressed(PadState* pad, int button)
{
    if (pad->isDown(button) && !pad->mLocked[button]) {
        pad->mLocked[button] = 1;
        return true;
    }
    return false;
}

// 0x8010DA10
MenuItem* MenuItem::getParent() const
{
    return mParent;
}

// 0x8010DA18
MenuPage* MenuItem::asPage()
{
    return 0;
}

// 0x8010DA20
int MenuItem::getItemCount() const
{
    return mItems.size();
}

// 0x8010DA34
MenuItem* MenuItem::getItem(int index) const
{
    return mItems[index].mPtr;
}

// 0x8010DA44
MenuItem& MenuItem::copyName(const MenuItemName& name)
{
    *(MenuItemName*)mName.mText = name;
    return *this;
}

// 0x8010DA98
char* MenuItem::getName()
{
    return mName.mText;
}

// 0x8010DAA0
void MenuItem::setColor(int color)
{
    mColor = color;
}

// 0x8010DAA8
void MenuItem::setFixedColor(int color)
{
    mFixedColor = color;
}

// 0x8010DAB0
MenuItem* MenuItem::setCallback(MenuCallback callback, int data)
{
    mCallback = callback;
    mData = data;
    return this;
}

// 0x8010DAC0
int MenuItem::isSelectable()
{
    return 1;
}

// 0x8010DAC8
void MenuItem::refresh()
{
}

// 0x8010DACC
int MenuItem::isOpen() const
{
    return mOpen;
}

// 0x8010DAD4
void MenuItem::open()
{
    mOpen = setOpen(1);
}

// 0x8010DB1C
int MenuItem::close()
{
    mOpen = setOpen(0);
    return mOpen ^ 1;
}

// 0x8010DB68
int MenuItem::toggle()
{
    if (mOpen) {
        mOpen = setOpen(0);
        return mOpen ^ 1;
    }
    mOpen = setOpen(1);
    return mOpen;
}

// 0x8010DBE4
int MenuItem::setOpen(int open)
{
    return 0;
}

// 0x8010DBEC
MenuItem* newItem(int color)
{
    MenuItem* item = new MenuItem;
    item->mColor = color;
    return item;
}

// 0x8010DC24
MenuItem* newFixedItem(int color, int fixedColor)
{
    MenuItem* item = new MenuItem;
    item->mColor = color;
    item->mFixedColor = fixedColor;
    return item;
}

// 0x8010DC68
MenuItem* newCallbackItem(int color, MenuCallback callback, int data)
{
    MenuItem* item = new MenuItem;
    item->mColor = color;
    item->mCallback = callback;
    item->mData = data;
    return item;
}

// 0x8010DCB4
MenuItem* newFixedCallbackItem(int color, int fixedColor, MenuCallback callback, int data)
{
    MenuItem* item = new MenuItem;
    item->mColor = color;
    item->mFixedColor = fixedColor;
    item->mCallback = callback;
    item->mData = data;
    return item;
}

// 0x8010DED8
MenuItem::MenuItem() : mParent(0)
{
    mColor = 2;
    mFixedColor = -1;
    mCallback = 0;
    mData = 0;
    mOpen = 0;
}

// 0x8010DF38
MenuItem::MenuItem(const char* name) : mParent(0), mName(name)
{
    mColor = 2;
    mFixedColor = -1;
    mCallback = 0;
    mData = 0;
    mOpen = 0;
}

// 0x8010DFD0
MenuItem::MenuItem(char* name) : mParent(0), mName(name)
{
    mColor = 2;
    mFixedColor = -1;
    mCallback = 0;
    mData = 0;
    mOpen = 0;
}

// 0x8010E068
void MenuItem::sortItems()
{
    std::sort(mItems.begin(), mItems.end(), ByItemName());
}

// 0x8010E09C
void MenuItem::sortItemRange(int first, int last)
{
    std::sort(mItems.begin() + first, mItems.begin() + last, ByItemName());
}

// 0x8010E0DC
int MenuItem::countLines()
{
    int count = 0;
    for (MenuItem* line = this; line; line = line->nextLine()) {
        count++;
    }
    return count;
}

// 0x8010E120
MenuItem* MenuItem::nextLine()
{
    if (mItems.begin() != mItems.end()) {
        return mItems.begin()->mPtr;
    }
    if (mParent) {
        return mParent->lineAfter(this);
    }
    return 0;
}

// 0x8010E170
MenuItem* MenuItem::prevLine()
{
    if (!mParent) {
        return 0;
    }
    return mParent->lineBefore(this);
}

// 0x8010E1A8
MenuItem* MenuItem::lineAfter(MenuItem* item)
{
    CountedRef<MenuItem>* pos = std::find(mItems.begin(), mItems.end(), item);
    if (++pos != mItems.end()) {
        return pos->mPtr;
    }
    if (mParent) {
        return mParent->lineAfter(this);
    }
    return 0;
}

// 0x8010E21C
MenuItem* MenuItem::lineBefore(MenuItem* item)
{
    CountedRef<MenuItem>* pos = std::find(mItems.begin(), mItems.end(), item);
    if (pos != mItems.begin()) {
        return pos[-1].mPtr->lastLine();
    }
    return this;
}

// 0x8010E274
MenuItem* MenuItem::lastLine()
{
    if (mItems.empty()) {
        return this;
    }
    return mItems.back().mPtr->lastLine();
}

// 0x8010E28C
int MenuItem::getLine()
{
    int line = 0;
    for (MenuItem* above = prevLine(); above; above = above->prevLine()) {
        line++;
    }
    return line;
}

// 0x8010E2F4
void MenuItem::activate()
{
    if (mCallback) {
        mCallback(this, mData);
    }
}

// 0x8010E328
void MenuItem::highlight(int on)
{
    if (on) {
        mColor = 3;
        return;
    }
    if (mFixedColor != -1) {
        mColor = mFixedColor;
        return;
    }
    if (!mParent) {
        mColor = 0;
        return;
    }
    if (mItems.size() != 0) {
        mColor = 1;
        return;
    }
    mColor = 2;
}

// 0x8010E378
void MenuItem::refreshAll()
{
    refresh();
    for (CountedRef<MenuItem>* pos = mItems.begin(); pos != mItems.end(); pos++) {
        pos->mPtr->refreshAll();
    }
}

// 0x8010E3FC
void toggleSubmenu(MenuItem* item, int unused)
{
    if (item->mOpen) {
        item->mOpen = item->setOpen(0);
    } else {
        item->mOpen = item->setOpen(1);
    }
    MenuPage* root = item->getRootPage();
    root->scrollTo(item->lastLine());
}

// 0x8010E484
MenuPage* MenuItem::getPage()
{
    for (MenuItem* item = this; item; item = item->mParent) {
        MenuPage* page = item->asPage();
        if (page) {
            return page;
        }
    }
    return 0;
}

// 0x8010E4E0
MenuPage* MenuItem::getRootPage()
{
    for (MenuItem* item = this; item; item = item->mParent) {
        MenuPage* page = item->asPage();
        if (page && page->mStack) {
            return page;
        }
    }
    return 0;
}

// 0x8010E548
void MenuPage::setTitle(const char* title)
{
    //! @bug: the title is used as the format string, so a '%' in it is read as a conversion
    setName(title);
}

// 0x8010E56C
void MenuPage::setPadHandler(MenuPadHandler handler, int data)
{
    mPadHandler = handler;
    mPadData = data;
}

// 0x8010E578
void MenuPage::clearPadHandler()
{
    mPadHandler = 0;
    mPadData = 0;
}

// 0x8010E588
void MenuStack::closeTop()
{
    MenuPage* top = mPages.begin() == mPages.end() ? 0 : mPages.end()[-1].mPtr;
    //! @bug: with no page open, top is 0 and this writes through a null pointer
    top->mStack = 0;
    mPages.pop_back();
}

// The functions that are too large to be inlined

// 0x8010A5D0
void MenuItem::clearItems()
{
    mItems.erase(mItems.begin(), mItems.end());
}

// 0x8010A660
void MenuItem::addItem(MenuItem* item)
{
    item->mParent = this;
    mItems.push_back(CountedRef<MenuItem>(item));
}

// 0x8010A908
MenuItem* MenuItem::addTextItem(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    char buf[100];
    buf[0] = 0;
    vsnprintf(buf, sizeof(buf), fmt, args);
    MenuItem* item = new MenuItem(buf);
    addItem(item);
    return item;
}

// 0x8010AA38
MenuItem* MenuItem::setName(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(mName.mText, sizeof(mName), fmt, args);
    return this;
}

int MenuItem::fn_8010AAE8(const float* pos, const MenuStyle* style, int skip, int n)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 69 of 110 instructions differ
    // (ours has 1 more), starting before the call to selectFont.
    float p[2];
    p[0] = pos[0];
    p[1] = pos[1];
    float lh = (float)style->mFont->mHeight;
    if (skip < 1) {
        selectFont(style->mFont, &style->mColors[mColor]);
        fn_80078F5C(style->mFont, p, mName.mText, 1.0f);
        flushImmediate();
        p[1] -= lh;
    }
    int k = 1;
    p[0] += style->mIndent * style->mFont->getGlyph(' ').mAdvance;
    for (CountedRef<MenuItem>* it = mItems.begin(); it != mItems.end() && k < n; it++) {
        int s = skip - k;
        int m = it->mPtr->fn_8010AAE8(p, style, s, n - k);
        int hidden;
        if (s >= 1) {
            hidden = m;
            if (m > s) {
                hidden = s;
            }
        } else {
            hidden = 0;
        }
        k += m;
        p[1] -= (float)(m - hidden) * lh;
    }
    return k;
}

MenuPage::MenuPage() : mState(10), mRepeatTimer(0.0f), mSelection(0), mSelectionLine(0), mFirstLine(0), mPageLines(0),
                       mCloseCallback(0), mCloseData(0), mPadHandler(0), mPadData(0), mStack(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 150 instructions differ
    // (ours has 8 fewer), starting before the call to MenuItem::setName.
    setName("No title");
    mStyle.mIndent = 3.0f;
    mStyle.unk98 = 0.0f;
    Vec4* c = mStyle.mColors;
    c[0].mX = 0.27f;
    c[0].mY = 0.3f;
    c[0].mZ = 0.94f;
    c[0].mW = 1.0f;
    c[1].mX = 0.13f;
    c[1].mY = 0.85f;
    c[1].mZ = 0.33f;
    c[1].mW = 1.0f;
    c[2].mX = 0.84f;
    c[2].mY = 0.46f;
    c[2].mZ = 0.15f;
    c[2].mW = 1.0f;
    c[3].mY = c[3].mX = 0.84f;
    c[3].mZ = 0.16f;
    c[3].mW = 1.0f;
    c[4].mX = 0.0f;
    c[4].mY = 0.0f;
    c[4].mZ = 0.0f;
    c[4].mW = 0.75f;
    c[5].mX = 1.0f;
    c[5].mZ = 0.0f;
    c[5].mY = 0.0f;
    c[6].mX = c[5].mW = 1.0f;
    c[6].mZ = c[6].mY = 0.3f;
    c[6].mW = 1.0f;
    c[7].mX = 0.63f;
    c[7].mY = 0.47f;
    c[7].mZ = 0.92f;
    c[7].mW = 1.0f;
    mColor = 0;
    __typeof__(mStyle)& r = mStyle;
    r.mMarginX = 5.0f;
    r.mMarginY = 5.0f;
    r.mFont = 0;
    r.unk8C = 2.0f;
    r.unk90 = 2.0f;
}

void MenuPage::fn_8010AEF4()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 143 of 344 instructions
    // differ, starting before the call to fn_8014BA38.
    fn_8014BA38(0, Size2D(1.0f, 1.0f));
    Size2D size = getScreenSize();
    Size2D box(size.mWidth * 0.95f, size.mHeight * 0.5f);
    Font* font = fn_8014BDB0();
    mStyle.mFont = font;
    if (!font) {
        return;
    }
    float lh = (float)font->mHeight;
    int lines = (int)(box.mHeight / lh);
    int total = countLines();
    if (lines > total) {
        lines = total;
    }
    if (lines < 2) {
        lines = 2;
    }
    box.mHeight = (float)lines * lh;
    Size2D pos((float)(int)floor(box.mWidth * -0.5f + 0.5), (float)(int)floor(box.mHeight * 0.5f + 0.5));
    Size2D margin(mStyle.mMarginX, mStyle.mMarginY);
    float x0 = pos.mWidth - margin.mWidth;
    float bw = box.mWidth + (margin.mWidth + margin.mWidth);
    float y0 = (pos.mHeight - box.mHeight) - margin.mHeight;
    float bh = box.mHeight + (margin.mHeight + margin.mHeight);
    setImmediateMaterial(mStyle.mColors[4], 0, 0.0f, 0, 0);
    addRect(x0, y0, bw, bh);
    float x1 = x0 + bw;
    float y1 = y0 + bh;
    setImmediateMaterial(mStyle.mColors[5], 0, 0.0f, 0, 0);
    float a[2];
    float b[2];
    a[0] = x0;
    a[1] = y0;
    b[0] = x1;
    b[1] = y0;
    addLine2D(a, b);
    a[0] = x1;
    a[1] = y0;
    b[0] = x1;
    b[1] = y1;
    addLine2D(a, b);
    a[0] = x1;
    a[1] = y1;
    b[0] = x0;
    b[1] = y1;
    addLine2D(a, b);
    a[1] = y1;
    b[0] = x0;
    b[1] = y0;
    a[0] = x0;
    addLine2D(a, b);
    flushImmediate();

    // Scroll so that the items asked for are shown, then the selection
    for (CountedRef<MenuItem>* it = mScrollTo.begin(); it != mScrollTo.end(); it++) {
        int d = it->mPtr->getLine();
        if (d < mFirstLine) {
            mFirstLine = d;
        } else if (d > mFirstLine + lines - 2) {
            mFirstLine = d - lines + 2;
        }
    }
    mScrollTo.erase(mScrollTo.begin(), mScrollTo.end());
    if (mSelection.get()) {
        unsigned int d = mSelectionLine;
        if (d < mFirstLine) {
            mFirstLine = d;
        } else {
            if (d > (mFirstLine + lines - 2)) {
            mFirstLine = d - lines + 2;
        }
        }
    }
    int last = total - lines + 1;
    if (mFirstLine > last) {
        mFirstLine = last;
    }
    if (mFirstLine < 1) {
        mFirstLine = 1;
    }

    // The title, then the lines
    float p[4];
    p[0] = pos.mWidth - 0.0f;
    p[2] = 0.0f;
    p[3] = (float)mStyle.mFont->unk8;
    p[1] = pos.mHeight - p[3];
    fn_8010AAE8(p, &mStyle, 0, 1);
    p[0] = pos.mWidth - 0.0f;
    p[2] = 0.0f;
    p[3] = lh + (float)mStyle.mFont->unk8;
    p[1] = pos.mHeight - p[3];
    fn_8010AAE8(p, &mStyle, mFirstLine, mFirstLine + lines - 1);
    mPageLines = lines - 2;
}

void MenuPage::fn_8010B454(float dt)
{
    // NON-MATCHING: ours has an extra `mr r11, r9`; the original has `subi r0, r9, 0x8` where ours
    // has `subi r0, r11, 0x8` near the call to MenuPage::fn_8010B9C8.
    PadState* pad = getPad(0);
    int choose = 0;
    if (wasPressed(pad, g_menuChooseButton) || wasPressed(pad, g_menuChooseButton2)) {
        choose = 1;
    }
    int back = 0;
    if (wasPressed(pad, g_menuBackButton) || wasPressed(pad, g_menuBackButton2)) {
        back = 1;
    }
    bool down = pad->mButtons[g_menuPageDownButton] > 0.0f;
    bool up = pad->mButtons[g_menuPageUpButton] > 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
    for (int i = 0; i < 3; i++) {
        dx += pad->mAxes[i].mX;
        dy += (*(pad->mAxes + i)).mY;
    }
    switch (mState) {
    case 0:
        if (mPadHandler) {
            mState = 9;
        } else if (choose) {
            mState = 5;
        } else if (back) {
            mState = 6;
        } else if (dy > 0.1f) {
            mRepeatTimer = -0.2833333f;
            fn_8010B9C8(-1);
            mState = 2;
        } else if (dy < -0.1f) {
            mRepeatTimer = -0.2833333f;
            fn_8010B9C8(1);
            mState = 2;
        } else if (down) {
            mRepeatTimer = -0.2833333f;
            fn_8010B9C8(mPageLines);
            mState = 3;
        } else if (up) {
            mRepeatTimer = -0.2833333f;
            fn_8010B9C8(-mPageLines);
            mState = 4;
        }
        break;
    case 1:
        if (!choose && !back && !down && !up && fabsf(dy) < 0.1f) {
            mState = 0;
        }
        break;
    case 5:
        if (!choose) {
            mState = 7;
        }
        break;
    case 6:
        if (!back) {
            mState = 8;
        }
        break;
    case 3:
        if (down) {
            mRepeatTimer += dt;
            if (mRepeatTimer >= 0.05f) {
                fn_8010B9C8(mPageLines);
                mRepeatTimer = 0.0f;
            }
        } else {
            mState = 0;
        }
        break;
    case 4:
        if (!up) {
            mState = 0;
        } else {
            mRepeatTimer += dt;
            if (mRepeatTimer >= 0.05f) {
                fn_8010B9C8(-mPageLines);
                mRepeatTimer = 0.0f;
            }
        }
        break;
    case 2:
        if (fabsf(dy) <= 0.1f) {
            mState = 0;
        } else {
            mRepeatTimer += dt;
            if (mRepeatTimer >= 0.05f) {
                fn_8010B9C8(dy < 0.0f ? 1 : -1);
                mRepeatTimer = 0.0f;
            }
        }
        break;
    case 7:
        if (mSelection.get()) {
            mSelection.get()->activate();
            fn_8010B9C8(0);
        }
        mState = 1;
        break;
    case 8:
        if (mCloseCallback) {
            mCloseCallback(this, mCloseData);
            fn_8010B9C8(0);
        }
        mState = 1;
        break;
    case 9:
        if (mPadHandler) {
            MenuPadInput s;
            s.mFrameTime = dt;
            s.mStickX = dx;
            s.mStickY = dy;
            s.mChoose = choose;
            s.mBack = back;
            s.mUp = up;
            s.mDown = down;
            mPadHandler(&s, mPadData);
            return;
        }
        mState = 1;
        break;
    case 10:
        fn_8010B9C8(0);
        mState = 1;
        break;
    }
}

void MenuPage::fn_8010B9C8(int n)
{
    // NON-MATCHING: an if/else is laid out the other way round; 62 of 222 instructions differ (ours
    // has 6 more), starting before the call to MenuItem::lineBefore.
    MenuItem* sel = mSelection.get() ? mSelection.get() : this;
    MenuItem* p;
    for (p = sel; p; p = p->prevLine()) {
        if (p->isSelectable()) {
            break;
        }
    }
    if (!p) {
        for (p = this; p && !p->isSelectable(); p = p->nextLine()) {
        }
    }
    sel = p;
    if (sel) {
        MenuItem* q = sel;
        while (n > 0) {
            q = q->nextLine();
            if (!q) {
                break;
            }
            if (q->isSelectable()) {
                n--;
                sel = q;
            }
        }
        if (q) {
            while (n < 0) {
                q = q->prevLine();
                if (!q) {
                    break;
                }
                if (q->isSelectable()) {
                    n++;
                    sel = q;
                }
            }
        }
    }
    if (sel && sel != mSelection.get()) {
        if (mSelection.get()) {
            mSelection.get()->highlight(0);
        }
        sel->highlight(1);
        mSelection = sel;
        mSelectionLine = mSelection.get()->getLine();
    }
    if (n < 0 && mFirstLine > 1) {
        n += mFirstLine;
        if (n < 1) {
            n = 1;
        }
        mFirstLine = n;
    }
}

// 0x8010BD28
void MenuPage::scrollTo(MenuItem* item)
{
    mScrollTo.push_back(CountedRef<MenuItem>(item));
}

// 0x8010BFCC
void MenuStack::openPage(CountedRef<MenuPage> page)
{
    if (page->mStack) {
        page->mStack->closePage(page);
    }
    mPages.push_back(page);
    page->mStack = this;
}

// 0x8010C294
void MenuStack::closePage(CountedRef<MenuPage> page)
{
    mPages.erase(std::remove(mPages.begin(), mPages.end(), page), mPages.end());
    page->mStack = 0;
}

// 0x8010C430
void MenuStack::update(float dt)
{
    CountedRef<MenuPage> top(mPages.begin() == mPages.end() ? 0 : mPages.end()[-1].mPtr);
    if (top.mPtr) {
        top->fn_8010B454(dt);
    }
}

// 0x8010C4DC
void MenuStack::draw()
{
    CountedRef<MenuPage> top(mPages.begin() == mPages.end() ? 0 : mPages.end()[-1].mPtr);
    if (top.mPtr) {
        top->fn_8010AEF4();
    }
}

// Draws text one glyph at a time
GlyphUV fn_8010D648(Font* font, const float* pos, const char* s, float scale) return r
{
    // NON-MATCHING: the three vectors' stores are scheduled in another order and the registers are
    // allocated differently.
    Vec p(pos[0], pos[1], 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (; *s; s++) {
        const Glyph& g = font->getGlyph(*s);
        drawGlyph(g, p, up, right);
        p.mX += scale * g.mAdvance;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
}

#include "elem/unk_static88.h"
