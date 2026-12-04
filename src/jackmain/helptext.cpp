#line 2 "c:/ad/jack/src/jackmain/helptext.cpp"
// The file name is made up (the original's isn't known).
// The help text overlays (jackmain/helptext.h). The names are made up.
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

Font* getDefaultFont();  // the default font
void setImmediateMaterial(const Vec4& color, void* texture, float frame, int flags, int alpha);  // starts a 2D batch
void addRect(float left, float top, float width, float height);  // a rectangle
void flushImmediate();  // draws the batch
int startStream(const char* name);  // starts a stream (elem/streamedmusic.cpp)
void playMusic(float t);
void stopMusic(float t);  // stops the stream
void playSoundData(const SoundData* d);  // plays a sound (jackmain/soundbyname.cpp)
extern int g_playerPad;
extern const Vec4 g_whiteF;  // white
inline void* findTexture(const char* name, ResourceSet* set);  // a texture (defined at the end)
inline void* findFont(const char* name, ResourceSet* set);  // a font
inline void* findSound(const char* name, ResourceSet* set);  // a sound

const char* g_typingSound = "fx/sounds/interface/typing";
const char* g_helpTextTable = "helptext.english";

// 0x800DEFDC (char*)
// Draws a string with a font, returning where it ends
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

// The same for the characters from s to e
template <class T>
ScreenPoint drawText(float scale, Font* font, const ScreenPoint& at, T text, T end) NAMED_RETURN(result)
{
    NAMED_RETURN_DECL(ScreenPoint, result)
    Vec pos(at.mX, at.mY, 0.0f);
    Vec up(0.0f, scale, 0.0f);
    Vec right(scale, 0.0f, 0.0f);
    for (T cur = text; cur != end; cur++) {
        const Glyph& glyph = font->getGlyph(*cur);
        drawGlyph(glyph, pos, up, right);
        pos.mX = scale * glyph.mAdvance + pos.mX;
    }
    result.mX = pos.mX;
    result.mY = pos.mY;
    NAMED_RETURN_END(result)
}

// A message to the player (13: an overlay stopped, 14: a blocking one started)
struct OverlayMessage {
    OverlayMessage(const int& type) {
        mType = type;
        mArg = 0;}

    /* 0x00 */ int mType;
    /* 0x04 */ int mArg;
};

static inline void tellPlayer(int type)  // tells the player
{
    if (g_sim != 0) {
        Thing* player = (Thing*)g_sim->playerCritter;
        if (player) {
            player->handleMessage(tempPtr(OverlayMessage(type)));
        }
    }
}

// Whether a button went down this frame
static inline int pressedButton(PadState* pad, int i)
{
    if (pad->isDown(i) && !pad->mLocked[i]) {
        pad->mLocked[i] = 1;
        return 1;
    }
    return 0;
}

inline void formatFilePath(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x104, fmt, args);
    va_end(args);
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
    tellPlayer(13);
}

// 0x800D6688
void HelpText::loadImages(const char* image, ConfigTable& table)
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
    table.descend("imagePos");
    float left = table.getFloat("left", 0.1f);
    float right = table.getFloat("right", 0.9f);
    float top = table.getFloat("top", 0.5f);
    float bottom = table.getFloat("bottom", 0.9f);
    float posX = screen.mWidth * (left - 0.5f);
    float posY = screen.mHeight * (0.5f - bottom);
    mImageCorner = ScreenPoint(posX, posY);
    mImageSize = ScreenPoint((right - 0.5f) * screen.mWidth - posX, screen.mHeight * (0.5f - top) - posY);
}

