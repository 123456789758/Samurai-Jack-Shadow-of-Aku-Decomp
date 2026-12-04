#ifndef ELEM_MUD_GAMECUBE_MEMCARD_H
#define ELEM_MUD_GAMECUBE_MEMCARD_H
// The file name is made up (the original's isn't known).
// Memory card operations (elem/mud/gamecube/memcard.cpp). One runs at a time, on the card
// thread: start one, then poll getOperationResult or wait with waitForOperation. Results: 0
// running, 1 no card, 2 an I/O error, 3 a broken card, 4 an unformatted card (encoding), 5 no
// such file (or no free name), 6 no room, 8 a bad checksum, 9 a size that doesn't match, 11
// done, 12 any other error. mc::Slot and its values are real (asserts).
#include <string.h>
#include <vector>

namespace mc {
enum Slot { SLOT_A, SLOT_B };
}

// A file name
struct CardFileName {
    void set(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }
    CardFileName() { mText[0] = 0; }
    CardFileName(const char* text) { set(text); }
    CardFileName(const CardFileName& other) { set(other.mText); }

    /* 0x00 */ char mText[0x20];
};

// A texture as the banner or icon of a save
struct SaveTexture {
    /* 0x00 */ char unk0[0x8];
    /* 0x08 */ unsigned char mFormat;  // 3 for the ones a save can use
    /* 0x09 */ unsigned char mFrames;
    /* 0x0A */ unsigned char unkA;
    /* 0x0B */ unsigned char mMipLevels;
    /* 0x0C */ unsigned long mSize;  // width << 16 | height
    /* 0x10 */ int mPalette;  // self-relative
    /* 0x14 */ int mPixels[1];  // self-relative, 1 for none: each frame's (unkA * mMipLevels per frame)
};

// The pictures of a save
struct SavePictures {
    SavePictures();

    /* 0x00 */ const SaveTexture* mBanner;
    /* 0x04 */ const SaveTexture* mIcon;  // up to 8 frames
    /* 0x08 */ int mIconSpeeds[8];  // per frame: 2 fast, 1 middle, else slow
    /* 0x28 */ int mIconBounces;  // the icon animation bounces instead of looping
};

// What a save is
struct SaveDesc {
    SaveDesc();

    /* 0x00 */ CardFileName mGameName;
    /* 0x20 */ CardFileName mComment;
    /* 0x40 */ const void* mData;
    /* 0x44 */ unsigned long mDataSize;
    /* 0x48 */ const void* mExtraData;  // a second block, read on its own (readSave's extra)
    /* 0x4C */ unsigned long mExtraSize;
    /* 0x50 */ SavePictures mPictures;
};

// What reading a save's header gives
struct SaveInfo {
    /* 0x00 */ unsigned long mDataSize;
    /* 0x04 */ unsigned long mExtraSize;
    /* 0x08 */ CardFileName mGameName;
    /* 0x28 */ CardFileName mComment;
};

// Each starts the operation; out is written when it finishes
void probeCard(mc::Slot slot, int* out);  // 1 no card, 2 not a memory card, 3 a memory card
void formatCard(mc::Slot slot);
void getFreeBlocks(mc::Slot slot, int* out);
void checkRoom(mc::Slot slot, int count, const SaveDesc* saves, int* out);  // whether they fit
void findFiles(mc::Slot slot, const char* pattern, std::vector<CardFileName>* out);  // ? and *
void makeNewFileName(mc::Slot slot, const char* prefix, CardFileName* out);
void readSaveInfo(mc::Slot slot, const char* filename, SaveInfo* out);
void writeSave(mc::Slot slot, const char* filename, const SaveDesc* save);
void readSave(mc::Slot slot, const char* filename, void* buf, unsigned long size, int extra);
void deleteSave(mc::Slot slot, const char* filename);
int getSaveBlocks(const SaveDesc* save);  // the blocks a save needs
int getOperationResult(float* progress);
int waitForOperation();  // waits for the operation to finish and returns its result

#endif
