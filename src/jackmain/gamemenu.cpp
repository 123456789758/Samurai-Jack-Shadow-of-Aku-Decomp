#line 2 "c:/ad/jack/src/jackmain/gamemenu.cpp"
// The file name is made up (the original's isn't known).
// The menus: a menu of up to 20 pages, each a titled list of items, and an animated picture item.
// The names are made up.
#include "elem/macros.h"
#include <new>
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "elem/bent/vecmath.h"
#include "elem/bent/scratch.h"
#include "elem/mud/configtable.h"
#include "elem/mud/font.h"
#include "elem/twig/restype.h"
#include "jackmain/gamemenu.h"

class ResourceSet;
void* findResource(const char* name, unsigned long tag, ResourceSet* set);
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a textured rectangle
void flushImmediate();  // draws the batch

inline void formatText(char* buf, const char* fmt, ...);
inline void formatText80(char* buf, const char* fmt, ...);
inline void* findTexture(const char* name, ResourceSet* set);  // a texture

extern Font* g_font;  // jackmain/frontend.cpp
extern void* g_selectionTexture;  // jackmain/frontend.cpp
extern void* g_backButtonTexture;  // the back button's
extern int g_selectButtonX;  // where the select button goes alone
extern int g_selectButtonY;
extern int g_selectButtonBackX;  // where it goes with a back button
extern int g_selectButtonBackY;
extern int g_backButtonX;  // where the back button goes
extern int g_backButtonY;

// A picture that plays a numbered sequence of textures ("<name>NN.tif")
class SequencePicture : public GameMenuItem {
public:
    SequencePicture(const char* name, int frames, int rate);
    virtual void drawItem();
    virtual void onFrame();  // the next picture

    /* 0x10 */ int mPictureCount;  // pictures
    /* 0x14 */ int mFramesShown;
    /* 0x18 */ int mFramesPerPicture;
    /* 0x1C */ FixedString<0x50> mName;
    /* 0x6C */ FixedString<0x50> mCurrentFile;
    /* 0xBC */ void* mTexture;
};

// Draws a string with a font, returning where it ends (first copy in jackmain/frontend.cpp)
// NON-MATCHING: this copy is emitted after the deferred functions here; the original emits it with
// the __node_alloc pair, before the static initializer (too big to be an inline candidate there)
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T text) NAMED_RETURN(result)
{
    NAMED_RETURN_DECL(ScreenPoint, result)
    Vec pos(at.mX, at.mY, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T cur = text; *cur; cur++) {
        const Glyph& glyph = font->getGlyph(*cur);
        drawGlyph(glyph, pos, up, right);
        pos.mX = scale * glyph.mAdvance + pos.mX;
    }
    result.mX = pos.mX;
    result.mY = pos.mY;
    NAMED_RETURN_END(result)
}

// 0x8009247C
void GameMenuPage::freeItems()
{
    // NON-MATCHING: 64 RTL insns, so deferred and inlined into freePages here; the original keeps
    // it out of line, first in the file.
    int count = mItems.size();
    for (int i = 0; i < count; i++) {
        delete mItems[i];
    }
    mItems.clear();
}

// 0x800924E4
void GameMenuPage::addItem(GameMenuItem* item)
{
    mItems.push_back(item);
}

// 0x8009263C
void GameMenuPage::drawTitle()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 62 of 150 instructions differ
    // (ours has 4 fewer), starting before the call to strncpy.
    int lines = 0;
    for (const char* chr = mTitle.mText; *chr; chr++) {
        if (*chr == '\n') {
            lines++;
        }
    }
    char line[80];
    float posY = (float)lines * 48.0f * 0.5f;
    for (const char* start = mTitle.mText; start; start = start + 1) {
        const char* end = start + 1;
        while (*end && *end != '\n') {
            end++;
        }
        strncpy(line, start, end - start);
        line[end - start] = 0;
        ScreenPoint at(-g_font->getTextWidth(line) * 0.5f, posY);
        posY -= 48.0f;
        ScreenPoint shadow(2.0f, -2.0f);
        selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, at + mTitleAt + shadow, line);
        selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, at + mTitleAt, line);
        if (!*end) {
            break;
        }
        start = end;
    }
    flushImmediate();
}

// 0x80092894
void GameMenuPage::drawPage()
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `stw r29, 0x8(r1)` near the
    // call to setImmediateMaterial.
    for (GameMenuItem** item = mItems.begin(); item != mItems.end(); item++) {
        (*item)->drawItem();
    }
    if (strlen(mTitle.mText)) {
        drawTitle();
    }
    if (!unk0 && mBackPage >= 0 && mShowBack) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_backButtonTexture, 0.0f, 0xC0000, 0);
        addRect((float)g_backButtonX, (float)g_backButtonY, 128.0f, 64.0f);
        if (mItems[mSelection]->showsSelectButton()) {
            setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_selectionTexture, 0.0f, 0xC0000, 0);
            addRect((float)g_selectButtonBackX, (float)g_selectButtonBackY, 128.0f, 64.0f);
        }
    } else if (mItems[mSelection]->showsSelectButton()) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), g_selectionTexture, 0.0f, 0xC0000, 0);
        addRect((float)g_selectButtonX, (float)g_selectButtonY, 128.0f, 64.0f);
    }
    flushImmediate();
}

ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);