void HelpText::loadText(std::string& text, ConfigTable& table, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 169 of 411 instructions differ (ours has 12 fewer), starting before the call
    // to ConfigTable::getString.
    mFont = (Font*)findFont(table.getString("font", "interface/courier new14"), 0);
    if (!mFont) {
        mFont = getDefaultFont();
    }
    mTeletypeRate = table.getFloat("teletypeRate", 25.0f);
    mTabStop = table.getInt("tabStop", 20);
    Size2D screen = getScreenSize();
    table.descend("textPos");
    float left = table.getFloat("left", 0.1f);
    float right = table.getFloat("right", 0.9f);
    float top = table.getFloat("top", 0.5f);
    float bottom = table.getFloat("bottom", 0.9f);
    mLeft = (left - 0.5f) * screen.mWidth;
    mTop = screen.mHeight * (0.5f - top);
    mRight = (right - 0.5f) * screen.mWidth;
    mBottom = screen.mHeight * (0.5f - bottom);
    table.setGlobalTable(g_helpTextTable);
    table.descend(name);
    table.descend("textColor");
    float alpha = table.getFloat("alpha", 1.0f);
    float red = table.getFloat("red", 0.0f);
    float green = table.getFloat("green", 0.0f);
    float blue = table.getFloat("blue", 0.0f);
    Vec4& ref = mColor;
    ref.mX = red;
    ref.mY = green;
    ref.mZ = blue;
    ref.mW = alpha;
    mPages.clear();
    for (;;) {
        int pageEnd = text.find("<page>", 0);
        if (pageEnd < 0) {
            addPage(text);
            mPage = mPages.begin();
            return;
        }
        std::string page(text, 0, pageEnd);
        addPage(page);
        text = std::string(text, pageEnd + 6);
    }
}

// 0x800D7104
void HelpText::loadAudio(const char* audio, ConfigTable& table, const char* name)
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes larger; 77 of 321 instructions differ
    // (ours has 4 fewer), starting before the call to ConfigTable::setGlobalTable.
    table.setGlobalTable(g_helpTextTable);
    table.descend(name);
    if (!audio) {
        audio = "";
    }
    std::string audioName(table.getString("audio", audio));
    mClips.clear();
    mSound = 0;
    table.descend("musicVolume");
    if (audioName.begin() == audioName.end()) {
        return;
    }
    mStreamingAudio = table.getBool("streamingAudio", 0);
    if (mStreamingAudio) {
        startStream(audioName.c_str());
        playMusic(0.0f);
        return;
    }
    const SoundData* sound = (const SoundData*)findSound(audioName.c_str(), 0);
    if (sound) {
        playSoundData(sound);
        return;
    }
    char buf[0x104];
    buf[0] = 0;
    int i;
    if (mSequenceLength == -1) {
        for (i = mSequenceStart;; i++) {
            formatFilePath(buf, "%s%03d", audioName.c_str(), i);
            const SoundData* clip = (const SoundData*)findSound(buf, 0);
            if (!clip) {
                break;
            }
            mClips.push_back(clip);
        }
    } else {
        for (i = mSequenceStart; i < mSequenceStart + mSequenceLength; i++) {
            formatFilePath(buf, "%s%03d", audioName.c_str(), i);
            const SoundData* clip = (const SoundData*)findSound(buf, 0);
            if (!clip && i == mSequenceStart) {
                return;
            }
            mClips.push_back(clip);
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
        loadImages(image, table);
    }
    table.setGlobalTable(g_helpTextTable);
    table.descend(name);
    std::string text;
    text = table.getString("gamecube_text", "");
    if (!text.size()) {
        text = table.getString("text", "");
    }
    if (text.size()) {
        loadText(text, table, name);
    }
    loadAudio(image, table, name);
    if (mBlocking) {
        tellPlayer(14);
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

// 0x800D7E08
void HelpText::typePage()
{
    // NON-MATCHING: 8 of 121 instructions differ (ours has 1 more), starting before the call to
    // findSound.
    float time = mFrame;
    for (TextRun* run = mPage->mRuns.begin(); run != mPage->mRuns.end(); run++) {
        if (run->mRate == 0.0f) {
            run->mShown = run->mText.size();
        } else {
            int shown = run->mShown;
            float left = time - run->mPause * 60.0f;
            float need = (float)run->mText.size() / (run->mRate * (1.0f / 60.0f));
            if (need <= left) {
                run->mShown = run->mText.size();
                time = left - need;
            } else {
                if (left <= 0.0f) {
                    run->mShown = 0;
                    return;
                }
                run->mShown = (int)(left * (1.0f / 60.0f) * run->mRate);
                time = 0.0f;
            }
            if (run->mShown > shown) {
                const SoundData* data = (const SoundData*)findSound(g_typingSound, 0);
                if (data) {
                    Sound* sound = createSound(data, 1, 0);
                    if (sound) {
                        sound->setVolume(-25.0f);
                        sound->play();
                        sound->releaseWhenDone();
                    }
                }
            }
        }
    }
}

// 0x800D7FE8
int HelpText::updateText()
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
    if (pressedButton(pad, 0)) {
        pressed = 1;
        mEndedWithA = 1;
        pad->mLocked[PAD_A] = pad->mButtons[PAD_A] > 0.0f;
    } else if (mHasCallback) {
        if (pressedButton(pad, 1)) {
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
                int wait;
                if (!mPages.size()) {
                    wait = (int)(mEndOfPagePause * 60.0f);
                } else {
                    wait = mPage->mTextFrames;
                    if (mFrame >= wait) {
                        mFrame = mPage->mFrames;
                        typePage();
                        return mBlocking;
                    }
                }
                mFrame = wait;
            }
        }
    }
    typePage();
    return mBlocking;
}

