#line 2 "c:/ad/jack/src/jackmain/helptext.cpp"
// The file name is made up (the original's isn't known).
// The help text overlays (jackmain/helptext.h). The names are made up, and the unmatched
// functions keep their address names.
// NON-MATCHING: 9 of 42 functions still differ (each has a note).
#include "elem/macros.h"
#include <new>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include "elem/bent/pad.h"
#include "elem/mud/nodegraph.h"
#include <vector>
#include "elem/bent/staged.h"
#include "elem/bent/taskmanager.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/sim.h"
#include "elem/mud/configtable.h"
#include "elem/mud/resourcemanager.h"
#include "elem/mud/font.h"
#include "elem/sound.h"
#include "elem/thing.h"
#include "elem/twig/restype.h"
#include "elem/mud/nodegraph.h"
#include "elem/mud/effecthost.h"
#include "elem/mud/effectGraph.h"
#include "jackmain/critter.h"
#include "jackmain/helptext.h"
#include "elem/screen.h"
#include "elem/unk_atof.h"

ELEM_RESTYPE(FOURCC('w', 'a', 'v', 'e'), 5, 0x20);
ELEM_RESTYPE(FOURCC('s', 'd', 't', 'a'), 1, 0x20);
ELEM_RESTYPE(FOURCC('s', 'u', 'r', 'f'), 0x21, 0x80);
ELEM_RESTYPE(FOURCC('f', 'o', 'n', 't'), 1, 0x20);
ELEM_RESTYPE(FOURCC('g', 's', 'h', 'd'), 9, 0x20);
ELEM_RESTYPE(FOURCC('t', 'e', 'r', 'n'), 6, 0x20);
ELEM_RESTYPE(FOURCC('r', 'd', 'm', 's'), 0x22, 0x20);
ELEM_RESTYPE(FOURCC('n', 'd', 'b', 'g'), 4, 0x20);
ELEM_RESTYPE(FOURCC('n', 'o', 'd', 'e'), 0x85, 0x20);
ELEM_RESTYPE(FOURCC('l', 'e', 'v', 'l'), 0x23, 0x20);
ELEM_RESTYPE(FOURCC('b', 'm', 's', 'h'), 0x12, 0x20);
ELEM_RESTYPE(FOURCC('b', 'o', 'd', 'y'), 0x1B, 0x20);
ELEM_RESTYPE(FOURCC('b', 'a', 'n', 'm'), 0xF, 0x20);

Font* fn_8014BDB0();  // the default font
void setImmediateMaterial(const Vec4& color, void* tex, float a, int b, int alpha);  // starts a 2D batch
void addRect(float x, float y, float w, float h);  // a rectangle
void flushImmediate();  // draws the batch
int fn_801463C0(const char* name);  // starts a stream (elem/streamedmusic.cpp)
void playMusic(float t);
void stopMusic(float t);  // stops the stream
void playSoundData(const SoundData* d);  // plays a sound (jackmain/soundbyname.cpp)
extern int g_playerPad;
extern const Vec4 g_whiteF;  // white
inline void* findTexture(const char* name, ResourceSet* a);  // a texture (defined at the end)
inline void* findFont(const char* name, ResourceSet* a);  // a font
inline void* findSound(const char* name, ResourceSet* a);  // a sound

const char* g_typingSound = "fx/sounds/interface/typing";
const char* g_helpTextTable = "helptext.english";

// 0x800DEFDC (char*)
// Draws a string with a font, returning where it ends
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T s) return r
{
    Vec pos(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; *q; q++) {
        const Glyph& glyph = font->getGlyph(*q);
        drawGlyph(glyph, pos, up, right);
        pos.mX = scale * glyph.mAdvance + pos.mX;
    }
    r.unk0 = pos.mX;
    r.unk4 = pos.mY;
}

// The same for the characters from s to e
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T s, T e) return r
{
    Vec p(at.unk0, at.unk4, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T q = s; q != e; q++) {
        const Glyph& g = font->getGlyph(*q);
        drawGlyph(g, p, up, right);
        p.mX = scale * g.mAdvance + p.mX;
    }
    r.unk0 = p.mX;
    r.unk4 = p.mY;
}

