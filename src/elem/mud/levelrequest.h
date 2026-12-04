#ifndef ELEM_MUD_LEVELREQUEST_H
#define ELEM_MUD_LEVELREQUEST_H
// The file name is made up (the original's isn't known).
// A request to change the level (the sim's SimRequests::mLevelRequest): the level switch node's
// (LevelSwitchNode::switchLevel, elem/mud/nodes.cpp), the front end's new games
// (jackmain/frontend.cpp) and the saved games' (jackmain/savegame.cpp, which declares it with fixed
// strings). The names are made up.

unsigned long strlcpy(char* dst, const char* src, unsigned long size);

// A path or name (an empty one for null)
struct PathBuffer {
    PathBuffer() { mText[0] = 0; }
    void set(const char* text)
    {
        if (text) {
            strlcpy(mText, text, sizeof(mText));
        } else {
            mText[0] = 0;
        }
    }

    /* 0x00 */ char mText[0x104];
};

struct LevelRequest {
    /* 0x000 */ PathBuffer mCutScene;
    /* 0x104 */ PathBuffer mLevel;
    /* 0x208 */ PathBuffer mStartSpot;
};

#endif