// 0x800D838C
void HelpText::drawHelp()
{
    // NON-MATCHING: the original's stack frame is 0x8 bytes smaller; an if/else is laid out the
    // other way round; 104 of 260 instructions differ (ours has 7 fewer), starting before the call
    // to setImmediateMaterial.
    if (mImages.size()) {
        setImmediateMaterial(g_whiteF, *mImage, mFrame * 5.0f * (1.0f / 60.0f), 0, 0);
        addRect(mImageCorner.mX, mImageCorner.mY, mImageSize.mX, mImageSize.mY);
        flushImmediate();
    }
    Font* font = 0;
    ScreenPoint at;
    at.mX = mLeft;
    at.mY = mTop;
    Vec4 color;
    color.mX = 0.0f;
    color.mY = 0.0f;
    color.mZ = 0.0f;
    color.mW = 0.0f;
    if (mPage->mRuns.size()) {
        for (TextRun* it = mPage->mRuns.begin(); it != mPage->mRuns.end(); it++) {
            TextRun run(*it);
            if (run.mFont != font || run.mColor.mX != color.mX || run.mColor.mY != color.mY ||
                run.mColor.mZ != color.mZ || run.mColor.mW != color.mW) {
                color = run.mColor;
                selectFont(run.mFont, &color);
                font = run.mFont;
            }
            if (run.mIndent) {
                at.mX = mLeft + run.mIndent;
            }
            if (run.mText.size() > (unsigned long)run.mShown) {
                at = drawText(1.0f, font, at, run.mText.begin(), run.mText.begin() + run.mShown);
                break;
            }
            at = drawText(1.0f, font, at, run.mText.c_str());
            if (run.mLineBreaks) {
                at.mX = mLeft;
                at.mY -= run.mLineBreaks * font->mHeight;
            }
        }
    }
    if (mPage->mIcons.size()) {
        void* tex = 0;
        for (TextIcon* i = mPage->mIcons.begin(); i != mPage->mIcons.end(); i++) {
            if (i->mFrame <= mFrame) {
                if (i->mTexture != tex) {
                    Vec4 white(1.0f, 1.0f, 1.0f, 1.0f);
                    setImmediateMaterial(white, i->mTexture, 0.0f, 0xC0000, 0);
                    tex = i->mTexture;
                }
                addRect(i->mX, i->mY, i->mWidth, i->mHeight);
            }
        }
    }
    flushImmediate();
}

// Ends the current line at a tag: the text before it becomes a line
static inline void endLine(TextPage& page, TextRun& cur, float& posX, int tagStart, int tagEnd)
{
    if (!(tagStart == 0)) {
        std::string save(cur.mText);
        cur.mText.erase(tagStart);
        page.mRuns.push_back(cur);
        if (cur.mRate > 0.01f) {
            page.mTextFrames += (int)(cur.mText.size() / (cur.mRate * (1.0f / 60.0f)));
        }
        cur.mPause = 0.0f;
        cur.mLineBreaks = 0;
        cur.mIndent = 0;
        cur.mIconHeight = 0;
        posX += cur.mFont->getTextWidth(cur.mText.c_str());
        cur.mText = save;
        cur.mText.erase(0, tagEnd + 1);
    } else {
        cur.mText.erase(0, tagEnd + 1);
    }
}