// A message to the player (13: an overlay stopped, 14: a blocking one started)
struct OverlayMessage {
    OverlayMessage(const int& type) {
        unk0 = type;
        unk4 = 0;}

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

static inline void fn_800D63C0_inline(int type)  // tells the player
{
    if (g_sim != 0) {
        Thing* p = (Thing*)g_sim->playerCritter;
        if (p) {
            p->handleMessage(tempPtr(OverlayMessage(type)));
        }
    }
}

// Whether a button went down this frame
static inline int fn_800D7FE8_inline(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, 0x104, fmt, ap);
    va_end(ap);
    buf[0x103] = 0;
}

// 0x800DFB54
int HelpText::nextPage()
{
    if (!mPages.size()) {
        return 1;
    }
    TextPage* page = mPage + 1;
    if (page == mPages.end()) {
        return 1;
    }
    mPage = page;
    return 0;
}

// 0x800DFBA0
int HelpText::nextImage()
{
    if (!mImages.size()) {
        return 1;
    }
    void** ptr = mImage + 1;
    if (ptr == mImages.end()) {
        return 1;
    }
    mImage = ptr;
    return 0;
}

// 0x800D63C0
HelpText::HelpText()
    : mCanDisable(0), mFrame(0), mAllowClickThrough(1), mSequenceStart(0), mSequenceLength(-1), mSequencePos(0), mDone(0), mSound(0), mPlaying(0),
      mTeletypeRate(0.0f), mHoldFrames(0), mHasCallback(0)
{
}

// 0x800D6450
HelpText::~HelpText()
{
    stop();
}

// 0x800D6558
void HelpText::stop()
{
    mImages.clear();
    mClips.clear();
    mPages.clear();
    if (mStreamingAudio) {
        stopMusic(0.25f);
    }
    if (mSound && mSound->isPlaying()) {
        mSound->stop();
        mSound->releaseWhenDone();
    }
    fn_800D63C0_inline(13);
}

void HelpText::fn_800D6688(const char* image, ConfigTable& t)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 97 of 260 instructions differ,
    // starting before the call to formatFilePath.
    char buf[0x104];
    buf[0] = 0;
    mImages.clear();
    int i = 0;
    while (1) {
        formatFilePath(buf, "%s%02d.tif", image, i);
        void* tex = findTexture(buf, 0);
        if (tex) {
            mImages.push_back(tex);
            i++;
        } else {
            break;
        }
    }
    if (i == 0) {
        void* tex = findTexture(image, 0);
        if (tex) {
            mImages.push_back(tex);
        }
    }
    mImage = mImages.begin();
    Size2D screen = getScreenSize();
    t.descend("imagePos");
    float l = t.getFloat("left", 0.1f);
    float r = t.getFloat("right", 0.9f);
    float top = t.getFloat("top", 0.5f);
    float b = t.getFloat("bottom", 0.9f);
    float x = screen.mWidth * (l - 0.5f);
    float y = screen.mHeight * (0.5f - b);
    mImageCorner = ScreenPoint(x, y);
    mImageSize = ScreenPoint((r - 0.5f) * screen.mWidth - x, screen.mHeight * (0.5f - top) - y);
}

void HelpText::fn_800D6A98(std::string& text, ConfigTable& t, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 169 of 411 instructions differ (ours has 12 fewer), starting before the call
    // to ConfigTable::getString.
    mFont = (Font*)findFont(t.getString("font", "interface/courier new14"), 0);
    if (!mFont) {
        mFont = fn_8014BDB0();
    }
    mTeletypeRate = t.getFloat("teletypeRate", 25.0f);
    mTabStop = t.getInt("tabStop", 20);
    Size2D screen = getScreenSize();
    t.descend("textPos");
    float l = t.getFloat("left", 0.1f);
    float r = t.getFloat("right", 0.9f);
    float top = t.getFloat("top", 0.5f);
    float b = t.getFloat("bottom", 0.9f);
    mLeft = (l - 0.5f) * screen.mWidth;
    mTop = screen.mHeight * (0.5f - top);
    mRight = (r - 0.5f) * screen.mWidth;
    mBottom = screen.mHeight * (0.5f - b);
    t.setGlobalTable(g_helpTextTable);
    t.descend(name);
    t.descend("textColor");
    float a = t.getFloat("alpha", 1.0f);
    float cr = t.getFloat("red", 0.0f);
    float cg = t.getFloat("green", 0.0f);
    float cb = t.getFloat("blue", 0.0f);
    Struct_800D63C0_Color& ref = mColor;
    ref.mX = cr;
    ref.mY = cg;
    ref.mZ = cb;
    ref.mW = a;
    mPages.clear();
    for (;;) {
        int p = text.find("<page>", 0);
        if (p < 0) {
            fn_800D879C(text);
            mPage = mPages.begin();
            return;
        }
        std::string page(text, 0, p);
        fn_800D879C(page);
        text = std::string(text, p + 6);
    }
}

