#line 2 "c:/ad/jack/src/elem/mud/menus.cpp"
// The file name is made up (the original's isn't known).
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
#include "elem/mud/menus.h"
#include "elem/mud/font.h"
#include "elem/bent/pad.h"
#include "elem/bent/scratch.h"
#include "elem/twig/restype.h"
#include "elem/screen.h"

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);

extern "C" int strcasecmp(const char* first, const char* second);

struct ScreenPoint {
    /* 0x00 */ char unk0[0x20];
};

ScreenPoint drawText(Font* font, const float* pos, const char* text, float scale);
Font* getDefaultFont();  // the debug font
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);
void addRect(float left, float top, float width, float height);  // a filled rectangle
void addLine2D(const float* point0, const float* point1);  // a line
void flushImmediate();

// The pad buttons the pages read (PadState indices; jackmain/main.cpp changes them)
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

// 0x8010AAE8
int MenuItem::drawItems(const float* pos, const MenuStyle* style, int skip, int count)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 69 of 110 instructions differ
    // (ours has 1 more), starting before the call to selectFont.
    float at[2];
    at[0] = pos[0];
    at[1] = pos[1];
    float lineHeight = (float)style->mFont->mHeight;
    if (skip < 1) {
        selectFont(style->mFont, &style->mColors[mColor]);
        drawText(style->mFont, at, mName.mText, 1.0f);
        flushImmediate();
        at[1] -= lineHeight;
    }
    int drawn = 1;
    at[0] += style->mIndent * style->mFont->getGlyph(' ').mAdvance;
    for (CountedRef<MenuItem>* it = mItems.begin(); it != mItems.end() && drawn < count; it++) {
        int skipLeft = skip - drawn;
        int lines = it->mPtr->drawItems(at, style, skipLeft, count - drawn);
        int hidden;
        if (skipLeft >= 1) {
            hidden = lines;
            if (lines > skipLeft) {
                hidden = skipLeft;
            }
        } else {
            hidden = 0;
        }
        drawn += lines;
        at[1] -= (float)(lines - hidden) * lineHeight;
    }
    return drawn;
}

// 0x8010AC9C
MenuPage::MenuPage() : mState(10), mRepeatTimer(0.0f), mSelection(0), mSelectionLine(0), mFirstLine(0), mPageLines(0),
                       mCloseCallback(0), mCloseData(0), mPadHandler(0), mPadData(0), mStack(0)
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 102 of 150 instructions differ
    // (ours has 8 fewer), starting before the call to MenuItem::setName.
    setName("No title");
    mStyle.mIndent = 3.0f;
    mStyle.unk98 = 0.0f;
    Vec4* colors = mStyle.mColors;
    colors[0].mX = 0.27f;
    colors[0].mY = 0.3f;
    colors[0].mZ = 0.94f;
    colors[0].mW = 1.0f;
    colors[1].mX = 0.13f;
    colors[1].mY = 0.85f;
    colors[1].mZ = 0.33f;
    colors[1].mW = 1.0f;
    colors[2].mX = 0.84f;
    colors[2].mY = 0.46f;
    colors[2].mZ = 0.15f;
    colors[2].mW = 1.0f;
    colors[3].mY = colors[3].mX = 0.84f;
    colors[3].mZ = 0.16f;
    colors[3].mW = 1.0f;
    colors[4].mX = 0.0f;
    colors[4].mY = 0.0f;
    colors[4].mZ = 0.0f;
    colors[4].mW = 0.75f;
    colors[5].mX = 1.0f;
    colors[5].mZ = 0.0f;
    colors[5].mY = 0.0f;
    colors[6].mX = colors[5].mW = 1.0f;
    colors[6].mZ = colors[6].mY = 0.3f;
    colors[6].mW = 1.0f;
    colors[7].mX = 0.63f;
    colors[7].mY = 0.47f;
    colors[7].mZ = 0.92f;
    colors[7].mW = 1.0f;
    mColor = 0;
    __typeof__(mStyle)& r = mStyle;
    r.mMarginX = 5.0f;
    r.mMarginY = 5.0f;
    r.mFont = 0;
    r.unk8C = 2.0f;
    r.unk90 = 2.0f;
}