// A tag's argument without the spaces around it
static inline void tagArgument(std::string& arg)
{
    while (' ' == arg[0]) {
        arg.erase(0, 1);
    }
    while (arg[arg.size() - 1] == ' ') {
        arg.erase(arg.size() - 1);
    }
}

void HelpText::addPage(std::string& text)
{
    // NON-MATCHING: the frame is 0x48 bytes smaller. The original's tag branches put their
    // strings 8 bytes higher (from 0x88; its width test's temporary keeps 0x30 for the whole `if`,
    // as if the `substr` were in the condition, which scores lower here), so its slots for the
    // 4-byte reference temporaries start at 0xE8 (ours 0xB4). It also writes the color into an
    // unused local Vec4 and the icon's texture straight into the icon.
    TextPage page;
    page.mRuns.clear();
    page.mIcons.clear();
    page.mFrames = 0;
    page.mTextFrames = 0;
    TextRun cur;
    cur.mText = text;
    cur.mFont = mFont;
    cur.mRate = mTeletypeRate;
    cur.mColor = mColor;
    int width = (int)(mRight - mLeft);
    cur.mIndent = 0;
    cur.mPause = 0.0f;
    cur.mLineBreaks = 0;
    cur.mShown = 0;
    int done = 0;
    int tab = mTabStop;
    float posX = 0.0f;
    float posY = mTop;
    while (!done) {
        int tagStart = cur.mText.find('<', 0);
        if (tagStart >= 0) {
            if (posX + cur.mFont->getTextWidth(std::string(cur.mText, 0, tagStart).c_str()) < (float)width) {
                int tagEnd = cur.mText.find(">", tagStart);
                if (tagEnd == -1) {
                    tagEnd = cur.mText.size();
                }
                if (cur.mText.compare(tagStart, 6, "<pause") == 0) {
                    float pause = atof(std::string(cur.mText, tagStart + 6, tagEnd - (tagStart + 6)).c_str());
                    endLine(page, cur, posX, tagStart, tagEnd);
                    cur.mPause += pause;
                    page.mTextFrames += (int)(pause * 60.0);
                } else if (cur.mText.compare(tagStart, 4, "<br>") == 0) {
                    std::string save(cur.mText);
                    cur.mText.erase(tagStart);
                    posX = 0.0f;
                    cur.mLineBreaks++;
                    posY -= cur.mFont->mHeight;
                    page.mRuns.push_back(cur);
                    if (cur.mRate > 0.01f) {
                        page.mTextFrames += (int)(cur.mText.size() / (cur.mRate * (1.0f / 60.0f)));
                    }
                    cur.mPause = 0.0f;
                    cur.mLineBreaks = 0;
                    cur.mIndent = 0;
                    cur.mIconHeight = 0;
                    cur.mText = save;
                    cur.mText.erase(0, tagEnd + 1);
                } else if (cur.mText.compare(tagStart, 7, "<settab") == 0) {
                    tab = atoi(std::string(cur.mText, tagStart + 7, tagEnd - (tagStart + 7)).c_str());
                    mTabStop = tab;
                    cur.mText.erase(tagStart, tagEnd - tagStart + 1);
                } else if (cur.mText.compare(tagStart, 5, "<tab>") == 0) {
                    endLine(page, cur, posX, tagStart, tagEnd);
                    if (cur.mIndent) {
                        posX = ceilf(posX / (float)tab) * (float)tab;
                    } else {
                        posX = ceilf((posX + 1.0f) / (float)tab) * (float)tab;
                    }
                    cur.mIndent += (int)posX;
                } else if (cur.mText.compare(tagStart, 5, "<font") == 0) {
                    std::string name = std::string(cur.mText, tagStart + 5, tagEnd - (tagStart + 5));
                    tagArgument(name);
                    Font* font = (Font*)findFont(name.c_str(), 0);
                    if (font) {
                        mFont = font;
                        endLine(page, cur, posX, tagStart, tagEnd);
                        cur.mFont = font;
                    } else {
                        cur.mText.erase(tagStart, tagEnd - tagStart + 1);
                    }
                } else if (cur.mText.compare(tagStart, 6, "<color") == 0) {
                    std::string name = std::string(cur.mText, tagStart + 6, tagEnd - (tagStart + 6));
                    tagArgument(name);
                    ConfigTable table("TextColors");
                    table.descend(name.c_str());
                    float alpha = table.getFloat("alpha", 1.0f);
                    float red = table.getFloat("red", 0.0f);
                    float green = table.getFloat("green", 0.0f);
                    float blue = table.getFloat("blue", 0.0f);
                    mColor.mX = red;
                    mColor.mY = green;
                    mColor.mZ = blue;
                    mColor.mW = alpha;
                    endLine(page, cur, posX, tagStart, tagEnd);
                    cur.mColor = mColor;
                } else if (cur.mText.compare(tagStart, 5, "<rate") == 0) {
                    mTeletypeRate = atoi(std::string(cur.mText, tagStart + 5, tagEnd - (tagStart + 5)).c_str());
                    endLine(page, cur, posX, tagStart, tagEnd);
                    cur.mRate = mTeletypeRate;
                } else if (cur.mText.compare(tagStart, 5, "<icon") == 0) {
                    std::string name = std::string(cur.mText, tagStart + 5, tagEnd - (tagStart + 5));
                    tagArgument(name);
                    ConfigTable table("Icons");
                    table.descend(name.c_str());
                    int iconWidth = (int)table.getFloat("w", 0.0f);
                    int iconHeight = (int)table.getFloat("h", 0.0f);
                    const char* texName = table.getString("texturename", 0);
                    void* tex;
                    if (!(!texName || !(tex = findTexture(texName, 0)))) {
                        TextIcon icon;
                        endLine(page, cur, posX, tagStart, tagEnd);
                        icon.mFrame = page.mTextFrames;
                        icon.mTexture = tex;
                        icon.mX = posX + mLeft;
                        icon.mY = posY;
                        icon.mWidth = iconWidth;
                        icon.mHeight = iconHeight;
                        page.mIcons.push_back(icon);
                        posX += iconWidth;
                        cur.mIndent = (int)posX;
                        if (iconHeight < cur.mIconHeight) {
                            iconHeight = cur.mIconHeight;
                        }
                        cur.mIconHeight = iconHeight;
                    } else {
                        cur.mText.erase(tagStart, tagEnd - tagStart + 1);
                    }
                } else {
                    cur.mText.erase(tagStart, tagEnd - tagStart + 1);
                }
                continue;
            }
        }
        {
            std::string rest(cur.mText);
            int space = 0;
            int wrapped = 0;
            while (cur.mText.end() != cur.mText.begin()) {
                if (posX + cur.mFont->getTextWidth(cur.mText.c_str()) <= (float)width) {
                    break;
                }
                wrapped = 1;
                space = cur.mText.rfind(' ');
                if (space > -1) {
                    cur.mText.erase(space);
                } else {
                    cur.mText.erase(0, std::string::npos);
                }
            }
            posX = 0.0f;
            cur.mLineBreaks++;
            posY -= cur.mFont->mHeight;
            page.mRuns.push_back(cur);
            if (cur.mRate > 0.01f) {
                page.mTextFrames += (int)(cur.mText.size() / (cur.mRate * (1.0f / 60.0f)));
            }
            cur.mPause = 0.0f;
            cur.mLineBreaks = 0;
            cur.mIndent = 0;
            cur.mIconHeight = 0;
            if (wrapped) {
                cur.mText = rest;
                if (space >= 0) {
                    cur.mText.erase(0, space + 1);
                }
            } else {
                done = 1;
            }
        }
    }
    page.mFrames = (int)(mEndOfPagePause * 60.0f + page.mTextFrames);
    mPages.push_back(page);
}

inline void* findTexture(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('s', 'u', 'r', 'f'), set);
}

inline void* findFont(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('f', 'o', 'n', 't'), set);
}

inline void* findSound(const char* name, ResourceSet* set)
{
    return findResource(name, FOURCC('w', 'a', 'v', 'e'), set);
}

// Every jackmain file's .sdata ends with three unreferenced zero words (from a header)
int lbl_803BEE54 = 0;
int lbl_803BEE58 = 0;
int lbl_803BEE5C = 0;

#include "elem/unk_static48.h"

#include "elem/unk_static88.h"