void HelpText::fn_800D7104(const char* audio, ConfigTable& t, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 77 of 321 instructions differ
    // (ours has 4 fewer), starting before the call to ConfigTable::setGlobalTable.
    t.setGlobalTable(g_helpTextTable);
    t.descend(name);
    if (!audio) {
        audio = "";
    }
    std::string a(t.getString("audio", audio));
    mClips.clear();
    mSound = 0;
    t.descend("musicVolume");
    if (a.begin() == a.end()) {
        return;
    }
    mStreamingAudio = t.getBool("streamingAudio", 0);
    if (mStreamingAudio) {
        fn_801463C0(a.c_str());
        playMusic(0.0f);
        return;
    }
    const SoundData* s = (const SoundData*)findSound(a.c_str(), 0);
    if (s) {
        playSoundData(s);
        return;
    }
    char buf[0x104];
    buf[0] = 0;
    int i;
    if (mSequenceLength == -1) {
        for (i = mSequenceStart;; i++) {
            formatFilePath(buf, "%s%03d", a.c_str(), i);
            const SoundData* c = (const SoundData*)findSound(buf, 0);
            if (!c) {
                break;
            }
            mClips.push_back(c);
        }
    } else {
        for (i = mSequenceStart; i < mSequenceStart + mSequenceLength; i++) {
            formatFilePath(buf, "%s%03d", a.c_str(), i);
            const SoundData* c = (const SoundData*)findSound(buf, 0);
            if (!c && i == mSequenceStart) {
                return;
            }
            mClips.push_back(c);
        }
    }
    if (mClips.size()) {
        mClip = mClips.begin();
        mSound = createSound(*mClips.begin(), 1, 0);
        if (mSound) {
            mSound->play();
            mSound->releaseWhenDone();
        }
    }
}

// 0x800D7608
int HelpText::load(const char* name)
{
    mFrame = 0;
    mHoldFrames = 0;
    ConfigTable table(g_helpTextTable);
    if (!table.descend(name)) {
        return 0;
    }
    mName = name;
    mCanDisable = table.getBool("canDisable", 0);
    mBlocking = table.getBool("blocking", 1);
    mHideGui = table.getBool("hideGui", 1);
    mAllowClickThrough = table.getBool("allowClickThrough", 1);
    mEndOfPagePause = table.getFloat("endOfPagePause", 0.0f);
    mSequenceStart = table.getInt("sequenceStart", 0);
    mSequenceLength = table.getInt("sequenceLength", -1);
    mSequencePos = 0;
    const char* image = table.getString("image", 0);
    if (image) {
        fn_800D6688(image, table);
    }
    table.setGlobalTable(g_helpTextTable);
    table.descend(name);
    std::string text;
    text = table.getString("gamecube_text", "");
    if (!text.size()) {
        text = table.getString("text", "");
    }
    if (text.size()) {
        fn_800D6A98(text, table, name);
    }
    fn_800D7104(image, table, name);
    if (mBlocking) {
        fn_800D63C0_inline(14);
    }
    return 1;
}

// 0x800D7CF0
int HelpText::nextClip()
{
    if (!mClips.size() || mClip == mClips.end()) {
        return 1;
    }
    if (mSound && mSound->isPlaying()) {
        mSound->stop();
    }
    mClip++;
    if (mClip == mClips.end()) {
        return 1;
    }
    if (!(!*mClip)) {
        mSound = createSound(*mClip, 1, 0);
        if (mSound) {
            mSound->play();
            mSound->releaseWhenDone();
        }
    } else {
        mSound = 0;
    }
    return 0;
}

void HelpText::fn_800D7E08()
{
    // NON-MATCHING: 8 of 121 instructions differ (ours has 1 more), starting before the call to
    // findSound.
    float t = mFrame;
    for (TextRun* l = mPage->unk0.begin(); l != mPage->unk0.end(); l++) {
        if (l->mRate == 0.0f) {
            l->mShown = l->unk0.size();
        } else {
            int shown = l->mShown;
            float left = t - l->mPause * 60.0f;
            float need = (float)l->unk0.size() / (l->mRate * (1.0f / 60.0f));
            if (need <= left) {
                l->mShown = l->unk0.size();
                t = left - need;
            } else {
                if (left <= 0.0f) {
                    l->mShown = 0;
                    return;
                }
                l->mShown = (int)(left * (1.0f / 60.0f) * l->mRate);
                t = 0.0f;
            }
            if (l->mShown > shown) {
                const SoundData* d = (const SoundData*)findSound(g_typingSound, 0);
                if (d) {
                    Sound* s = createSound(d, 1, 0);
                    if (s) {
                        s->setVolume(-25.0f);
                        s->play();
                        s->releaseWhenDone();
                    }
                }
            }
        }
    }
}

