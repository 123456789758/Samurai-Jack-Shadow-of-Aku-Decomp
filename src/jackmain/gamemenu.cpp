#line 2 "c:/ad/jack/src/jackmain/gamemenu.cpp"
// The file name is made up (the original's isn't known).
// The menus: a menu of up to 20 pages, each a titled list of items, and an animated picture item.
// The names are made up, and the unmatched functions keep their address names.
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
void* findResource(const char* name, unsigned long tag, ResourceSet* a);
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a textured rectangle
void flushImmediate();  // draws the batch

inline void formatText(char* buf, const char* fmt, ...);
inline void formatText80(char* buf, const char* fmt, ...);
inline void* findTexture(const char* name, ResourceSet* a);  // a texture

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
    virtual void fn_800616B8();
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
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T s) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Glyph& g = font->getGlyph(*q);
        drawGlyph(g, p, up, right);
        p.mX = scale * g.mAdvance + p.mX;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
}

// 0x8009247C
void GameMenuPage::freeItems()
{
    // NON-MATCHING: 64 RTL insns, so deferred and inlined into fn_80092FBC here; the original keeps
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

void GameMenuPage::fn_8009263C()
{
    // NON-MATCHING: the original's stack frame is 0x10 bytes larger; 62 of 150 instructions differ
    // (ours has 4 fewer), starting before the call to strncpy.
    int lines = 0;
    for (const char* p = mTitle.mText; *p; p++) {
        if (*p == '\n') {
            lines++;
        }
    }
    char line[80];
    float y = (float)lines * 48.0f * 0.5f;
    for (const char* s = mTitle.mText; s; s = s + 1) {
        const char* e = s + 1;
        while (*e && *e != '\n') {
            e++;
        }
        strncpy(line, s, e - s);
        line[e - s] = 0;
        ScreenPoint at(-g_font->getTextWidth(line) * 0.5f, y);
        y -= 48.0f;
        ScreenPoint shadow(2.0f, -2.0f);
        selectFont(g_font, tempPtr(Vec4(0.0f, 0.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, at + mTitleAt + shadow, line);
        selectFont(g_font, tempPtr(Vec4(1.0f, 1.0f, 0.0f, 1.0f)));
        drawText(1.0f, g_font, at + mTitleAt, line);
        if (!*e) {
            break;
        }
        s = e;
    }
    flushImmediate();
}

void GameMenuPage::fn_80092894()
{
    // NON-MATCHING: ours has an extra `mr r3, r31`; ours has an extra `stw r29, 0x8(r1)` near the
    // call to setImmediateMaterial.
    for (GameMenuItem** p = mItems.begin(); p != mItems.end(); p++) {
        (*p)->fn_800616B8();
    }
    if (strlen(mTitle.mText)) {
        fn_8009263C();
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

void GameMenu::fn_80092FBC()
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
static inline void fn_8009314C_inline(GameMenuItem* it, ScreenPoint p) { it->mPosition = p; }

// 0x8009314C
void GameMenuPage::spreadItems(float x, float top, float bottom)
{
    unsigned int count = mItems.size() - 1;
    float step = (bottom - top) / (float)count;
    for (int index = 0; index < mItems.size(); index++) {
        fn_8009314C_inline(mItems[index], Struct_8009314C(x, step * (float)index + top));
    }
}

// 0x80093218
void GameMenuPage::spaceItems(float x, float y, float step)
{
    for (int index = 0; index < mItems.size(); index++) {
        fn_8009314C_inline(mItems[index], Struct_8009314C(x, step * (float)index + y));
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
    char gc[80];
    gc[0] = 0;
    mTitle = table.getString(title, title);
    formatText80(gc, "gc_%s", title);
    mTitle = table.getString(gc, mTitle.mText);
}

// 0x8009345C
void GameMenuPage::setTitleFormatted(const char* title, int arg)
{
    ConfigTable table("frontend");
    char gc[80];
    gc[0] = 0;
    mTitle = table.getString(title, title);
    formatText80(gc, "gc_%s", title);
    formatText(mTitle.mText, table.getString(gc, mTitle.mText), arg);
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
void SequencePicture::fn_800616B8()
{
    if (mTexture) {
        setImmediateMaterial(Vec4(1.0f, 1.0f, 1.0f, 1.0f), mTexture, 0.0f, 0xC0000, 0);
        addRect(mPosition.unk0, mPosition.unk4, 64.0f, 64.0f);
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
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x50, fmt, ap);
    va_end(ap);
    buf[0x4F] = 0;
}

inline void formatText(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x100, fmt, ap);
    va_end(ap);
    buf[0xFF] = 0;
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BE980 = 0;
int lbl_803BE984 = 0;
int lbl_803BE988 = 0;

#include "elem/unk_static88.h"
