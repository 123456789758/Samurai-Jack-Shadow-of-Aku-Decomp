#line 2 "c:/ad/jack/src/elem/videomode.cpp"
// The file name is made up (the original's isn't known).
// Video modes: a table of the TV modes and a description of the current one (its frame buffer
// size, whether it's progressive or letterboxed). The names are made up; the tables are named
// after the mode numbers that select them.
#include <new>

extern "C" unsigned long VIGetTvFormat();
extern "C" unsigned long VIGetDTVStatus();

struct VideoModeInfo {
    /* 0x00 */ int mId;
    /* 0x04 */ int mWidth;
    /* 0x08 */ int mHeight;
    /* 0x0C */ int mLetterboxHeight;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;  // unk10, progressive
    /* 0x1C */ float unk1C;  // unk14, progressive
    /* 0x20 */ int unk20;
    /* 0x24 */ int mProgressive;
    /* 0x28 */ int mLetterboxed;
    /* 0x2C */ int unk2C;
};

VideoModeInfo g_modeInfo1 = {0, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo2 = {1, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo3 = {2, 640, 528, 432, 1920.0f, 2304.0f, 5760.0f, 9216.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo4 = {3, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo5 = {4, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo6 = {5, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo7 = {6, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 1, 0, 0, 1};
VideoModeInfo g_modeInfo8 = {6, 640, 480, 360, 1920.0f, 1920.0f, 5760.0f, 7680.0f, 0, 1, 0, 1};
VideoModeInfo g_modeInfo11 = {7, 480, 272, 272, 4320.0f, 4352.0f, 4320.0f, 4352.0f, 0, 0, 0, 1};

// The current mode
struct VideoMode {
    /* 0x00 */ const VideoModeInfo* mInfo;
    /* 0x04 */ int mWidth;
    /* 0x08 */ int mHeight;
    /* 0x0C */ int mLetterboxHeight;
    /* 0x10 */ int mId;  // the info's
    /* 0x14 */ int mFrameWidth;
    /* 0x18 */ int mFrameHeight;  // the height used: letterboxed or not
    /* 0x1C */ float unk1C;  // the info's unk10 or unk18
    /* 0x20 */ float unk20;  // the info's unk14 or unk1C
    /* 0x24 */ int unk24;
    /* 0x28 */ int mProgressive;
    /* 0x2C */ int mLetterboxed;  // (progressive and letterboxed exclude each other)
    /* 0x30 */ int unk30;
};

// 0x8015D6A8
int setVideoMode(VideoMode* video, int mode)
{
    // NON-MATCHING: the original copies the mode pointer into another register for the
    // progressive scan test (register allocation)
    if (mode == 0) {
        mode = 1;
        switch (VIGetTvFormat()) {
        case 0:
            break;
        case 1:
            mode = 3;
            break;
        case 5:
            mode = 6;
            break;
        case 2:
            mode = 5;
            break;
        }
    }
    switch (mode) {
    case 1:
        video->mInfo = &g_modeInfo1;
        break;
    case 2:
        video->mInfo = &g_modeInfo2;
        break;
    case 3:
        video->mInfo = &g_modeInfo3;
        break;
    case 4:
        video->mInfo = &g_modeInfo4;
        break;
    case 5:
        video->mInfo = &g_modeInfo5;
        break;
    case 6:
        video->mInfo = &g_modeInfo6;
        break;
    case 7:
        video->mInfo = &g_modeInfo7;
        break;
    case 8:
        if (!VIGetDTVStatus()) {
            return 0;
        }
        video->mInfo = &g_modeInfo8;
        break;
    case 9:
        return 0;
    case 10:
        return 0;
    case 11:
        video->mInfo = &g_modeInfo11;
        break;
    }
    const VideoModeInfo* info = video->mInfo;
    int width = info->mWidth;
    video->mWidth = width;
    int height = info->mHeight;
    video->mHeight = height;
    int letterboxHeight = info->mLetterboxHeight;
    video->mLetterboxHeight = letterboxHeight;
    video->mId = info->mId;
    video->mFrameWidth = width;
    video->mFrameHeight = info->mLetterboxed ? letterboxHeight : height;
    video->unk1C = info->mProgressive ? info->unk18 : info->unk10;
    video->unk20 = video->mInfo->mProgressive ? video->mInfo->unk1C : video->mInfo->unk14;
    video->unk24 = video->mInfo->unk20;
    video->mProgressive = video->mInfo->mProgressive;
    video->mLetterboxed = video->mInfo->mLetterboxed;
    video->unk30 = video->mInfo->unk2C;
    return 1;
}

// 0x8015D8B4
int setVideoProgressive(VideoMode* video, int progressive)
{
    video->mProgressive = progressive;
    video->unk1C = progressive ? video->mInfo->unk18 : video->mInfo->unk10;
    video->unk20 = progressive ? video->mInfo->unk1C : video->mInfo->unk14;
    if (progressive) {
        video->mLetterboxed = 0;
        video->mFrameHeight = video->mHeight;
    }
    return 1;
}

// 0x8015D914
int setVideoLetterboxed(VideoMode* video, int letterboxed)
{
    video->mLetterboxed = letterboxed;
    video->mFrameHeight = letterboxed ? video->mLetterboxHeight : video->mHeight;
    if (letterboxed) {
        video->mProgressive = 0;
        video->unk1C = video->mInfo->unk10;
        video->unk20 = video->mInfo->unk14;
    }
    return 1;
}

// 0x8015D95C
// The letterboxed height follows (3/4 of it)
int setVideoSize(VideoMode* video, int width, int height)
{
    if (width > video->mInfo->mWidth || height > video->mInfo->mHeight) {
        return 0;
    }
    int letterboxHeight = height * 3 >> 2;
    video->mWidth = width;
    video->mHeight = height;
    video->mLetterboxHeight = letterboxHeight;
    video->mFrameWidth = width;
    video->mFrameHeight = video->mLetterboxed ? letterboxHeight : height;
    return 1;
}

// 0x8015D9BC
int setVideoWidth(VideoMode* video, int width)
{
    if (width > video->mInfo->mWidth) {
        return 0;
    }
    video->mWidth = width;
    video->mFrameWidth = width;
    return 1;
}

// 0x8015D9E8
int setVideoHeight(VideoMode* video, int height)
{
    if (height > video->mInfo->mHeight) {
        return 0;
    }
    int letterboxHeight = height * 3 >> 2;
    video->mHeight = height;
    video->mLetterboxHeight = letterboxHeight;
    video->mFrameHeight = video->mLetterboxed ? letterboxHeight : height;
    return 1;
}

// 0x8015DA34
int fn_8015DA34(VideoMode* video, int value)
{
    if (value != 1) {
        return 0;
    }
    video->unk30 = 1;
    return 1;
}