int HelpText::fn_800D7FE8()
{
    // NON-MATCHING: 14 of 235 instructions differ (ours has 2 more), starting before the call to
    // getPad.
    if (mHoldFrames) {
        mHoldFrames--;
    } else {
        mFrame++;
    }
    mPlaying = mSound && !mSound->isPlaying() ? 0 : 1;
    int pressed = 0;
    PadState* pad = getPad(g_playerPad);
    if (fn_800D7FE8_inline(pad, 0)) {
        pressed = 1;
        mEndedWithA = 1;
        pad->mLocked[PAD_A] = pad->mButtons[PAD_A] > 0.0f;
    } else if (mHasCallback) {
        if (fn_800D7FE8_inline(pad, 1)) {
            mEndedWithA = 0;
            pressed = 1;
            pad->mLocked[PAD_B] = pad->isDown(PAD_B);
        }
    }
    if (mFrame >= mPage->mFrames && !mPlaying && !mHasCallback && pressed) {
        mSequencePos++;
        int last = mSequenceLength != -1 && mSequencePos >= mSequenceLength;
        int pages = last || nextPage();
        int images = last || nextImage();
        int audio = last || nextClip();
        if (pages && images && audio) {
            if (!mCanDisable) {
                mDone = 1;
                return mBlocking;
            }
        } else {
            mFrame = 0;
            mHoldFrames = 0;
        }
    } else {
        if (mBlocking && mAllowClickThrough && pressed) {
            mPlaying = 0;
            if (mHasCallback) {
                mDone = 1;
                mFrame = mPage->mFrames;
                mHasCallback = 0;
            } else {
                int t;
                if (!mPages.size()) {
                    t = (int)(mEndOfPagePause * 60.0f);
                } else {
                    t = mPage->mTextFrames;
                    if (mFrame >= t) {
                        mFrame = mPage->mFrames;
                        fn_800D7E08();
                        return mBlocking;
                    }
                }
                mFrame = t;
            }
        }
    }
    fn_800D7E08();
    return mBlocking;
}

void HelpText::fn_800D838C()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 104 of 260 instructions differ (ours has 7 fewer), starting before the call
    // to setImmediateMaterial.
    if (mImages.size()) {
        setImmediateMaterial(g_whiteF, *mImage, mFrame * 5.0f * (1.0f / 60.0f), 0, 0);
        addRect(mImageCorner.unk0, mImageCorner.unk4, mImageSize.unk0, mImageSize.unk4);
        flushImmediate();
    }
    Font* font = 0;
    ScreenPoint at;
    at.unk0 = mLeft;
    at.unk4 = mTop;
    Struct_800D63C0_Color c;
    c.mX = 0.0f;
    c.mY = 0.0f;
    c.mZ = 0.0f;
    c.mW = 0.0f;
    if (mPage->unk0.size()) {
        for (TextRun* it = mPage->unk0.begin(); it != mPage->unk0.end(); it++) {
            TextRun l(*it);
            if (l.mFont != font || l.unk14.mX != c.mX || l.unk14.mY != c.mY ||
                l.unk14.mZ != c.mZ || l.unk14.mW != c.mW) {
                c = l.unk14;
                selectFont(l.mFont, &c);
                font = l.mFont;
            }
            if (l.mIndent) {
                at.unk0 = mLeft + l.mIndent;
            }
            if (l.unk0.size() > (unsigned long)l.mShown) {
                at = drawText(1.0f, font, at, l.unk0.begin(), l.unk0.begin() + l.mShown);
                break;
            }
            at = drawText(1.0f, font, at, l.unk0.c_str());
            if (l.mLineBreaks) {
                at.unk0 = mLeft;
                at.unk4 -= l.mLineBreaks * font->mHeight;
            }
        }
    }
    if (mPage->unk10.size()) {
        void* tex = 0;
        for (TextIcon* i = mPage->unk10.begin(); i != mPage->unk10.end(); i++) {
            if (i->mFrame <= mFrame) {
                if (i->mTexture != tex) {
                    Vec4 w(1.0f, 1.0f, 1.0f, 1.0f);
                    setImmediateMaterial(w, i->mTexture, 0.0f, 0xC0000, 0);
                    tex = i->mTexture;
                }
                addRect(i->mX, i->mY, i->mWidth, i->mHeight);
            }
        }
    }
    flushImmediate();
}