// 0x8010AEF4
void MenuPage::drawPage()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes smaller; 143 of 344 instructions
    // differ, starting before the call to begin2D.
    begin2D(0, Size2D(1.0f, 1.0f));
    Size2D size = getScreenSize();
    Size2D box(size.mWidth * 0.95f, size.mHeight * 0.5f);
    Font* font = getDefaultFont();
    mStyle.mFont = font;
    if (!font) {
        return;
    }
    float lineHeight = (float)font->mHeight;
    int lines = (int)(box.mHeight / lineHeight);
    int total = countLines();
    if (lines > total) {
        lines = total;
    }
    if (lines < 2) {
        lines = 2;
    }
    box.mHeight = (float)lines * lineHeight;
    Size2D pos((float)(int)floor(box.mWidth * -0.5f + 0.5), (float)(int)floor(box.mHeight * 0.5f + 0.5));
    Size2D margin(mStyle.mMarginX, mStyle.mMarginY);
    float left = pos.mWidth - margin.mWidth;
    float boxWidth = box.mWidth + (margin.mWidth + margin.mWidth);
    float bottom = (pos.mHeight - box.mHeight) - margin.mHeight;
    float boxHeight = box.mHeight + (margin.mHeight + margin.mHeight);
    setImmediateMaterial(mStyle.mColors[4], 0, 0.0f, 0, 0);
    addRect(left, bottom, boxWidth, boxHeight);
    float right = left + boxWidth;
    float top = bottom + boxHeight;
    setImmediateMaterial(mStyle.mColors[5], 0, 0.0f, 0, 0);
    float from[2];
    float to[2];
    from[0] = left;
    from[1] = bottom;
    to[0] = right;
    to[1] = bottom;
    addLine2D(from, to);
    from[0] = right;
    from[1] = bottom;
    to[0] = right;
    to[1] = top;
    addLine2D(from, to);
    from[0] = right;
    from[1] = top;
    to[0] = left;
    to[1] = top;
    addLine2D(from, to);
    from[1] = top;
    to[0] = left;
    to[1] = bottom;
    from[0] = left;
    addLine2D(from, to);
    flushImmediate();

    // Scroll so that the items asked for are shown, then the selection
    for (CountedRef<MenuItem>* it = mScrollTo.begin(); it != mScrollTo.end(); it++) {
        int line = it->mPtr->getLine();
        if (line < mFirstLine) {
            mFirstLine = line;
        } else if (line > mFirstLine + lines - 2) {
            mFirstLine = line - lines + 2;
        }
    }
    mScrollTo.erase(mScrollTo.begin(), mScrollTo.end());
    if (mSelection.get()) {
        unsigned int line = mSelectionLine;
        if (line < mFirstLine) {
            mFirstLine = line;
        } else {
            if (line > (mFirstLine + lines - 2)) {
                mFirstLine = line - lines + 2;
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
    float at[4];
    at[0] = pos.mWidth - 0.0f;
    at[2] = 0.0f;
    at[3] = (float)mStyle.mFont->mBaseline;
    at[1] = pos.mHeight - at[3];
    drawItems(at, &mStyle, 0, 1);
    at[0] = pos.mWidth - 0.0f;
    at[2] = 0.0f;
    at[3] = lineHeight + (float)mStyle.mFont->mBaseline;
    at[1] = pos.mHeight - at[3];
    drawItems(at, &mStyle, mFirstLine, mFirstLine + lines - 1);
    mPageLines = lines - 2;
}

// 0x8010B454
void MenuPage::handlePad(float timeStep)
{
    // NON-MATCHING: ours has an extra `mr r11, r9`; the original has `subi r0, r9, 0x8` where ours
    // has `subi r0, r11, 0x8` near the call to MenuPage::moveSelection.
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
    float stickX = 0.0f;
    float stickY = 0.0f;
    for (int i = 0; i < 3; i++) {
        stickX += pad->mAxes[i].mX;
        stickY += (*(pad->mAxes + i)).mY;
    }
    switch (mState) {
    case 0:
        if (mPadHandler) {
            mState = 9;
        } else if (choose) {
            mState = 5;
        } else if (back) {
            mState = 6;
        } else if (stickY > 0.1f) {
            mRepeatTimer = -0.2833333f;
            moveSelection(-1);
            mState = 2;
        } else if (stickY < -0.1f) {
            mRepeatTimer = -0.2833333f;
            moveSelection(1);
            mState = 2;
        } else if (down) {
            mRepeatTimer = -0.2833333f;
            moveSelection(mPageLines);
            mState = 3;
        } else if (up) {
            mRepeatTimer = -0.2833333f;
            moveSelection(-mPageLines);
            mState = 4;
        }
        break;
    case 1:
        if (!choose && !back && !down && !up && fabsf(stickY) < 0.1f) {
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
            mRepeatTimer += timeStep;
            if (mRepeatTimer >= 0.05f) {
                moveSelection(mPageLines);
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
            mRepeatTimer += timeStep;
            if (mRepeatTimer >= 0.05f) {
                moveSelection(-mPageLines);
                mRepeatTimer = 0.0f;
            }
        }
        break;
    case 2:
        if (fabsf(stickY) <= 0.1f) {
            mState = 0;
        } else {
            mRepeatTimer += timeStep;
            if (mRepeatTimer >= 0.05f) {
                moveSelection(stickY < 0.0f ? 1 : -1);
                mRepeatTimer = 0.0f;
            }
        }
        break;
    case 7:
        if (mSelection.get()) {
            mSelection.get()->activate();
            moveSelection(0);
        }
        mState = 1;
        break;
    case 8:
        if (mCloseCallback) {
            mCloseCallback(this, mCloseData);
            moveSelection(0);
        }
        mState = 1;
        break;
    case 9:
        if (mPadHandler) {
            MenuPadInput input;
            input.mFrameTime = timeStep;
            input.mStickX = stickX;
            input.mStickY = stickY;
            input.mChoose = choose;
            input.mBack = back;
            input.mUp = up;
            input.mDown = down;
            mPadHandler(&input, mPadData);
            return;
        }
        mState = 1;
        break;
    case 10:
        moveSelection(0);
        mState = 1;
        break;
    }
}

// 0x8010B9C8
void MenuPage::moveSelection(int steps)
{
    // NON-MATCHING: an if/else is laid out the other way round; 62 of 222 instructions differ (ours
    // has 6 more), starting before the call to MenuItem::lineBefore.
    MenuItem* sel = mSelection.get() ? mSelection.get() : this;
    MenuItem* start;
    for (start = sel; start; start = start->prevLine()) {
        if (start->isSelectable()) {
            break;
        }
    }
    if (!start) {
        for (start = this; start && !start->isSelectable(); start = start->nextLine()) {
        }
    }
    sel = start;
    if (sel) {
        MenuItem* line = sel;
        while (steps > 0) {
            line = line->nextLine();
            if (!line) {
                break;
            }
            if (line->isSelectable()) {
                steps--;
                sel = line;
            }
        }
        if (line) {
            while (steps < 0) {
                line = line->prevLine();
                if (!line) {
                    break;
                }
                if (line->isSelectable()) {
                    steps++;
                    sel = line;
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
    if (steps < 0 && mFirstLine > 1) {
        steps += mFirstLine;
        if (steps < 1) {
            steps = 1;
        }
        mFirstLine = steps;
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
void MenuStack::update(float timeStep)
{
    CountedRef<MenuPage> top(mPages.begin() == mPages.end() ? 0 : mPages.end()[-1].mPtr);
    if (top.mPtr) {
        top->handlePad(timeStep);
    }
}

// 0x8010C4DC
void MenuStack::draw()
{
    CountedRef<MenuPage> top(mPages.begin() == mPages.end() ? 0 : mPages.end()[-1].mPtr);
    if (top.mPtr) {
        top->drawPage();
    }
}

// 0x8010D648
// Draws text one glyph at a time
TextEnd drawGlyphs(Font* font, const float* pos, const char* text, float scale) NAMED_RETURN(result)
{
    NAMED_RETURN_DECL(TextEnd, result)
    // NON-MATCHING: the three vectors' stores are scheduled in another order and the registers are
    // allocated differently.
    Vec at(pos[0], pos[1], 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (; *text; text++) {
        const Glyph& glyph = font->getGlyph(*text);
        drawGlyph(glyph, at, up, right);
        at.mX += scale * glyph.mAdvance;
    }
    result.mX = at.mX;
    result.mY = at.mY;
    NAMED_RETURN_END(result)
}

#include "elem/unk_static88.h"