// 0x80092EF0
GameMenu::GameMenu() : mPages(0)
{
    
}

// 0x80092F44
int GameMenu::addPage()
{
    return mPages++;
}

// 0x80092F5C
void GameMenu::resetPages()
{
    for (int i = 0; i < mPages; i++) {
        getPage(i)->reset();
    }
}

// 0x80092FAC
GameMenuPage* GameMenu::getPage(int i)
{
    return &unk4[i];
}

// 0x80092FBC
void GameMenu::freePages()
{
    for (int i = 0; i < mPages; i++) {
        unk4[i].freeItems();
    }
    mPages = 0;
}

// 0x8009301C
GameMenuPage::GameMenuPage() : mShowBack(1)
{
    mSelection = 0;
}

// 0x80093054
int GameMenuPage::updateItems()
{
    for (GameMenuItem** item = mItems.begin(); item != mItems.end(); item++) {
        (*item)->onFrame();
    }
    if (unk0) {
        return unk0(this);
    }
    return 0;
}

// 0x800930DC
void GameMenuPage::select(int i)
{
    if (i >= 0) {
        mSelection = i;
    }
    for (unsigned int index = 0; index < mItems.size(); index++) {
        mItems[index]->mSelected = index == (unsigned int)mSelection;
    }
}

// Places an item (the position is passed by value)
static inline void placeItem(GameMenuItem* it, ScreenPoint p) { it->mPosition = p; }

// 0x8009314C
void GameMenuPage::spreadItems(float posX, float top, float bottom)
{
    unsigned int count = mItems.size() - 1;
    float step = (bottom - top) / (float)count;
    for (int index = 0; index < mItems.size(); index++) {
        placeItem(mItems[index], ScreenPoint(posX, step * (float)index + top));
    }
}

// 0x80093218
void GameMenuPage::spaceItems(float posX, float posY, float step)
{
    for (int index = 0; index < mItems.size(); index++) {
        placeItem(mItems[index], ScreenPoint(posX, step * (float)index + posY));
    }
}

// 0x800932B4
void GameMenuPage::reset()
{
    for (GameMenuItem** item = mItems.begin(); item != mItems.end(); item++) {
        (*item)->resetDefault();
    }
    mSelection = 0;
}

// 0x80093328
void GameMenuPage::reloadItemTextures()
{
    for (GameMenuItem** item = mItems.begin(); item != mItems.end(); item++) {
        (*item)->reloadTextures();
    }
}

// 0x80093390
void GameMenuPage::setTitle(const char* title)
{
    ConfigTable table("frontend");
    char gcKey[80];
    gcKey[0] = 0;
    mTitle = table.getString(title, title);
    formatText80(gcKey, "gc_%s", title);
    mTitle = table.getString(gcKey, mTitle.mText);
}

// 0x8009345C
void GameMenuPage::setTitleFormatted(const char* title, int arg)
{
    ConfigTable table("frontend");
    char gcKey[80];
    gcKey[0] = 0;
    mTitle = table.getString(title, title);
    formatText80(gcKey, "gc_%s", title);
    formatText(mTitle.mText, table.getString(gcKey, mTitle.mText), arg);
}

// 0x80093524
void GameMenuPage::setTitleAt(ScreenPoint pos)
{
    mTitleAt = pos;
}

// 0x80093538
SequencePicture::SequencePicture(const char* name, int frames, int rate)
    : mPictureCount(frames), mFramesShown(0), mFramesPerPicture(rate), mName(name), mTexture(0)
{
    onFrame();
}

// 0x800935C8
void SequencePicture::drawItem()
{
    if (mTexture) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTexture, 0.0f, 0xC0000, 0);
        addRect(mPosition.mX, mPosition.mY, 64.0f, 64.0f);
    }
}

// 0x80093648
void SequencePicture::onFrame()
{
    formatText80(mCurrentFile.mText, "%s%02d.tif", mName.mText, mFramesShown / mFramesPerPicture);
    mTexture = findTexture(mCurrentFile.mText, 0);
    if (++mFramesShown / mFramesPerPicture == mPictureCount) {
        mFramesShown = 0;
    }
}

inline void formatText80(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x50, fmt, args);
    va_end(args);
    buf[0x4F] = 0;
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x100, fmt, args);
    va_end(args);
    buf[0xFF] = 0;
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE980 = 0;
int lbl_803BE984 = 0;
int lbl_803BE988 = 0;

#include "elem/unk_static88.h"