// Ends the current line at a tag: the text before it becomes a line
static inline void fn_800D879C_inline(TextPage& page, TextRun& cur, float& x, int lt, int gt)
{
    if (!(lt == 0)) {
        std::string save(cur.unk0);
        cur.unk0.erase(lt);
        page.unk0.push_back(cur);
        if (cur.mRate > 0.01f) {
            page.mTextFrames += (int)(cur.unk0.size() / (cur.mRate * (1.0f / 60.0f)));
        }
        cur.mPause = 0.0f;
        cur.mLineBreaks = 0;
        cur.mIndent = 0;
        cur.mIconHeight = 0;
        x += cur.mFont->getTextWidth(cur.unk0.c_str());
        cur.unk0 = save;
        cur.unk0.erase(0, gt + 1);
    } else {
        cur.unk0.erase(0, gt + 1);
    }
}

// A tag's argument without the spaces around it
static inline void fn_800D879C_inline2(std::string& s)
{
    while (' ' == s[0]) {
        s.erase(0, 1);
    }
    while (s[s.size() - 1] == ' ') {
        s.erase(s.size() - 1);
    }
}

void HelpText::fn_800D879C(std::string& text)
{
    // NON-MATCHING: the frame is 0x48 bytes smaller. The original's tag branches put their
    // strings 8 bytes higher (from 0x88; its width test's temporary keeps 0x30 for the whole `if`,
    // as if the `substr` were in the condition, which scores lower here), so its slots for the
    // 4-byte reference temporaries start at 0xE8 (ours 0xB4). It also writes the color into an
    // unused local Vec4 and the icon's texture straight into the icon.
    TextPage page;
    page.unk0.clear();
    page.unk10.clear();
    page.mFrames = 0;
    page.mTextFrames = 0;
    TextRun cur;
    cur.unk0 = text;
    cur.mFont = mFont;
    cur.mRate = mTeletypeRate;
    cur.unk14 = mColor;
    int width = (int)(mRight - mLeft);
    cur.mIndent = 0;
    cur.mPause = 0.0f;
    cur.mLineBreaks = 0;
    cur.mShown = 0;
    int done = 0;
    int tab = mTabStop;
    float x = 0.0f;
    float y = mTop;
    while (!done) {
        int lt = cur.unk0.find('<', 0);
        if (lt >= 0) {
            if (x + cur.mFont->getTextWidth(std::string(cur.unk0, 0, lt).c_str()) < (float)width) {
                int gt = cur.unk0.find(">", lt);
                if (gt == -1) {
                    gt = cur.unk0.size();
                }
                if (cur.unk0.compare(lt, 6, "<pause") == 0) {
                    float t = atof(std::string(cur.unk0, lt + 6, gt - (lt + 6)).c_str());
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.mPause += t;
                    page.mTextFrames += (int)(t * 60.0);
                } else if (cur.unk0.compare(lt, 4, "<br>") == 0) {
                    std::string save(cur.unk0);
                    cur.unk0.erase(lt);
                    x = 0.0f;
                    cur.mLineBreaks++;
                    y -= cur.mFont->mHeight;
                    page.unk0.push_back(cur);
                    if (cur.mRate > 0.01f) {
                        page.mTextFrames += (int)(cur.unk0.size() / (cur.mRate * (1.0f / 60.0f)));
                    }
                    cur.mPause = 0.0f;
                    cur.mLineBreaks = 0;
                    cur.mIndent = 0;
                    cur.mIconHeight = 0;
                    cur.unk0 = save;
                    cur.unk0.erase(0, gt + 1);
                } else if (cur.unk0.compare(lt, 7, "<settab") == 0) {
                    tab = atoi(std::string(cur.unk0, lt + 7, gt - (lt + 7)).c_str());
                    mTabStop = tab;
                    cur.unk0.erase(lt, gt - lt + 1);
                } else if (cur.unk0.compare(lt, 5, "<tab>") == 0) {
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    if (cur.mIndent) {
                        x = ceilf(x / (float)tab) * (float)tab;
                    } else {
                        x = ceilf((x + 1.0f) / (float)tab) * (float)tab;
                    }
                    cur.mIndent += (int)x;
                } else if (cur.unk0.compare(lt, 5, "<font") == 0) {
                    std::string name = std::string(cur.unk0, lt + 5, gt - (lt + 5));
                    fn_800D879C_inline2(name);
                    Font* f = (Font*)findFont(name.c_str(), 0);
                    if (f) {
                        mFont = f;
                        fn_800D879C_inline(page, cur, x, lt, gt);
                        cur.mFont = f;
                    } else {
                        cur.unk0.erase(lt, gt - lt + 1);
                    }
                } else if (cur.unk0.compare(lt, 6, "<color") == 0) {
                    std::string name = std::string(cur.unk0, lt + 6, gt - (lt + 6));
                    fn_800D879C_inline2(name);
                    ConfigTable c("TextColors");
                    c.descend(name.c_str());
                    float a = c.getFloat("alpha", 1.0f);
                    float r = c.getFloat("red", 0.0f);
                    float g = c.getFloat("green", 0.0f);
                    float b = c.getFloat("blue", 0.0f);
                    mColor.mX = r;
                    mColor.mY = g;
                    mColor.mZ = b;
                    mColor.mW = a;
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.unk14 = mColor;
                } else if (cur.unk0.compare(lt, 5, "<rate") == 0) {
                    mTeletypeRate = atoi(std::string(cur.unk0, lt + 5, gt - (lt + 5)).c_str());
                    fn_800D879C_inline(page, cur, x, lt, gt);
                    cur.mRate = mTeletypeRate;
                } else if (cur.unk0.compare(lt, 5, "<icon") == 0) {
                    std::string name = std::string(cur.unk0, lt + 5, gt - (lt + 5));
                    fn_800D879C_inline2(name);
                    ConfigTable c("Icons");
                    c.descend(name.c_str());
                    int w = (int)c.getFloat("w", 0.0f);
                    int h = (int)c.getFloat("h", 0.0f);
                    const char* tn = c.getString("texturename", 0);
                    void* tex;
                    if (!(!tn || !(tex = findTexture(tn, 0)))) {
                        TextIcon icon;
                        fn_800D879C_inline(page, cur, x, lt, gt);
                        icon.mFrame = page.mTextFrames;
                        icon.mTexture = tex;
                        icon.mX = x + mLeft;
                        icon.mY = y;
                        icon.mWidth = w;
                        icon.mHeight = h;
                        page.unk10.push_back(icon);
                        x += w;
                        cur.mIndent = (int)x;
                        if (h < cur.mIconHeight) {
                            h = cur.mIconHeight;
                        }
                        cur.mIconHeight = h;
                    } else {
                        cur.unk0.erase(lt, gt - lt + 1);
                    }
                } else {
                    cur.unk0.erase(lt, gt - lt + 1);
                }
                continue;
            }
        }
        {
            std::string rest(cur.unk0);
            int sp = 0;
            int wrapped = 0;
            while (cur.unk0.end() != cur.unk0.begin()) {
                if (x + cur.mFont->getTextWidth(cur.unk0.c_str()) <= (float)width) {
                    break;
                }
                wrapped = 1;
                sp = cur.unk0.rfind(' ');
                if (sp > -1) {
                    cur.unk0.erase(sp);
                } else {
                    cur.unk0.erase(0, std::string::npos);
                }
            }
            x = 0.0f;
            cur.mLineBreaks++;
            y -= cur.mFont->mHeight;
            page.unk0.push_back(cur);
            if (cur.mRate > 0.01f) {
                page.mTextFrames += (int)(cur.unk0.size() / (cur.mRate * (1.0f / 60.0f)));
            }
            cur.mPause = 0.0f;
            cur.mLineBreaks = 0;
            cur.mIndent = 0;
            cur.mIconHeight = 0;
            if (wrapped) {
                cur.unk0 = rest;
                if (sp >= 0) {
                    cur.unk0.erase(0, sp + 1);
                }
            } else {
                done = 1;
            }
        }
    }
    page.mFrames = (int)(mEndOfPagePause * 60.0f + page.mTextFrames);
    mPages.push_back(page);
}

inline void* findTexture(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), a);
}

inline void* findFont(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), a);
}

inline void* findSound(const char* name, ResourceSet* a)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), a);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE54 = 0;
int lbl_803BEE58 = 0;
int lbl_803BEE5C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
