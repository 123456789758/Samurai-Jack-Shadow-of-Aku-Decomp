#ifndef JACKMAIN_HELPTEXT_H
#define JACKMAIN_HELPTEXT_H
// The file name is made up (the original's isn't known).
// A help text overlay (jackmain/helptext.cpp): an entry of the Lua table "helptext.english"
// with pages of teletyped text (with tags: <page>, <pause n>, <br>, <settab n>, <tab>, <font name>,
// <color name>, <rate n>, <icon name>), a sequence of images and audio clips. Made by the overlays
// of jackmain/overlays.h. The names are made up.
#include <string>
#include <vector>
#include "elem/bent/vecmath.h"
#include "jackmain/screenpoint.h"

class Font;
struct SoundData;
class Sound;

// A run of text in one font and color
struct TextRun {
    // 0x800DF4D8: the implicit assignment
    /* 0x00 */ std::string mText;
    /* 0x10 */ Font* mFont;
    /* 0x14 */ Vec4 mColor;  // red, green, blue, alpha
    /* 0x24 */ float mRate;  // characters per second (0: all at once)
    /* 0x28 */ int mIndent;  // where it starts (from the left of the text box)
    /* 0x2C */ int mLineBreaks;  // line breaks after it
    /* 0x30 */ float mPause;  // the pause before it (seconds)
    /* 0x34 */ int mShown;  // the characters shown
    /* 0x38 */ int mIconHeight;  // the tallest icon on its line
};

struct TextIcon {
    /* 0x00 */ void* mTexture;
    /* 0x04 */ float mX;
    /* 0x08 */ float mY;
    /* 0x0C */ float mWidth;
    /* 0x10 */ float mHeight;
    /* 0x14 */ int mFrame;  // the frame it appears in
};

struct TextPage {
    // 0x800DF86C: the implicit copy constructor
    // 0x800DF754: the implicit destructor
    /* 0x00 */ std::vector<TextRun> mRuns;
    /* 0x10 */ std::vector<TextIcon> mIcons;
    /* 0x20 */ int mTextFrames;  // the frames its text takes
    /* 0x24 */ int mFrames;  // and with the end of page pause
};

class HelpText {
public:
    HelpText();
    ~HelpText();
    void stop();
    void loadImages(const char* image, class ConfigTable& t);  // loads the images
    void loadText(std::string& text, ConfigTable& t, const char* name);  // the text and its pages
    void loadAudio(const char* audio, ConfigTable& t, const char* name);  // loads the audio
    int load(const char* name);  // zero: failed
    int nextClip();  // the next audio clip; nonzero: there is none
    void typePage();  // types the current page
    int updateText();  // update; returns whether it blocks
    void drawHelp();  // draws it
    void addPage(std::string& text);  // adds a page
    int nextPage();  // nonzero: there is none
    int nextImage();  // nonzero: there is none

    /* 0x00 */ int unk0;
    /* 0x04 */ int mCanDisable;
    /* 0x08 */ int mBlocking;
    /* 0x0C */ int mHideGui;
    /* 0x10 */ int mFrame;
    /* 0x14 */ int mAllowClickThrough;
    /* 0x18 */ const char* mName;
    /* 0x1C */ int mSequenceStart;
    /* 0x20 */ int mSequenceLength;  // -1: all
    /* 0x24 */ int mSequencePos;  // how far it is in the sequence
    /* 0x28 */ int mDone;
    /* 0x2C */ int mEndedWithA;  // A ended it (B: 0); the done callback's argument
    /* 0x30 */ std::vector<void*> mImages;
    /* 0x40 */ void** mImage;  // the current one
    /* 0x44 */ ScreenPoint mImageCorner;  // its rectangle: corner
    /* 0x4C */ ScreenPoint mImageSize;  // and size
    /* 0x54 */ int mStreamingAudio;
    /* 0x58 */ std::vector<const SoundData*> mClips;  // audio clips
    /* 0x68 */ const SoundData** mClip;  // the current one
    /* 0x6C */ Sound* mSound;  // playing
    /* 0x70 */ int mPlaying;  // it is playing
    /* 0x74 */ float mLeft;  // the text box: left
    /* 0x78 */ float mTop;
    /* 0x7C */ float mRight;
    /* 0x80 */ float mBottom;
    /* 0x84 */ Font* mFont;
    /* 0x88 */ Vec4 mColor;
    /* 0x98 */ float mTeletypeRate;
    /* 0x9C */ int mTabStop;
    /* 0xA0 */ int mHoldFrames;  // frames it holds
    /* 0xA4 */ float mEndOfPagePause;
    /* 0xA8 */ std::vector<TextPage> mPages;
    /* 0xB8 */ TextPage* mPage;  // the current one
    /* 0xBC */ int mHasCallback;  // it has a callback (B ends it too)
};

#endif
